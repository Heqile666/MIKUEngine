#include "Engine/Animation/FittedAttachment.inl"

// A fitted layer has its own topology and velocities. Work in the moving
// material frame so skinning, the original seams and authored pleats survive
// large skeletal rotations. All distances here are metres.
namespace tissue
{
    struct FittedPanel
    {
        struct Particle
        {
            V rest{}, normal{}, x{}, previous{}, velocity{}, target{};
            Index vertex = UINT32_MAX;
            float mobility = 1.f;
        };
        struct Edge { Index a,b; float length; };
        struct Face { glm::uvec3 id; V normal; float area; };
        struct Drive { Index particle, patch; LayerPoint link; };
        struct Output
        {
            Index corner, surface;
            glm::uvec3 id;
            V weights;
            V direction{};
        };
        std::vector<Particle> nodes;
        std::vector<Edge> edges;
        std::vector<Face> faces;
        std::vector<Drive> drives;
        std::vector<Output> output;
        std::vector<Output> lining;
        std::vector<FittedAttachment> attachments;
        Index framePatch = UINT32_MAX, body = UINT32_MAX;
        M frame{1.f};
        float damping = 0.f, stretch = 0.f, bend = 0.f, thickness = 0.f;
        bool ready = false;

        void Bind(const MeshAsset& mesh, const SectionPhysicsProfile& profile, const std::vector<Patch>& patches)
        {
            if (profile.fittedPanel.empty()) { return; }
            for (const auto& part : profile.fittedPanel)
            {
                if (part.surface >= mesh.sections.size() ||
                    mesh.sections[part.surface].vertexCount / 3 != part.triangleCount) { return; }
            }
            const auto& cloth = profile.fittedPanel.front();
            const auto& vertices = mesh.skin->referenceVertices;
            using Key = std::array<int,3>;
            const auto key = [&](Index v) {
                const auto p = glm::ivec3(glm::round(vertices[v].position * 1.e6f));
                return Key{p.x,p.y,p.z};
            };
            std::map<Key,Index> weld;
            std::map<std::pair<Index,Index>,unsigned> uses;
            const auto corners = [&](const auto& part, const auto& each) {
                for (const auto& [first,end] : part.ranges)
                {
                    for (Index i=first; i<end; ++i)
                    { each(mesh.sections[part.surface].firstVertex + 3*i); }
                }
            };
            corners(cloth, [&](Index start) {
                glm::uvec3 t{};
                for (int k=0; k<3; ++k)
                {
                    const Index v = start+k;
                    const auto [it,fresh] = weld.emplace(key(v),Index(nodes.size()));
                    if (fresh)
                    {
                        nodes.push_back({vertices[v].position});
                        nodes.back().vertex = v;
                    }
                    t[k] = it->second;
                    output.push_back({v,cloth.surface,glm::uvec3(t[k]),V(1,0,0)});
                }
                const V n = glm::cross(nodes[t.y].rest-nodes[t.x].rest, nodes[t.z].rest-nodes[t.x].rest);
                const float area = glm::length(n);
                if (area < 1.e-10f) { return; }
                faces.push_back({t,n/area,area});
                const V outward = glm::dot(n,vertices[start].normal) < 0.f ? -n : n;
                for (int k=0; k<3; ++k)
                {
                    nodes[t[k]].normal += outward;
                    ++uses[std::minmax(t[k],t[(k+1)%3])];
                }
            });
            if (faces.empty()) { return; }
            for (auto& n : nodes) { n.normal = Unit(n.normal,V(0)); }
            for (const auto& [ij,count] : uses)
            {
                const auto [i,j] = ij;
                edges.push_back({i,j,glm::distance(nodes[i].rest,nodes[j].rest)});
                // Hem, neckline and sewn edges follow the skin attachment.
                if (count == 1) { nodes[i].mobility = nodes[j].mobility = 0.f; }
            }
            for (Index i=0; i<patches.size(); ++i)
            {
                const auto& p = patches[i];
                if (p.thigh || p.authored || !p.layers.count(cloth.surface)) { continue; }
                std::vector<bool> bound(nodes.size());
                for (const auto& link : p.layers.at(cloth.surface))
                {
                    const auto it = weld.find(key(link.vertex));
                    if (it == weld.end() || bound[it->second]) { continue; }
                    bound[it->second] = true;
                    drives.push_back({it->second,i,link});
                    framePatch = i;
                    body = p.body;
                }
            }
            if (drives.empty()) { return; }
            const auto project = [&](Output& dst, V p, float range) {
                float best = range*range;
                for (const auto& face : faces)
                {
                    const auto id = face.id;
                    const V a=nodes[id.x].rest, b=nodes[id.y].rest, c=nodes[id.z].rest;
                    const V d=p-glm::clamp(p,glm::min(a,glm::min(b,c)),glm::max(a,glm::max(b,c)));
                    if (glm::dot(d,d) >= best) { continue; }
                    const V w=ClosestTriangleWeights(p,a,b,c);
                    const V gap=p-(w.x*a+w.y*b+w.z*c);
                    if (glm::dot(gap,gap) < best)
                    { best=glm::dot(gap,gap); dst.id=id; dst.weights=w; }
                }
            };
            // Bind the inner surface too. Near a neckline or armhole a
            // closest point can lie off to the side, on exposed skin.
            // Keep only material points underneath the panel.
            if (body < mesh.sections.size())
            {
                std::map<Key,Output> sites;
                for (const auto& p : patches)
                {
                    if (p.thigh || p.authored || p.body != body) { continue; }
                    for (const auto& e : p.points)
                    {
                        const auto [it,fresh] = sites.try_emplace(key(e.vertex),Output{e.vertex,body,{},{}});
                        if (!fresh) { continue; }
                        auto& site = it->second;
                        const V u = vertices[e.vertex].position;
                        project(site,u,.009f);
                        if (site.weights == V(0)) { continue; }
                        V q(0), n(0);
                        for (int k=0; k<3; ++k)
                        {
                            const auto& t = nodes[site.id[k]];
                            q += t.rest*site.weights[k];
                            n += t.normal*site.weights[k];
                        }
                        n = Unit(n,V(0));
                        const V d = q-u;
                        // The closest sheet can be the inside of a lined
                        // garment. Its authored normal points into the body.
                        if (glm::dot(vertices[e.vertex].normal,n) < 0.f) { n = -n; }
                        if (glm::dot(vertices[e.vertex].normal,n) < .25f ||
                            glm::length(d-glm::dot(d,n)*n) > .002f)
                        { site.weights = V(0); }
                        site.direction = -Unit(n+vertices[e.vertex].normal,n);
                    }
                }
                for (Index draw : {body,patches[framePatch].bodyOutline})
                {
                    if (draw >= mesh.sections.size()) { continue; }
                    const auto& part = mesh.sections[draw];
                    for (Index v=part.firstVertex; v<part.firstVertex+part.vertexCount; ++v)
                    {
                        const auto it = sites.find(key(v));
                        if (it == sites.end() || it->second.weights == V(0)) { continue; }
                        lining.push_back(it->second);
                        lining.back().corner = v;
                    }
                }
            }
            if (cloth.outline<mesh.sections.size())
            {
                const auto& line=mesh.sections[cloth.outline];
                for (Index v=line.firstVertex; v<line.firstVertex+line.vertexCount; ++v)
                {
                    const auto it=weld.find(key(v));
                    if (it!=weld.end()) { output.push_back({v,cloth.surface,glm::uvec3(it->second),V(1,0,0)}); }
                }
            }
            for (size_t i=1; body<mesh.sections.size() && i<profile.fittedPanel.size(); ++i)
            { attachments.emplace_back().Bind(mesh,body,cloth,profile.fittedPanel[i]); }
            const auto& m = profile.material;
            damping = 10.f + 5.f*m.damping + 12.f*m.friction;
            const float stiffness = .5f*(m.warp+m.weft) / (std::max)(.01f,m.density);
            stretch = .65f*stiffness/(stiffness+1200.f);
            bend = .11f*m.bending/(m.bending+.00004f);
            thickness = m.thickness;
        }

