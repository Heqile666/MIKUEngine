// Included by FittedTissue.inl inside MIKU. Retain the original contact
// side of interlocking trim after the garment's general closest-point pass.
namespace tissue
{
    struct FittedJewelry
    {
        struct Link
        {
            Index surface, face;
            V center, bary;
            std::vector<Index> corners, adjacent;
            M restFrame{1.f};
            std::vector<V> offsets;
        };
        std::vector<Link> links;
        Index body = UINT32_MAX;

        void Bind(const MeshAsset& mesh, const SectionPhysicsProfile& profile,
                  const std::vector<Patch>& patches)
        {
            for (const auto& part : profile.sections)
            { if (part.role == ClothRole::Collider) { body = part.surface; break; } }
            if (body >= mesh.sections.size()) { return; }
            const auto& skin = *mesh.skin;
            const auto& vertices = skin.referenceVertices;
            const auto& target = mesh.sections[body];
            const auto nearLeg = [&](V p) {
                for (const auto& patch : patches)
                {
                    if (!patch.thigh || patch.hip >= skin.referenceGlobals.size() ||
                        patch.knee >= skin.referenceGlobals.size()) { continue; }
                    const V hip(skin.referenceGlobals[patch.hip][3]);
                    const V axis = V(skin.referenceGlobals[patch.knee][3])-hip;
                    const float length2 = glm::dot(axis,axis);
                    if (length2 < 1.e-6f) { continue; }
                    const float t = glm::dot(p-hip,axis)/length2;
                    const V d = p-hip-t*axis;
                    if (t >= -.1f && t <= 1.f && glm::dot(d,d) < .13f*length2) { return true; }
                }
                return false;
            };
            std::vector<Index> faces;
            for (Index i=target.firstVertex; i+2<target.firstVertex+target.vertexCount; i+=3)
            { if (nearLeg(vertices[i].position)) { faces.push_back(i); } }
            if (faces.empty()) { return; }

            using Key = std::array<int,3>;
            const auto key = [&](Index v) {
                const auto p = glm::ivec3(glm::round(vertices[v].position*1.e5f));
                return Key{p.x,p.y,p.z};
            };
            for (const auto& part : profile.sections)
            {
                if (part.role == ClothRole::Collider || part.surface >= mesh.sections.size()) { continue; }
                const auto& draw = mesh.sections[part.surface];
                // Weld UV splits before finding connected rings. A closed
                // triangulated torus has twice as many faces as vertices.
                std::map<Key,Index> weld;
                std::vector<Index> roots;
                const auto root = [&](Index i) {
                    while (roots[i]!=i) { roots[i]=roots[roots[i]]; i=roots[i]; }
                    return i;
                };
                std::vector<std::pair<Index,Index>> triangles;
                for (Index f=draw.firstVertex; f+2<draw.firstVertex+draw.vertexCount; f+=3)
                {
                    if (!nearLeg(vertices[f].position)) { continue; }
                    const Index id = Index(roots.size());
                    roots.push_back(id);
                    triangles.emplace_back(f,id);
                    for (Index i=f; i<f+3; ++i)
                    {
                        const auto [it, fresh] = weld.emplace(key(i),id);
                        if (!fresh) { roots[root(id)] = root(it->second); }
                    }
                }
                std::map<Index,std::vector<Index>> islands;
                for (const auto& [f,id] : triangles)
                { for (Index i=f; i<f+3; ++i) { islands[root(id)].push_back(i); } }
                std::map<Key,Index> copies;
                for (auto& [id, corners] : islands)
                {
                    V lo(FLT_MAX), hi(-FLT_MAX);
                    std::set<Key> unique;
                    for (Index i : corners)
                    {
                        lo=glm::min(lo,vertices[i].position);
                        hi=glm::max(hi,vertices[i].position);
                        unique.insert(key(i));
                    }
                    if (glm::length(hi-lo)>.025f || unique.size()*6!=corners.size()) { continue; }
                    const V center=.5f*(lo+hi);
                    Index face=UINT32_MAX;
                    V bary(0);
                    float best=.045f*.045f;
                    for (Index f : faces)
                    {
                        const V a=vertices[f].position, b=vertices[f+1].position, c=vertices[f+2].position;
                        const V w=ClosestTriangleWeights(center,a,b,c);
                        const V d=center-(w.x*a+w.y*b+w.z*c);
                        const float distance=glm::dot(d,d);
                        if (distance<best) { best=distance; face=f; bary=w; }
                    }
                    if (face==UINT32_MAX) { continue; }
                    const Index index=Index(links.size());
                    for (const auto& k : unique) { copies.emplace(k,index); }
                    links.push_back({part.surface,face,center,bary,std::move(corners),{}});
                    auto& link=links.back();
                    const V normal=Unit(vertices[face].normal*bary.x+vertices[face+1].normal*bary.y+
                                        vertices[face+2].normal*bary.z,V(0,0,1));
                    const V side=Unit(glm::cross(normal,vertices[face+1].position-vertices[face].position),
                                      Frame(normal)[1]);
                    link.restFrame=M(glm::cross(side,normal),side,normal);
                    for (Index j=0; j<index; ++j)
                    {
                        if (links[j].surface!=part.surface || glm::distance(center,links[j].center)>.010f) { continue; }
                        links[j].adjacent.push_back(index);
                        links[index].adjacent.push_back(j);
                    }
                }
                if (copies.empty() || part.outline>=mesh.sections.size()) { continue; }
                const auto& line=mesh.sections[part.outline];
                for (Index i=line.firstVertex; i<line.firstVertex+line.vertexCount; ++i)
                {
                    const auto it=copies.find(key(i));
                    if (it!=copies.end()) { links[it->second].corners.push_back(i); }
                }
            }
            for (auto& link : links)
            {
                for (Index i : link.corners)
                { link.offsets.push_back(glm::transpose(link.restFrame)*(vertices[i].position-link.center)); }
            }
        }

