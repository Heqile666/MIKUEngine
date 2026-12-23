// Bind once in mesh space, then refit the body after skinning, blend shapes
// and independent per-section simulations have been composed.
struct HairSurface
{
    using Index=std::uint32_t;
    using V=glm::vec3;
    static constexpr Index Missing=UINT32_MAX;
    static constexpr float Pitch=.006f;
    static float Sqr(float v) { return v*v; }
    static float Sqr(V v) { return glm::dot(v,v); }
    #include "GarmentContact.inl"
    using Key=std::array<float,3>;
    struct Point
    {
        Index vertex;
        float mobility=1.f, gap=0.f;
        Index face=Missing;
        V bary{};
        float extent=0.f;
        float rootWeight=0.f;
        float bindHeight=0.f;
        bool nearAnchor=false;
        V localRoot{};
        float degree=0.f;
    };
    struct Copy { Index vertex, point, section; };
    #include "HairEnvelope.inl"
    struct Constraint
    {
        Index i,j;
        float limit,share;
    };
    // A welded island never shares endpoints with a different island.
    // Keep the original projection order inside each one.
    struct Island
    {
        V center{};
        std::vector<Index> active;
        std::vector<Constraint> stretch;
        std::vector<glm::uvec2> longEdges;
    };
    struct Panel
    {
        Index primary;
        Index anchor=Missing;
        // A pinned scalp cannot yield to a loose garment. Resolve the
        // opted-in garment draws against this anchor-local volume first.
        std::vector<Index> guardNodes;
        std::vector<Copy> guardCopies;
        std::vector<glm::uvec2> guardEdges;
        V guardCenter{};
        float guardRadius=0.f;
        std::vector<Point> points;
        std::vector<Copy> copies;
        std::vector<glm::uvec2> thickness;
        std::vector<glm::uvec3> triangles;
        std::vector<V> edgeLimits; // Per triangle, in xy / yz / zx order.
        std::vector<Envelope> envelopes;
        std::vector<Island> islands;
        // Pose followers can reuse these grids after the leader finishes
        // skinning, even when the follower was requested first.
        mutable std::vector<Envelope::Field> fields;
        std::vector<Constraint> stretch;
        mutable std::vector<V> previousWorld;
        mutable std::uint64_t lastFrame=0;
    };
    ContactTree tree;
    std::vector<Panel> panels;
    float clearance=0.f;
    bool contacts=false;
    bool layerContacts=false;

    // The body BVH can include clothing and props. An inset belongs to
    // the attachment surface only, never to a passing sleeve or finger.
    static bool OnAnchor(const MeshSkinning& skin,Index anchor,Index face,V bary)
    {
        if (face==Missing) { return false; }
        float weight=0.f;
        for (int j=0;j<3;++j)
        {
            const auto& w=skin.influences[face+j];
            for (int k=0;k<4;++k)
            { if (w.joints[k]==anchor) { weight+=bary[j]*w.weights[k]; } }
        }
        return weight>.04f;
    }

    // A lock can have two skins joined along a thin ridge. A contact on
    // the inner skin must not push it through the visible one. Restrict
    // pairs to the same three-ring neighbourhood, so neighbouring loose
    // locks can pass and slide without being linked in the bind pose.
    static void BindThickness(Panel& panel,const MeshSkinning& skin)
    {
        const auto rest=[&](Index i){ return skin.referenceVertices[panel.points[i].vertex].position; };
        std::vector<V> normals(panel.points.size(),V(0));
        std::vector<std::vector<Index>> neighbours(panel.points.size());
        for (const auto t : panel.triangles)
        {
            const V n=glm::cross(rest(t.y)-rest(t.x),rest(t.z)-rest(t.x));
            for (auto i : {t.x,t.y,t.z}) { normals[i]+=n; }
        }
        for (auto& n : normals) { if (Sqr(n)>1.e-20f) { n=glm::normalize(n); } }
        for (const auto& e : panel.stretch)
        {
            neighbours[e.i].push_back(e.j);
            neighbours[e.j].push_back(e.i);
        }
        for (const auto& island : panel.islands)
        for (auto i : island.active)
        {
            // Scalp seating moves a point toward its attachment and cannot
            // serve as evidence of a collision on the opposite surface.
            if (panel.points[i].rootWeight>0.f) { continue; }
            float best=Sqr(3.f*Pitch);
            Index mate=Missing;
            for (auto adjacent : neighbours[i])
            for (auto via : neighbours[adjacent])
            for (auto j : neighbours[via])
            {
                if (panel.points[j].rootWeight>0.f || glm::dot(normals[i],normals[j])>-.5f) { continue; }
                const V d=rest(j)-rest(i);
                const float r=Sqr(d);
                if (r>=best || r<1.e-12f) { continue; }
                const float h=.5f*std::sqrt(r);
                if (glm::dot(normals[i],d)<-h && glm::dot(normals[j],d)>h)
                { mate=j; best=r; }
            }
            if (mate!=Missing) { panel.thickness.emplace_back(i,mate); }
        }
    }

