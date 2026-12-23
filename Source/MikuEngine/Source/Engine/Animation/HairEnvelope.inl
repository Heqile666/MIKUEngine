// A one-sided contact field for open, layered or two-sided garments. A
// closest-normal query on those surfaces can pull a lock inside the garment
// when the limb passes between the lock and the outer layer. Directions and
// the active region are specified in the binding's anchor frame.
struct Envelope
{
    struct Sample { Index first; float u,v; };
    Index joint=Missing;
    V direction{}, tangent{};
    float pitch=0.f, margin=0.f, slope=0.f, cushion=0.f, reach=0.f;
    std::vector<Sample> samples;
    std::vector<Index> faces;
    std::vector<float> influence;
    std::vector<std::string> followerSlots;
    // A soft, sliding upper bound on separation for selected loose ends.
    // The ordinary one-sided envelope remains the fallback at large gaps.
    ContactTree support;
    std::vector<float> drape;
    float follow=0.f, slack=0.f, capture=0.f;

    template<class Lookup>
    Envelope(const MeshAsset& mesh,const nlohmann::json& item,const Lookup& section,
             const std::vector<Point>& points,const std::vector<V>& centers)
    {
        const auto& skin=*mesh.skin;
        const auto& bind=skin.referenceVertices;
        const auto& bones=skin.skeleton.bones;
        if (item.contains("followerSlots"))
        { followerSlots=item.at("followerSlots").get<std::vector<std::string>>(); }
        const auto name=item.at("anchor").get<std::string>();
        for (Index i=0;i<bones.size();++i) { if (bones[i].name==name) { joint=i; break; } }
        if (joint==Missing) { throw std::runtime_error("Unknown hair envelope anchor: "+name); }
        const auto& axis=item.at("direction");
        if (!axis.is_array() || axis.size()!=3) { throw std::runtime_error("Expected hair envelope direction"); }
        for (int k=0;k<3;++k) { direction[k]=axis.at(k).get<float>(); }
        const float start=item.at("fromMeters").get<float>(), end=item.at("fullMeters").get<float>();
        pitch=item.value("pitchMeters",.01f);
        margin=item.value("marginMeters",.01f);
        slope=item.value("slope",1.f);
        cushion=item.value("cushionMeters",.02f);
        reach=item.value("reachMeters",0.f);
        if (!(Sqr(direction)>1.e-10f && std::isfinite(Sqr(direction)) &&
              std::isfinite(start) && std::isfinite(end) && end>start &&
              pitch>=.002f && pitch<=.1f && margin>=0.f && margin<=.1f &&
              slope>=.1f && slope<=10.f && cushion>=0.f && cushion<=.2f && reach>=0.f && reach<=2.f))
        { throw std::runtime_error("Invalid hair envelope parameters"); }
        direction=glm::normalize(direction);
        tangent=glm::normalize(glm::cross(direction,std::abs(direction.y)<.9f ? V(0,1,0) : V(1,0,0)));
        const auto& frame=skin.referenceGlobals[joint];
        const float radius=item.value("targetRadiusMeters",0.f);
        if (!(radius>=0.f && std::isfinite(radius))) { throw std::runtime_error("Invalid envelope target radius"); }
        const V n=glm::normalize(glm::mat3(frame)*direction);
        // Fade along the anchor-local height before the envelope reaches
        // another articulated part (for example the ear above a shoulder).
        const float top=item.value("topMeters",0.f);
        const float fade=item.value("fadeMeters",0.f);
        if (!(fade>=0.f && std::isfinite(fade) && std::isfinite(top))) { throw std::runtime_error("Invalid envelope fade"); }
        const V up=glm::normalize(V(frame[0]));
        const bool island=item.value("byIsland",false);
        influence.reserve(points.size());
        for (const auto& p : points)
        {
            const V ref=island ? centers[influence.size()] : bind[p.vertex].position;
            const float depth=glm::dot(ref-V(frame[3]),n);
            const float mask=fade>0.f ? 1.f-glm::smoothstep(top-fade,top,glm::dot(bind[p.vertex].position-V(frame[3]),up)) : 1.f;
            influence.push_back(mask*glm::smoothstep(start,end,depth));
        }
        std::set<Index> used;
        const auto& targets=item.at("targets");
        if (!targets.is_array()) { throw std::runtime_error("Expected hair envelope targets"); }
        for (const auto& slot : targets)
        {
            const auto s=section(slot);
            if (!used.insert(s).second) { throw std::runtime_error("Duplicate hair envelope target"); }
            const auto& part=mesh.sections[s];
            // Fixed barycentric samples survive folds and large rotations.
            // Re-tessellating from the current pose causes popping as a span
            // crosses the threshold between two subdivision counts.
            for (Index j=0;j+2<part.vertexCount;j+=3)
            {
                const Index v=part.firstVertex+j;
                const V a=bind[v].position,b=bind[v+1].position,c=bind[v+2].position;
                if (radius>0.f && Sqr((a+b+c)/3.f-V(frame[3]))>Sqr(radius)) { continue; }
                const float size=std::sqrt((std::max)({Sqr(a-b),Sqr(b-c),Sqr(c-a)}));
                const int steps=int(std::clamp(std::ceil(size/pitch),1.f,24.f));
                if (samples.size()>4000000) { throw std::runtime_error("Hair envelope too dense"); }
                faces.push_back(v);
                for (int u=0;u<=steps;++u) for (int w=0;w<=steps-u;++w)
                { samples.push_back({v,float(u)/steps,float(w)/steps}); }
            }
        }
        if (samples.empty()) { throw std::runtime_error("Empty hair envelope"); }
        if (!item.contains("drape")) { return; }
        const auto& params=item.at("drape");
        follow=params.at("strength").get<float>();
        slack=params.at("slackMeters").get<float>();
        capture=params.at("reachMeters").get<float>();
        if (!(follow>=0.f && follow<=1.f && slack>=0.f && capture>slack && capture<=1.f))
        { throw std::runtime_error("Invalid hair drape"); }
        const auto mask=[&](const char* key) {
            std::set<Index> ids;
            for (const auto& jointName : params.at(key).get<std::vector<std::string>>())
            {
                Index j=0;
                while (j<bones.size() && bones[j].name!=jointName) { ++j; }
                if (j==bones.size()) { throw std::runtime_error("Unknown drape joint: "+jointName); }
                ids.insert(j);
            }
            return ids;
        };
        const auto ends=mask("joints"), contact=mask("supportJoints");
        const auto weight=[&](Index v,const auto& joints) {
            const auto& w=skin.influences[v];
            float sum=0.f;
            for (int k=0;k<4;++k) { if (joints.count(w.joints[k])) { sum+=w.weights[k]; } }
            return sum;
        };
        for (const auto& p : points)
        { drape.push_back(glm::smoothstep(.05f,.68f,weight(p.vertex,ends))*(1.f-p.rootWeight)*p.mobility); }
        for (const auto v : faces)
        {
            const float w=weight(v,contact)+weight(v+1,contact)+weight(v+2,contact);
            if (w>1.5f) { support.faces.push_back(v); }
        }
        if (support.faces.empty()) { throw std::runtime_error("Missing drape support"); }
        support.Build(bind,0,Index(support.faces.size()));
    }

