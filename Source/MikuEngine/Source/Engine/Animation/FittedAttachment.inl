// Sewn accessories keep their material coordinates while the body
// underneath moves with both skinning and the tissue solve.
namespace tissue
{
    struct FittedAttachment
    {
        struct Contact
        {
            Index first = UINT32_MAX;
            V bary{};
        };
        struct Site
        {
            Index vertex{};
            Contact body;
            V offset{}, normal{}, residual{}, velocity{};
            float freedom = 1.f;
            std::vector<Index> skin, cloth;
        };
        struct Edge { Index a,b; float length; };
        struct Copy { Index vertex, site; };
        struct State { V initial, x, normal, goal, minimum; };
        Index surface{};
        bool strap = false, seeded = false;
        std::vector<Site> sites;
        std::vector<Edge> edges;
        std::vector<glm::uvec3> faces;
        std::vector<Copy> copies;
        std::vector<State> state;
        float elapsed = 0.f;

        void Bind(const MeshAsset& mesh, Index body,
                  const SectionPhysicsProfile::PanelPart& panel,
                  const SectionPhysicsProfile::PanelPart& part)
        {
            surface = part.surface;
            strap = part.strap;
            const auto& v = mesh.skin->referenceVertices;
            using Key = std::array<int,3>;
            const auto key = [&](Index i) {
                auto p=glm::ivec3(glm::round(v[i].position*1.e6f));
                return Key{p.x,p.y,p.z};
            };
            std::map<Key,Index> weld;
            std::set<std::pair<Index,Index>> links;
            const auto& section = mesh.sections[surface];
            std::vector<bool> selected(section.vertexCount/3);
            for (auto [start,end] : part.ranges)
            for (Index j=start; j<end; ++j)
            {
                selected[j]=true;
                glm::uvec3 tri{};
                for (int k=0; k<3; ++k)
                {
                    const Index i=section.firstVertex+3*j+k;
                    auto [it,fresh]=weld.emplace(key(i),Index(sites.size()));
                    if (fresh) { sites.emplace_back().vertex=i; }
                    tri[k]=it->second;
                    copies.push_back({i,tri[k]});
                }
                for (int k=0; k<3; ++k) { links.insert(std::minmax(tri[k],tri[(k+1)%3])); }
                faces.push_back(tri);
            }
            if (part.outline<mesh.sections.size())
            {
                const auto& out=mesh.sections[part.outline];
                for (Index i=out.firstVertex; i<out.firstVertex+out.vertexCount; ++i)
                {
                    auto it=weld.find(key(i));
                    if (it!=weld.end()) { copies.push_back({i,it->second}); }
                }
            }
            for (auto [a,b] : links)
            {
                const float len=glm::distance(v[sites[a].vertex].position,v[sites[b].vertex].position);
                if (len>1.e-6f) { edges.push_back({a,b,len}); }
            }
            // A geometric edge continuing into an unselected piece is sewn.
            // Fade the attachment over the adjacent rows, including the lining.
            if (strap)
            {
                std::vector<V> pins;
                for (Index j=0; j<selected.size(); ++j)
                {
                    if (selected[j]) { continue; }
                    for (int k=0; k<3; ++k)
                    {
                        const Index i=section.firstVertex+3*j+k;
                        if (weld.count(key(i))) { pins.push_back(v[i].position); }
                    }
                }
                for (auto& s : sites)
                for (V p : pins)
                { s.freedom=(std::min)(s.freedom,glm::smoothstep(0.f,.042f,glm::distance(p,v[s.vertex].position))); }
            }
            const auto& skin=mesh.sections[body];
            V lo(1.e30f),hi(-1.e30f);
            for (const auto& s : sites)
            {
                const V p=v[s.vertex].position;
                lo=glm::min(lo,p); hi=glm::max(hi,p);
            }
            struct Triangle { Index i; V lo,hi; };
            std::vector<Triangle> nearby;
            const auto include=[&](Index i) {
                const V a=v[i].position,b=v[i+1].position,c=v[i+2].position;
                const V mn=glm::min(a,glm::min(b,c)),mx=glm::max(a,glm::max(b,c));
                if (glm::any(glm::greaterThan(mn,hi+.05f)) || glm::any(glm::lessThan(mx,lo-.05f))) { return; }
                const V n=glm::cross(b-a,c-a);
                if (glm::dot(n,n)>1.e-20f) { nearby.push_back({i,mn,mx}); }
            };
            // At an armpit the nearest surface can jump between torso
            // and arm. Limit material anchors to the joint domain of the
            // base panel. Moving limbs still participate as touch colliders.
            std::vector<bool> joints(mesh.skin->skeleton.bones.size());
            for (auto [start,end] : panel.ranges)
            for (Index j=start*3; j<end*3; ++j)
            {
                const auto& w=mesh.skin->influences[mesh.sections[panel.surface].firstVertex+j];
                for (int k=0; k<4; ++k) { if (w.weights[k]>.28f) { joints[w.joints[k]]=true; } }
            }
            for (Index i=skin.firstVertex; i+2<skin.firstVertex+skin.vertexCount; i+=3)
            {
                float coverage=0;
                for (Index j=i; j<i+3; ++j)
                {
                    const auto& w=mesh.skin->influences[j];
                    for (int k=0; k<4; ++k)
                    { if (w.weights[k]>0.f && joints[w.joints[k]]) { coverage+=w.weights[k]; } }
                }
                if (!strap || coverage>2.f) { include(i); }
            }
            const size_t skinEnd=nearby.size();
            for (auto [start,end] : panel.ranges)
            for (Index j=start; j<end; ++j) { include(mesh.sections[panel.surface].firstVertex+3*j); }
            for (auto& s : sites)
            {
                const V p=v[s.vertex].position;
                float best=.05f*.05f;
                for (size_t j=0; j<nearby.size(); ++j)
                {
                    const auto& t=nearby[j];
                    const bool inner=j<skinEnd;
                    const float radius=strap ? .024f : .013f;
                    const V box=p-glm::clamp(p,t.lo,t.hi);
                    if (glm::dot(box,box)>(inner ? (std::max)(best,radius*radius) : radius*radius)) { continue; }
                    const Index i=t.i;
                    const V a=v[i].position,b=v[i+1].position,c=v[i+2].position;
                    const V w=ClosestTriangleWeights(p,a,b,c);
                    const V d=p-(a*w.x+b*w.y+c*w.z);
                    const float d2=glm::dot(d,d);
                    if (inner && d2<best)
                    {
                        best=d2;
                        s.body={i,w};
                        s.normal=Unit(v[i].normal*w.x+v[i+1].normal*w.y+v[i+2].normal*w.z,V(0));
                        s.offset=d;
                    }
                    if (d2<radius*radius && (!inner || strap))
                    { (inner ? s.skin : s.cloth).push_back(i); }
                }
            }
            state.resize(sites.size());
        }