    HairSurface(const MeshAsset& mesh, const nlohmann::json& config, const SecondaryMotionSettings& settings,
                const MotionRig& rig, Index owner)
    {
        clearance=settings.hairPhysics.surfaceGap;
        contacts=settings.hairPhysics.surfaceCollision && settings.hairPhysics.solver!=HairSolver::Legacy;
        layerContacts=settings.hairPhysics.selfCollision;
        const auto& skin=*mesh.skin;
        const auto& bind=skin.referenceVertices;
        const auto section=[&](const nlohmann::json& name) {
            const auto slot=mesh.info.FindSlot(name.get<std::string>());
            const auto& slots=mesh.info.sectionSlots;
            if (slot)
            {
                const auto it=std::find(slots.begin(),slots.end(),*slot);
                if (it!=slots.end() && size_t(it-slots.begin())<mesh.sections.size()) { return Index(it-slots.begin()); }
            }
            throw std::runtime_error("Unknown hair surface slot: "+name.dump());
        };
        std::set<Index> used;
        for (const auto& name : config.at("targets"))
        {
            const Index s=section(name);
            if (!used.insert(s).second) { throw std::runtime_error("Duplicate hair contact target"); }
            const auto& part=mesh.sections[s];
            for (Index j=0; j+2<part.vertexCount; j+=3) { tree.faces.push_back(part.firstVertex+j); }
        }
        if (tree.faces.empty()) { throw std::runtime_error("Empty hair contact mesh"); }
        tree.Build(bind,0,Index(tree.faces.size()));
        const ContactTree::Pose rest(tree,bind);
        const auto guides=HairGuides(skin,rig);
        const auto key=[&](Index v) {
            const auto p=skin.bindVertices[v].position;
            return Key{p.x,p.y,p.z};
        };
        for (const auto& layer : config.at("layers"))
        {
            if (!layer.is_array() || layer.empty()) { throw std::runtime_error("Empty hair layer list"); }
            std::vector<Index> slots;
            for (const auto& name : layer)
            {
                auto id=section(name);
                if (!used.insert(id).second) { throw std::runtime_error("Hair layers must be disjoint from targets"); }
                slots.push_back(id);
            }
            if (owner!=Missing && std::find(slots.begin(),slots.end(),owner)==slots.end()) { continue; }
            auto& panel=panels.emplace_back();
            panel.primary=slots.front();
            const auto& part=mesh.sections[panel.primary];
            const auto it=settings.physicsPaint.find(panel.primary);
            const auto* paint=it!=settings.physicsPaint.end() && it->second.kind==PhysicsKind::Hair &&
                it->second.VertexCount()==part.vertexCount && it->second.topology==PhysicsTopology(mesh,panel.primary)
                ? &it->second : nullptr;
            std::map<Key,Index> map;
            std::vector<Index> ids;
            for (Index j=0;j<part.vertexCount;++j)
            {
                const auto v=part.firstVertex+j;
                const auto entry=map.emplace(key(v),Index(panel.points.size()));
                const auto id=entry.first->second;
                ids.push_back(id);
                if (entry.second)
                {
                    auto& a=panel.points.emplace_back();
                    a.vertex=v;
                    const auto& weights=skin.influences[v];
                    bool driven=false;
                    for (unsigned k=0;k<4;++k)
                    { driven|=weights.weights[k]>0.f && guides[weights.joints[k]]!=Missing; }
                    // A lock welded to the head can still clip a moving
                    // shoulder. Allow contact on those patches in Replace.
                    if (!contacts || (!driven && settings.hair.mode!=MotionMode::Replace)) { a.mobility=0.f; }
                    a.gap=settings.hairPhysics.surfaceGap;
                    ContactTree::Pose::Hit hit{Sqr(.06f)};
                    if (a.mobility>0.f) { rest.Query(0,bind[v].position,hit); }
                    if (hit.face!=Missing && Sqr(hit.normal)>1.e-12f)
                    {
                        const float h=glm::dot(hit.offset,glm::normalize(hit.normal));
                        a.bindHeight=HairBindHeight(h,hit.d2);
                        // Preserve intentional roots seated under the scalp.
                        // Only the local patch may retain its original inset.
                        if (h<-.008f) { a.gap=h; }
                        a.face=hit.face; a.bary=hit.bary;
                        a.extent=.08f-std::sqrt(hit.d2);
                    }
                }
                if (paint)
                {
                    const float m=paint->Value(&PhysicsPaint::mask,j,1.f)*(1.f-paint->Value(&PhysicsPaint::pin,j,0.f))*
                                  paint->Value(&PhysicsPaint::motionWeight,j,1.f);
                    panel.points[id].mobility=(std::min)(panel.points[id].mobility,m);
                }
            }
            // Open scalp seams have no unique inside/outside. Preserve the
            // authored head-local seating of the cap and blend out down the
            // neck, without pinning loose locks at the same height.
            if (contacts && config.contains("rootBinding") && settings.hair.mode==MotionMode::Replace)
            {
                const auto& root=config.at("rootBinding");
                if (section(root.at("surface"))==panel.primary)
                {
                    const auto name=root.at("anchor").get<std::string>();
                    const auto& bones=skin.skeleton.bones;
                    for (Index j=0;j<bones.size();++j) { if (bones[j].name==name) { panel.anchor=j; break; } }
                    V axis;
                    for (int j=0;j<3;++j) { axis[j]=root.at("direction").at(j).get<float>(); }
                    const float lo=root.at("fromMeters").get<float>(),hi=root.at("fullMeters").get<float>();
                    if (panel.anchor==Missing || !std::isfinite(Sqr(axis)) || !(Sqr(axis)>1.e-10f) ||
                        !(hi>lo) || !std::isfinite(hi-lo)) { throw std::runtime_error("Invalid hair root binding"); }
                    if (root.contains("guard"))
                    {
                        const auto& guard=root.at("guard");
                        const auto& center=guard.at("centerMeters");
                        const auto& layers=guard.at("layers");
                        panel.guardRadius=guard.at("radiusMeters").get<float>();
                        if (!layers.is_array() || !center.is_array() || center.size()!=3 ||
                            !(panel.guardRadius>0.f && std::isfinite(panel.guardRadius)))
                        { throw std::runtime_error("Invalid hair root guard"); }
                        for (int k=0;k<3;++k) { panel.guardCenter[k]=center.at(k).get<float>(); }
                        if (!std::isfinite(Sqr(panel.guardCenter))) { throw std::runtime_error("Invalid guard center"); }
                        std::map<Key,Index> nodes;
                        std::set<std::pair<Index,Index>> edges;
                        for (const auto& layerName : layers)
                        {
                            const auto slot=section(layerName);
                            if (slot==panel.primary) { throw std::runtime_error("Guard must target a separate layer"); }
                            const auto& draw=mesh.sections[slot];
                            for (Index j=0;j+2<draw.vertexCount;j+=3)
                            {
                                Index tri[3];
                                for (Index k=0;k<3;++k)
                                {
                                    const Index v=draw.firstVertex+j+k;
                                    const auto [it,fresh]=nodes.emplace(key(v),Index(nodes.size()));
                                    if (fresh) { panel.guardNodes.push_back(v); }
                                    tri[k]=it->second;
                                    panel.guardCopies.push_back({v,tri[k],slot});
                                }
                                for (int k=0;k<3;++k)
                                {
                                    const auto i=tri[k],j2=tri[(k+1)%3];
                                    if (i!=j2 && edges.emplace(std::minmax(i,j2)).second)
                                    { panel.guardEdges.emplace_back(i,j2); }
                                }
                            }
                        }
                    }
                    const auto inverse=glm::inverse(skin.referenceGlobals[panel.anchor]);
                    axis=glm::normalize(axis);
                    for (auto& a : panel.points)
                    {
                        const auto& w=skin.influences[a.vertex];
                        a.localRoot=V(inverse*glm::vec4(bind[a.vertex].position,1.f));
                        for (int k=0;k<4;++k)
                        {
                            if (w.joints[k]==panel.anchor)
                            { a.rootWeight=glm::smoothstep(.04f,.28f,w.weights[k])*glm::smoothstep(lo,hi,glm::dot(axis,a.localRoot)); }
                        }
                        a.nearAnchor=OnAnchor(skin,panel.anchor,a.face,a.bary);
                        if (a.nearAnchor && a.rootWeight>0.f && a.bindHeight<0.f)
                        {
                            // Do not first push a shallow seated root out
                            // and then blend it back through the scalp.
                            a.gap=a.bindHeight;
                        }
                    }
                }
            }
            for (auto s : slots)
            {
                const auto& layerPart=mesh.sections[s];
                for (Index j=0;j<layerPart.vertexCount;++j)
                {
                    const auto v=layerPart.firstVertex+j;
                    const auto found=map.find(key(v));
                    if (found!=map.end()) { panel.copies.push_back({v,found->second,s}); }
                }
            }
            if (contacts)
            {
                const auto& envelopes=config.contains("envelopes") ? config.at("envelopes") : nlohmann::json::array();
                if (!envelopes.is_array()) { throw std::runtime_error("Expected hair envelope list"); }
                // A curved ribbon may wrap from behind the ear to the chest.
                // Choose a consistent contact side across each welded island.
                std::vector<Index> parent(panel.points.size());
                std::iota(parent.begin(),parent.end(),0u);
                const auto find=[&](Index i) {
                    while (i!=parent[i]) { parent[i]=parent[parent[i]]; i=parent[i]; }
                    return i;
                };
                // Diffusion and the first relaxation sweeps visit all three
                // edges of every triangle, including shared edges twice.
                // Only the later island constraints use the unique graph.
                std::vector<glm::uvec2> longEdges;
                std::set<std::pair<Index,Index>> unique;
                panel.triangles.reserve(ids.size()/3);
                panel.edgeLimits.reserve(ids.size()/3);
                for (Index j=0;j+2<ids.size();j+=3)
                {
                    const glm::uvec3 t(ids[j],ids[j+1],ids[j+2]);
                    panel.triangles.push_back(t);
                    V limits;
                    for (int k=0;k<3;++k)
                    {
                        const Index x=t[k],y=t[(k+1)%3];
                        parent[find(x)]=find(y);
                        auto& u=panel.points[x];
                        auto& v=panel.points[y];
                        ++u.degree; ++v.degree;
                        const float len=glm::distance(bind[u.vertex].position,bind[v.vertex].position);
                        limits[k]=1.10f*len;
                        if (!unique.insert(std::minmax(x,y)).second) { continue; }
                        const float a=u.mobility*(1.f-u.rootWeight), b=v.mobility*(1.f-v.rootWeight);
                        if (a+b<=1.e-6f) { continue; }
                        panel.stretch.push_back({x,y,len+(std::min)(len*.07f+.0003f,.002f),a/(a+b)});
                        if (len>4.f*Pitch && a*b>0.f) { longEdges.emplace_back(x,y); }
                    }
                    panel.edgeLimits.push_back(limits);
                }
                unique.clear();
                std::vector<Index> indices(parent.size(),Missing);
                for (Index i=0;i<parent.size();++i)
                {
                    auto& id=indices[find(i)];
                    if (id==Missing) { id=Index(panel.islands.size()); panel.islands.emplace_back(); }
                    const auto& a=panel.points[i];
                    if (a.mobility>0.f && a.rootWeight<1.f) { panel.islands[id].active.push_back(i); }
                }
                for (const auto& edge:panel.stretch) { panel.islands[indices[find(edge.i)]].stretch.push_back(edge); }
                for (const auto& edge:longEdges) { panel.islands[indices[find(edge.x)]].longEdges.push_back(edge); }
                BindThickness(panel,skin);
                // Only SeparateLayers needs the global order after binding.
                if (!layerContacts || panel.anchor!=Missing || panel.islands.size()<2)
                { std::vector<Constraint>().swap(panel.stretch); }
                std::vector<glm::vec4> totals(parent.size(),glm::vec4(0));
                std::vector<V> centers(parent.size());
                for (Index i=0;i<parent.size();++i)
                { totals[find(i)]+=glm::vec4(bind[panel.points[i].vertex].position,1.f); }
                for (Index i=0;i<parent.size();++i)
                {
                    const auto root=find(i);
                    const auto t=totals[root];
                    panel.islands[indices[root]].center=centers[i]=V(t)/t.w;
                }
                for (const auto& item : envelopes)
                {
                    if (section(item.at("surface"))==panel.primary)
                    {
                        auto& envelope=panel.envelopes.emplace_back(mesh,item,section,panel.points,centers);
                        if (settings.hairPhysics.solver==HairSolver::Hybrid)
                        { envelope.follow*=settings.hairPhysics.constraintScale; }
                    }
                }
            }
        }
    }