    struct Field
    {
        const Envelope& source;
        V n{},x{},y{},origin{};
        float cell=0.f;
        int width=0,height=0;
        std::vector<float> z;
        Field(const Envelope& e,const SkeletalMeshPose& pose) : source(e)
        {
            if (e.joint>=pose.modelTransforms.size()) { return; }
            const auto& frame=pose.modelTransforms[e.joint];
            n=glm::normalize(glm::mat3(frame)*e.direction);
            y=glm::normalize(glm::cross(n,glm::mat3(frame)*e.tangent));
            x=glm::cross(y,n);
            origin=V(frame[3]);
            // Anchor grid coordinates to the skeleton, not the moving bounds.
            // Pad past the silhouette so the extension has fallen away before
            // leaving the grid. Bound memory for unusually large assets.
            float extentX=0.f,extentY=0.f,depth=0.f;
            const auto& vertices=pose.vertices;
            // Only triangle corners set the bounds. The old sample order
            // visits a, c, b for every triangle, independently of pitch.
            struct Batch
            {
                size_t index;
                float extentX=0.f,extentY=0.f,depth=0.f;
                std::vector<float> grid;
            };
            constexpr size_t MaxBatches=24;
            std::array<Batch,MaxBatches> batches;
            const size_t count=(std::min)(MaxBatches,1+(e.samples.size()-1)/32768);
            for (size_t i=0;i<count;++i) { batches[i].index=i; }
            const auto bounds=[&](Batch& batch) {
                const auto begin=e.faces.size()*batch.index/count;
                const auto end=e.faces.size()*(batch.index+1)/count;
                float ex=0.f,ey=0.f,d=0.f;
                for (size_t k=begin;k<end;++k)
                {
                    const Index v=e.faces[k];
                    for (const auto j : {v,v+2u,v+1u})
                    {
                        const V p=vertices[j].position-origin;
                        ex=(std::max)(ex,std::abs(glm::dot(p,x)));
                        ey=(std::max)(ey,std::abs(glm::dot(p,y)));
                        d=(std::max)(d,glm::dot(p,n));
                    }
                }
                batch.extentX=ex; batch.extentY=ey; batch.depth=d;
            };
            if (count==1) { bounds(batches[0]); }
            else { std::for_each(std::execution::par,batches.begin(),batches.begin()+count,bounds); }
            for (size_t i=0;i<count;++i)
            {
                extentX=(std::max)(extentX,batches[i].extentX);
                extentY=(std::max)(extentY,batches[i].extentY);
                depth=(std::max)(depth,batches[i].depth);
            }
            const float padding=(depth+e.margin+e.cushion)/e.slope+2.f*e.pitch;
            cell=(std::max)(e.pitch,((std::max)(extentX,extentY)+padding)/384.f);
            if (!std::isfinite(cell) || !std::isfinite(Sqr(x))) { return; }
            width=2*int(std::ceil((extentX+padding)/cell))+3;
            height=2*int(std::ceil((extentY+padding)/cell))+3;
            origin-=x*(float(width/2)*cell)+y*(float(height/2)*cell);
            x/=cell; y/=cell;
            // Every batch owns its splats, including the one-cell border
            // reached by neighbouring samples. Reduce the max in input order
            // before extending, keeping exactly the same sample arithmetic.
            const auto cells=size_t(width)*height;
            constexpr size_t scratchFloats=16*1024*1024/sizeof(float);
            const size_t lanes=(std::min)(count,1+scratchFloats/cells);
            const float cost=e.slope*cell;
            const auto raster=[&](Batch& batch) {
                auto& grid=batch.grid;
                grid.assign(cells,-FLT_MAX);
                const size_t begin=e.samples.size()*batch.index/lanes;
                const size_t end=e.samples.size()*(batch.index+1)/lanes;
                for (size_t k=begin;k<end;++k)
                {
                    const auto& s=e.samples[k];
                    const V a=vertices[s.first].position;
                    const V p=a-origin+(vertices[s.first+1].position-a)*s.u+(vertices[s.first+2].position-a)*s.v;
                    const float u=glm::dot(x,p),v=glm::dot(y,p);
                    if (!(u>=0.f && v>=0.f && u<width-1 && v<height-1)) { continue; }
                    const float d=glm::dot(n,p);
                    const int i=int(u),j=int(v);
                    const float dx=u-i,dy=v-j;
                    auto* a0=&grid[j*width+i];
                    a0[0]=(std::max)(a0[0],d-cost*(dx+dy));
                    a0[1]=(std::max)(a0[1],d-cost*(1.f-dx+dy));
                    a0[width]=(std::max)(a0[width],d-cost*(dx+1.f-dy));
                    a0[width+1]=(std::max)(a0[width+1],d-cost*(2.f-dx-dy));
                }
            };
            if (lanes==1) { raster(batches[0]); }
            else { std::for_each(std::execution::par,batches.begin(),batches.begin()+lanes,raster); }
            z.swap(batches[0].grid);
            for (size_t i=1;i<lanes;++i)
            {
                const auto& grid=batches[i].grid;
                for (size_t k=0;k<cells;++k) { z[k]=(std::max)(z[k],grid[k]); }
            }
            // Separable max-plus distance transform. A bounded slope rounds
            // off the edge of an arm before the hair slides past its outline.
            const auto extend=[&](int i,int prev) { z[i]=(std::max)(z[i],z[prev]-cost); };
            for (int j=0;j<height;++j)
            {
                const int k=j*width;
                for (int i=1;i<width;++i) { extend(k+i,k+i-1); }
                for (int i=width-1;i>0;--i) { extend(k+i-1,k+i); }
            }
            for (int i=width;i<width*height;++i) { extend(i,i-width); }
            for (int i=width*height-1;i>=width;--i) { extend(i-width,i); }
            // For open cloth, average out folds smaller than the contact
            // band. The original field is a hard lower bound at every node.
            const int r=(std::min)(int(e.cushion/cell),16);
            if (r>1 && e.reach==0.f)
            {
                std::vector<float> row(cells);
                const auto blur=[&](int start,int stride,int length,bool last) {
                    double sum=0.;
                    const auto at=[&](int i) { return start+std::clamp(i,0,length-1)*stride; };
                    const auto& input=last ? row : z;
                    for (int i=-r;i<=r;++i) { sum+=input[at(i)]; }
                    for (int i=0;i<length;++i)
                    {
                        const int k=start+stride*i;
                        const float h=float(sum/(2*r+1));
                        if (last) { z[k]=(std::max)(z[k],h+.5f*cost*r); }
                        else { row[k]=h; }
                        sum+=double(input[at(i+r+1)])-input[at(i-r)];
                    }
                };
                for (int j=0;j<height;++j) { blur(j*width,1,width,false); }
                for (int i=0;i<width;++i) { blur(i,width,height,true); }
            }
        }