        void Reset()
        {
            ready = false;
            for (auto& a : attachments) { a.elapsed=0.f; a.seeded=false; }
            for (auto& n : nodes) { n.x = n.velocity = n.target = V(0); }
        }

        void Step(const std::vector<Patch>& patches, float dt)
        {
            if (drives.empty()) { return; }
            const auto& ref = patches[framePatch];
            frame = ref.rotation * glm::transpose(ref.basis);
            const float decay = std::exp(-dt*damping);
            for (auto& n : nodes)
            {
                n.target = V(0);
                n.previous = n.x;
                n.x += (dt*decay)*n.velocity;
            }
            for (const auto& d : drives)
            {
                const auto& p = patches[d.patch];
                V motion(0);
                for (int k=0; k<3; ++k)
                {
                    if (!d.link.sources[k]) { continue; }
                    const auto& e = p.points[d.link.sources[k]-1];
                    const V shift = p.Shift(e);
                    motion += shift * (p.Influence(e,shift)*d.link.weights[k]);
                }
                nodes[d.particle].target += glm::transpose(frame) * (p.rotation * motion);
            }
            for (auto& n : nodes)
            {
                if (!ready || !n.mobility) { n.x = n.target; }
                else { n.x = glm::mix(n.x,n.target,1.f-std::exp(-dt*55.f)); }
            }
            for (int pass=0; pass<4; ++pass)
            {
                for (size_t i=0; i<edges.size(); ++i)
                {
                    const auto& e = edges[pass%2 ? edges.size()-1-i : i];
                    auto &a=nodes[e.a], &b=nodes[e.b];
                    const float inv = a.mobility + b.mobility;
                    if (!inv) { continue; }
                    const V d = (b.rest-a.rest) + (b.x-a.x);
                    const float length = glm::length(d);
                    if (length < 1.e-8f) { continue; }
                    // Preserve rest length and damp high-frequency changes of
                    // slope without flattening the original folds.
                    const V impulse = (stretch*(1.f-e.length/length)*d + bend*(b.x-a.x))/inv;
                    a.x += a.mobility*impulse;
                    b.x -= b.mobility*impulse;
                }
                // One-sided area barrier permits compression but never seeks
                // a reflected solution across the midline.
                for (const auto& f : faces)
                {
                    auto &a=nodes[f.id.x], &b=nodes[f.id.y], &c=nodes[f.id.z];
                    const V u=(b.rest-a.rest)+(b.x-a.x), v=(c.rest-a.rest)+(c.x-a.x);
                    const float gap=.42f*f.area-glm::dot(glm::cross(u,v),f.normal);
                    if (gap <= 0.f) { continue; }
                    const V db=glm::cross(v,f.normal), dc=glm::cross(f.normal,u), da=-db-dc;
                    const float w=a.mobility*glm::dot(da,da)+b.mobility*glm::dot(db,db)+c.mobility*glm::dot(dc,dc);
                    if (w < 1.e-12f) { continue; }
                    a.x += (gap*a.mobility/w)*da;
                    b.x += (gap*b.mobility/w)*db;
                    c.x += (gap*c.mobility/w)*dc;
                }
                for (auto& n : nodes)
                {
                    if (!n.mobility) { continue; }
                    // Slide tangentially. A compressive load is transmitted to
                    // the body by Patch::BindProbes via the same support face.
                    V slip = n.x-n.target;
                    const float gap = glm::dot(slip,n.normal);
                    slip -= (std::min)(gap,0.f)*n.normal;
                    n.x = n.target + Cap(slip,2.f*thickness);
                }
            }
            for (auto& n : nodes) { n.velocity = ready ? Cap((n.x-n.previous)/dt,1.5f) : V(0); }
            ready = true;
            for (auto& a : attachments) { a.elapsed+=dt; }
        }