    // Separate overlaid locks when the same envelope would flatten both
    // onto its surface. Measure relative compression along the envelope
    // normal. Query neighbours in the current tangent plane every frame
    // so the sheets can slide without permanent cross-strand tethers.
    template<class Position>
    static void SeparateLayers(const Panel& panel,const Envelope::Field& field,const MeshSkinning& skin,
                               const Position& position,std::vector<V>& q)
    {
        if (field.z.empty() || panel.islands.size()<2 || panel.anchor!=Missing) { return; }
        const auto& source=field.source;
        const V axis=glm::normalize(glm::mat3(skin.referenceGlobals[source.joint])*source.direction);
        const int width=(field.width+2)/3,height=(field.height+2)/3;
        struct Sample { glm::vec2 uv; float order,depth,push; Index next; };
        std::vector<Sample> samples(q.size());
        std::vector<Index> bins(size_t(width)*height,Missing);
        for (const auto& island : panel.islands)
        for (auto i : island.active)
        {
            if (source.influence[i]<=0.f) { continue; }
            auto& a=samples[i];
            const V d=q[i]-field.origin;
            a.uv=glm::vec2(glm::dot(field.x,d),glm::dot(field.y,d))/3.f;
            a.order=glm::dot(island.center,axis);
            a.depth=glm::dot(field.n,position(i));
            a.push=glm::dot(field.n,q[i]-position(i));
            if (a.push<=0.f || a.uv.x<0.f || a.uv.y<0.f || a.uv.x>=width || a.uv.y>=height) { continue; }
            auto& head=bins[int(a.uv.x)+int(a.uv.y)*width];
            a.next=head; head=i;
        }
        std::vector<float> lift(q.size(),0.f);
        for (const auto& island : panel.islands)
        for (auto i : island.active)
        {
            if (source.influence[i]<=0.f) { continue; }
            const auto& a=samples[i];
            for (int y=(std::max)(0,int(a.uv.y)-1);y<height && y<=int(a.uv.y)+1;++y)
            for (int x=(std::max)(0,int(a.uv.x)-1);x<width && x<=int(a.uv.x)+1;++x)
            for (auto j=bins[x+y*width];j!=Missing;j=samples[j].next)
            {
                const auto& b=samples[j];
                const float h=a.depth-b.depth;
                if (a.order<=b.order+field.cell || h<=0.f || b.push<=a.push) { continue; }
                const float r=glm::distance(a.uv,b.uv);
                if (r>=1.f) { continue; }
                const float need=b.push-a.push-.5f*h-.75f*(std::max)(0.f,r-1.f/6.f)*field.cell;
                if (need<=0.f) { continue; }
                const float w=glm::smoothstep(0.f,.125f*field.cell,h)*
                    (1.f-glm::smoothstep(1.f/3.f,1.f,r))*source.influence[i]*source.influence[j];
                lift[i]=(std::max)(lift[i],w*need);
            }
        }
        // Spread the correction around the whole cross section before
        // limiting edge lengths. Never transfer it across island seams.
        for (int pass=0;pass<5;++pass)
        for (const auto& e : panel.stretch)
        {
            const float falloff=.25f*e.limit;
            lift[e.i]=(std::max)(lift[e.i],lift[e.j]-falloff);
            lift[e.j]=(std::max)(lift[e.j],lift[e.i]-falloff);
        }
        for (Index i=0;i<q.size();++i) { q[i]+=field.n*lift[i]; }
    }