        V Push(Index i,V p,V displacement,float gap,bool slide=false) const
        {
            return Project(source.influence[i],p,displacement,gap,slide);
        }

        V Project(float w,V p,V displacement,float gap,bool slide=false) const
        {
            if (w<=0.f || z.empty()) { return V(0); }
            const V q=p+displacement-origin;
            const float u=glm::dot(x,q),v=glm::dot(y,q);
            if (!(u>=0.f && v>=0.f && u<width-1 && v<height-1)) { return V(0); }
            const auto* h=&z[int(v)*width+int(u)];
            const float t=u-int(u);
            const float heightAtPoint=glm::mix(glm::mix(h[0],h[1],t),glm::mix(h[width],h[width+1],t),v-int(v));
            const float penetration=heightAtPoint+gap+source.margin-glm::dot(n,p-origin);
            // Ease into the contact over a narrow band. Compare the required
            // correction with the current one so repeated projections do not
            // stiffen the feathered boundary.
            const float r=source.cushion;
            if (!slide && penetration<=-r) { return V(0); }
            const float lift=slide || penetration>=r ? penetration : Sqr(penetration+r)/(4.f*r);
            // A depth maximum can be a completely different fold when
            // the anchor rotates. A distant layer is not a backstop.
            const float reach=source.reach;
            const float local=reach>0.f ? 1.f-glm::smoothstep(reach,2.f*reach,penetration) : 1.f;
            const float need=w*local*lift-glm::dot(n,displacement);
            if (need<=0.f || local<=0.f) { return V(0); }
            if (!slide && source.reach==0.f) { return n*need; }
            // Project onto the sloping surface, allowing a ribbon to slip
            // around the silhouette while the length constraints tighten.
            // Interpolate centred slopes at the grid nodes. Differentiating
            // the four heights of the current cell directly creates a jump
            // in the contact normal each time a lock crosses a grid line.
            const auto sample=[&](int offset) {
                const float* d=h+offset;
                return glm::mix(glm::mix(d[0],d[1],t),glm::mix(d[width],d[width+1],t),v-int(v));
            };
            const int radius=(std::min)({3,int(u),int(v),width-2-int(u),height-2-int(v)});
            if (radius<=0) { return n*need; }
            const float du=(sample(radius)-sample(-radius))/(2.f*radius);
            const float dv=(sample(radius*width)-sample(-radius*width))/(2.f*radius);
            const V grad=n-w*local*(du*x+dv*y);
            return grad*(need/Sqr(grad));
        }
    };
};