        void Apply(SkeletalMeshPose& pose, float fade, std::vector<Index>& dirty,
                   const SkeletalMeshComponent& component, Index owner)
        {
            if (!ready || owner != UINT32_MAX || component.sectionPhysics.count(body)) { return; }
            if (output.empty() || component.sectionPhysics.count(output.front().surface)) { return; }
            // Preserve a small clearance under load. The local normal follows
            // the same material triangle for all copies at a seam. Keep the
            // response bounded at open borders and in intentionally inset trim.
            const auto separate = [&](const Output& o, float padding, float limit) {
                V q(0);
                for (int k=0; k<3; ++k)
                {
                    const auto& t = nodes[o.id[k]];
                    if (t.vertex >= pose.vertices.size()) { return; }
                    q += pose.vertices[t.vertex].position*o.weights[k];
                }
                const V n = frame*o.direction;
                auto& p = pose.vertices[o.corner].position;
                const float gap = glm::dot(p-q,n);
                p += (fade*glm::clamp(padding-gap,0.f,limit))*n;
            };
            for (const auto& o : output)
            {
                if (component.sectionPhysics.count(o.surface) || o.corner >= pose.vertices.size()) { continue; }
                V slip(0);
                for (int k=0; k<3; ++k)
                {
                    const auto& n = nodes[o.id[k]];
                    slip += o.weights[k]*(n.x-n.target);
                }
                pose.vertices[o.corner].position += fade * (frame*slip);
                const Index block=o.corner/MeshSkinning::VerticesPerBlock;
                if (dirty.empty() || dirty.back()!=block) { dirty.push_back(block); }
            }
            for (const auto& o : lining)
            {
                if (o.corner >= pose.vertices.size()) { continue; }
                separate(o,.42f*thickness,.004f);
                const Index block=o.corner/MeshSkinning::VerticesPerBlock;
                if (dirty.empty() || dirty.back()!=block) { dirty.push_back(block); }
            }
            for (auto& a : attachments)
            {
                if (!component.sectionPhysics.count(a.surface))
                { a.Solve(pose,frame,thickness,damping,fade,dirty); }
            }
        }
    };
}