    // Transmission and inverted hulls can have different winding. Register
    // them after all per-corner and section blends, even without contacts.
    // Large translucent follower triangles can cut straight through a
    // fold while all three corners are clear. Sample the projected surface
    // of each face. Apply the largest residual as a common normal shift,
    // sharing it across UV seams so adjacent triangles do not split.
    void ProjectLayer(SkeletalMeshPose& pose,Index first,Index count,const Envelope::Field& field,
                      float fade,std::vector<Index>& dirty) const
    {
        if (field.z.empty() || !count || count%3) { return; }
        const auto& bind=pose.asset->skin->bindVertices;
        std::map<Key,Index> welded;
        std::vector<Index> points(count);
        std::vector<V> outside(count);
        std::vector<float> residual(count,0.f);
        for (Index j=0;j<count;++j)
        {
            const V p=pose.vertices[first+j].position;
            const V q=bind[first+j].position;
            points[j]=welded.emplace(Key{q.x,q.y,q.z},j).first->second;
            outside[j]=p+field.Project(1.f,p,V(0),clearance);
        }
        // Parallel face queries never mutate an adjacent face's vertices.
        std::vector<Index> batches((count/3+31)/32);
        std::iota(batches.begin(),batches.end(),0u);
        std::for_each(std::execution::par,batches.begin(),batches.end(),[&](Index batch) {
            const Index end=(std::min)(count,96*(batch+1));
            for (Index j=96*batch;j<end;j+=3)
            {
                const V a=outside[j],u=outside[j+1]-a,v=outside[j+2]-a;
                const float len=std::sqrt((std::max)({Sqr(u),Sqr(v),Sqr(u-v)}));
                const int steps=int(std::clamp(std::ceil(len/(2.f*field.cell)),1.f,48.f));
                float shift=0.f;
                for (int k=0;k<=steps;++k) for (int h=0;h<=steps-k;++h)
                {
                    if ((k==0 && h==0) || k==steps || h==steps) { continue; }
                    const V p=a+u*(float(k)/steps)+v*(float(h)/steps);
                    const V push=field.Project(1.f,p,V(0),clearance);
                    shift=(std::max)(shift,glm::dot(field.n,push));
                }
                residual[j]=shift;
            }
        });
        std::vector<float> extra(count,0.f);
        for (Index j=0;j<count;++j)
        {
            auto& value=extra[points[j]];
            value=(std::max)(value,residual[j-j%3]);
        }
        for (Index j=0;j<count;++j)
        {
            const auto v=first+j;
            auto& p=pose.vertices[v].position;
            const V offset=outside[j]-p+field.n*extra[points[j]];
            if (Sqr(offset)<1.e-16f) { continue; }
            p+=fade*offset;
            const auto block=v/MeshSkinning::VerticesPerBlock;
            if (dirty.empty() || dirty.back()!=block) { dirty.push_back(block); }
        }
    }