        void Apply(SkeletalMeshPose& pose, float fade, std::vector<Index>& dirty,
                   const SkeletalMeshComponent& component, Index owner) const
        {
            if (links.empty() || owner!=UINT32_MAX || component.sectionPhysics.count(body)) { return; }
            const float scale=glm::clamp(fade*component.PhysicsSettings(owner).collision.recovery,0.f,1.f);
            if (!(scale>0.f)) { return; }
            const auto& v=pose.vertices;
            struct Goal { V center{}, normal{}; M frame{1.f}; float height=0.f; bool active=false; };
            std::vector<Goal> goals(links.size());
            for (Index i=0; i<links.size(); ++i)
            {
                const auto& link=links[i];
                if (link.adjacent.empty() || component.sectionPhysics.count(link.surface)) { continue; }
                V n(0), q(0);
                for (Index k=0; k<3; ++k)
                {
                    const auto& corner=v[link.face+k];
                    q+=link.bary[k]*corner.position;
                    n+=link.bary[k]*corner.normal;
                }
                n=Unit(n,V(0));
                if (glm::dot(n,n)<.5f) { continue; }
                const V side=Unit(glm::cross(n,v[link.face+1].position-v[link.face].position),Frame(n)[1]);
                auto& g=goals[i];
                g.active=true;
                g.normal=n;
                g.frame=M(glm::cross(side,n),side,n);
                float bottom=0.f;
                V current(0);
                for (size_t j=0; j<link.corners.size(); ++j)
                {
                    bottom=(std::min)(bottom,link.offsets[j].z);
                    current+=v[link.corners[j]].position-g.frame*link.offsets[j];
                }
                current/=float(link.corners.size());
                const float clearance=.004f-bottom;
                g.height=glm::dot(q,n)+clearance;
                const V anchor=q+clearance*n;
                g.center=anchor+Cap(current-anchor,.003f);
            }
            // Enforce neighbouring link spacing and the unilateral skin
            // planes together. The final projection is always the skin.
            for (int pass=0; pass<24; ++pass)
            {
                for (Index k=0; k<links.size(); ++k)
                {
                const Index i=(pass&1) ? Index(links.size())-1-k : k;
                for (Index j : links[i].adjacent)
                {
                    if (i>=j || !goals[i].active || !goals[j].active) { continue; }
                    const float rest=glm::distance(links[i].center,links[j].center);
                    const V d=goals[i].center-goals[j].center;
                    const float len=glm::length(d);
                    if (len<1.e-7f) { continue; }
                    const V shift=(.5f*(len-glm::clamp(len,.94f*rest,1.06f*rest))/len)*d;
                    goals[i].center-=shift;
                    goals[j].center+=shift;
                }
                }
                for (auto& g : goals)
                { if (g.active) { g.center+=g.normal*(std::max)(0.f,g.height-glm::dot(g.normal,g.center)); } }
            }
            for (Index i=0; i<links.size(); ++i)
            {
                const auto& g=goals[i];
                if (!g.active) { continue; }
                for (size_t k=0; k<links[i].corners.size(); ++k)
                {
                    const Index j=links[i].corners[k];
                    const V goal=g.center+g.frame*links[i].offsets[k];
                    pose.vertices[j].position=glm::mix(v[j].position,goal,scale);
                    const Index block=j/MeshSkinning::VerticesPerBlock;
                    if (dirty.empty() || dirty.back()!=block) { dirty.push_back(block); }
                }
            }
        }
    };
}