        void Solve(SkeletalMeshPose& pose, M frame, float thickness, float damping, float fade,
                   std::vector<Index>& dirty)
        {
            auto& v=pose.vertices;
            const float dt=(std::min)(elapsed,1.f/30.f);
            const float decay=std::exp(-dt*damping);
            for (Index j=0; j<sites.size(); ++j)
            {
                const auto& s=sites[j];
                auto& p=state[j];
                p.initial=p.x=p.goal=p.minimum=v[s.vertex].position;
                p.normal=V(0);
                if (s.body.first==UINT32_MAX || !s.freedom) { continue; }
                const Index i=s.body.first;
                const V w=s.body.bary;
                const V q=v[i].position*w.x+v[i+1].position*w.y+v[i+2].position*w.z;
                const V n=Unit(v[i].normal*w.x+v[i+1].normal*w.y+v[i+2].normal*w.z,frame*s.normal);
                p.normal=n;
                if (strap)
                {
                    // Carry the lower seam on the deformed torso. Keep a
                    // tangential degree of freedom around the clavicle.
                    V offset=frame*s.offset;
                    offset+=n*(glm::dot(s.offset,s.normal)-glm::dot(offset,n));
                    p.goal=glm::mix(p.initial,q+offset,s.freedom*.94f);
                    p.x=p.goal;
                    if (seeded) { p.x+=frame*Cap((s.residual+dt*decay*s.velocity)*std::exp(-dt*38.f),.009f); }
                }
                // Project against the outer envelope, even if the nearest
                // triangle belongs to an inward-facing fold or inner lining.
                const auto envelope=[&](const std::vector<Index>& faces, float pad, float depth) {
                    for (Index t : faces)
                    {
                        const V a=v[t].position,b=v[t+1].position,c=v[t+2].position;
                        const V r=ClosestTriangleWeights(p.goal,a,b,c);
                        const V d=(r.x*a+r.y*b+r.z*c)-p.goal;
                        const float along=glm::dot(d,n);
                        const V tangent=d-n*along;
                        const float lateral=glm::length(tangent);
                        depth=(std::max)(depth,along+pad-1.45f*lateral);
                    }
                    return depth;
                };
                float depth=glm::dot(q-p.goal,n)+.38f*thickness;
                if (strap) { depth=envelope(s.skin,.4f*thickness,depth); }
                depth=envelope(s.cloth,(strap ? .65f : .64f)*thickness,depth);
                p.minimum=p.goal+n*glm::clamp(depth,-.01f,strap ? .01f : .006f);
            }
            // Gauss-Seidel stretch and bending in the moving attachment
            // frame, followed by unilateral contact. Metal keeps more of
            // its etched shape than the flexible cloth.
            for (int iter=0; iter<(strap ? 12 : 6); ++iter)
            {
                for (size_t k=0; k<edges.size(); ++k)
                {
                    const auto& e=edges[iter%2 ? k : edges.size()-1-k];
                    auto& a=state[e.a]; auto& b=state[e.b];
                    const float ma=sites[e.a].freedom,mb=sites[e.b].freedom;
                    if (ma+mb<1.e-6f) { continue; }
                    const V d=b.x-a.x;
                    const float len=glm::length(d);
                    if (len<1.e-7f) { continue; }
                    const V bend=d-(b.goal-a.goal);
                    const V delta=((strap ? .68f : .12f)*(1.f-e.length/len)*d+(strap ? .1f : .48f)*bend)/(ma+mb);
                    a.x+=ma*delta; b.x-=mb*delta;
                }
                for (Index j=0; j<sites.size(); ++j)
                {
                    auto& p=state[j];
                    const float m=sites[j].freedom;
                    if (!m) { continue; }
                    p.x=glm::mix(p.x,p.goal,strap ? .03f : .09f);
                    p.x+=m*(std::max)(0.f,glm::dot(p.minimum-p.x,p.normal))*p.normal;
                    p.x=p.goal+Cap(p.x-p.goal,strap ? .016f : .007f);
                }
            }
            // Constrain signed area against the skinned sheet. Narrow tips
            // can turn inside out even while all three edges stay in range.
            // A common outward translation after each correction preserves
            // contact without flattening the embossed surface.
            for (int pass=0; pass<6; ++pass)
            {
                bool changed=false;
                for (const auto& t : faces)
                {
                    auto& a=state[t.x]; auto& b=state[t.y]; auto& c=state[t.z];
                    const V ref=glm::cross(b.initial-a.initial,c.initial-a.initial);
                    const float area=glm::length(ref);
                    if (area<1.e-10f) { continue; }
                    const V n=ref/area;
                    const V u=b.x-a.x, w=c.x-a.x;
                    const float loss=.32f*area-glm::dot(glm::cross(u,w),n);
                    if (loss<=0.f) { continue; }
                    const V db=glm::cross(w,n), dc=glm::cross(n,u), da=-db-dc;
                    const float wa=sites[t.x].freedom, wb=sites[t.y].freedom, wc=sites[t.z].freedom;
                    const float inv=wa*glm::dot(da,da)+wb*glm::dot(db,db)+wc*glm::dot(dc,dc);
                    if (inv<1.e-12f) { continue; }
                    a.x+=(wa*loss/inv)*da;
                    b.x+=(wb*loss/inv)*db;
                    c.x+=(wc*loss/inv)*dc;
                    const V axis=Unit(a.normal+b.normal+c.normal,V(0));
                    float lift=0.f;
                    for (Index id : {t.x,t.y,t.z})
                    {
                        const auto& p=state[id];
                        const float along=glm::dot(p.normal,axis);
                        if (along>.65f && sites[id].freedom>.99f)
                        { lift=(std::max)(lift,glm::dot(p.normal,p.minimum-p.x)/along); }
                    }
                    for (Index id : {t.x,t.y,t.z})
                    {
                        auto& p=state[id];
                        p.x=p.goal+Cap(p.x-p.goal+(sites[id].freedom*lift)*axis,strap ? .016f : .008f);
                    }
                    changed=true;
                }
                if (!changed) { break; }
            }
            if (dt>0.f && strap)
            {
                for (Index j=0; j<sites.size(); ++j)
                {
                    auto& s=sites[j];
                    const V shift=glm::transpose(frame)*(state[j].x-state[j].goal);
                    s.velocity=seeded ? Cap((shift-s.residual)/dt,.65f) : V(0);
                    s.residual=shift;
                }
                seeded=true;
            }
            elapsed=0.f;
            for (const auto& c : copies)
            {
                const auto& s=state[c.site];
                v[c.vertex].position=glm::mix(s.initial,s.x,fade);
                const Index block=c.vertex/MeshSkinning::VerticesPerBlock;
                if (dirty.empty() || dirty.back()!=block) { dirty.push_back(block); }
            }
        }
    };
}