    void Sync(SkeletalMeshPose& pose,const SkeletalMeshComponent& component,Index owner,
              std::vector<Index>& dirty) const
    {
        for (const auto& panel : panels)
        {
            if (owner!=Missing && owner!=panel.primary) { continue; }
            if (owner==Missing && component.sectionPhysics.count(panel.primary)) { continue; }
            // Copies are contiguous by section. Section overrides may change
            // between poses, but are constant for all copies in one draw.
            Index lastSection=Missing;
            bool enabled=false;
            for (const auto& c : panel.copies)
            {
                if (lastSection!=c.section)
                {
                    lastSection=c.section;
                    enabled=c.section!=panel.primary && !component.animationOnlySections.count(c.section) &&
                        !component.sectionPhysics.count(c.section) && !component.sectionMotionWeights.count(c.section);
                }
                if (!enabled) { continue; }
                const V p=pose.vertices[panel.points[c.point].vertex].position;
                auto& v=pose.vertices[c.vertex];
                if (Sqr(p-v.position)<1.e-16f) { continue; }
                v.position=p;
                const auto block=c.vertex/MeshSkinning::VerticesPerBlock;
                if (dirty.empty() || dirty.back()!=block) { dirty.push_back(block); }
            }
        }
    }

    // The root volume follows its anchor. Only touched garment edges and
    // their neighbours need a solve. Measure strain against this frame's
    // authored drape, preserving its motion and the welded outline.
    static void ResolveGuard(const Panel& panel,SkeletalMeshPose& pose,const SkeletalMeshComponent& component,
                             float fade,std::vector<Index>& dirty)
    {
        const auto& frame=pose.modelTransforms[panel.anchor];
        if (!(std::abs(glm::determinant(glm::mat3(frame)))>1.e-10f)) { return; }
        const auto inverse=glm::inverse(frame);
        const auto local=[&](Index i) {
            const auto p=pose.vertices[panel.guardNodes[i]].position;
            return V(inverse*glm::vec4(p,1.f))-panel.guardCenter;
        };
        const float r=panel.guardRadius;
        const auto count=panel.guardNodes.size();
        Index first=0;
        while (first<count && Sqr(local(first))>=r*r) { ++first; }
        if (first==count) { return; }

        std::vector<V> p(count),initial(count);
        std::vector<unsigned char> active(count);
        const auto project=[&](Index i) {
            const float d2=Sqr(p[i]);
            if (d2>=r*r) { return; }
            p[i]=d2>1.e-12f ? p[i]*(r/std::sqrt(d2)) : V(0,0,-r);
            active[i]=1;
        };
        for (Index i=0;i<count;++i) { initial[i]=p[i]=local(i); project(i); }
        for (int pass=0;pass<24;++pass)
        {
            float peak=0.f;
            for (const auto e : panel.guardEdges)
            {
                if (!active[e.x] && !active[e.y]) { continue; }
                const V span=p[e.y]-p[e.x];
                const float d=glm::length(span);
                if (d<1.e-7f) { continue; }
                const float ref=glm::distance(initial[e.x],initial[e.y]);
                const float error=d-std::clamp(d,.94f*ref,1.04f*ref);
                if (std::abs(error)<1.e-6f) { continue; }
                const V correction=(.5f*error/d)*span;
                p[e.x]+=correction;
                p[e.y]-=correction;
                active[e.x]=active[e.y]=1;
                peak=(std::max)(peak,std::abs(error));
            }
            for (Index i=0;i<count;++i) { if (active[i]) { project(i); } }
            if (peak<.0001f) { break; }
        }
        for (const auto& c : panel.guardCopies)
        {
            if (!active[c.point] || component.animationOnlySections.count(c.section) ||
                component.sectionPhysics.count(component.PhysicsSurface(c.section))) { continue; }
            const V offset=glm::mat3(frame)*(p[c.point]-initial[c.point]);
            if (Sqr(offset)<1.e-16f) { continue; }
            pose.vertices[c.vertex].position+=fade*offset;
            const auto block=c.vertex/MeshSkinning::VerticesPerBlock;
            if (dirty.empty() || dirty.back()!=block) { dirty.push_back(block); }
        }
    }

    void Resolve(SkeletalMeshPose& pose, const SkeletalMeshComponent& component, Index owner,
                 float fade, std::vector<Index>& dirty,const HairObstacles* objects) const
    {
        for (const auto& panel : panels) { panel.fields.clear(); }
        if (!contacts || !(fade>0.f) || panels.empty()) { return; }
        // Resolve the pinned side before refitting the live contact tree.
        for (const auto& panel : panels)
        {
            if (panel.guardNodes.empty() || panel.anchor>=pose.modelTransforms.size() ||
                (owner!=Missing && owner!=panel.primary) ||
                (owner==Missing && component.sectionPhysics.count(panel.primary)) ||
                component.animationOnlySections.count(panel.primary)) { continue; }
            ResolveGuard(panel,pose,component,fade,dirty);
        }
        const ContactTree::Pose body(tree,pose.vertices);
        for (const auto& panel : panels)
        {
            const auto controlled=[&](Index s) {
                auto surface=component.PhysicsSurface(s);
                if (component.animationOnlySections.count(s)) { return false; }
                if (component.sectionPhysics.count(surface)) { return surface==owner; }
                return owner==Missing ? !component.sectionPhysics.count(panel.primary) : owner==panel.primary;
            };
            if (!controlled(panel.primary) && owner!=Missing && owner!=panel.primary) { continue; }
            if (owner==Missing && component.sectionPhysics.count(panel.primary)) { continue; }
            const auto count=panel.points.size();
            std::vector<V> delta(count,V(0)),sum(count);
            std::vector<ContactTree::Pose::Probe> probes(count);
            std::vector<Index> batches((count+63)/64);
            std::iota(batches.begin(),batches.end(),0u);
            const auto parallel=[&](const auto& fn) {
                std::for_each(std::execution::par,batches.begin(),batches.end(),[&](Index b) {
                    const Index end=(std::min)(Index(count),64*(b+1));
                    for (Index i=64*b;i<end;++i) { fn(i); }
                });
            };
            const auto position=[&](Index i) { return pose.vertices[panel.points[i].vertex].position; };
            const auto current=[&](Index i) { return position(i)+delta[i]; };
            const bool scene=objects && !objects->Empty();
            auto& history=panel.previousWorld;
            const auto worldPoint=[&](V p) { return V(objects->actor*glm::vec4(p,1.f)); };
            if (!scene) { history.clear(); }
            else if (!objects->continuous || history.size()!=count || panel.lastFrame+1!=objects->frame)
            {
                history.resize(count);
                for (Index i=0;i<count;++i) { history[i]=worldPoint(position(i)); }
            }
            if (scene) { panel.lastFrame=objects->frame; }
            const float padding=scene ? clearance*(std::max)({glm::length(V(objects->actor[0])),
                glm::length(V(objects->actor[1])),glm::length(V(objects->actor[2]))}) : 0.f;
            const auto outside=[&](Index i,V d) {
                const auto& a=panel.points[i];
                if (a.rootWeight>0.f && panel.anchor<pose.modelTransforms.size())
                {
                    const V root(pose.modelTransforms[panel.anchor]*glm::vec4(a.localRoot,1.f));
                    d=glm::mix(d,root-position(i),a.rootWeight);
                }
                return scene ? d+objects->Project(history[i],position(i)+d,padding) : d;
            };
            auto& fields=panel.fields;
            fields.reserve(panel.envelopes.size());
            for (const auto& e : panel.envelopes) { fields.emplace_back(e,pose); }
            const auto avoid=[&](Index i,V p,V d) {
                for (const auto& field : fields) { d+=field.Push(i,p,d,clearance); }
                return d;
            };
            // A lock may leave its bind patch entirely. A tangent-plane
            // test alone can then pull it back from arbitrarily far behind
            // the plane (e.g. when an open sleeve rotates). Fade the patch
            // in 3D and let the live contact queries handle distant locks.
            // Use the unprojected point so iteration cannot renew a contact.
            const auto proximity=[&](const Point& a,V p) {
                if (a.face==Missing) { return 0.f; }
                const auto& v=pose.vertices;
                const V anchor=v[a.face].position*a.bary.x+v[a.face+1].position*a.bary.y+v[a.face+2].position*a.bary.z;
                const float radius=a.extent+(std::max)(0.f,-a.gap);
                return 1.f-glm::smoothstep(radius-.5f*a.extent,radius,glm::distance(anchor,p));
            };
            std::vector<float> nearby(count);
            const auto backstop=[&](Index i,V p) {
                const auto& a=panel.points[i];
                if (nearby[i]<=0.f) { return V(0); }
                return nearby[i]*body.Backstop(p,a.face,a.bary,a.gap,a.extent);
            };
            const auto gap=[&](const Point& a,V p) {
                if (a.gap>=0.f || a.face==Missing) { return clearance; }
                const auto& v=pose.vertices;
                const V anchor=v[a.face].position*a.bary.x+v[a.face+1].position*a.bary.y+v[a.face+2].position*a.bary.z;
                return Sqr(anchor-p)<=Sqr(a.extent-a.gap) ? a.gap : clearance;
            };
            parallel([&](Index i) {
                const auto& a=panel.points[i];
                if (a.mobility<=0.f) { return; }
                const V p=position(i);
                nearby[i]=proximity(a,p);
                V d=avoid(i,p,V(0));
                d+=backstop(i,p+d);
                delta[i]=outside(i,d+body.Push(p+d,gap(a,p+d),.08f,probes[i]));
            });
            // Diffuse the correction over the welded surface. Reproject after
            // each pass so that smoothing never erases the separating normal.
            for (int pass=0;pass<5;++pass)
            {
                std::fill(sum.begin(),sum.end(),V(0));
                const auto add=[&](Index i,Index j) {
                    sum[i]+=delta[j]; sum[j]+=delta[i];
                };
                for (const auto t : panel.triangles)
                {
                    add(t.x,t.y); add(t.y,t.z); add(t.z,t.x);
                }
                parallel([&](Index i) {
                    const auto& a=panel.points[i];
                    if (a.mobility<=0.f || a.degree<=0.f || Sqr(delta[i])+Sqr(sum[i])<1.e-16f) { return; }
                    V d=glm::mix(delta[i],sum[i]/a.degree,.68f);
                    const V p=position(i);
                    d=avoid(i,p,d);
                    d+=backstop(i,p+d);
                    d+=body.Push(p+d,gap(a,p+d),.08f,probes[i]);
                    delta[i]=outside(i,d);
                });
            }
            // Opposite exits on a narrow limb can leave a triangle spanning
            // the entire limb even though all three corners are outside.
            // Keep neighbouring samples on the less displaced side, limit
            // stretch and project interior samples as well as the corners.
            std::vector<ContactTree::Pose::Probe> centers(panel.triangles.size());
            std::vector<ContactTree::Pose::Probe> nextCenters(centers.size());
            std::vector<V> impulses(centers.size());
            std::vector<unsigned char> movedAt(count,0);
            std::vector<size_t> faceBatches((centers.size()+63)/64);
            std::iota(faceBatches.begin(),faceBatches.end(),size_t(0));
            for (int pass=0;pass<4;++pass)
            {
                const auto relaxEdge=[&](Index i,Index j,float limit) {
                    const float wi=panel.points[i].mobility, wj=panel.points[j].mobility;
                    if (wi+wj<=0.f) { return; }
                    const V span=current(j)-current(i);
                    if (Sqr(span)<=Sqr(limit)+1.e-12f) { return; }
                    const V relax=span*(1.f-limit/glm::length(span));
                    float t=wi/(wi+wj);
                    if (wi*wj>0.f && glm::dot(probes[i].n,probes[j].n)<-.3f && Sqr(span)>4.f*Sqr(limit))
                    { t=Sqr(delta[i])>Sqr(delta[j]) ? 1.f : 0.f; }
                    delta[i]+=t*relax; delta[j]-=(1.f-t)*relax;
                };
                for (size_t f=0;f<panel.triangles.size();++f)
                {
                    const auto t=panel.triangles[f];
                    const auto limit=panel.edgeLimits[f];
                    relaxEdge(t.x,t.y,limit.x);
                    relaxEdge(t.y,t.z,limit.y);
                    relaxEdge(t.z,t.x,limit.z);
                }
                const auto queryCenter=[&](size_t f, ContactTree::Pose::Probe& probe)->V {
                    const auto t=panel.triangles[f];
                    const V a=current(t.x),b=current(t.y),c=current(t.z);
                    const float size2=(std::max)({Sqr(a-b),Sqr(b-c),Sqr(c-a)});
                    if (size2<4.f*Sqr(Pitch)) { return V(0); }
                    const V center=(a+b+c)/3.f;
                    const float spacing=(gap(panel.points[t.x],a)+gap(panel.points[t.y],b)+gap(panel.points[t.z],c))/3.f;
                    V impulse=body.Push(center,spacing,(std::min)(.08f,std::sqrt(size2)+clearance),probe);
                    if (scene)
                    {
                        const V old=(history[t.x]+history[t.y]+history[t.z])/3.f;
                        impulse+=objects->Project(old,center+impulse,padding);
                    }
                    return impulse;
                };
                // Each worker owns separate outputs. No writes to delta, pose or
                // the previous probe cache until the parallel pass has joined.
                std::for_each(std::execution::par,faceBatches.begin(),faceBatches.end(),[&](size_t batch) {
                    const size_t end=(std::min)(centers.size(),64*(batch+1));
                    for (size_t f=64*batch;f<end;++f)
                    {
                        nextCenters[f]=centers[f];
                        impulses[f]=queryCenter(f,nextCenters[f]);
                    }
                });
                const auto stampId=static_cast<unsigned char>(pass+1);
                for (size_t f=0;f<panel.triangles.size();++f)
                {
                    const auto t=panel.triangles[f];
                    V impulse=impulses[f];
                    if (movedAt[t.x]==stampId || movedAt[t.y]==stampId || movedAt[t.z]==stampId)
                    {
                        // A prior face moved a corner. Discard the speculative
                        // cache as well as the impulse, including size-test misses.
                        nextCenters[f]=centers[f];
                        impulse=queryCenter(f,nextCenters[f]);
                    }
                    if (Sqr(impulse)<1.e-12f) { continue; }
                    if (Sqr(impulse)>Sqr(Pitch)) { impulse*=Pitch/glm::length(impulse); }
                    for (int k=0;k<3;++k)
                    {
                        const auto j=t[k];
                        if (panel.points[j].mobility>0.f) { delta[j]+=impulse; movedAt[j]=stampId; }
                    }
                }
                centers.swap(nextCenters);
                parallel([&](Index i) {
                    const auto& a=panel.points[i];
                    if (a.mobility<=0.f || Sqr(delta[i])<1.e-16f) { return; }
                    delta[i]=avoid(i,position(i),delta[i]);
                    delta[i]+=backstop(i,current(i));
                    delta[i]+=body.Push(current(i),gap(a,current(i)),.08f,probes[i]);
                    delta[i]=outside(i,delta[i]);
                });
            }
            // A soft contact or attachment can undo the last stretch
            // solve. Limit the strain of the actual skinned ribbon too.
            std::vector<V> q(count);
            for (Index i=0;i<count;++i) { q[i]=current(i); }
            // Transfer only compressive contact motion. Keep the inner
            // point clear of the obstacle, allow tangential slip, and
            // let the existing strain and contact passes settle the skin.
            // Keep a third of the current skinned thickness along the
            // applied push. Fade out when the push grazes the surface.
            constexpr float retainedThickness=.35f;
            for (auto e : panel.thickness)
            {
                const V push=delta[e.y];
                const float r=Sqr(push);
                if (r<=1.e-12f) { continue; }
                const V span=position(e.x)-position(e.y);
                const float height=glm::dot(span,push);
                if (height<=0.f) { continue; }
                const float need=retainedThickness*height-glm::dot(current(e.x)-current(e.y),push);
                if (need<=0.f) { continue; }
                const float weight=glm::smoothstep(0.f,.25f*r*Sqr(span),height*height);
                q[e.x]+=push*(weight*need/r);
            }
            if (layerContacts) for (const auto& field : fields)
            { SeparateLayers(panel,field,*pose.asset->skin,position,q); }
            // The attachment frame is rigid, but the underlying skin may
            // move independently (eyelids, cheeks, neck). Resolve it on
            // the composed pose, including points with full root weight.
            // Strain relaxation can also pull a free temple lock back in.
            std::fill(movedAt.begin(),movedAt.end(),0);
            const auto separateRoots=[&](bool afterStrain) {
                if (panel.anchor==Missing) { return; }
                parallel([&](Index i) {
                    const auto& a=panel.points[i];
                    if (!a.nearAnchor || a.mobility<=0.f) { return; }
                    // Free points were just projected by the surface pass.
                    // Fully seated points cannot move in strain or drape.
                    if (afterStrain ? a.rootWeight>=1.f : a.rootWeight<=0.f) { return; }
                    if (a.rootWeight<=0.f && a.gap<0.f) { return; }
                    ContactTree::Pose::Hit hit{Sqr(2.f*Pitch+clearance)};
                    body.Query(0,q[i],hit);
                    if (!OnAnchor(*pose.asset->skin,panel.anchor,hit.face,hit.bary)) { return; }
                    movedAt[i]=hit.d2<Sqr(Pitch+clearance);
                    // Only preserve the interior side while still on
                    // the local patch, not after sliding across the head.
                    const float attachment=a.rootWeight*proximity(a,q[i]);
                    q[i]+=HairRootSeparation(hit.offset,hit.normal,a.bindHeight,attachment,clearance);
                });
            };
            separateRoots(false);
            std::vector<float> errors(panel.islands.size(),0.f);
            for (int pair=0;pair<64;pair+=2)
            {
                std::for_each(std::execution::par,panel.islands.begin(),panel.islands.end(),[&](const Island& island){
                    for (int pass=pair;pass<pair+2;++pass)
                    {
                        float worst=0.f;
                        for (const auto& e : island.stretch)
                        {
                            const V span=q[e.j]-q[e.i];
                            if (Sqr(span)<=Sqr(e.limit)) { continue; }
                            const float d=glm::length(span);
                            const V move=(1.f-e.limit/d)*span;
                            q[e.i]+=e.share*move;
                            q[e.j]-=(1.f-e.share)*move;
                            worst=(std::max)(worst,d-e.limit);
                        }
                        if (pass%2==0)
                        {
                            for (Index i : island.active)
                            {
                                const auto& a=panel.points[i];
                                for (const auto& field : fields)
                                {
                                    if (field.source.influence[i]<.999f) { continue; }
                                    V correction=field.Push(i,position(i),q[i]-position(i),clearance,true);
                                    q[i]+=(1.f-a.rootWeight)*correction;
                                }
                            }
                        }
                        if (pass%4==0) for (const auto& field : fields)
                        {
                            for (const auto e : island.longEdges)
                            {
                                const auto& w=field.source.influence;
                                if (w[e.x]<.999f || w[e.y]<.999f) { continue; }
                                const V p=(position(e.x)+position(e.y))*.5f;
                                const V d=(q[e.x]+q[e.y])*.5f-p;
                                const V correction=field.Push(e.x,p,d,clearance,true);
                                q[e.x]+=correction; q[e.y]+=correction;
                            }
                        }
                        if (pass%2) { errors[size_t(&island-panel.islands.data())]=worst; }
                    }
                });
                if (std::none_of(errors.begin(),errors.end(),[](float x){return x>=.0002f;})) { break; }
            }
            // A strand may rest against a moving patch, but must still slide
            // tangentially. Limit travel to the empty ball around each
            // collision-resolved point, including intervening layers.
            for (const auto& field : fields)
            {
                const auto& e=field.source;
                if (e.support.faces.empty() || !(e.follow>0.f)) { continue; }
                const ContactTree::Pose patch(e.support,pose.vertices);
                const auto origin=q;
                std::vector<float> radius(count,0.f);
                parallel([&](Index i) {
                    if (!(e.drape[i]>0.f)) { return; }
                    ContactTree::Pose::Hit hit{Sqr(e.capture)};
                    patch.Query(0,origin[i],hit);
                    if (hit.face==Missing || hit.d2<=Sqr(clearance+e.slack)) { return; }
                    const float distance=std::sqrt(hit.d2);
                    ContactTree::Pose::Hit obstruction=hit;
                    body.Query(0,origin[i],obstruction);
                    const float room=std::sqrt(obstruction.d2)-clearance-e.slack;
                    if (!(room>0.f)) { return; }
                    radius[i]=room;
                    const float falloff=1.f-glm::smoothstep(.70f*e.capture,e.capture,distance);
                    q[i]-=hit.offset*(room/distance*e.drape[i]*e.follow*falloff);
                });
                for (const auto& island : panel.islands)
                {
                    if (std::none_of(island.active.begin(),island.active.end(),[&](Index i){return radius[i]>0.f;})) { continue; }
                    for (int pass=0;pass<24;++pass)
                    {
                        float worst=0.f;
                        for (const auto& edge : island.stretch)
                        {
                            const auto i=edge.i,j=edge.j;
                            if (radius[i]+radius[j]<=0.f) { continue; }
                            const V span=q[j]-q[i];
                            if (Sqr(span)<=Sqr(edge.limit)) { continue; }
                            const float limit=(std::max)(edge.limit,glm::distance(origin[i],origin[j]));
                            const float d=glm::length(span);
                            if (d<=limit) { continue; }
                            const V move=(1.f-limit/d)*span;
                            const float t=radius[i]<=0.f ? 0.f : radius[j]<=0.f ? 1.f : edge.share;
                            q[i]+=t*move; q[j]-=(1.f-t)*move;
                            for (Index k : {i,j})
                            {
                                const V shift=q[k]-origin[k];
                                if (Sqr(shift)>Sqr(radius[k])) { q[k]=origin[k]+shift*(radius[k]/glm::length(shift)); }
                            }
                            worst=(std::max)(worst,d-limit);
                        }
                        if (worst<.0002f) { break; }
                    }
                }
            }
            separateRoots(true);
            // A thin rim can pass through an edge even when both
            // endpoints clear it. Only inspect exposed, mobile spans
            // adjacent to an anchor contact. Apply a common offset to
            // the edge, taking the strongest request at a welded seam.
            if (panel.anchor!=Missing)
            {
                std::fill(sum.begin(),sum.end(),V(0));
                std::for_each(std::execution::par,panel.islands.begin(),panel.islands.end(),[&](const Island& island){
                    for (const auto& e : island.stretch)
                    {
                        if (!movedAt[e.i] && !movedAt[e.j]) { continue; }
                        const auto& a=panel.points[e.i];
                        const auto& b=panel.points[e.j];
                        if (!a.nearAnchor || !b.nearAnchor || a.bindHeight<0.f || b.bindHeight<0.f ||
                            Sqr(q[e.i]-q[e.j])<Sqr(Pitch)) { continue; }
                        ContactTree::Pose::Hit hit{Sqr(Pitch)};
                        body.Query(0,.5f*(q[e.i]+q[e.j]),hit);
                        if (!OnAnchor(*pose.asset->skin,panel.anchor,hit.face,hit.bary)) { continue; }
                        auto push=HairRootSeparation(hit.offset,hit.normal,0.f,.5f*(a.rootWeight+b.rootWeight),clearance);
                        if (Sqr(push)>Sqr(.5f*Pitch)) { push*=.5f*Pitch/glm::length(push); }
                        for (auto i : {e.i,e.j})
                        { if (Sqr(push)>Sqr(sum[i])) { sum[i]=push; } }
                    }
                });
                for (Index i=0;i<count;++i) { q[i]+=sum[i]; }
            }
            for (Index i=0;i<count;++i) { delta[i]=q[i]-position(i); }
            if (scene) { parallel([&](Index i){delta[i]+=objects->Project(history[i],current(i),padding);}); }
            Index lastSection=Missing;
            bool enabled=false;
            for (const auto& c : panel.copies)
            {
                if (lastSection!=c.section)
                {
                    lastSection=c.section;
                    enabled=controlled(c.section);
                }
                if (!enabled) { continue; }
                const auto& p=panel.points[c.point];
                const float weight=fade*p.mobility;
                auto& v=pose.vertices[c.vertex];
                auto move=delta[c.point]*weight;
                if (Sqr(move)<1.e-16f) { continue; }
                v.position+=move;
                const auto block=c.vertex/MeshSkinning::VerticesPerBlock;
                if (dirty.empty() || dirty.back()!=block) { dirty.push_back(block); }
            }
            if (scene) for (Index i=0;i<count;++i) { history[i]=worldPoint(position(i)); }
        }
    }
};
