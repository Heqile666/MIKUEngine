// Included inside MIKU by FittedTissue.inl. The volume solver supplies the
// inertial and frictional response. Resolve only the remaining unilateral
// constraint at render resolution, including seams beyond the cage.
namespace tissue
{
    struct FittedContact
    {
        struct Region
        {
            Index surface;
            std::vector<Index> vertices;
        };
        struct Capsule
        {
            V start, axis, lo, hi, inward;
            float inv, radius;
        };
        std::vector<Region> regions;
        std::vector<Capsule> contacts;
        float compression = 0.f;
        Index support = UINT32_MAX;

        void Bind(const MeshAsset& mesh, const SectionPhysicsProfile& profile,
                  const std::vector<MotionSpring>& springs, const std::vector<Patch>& patches,
                  const MotionRig& rig)
        {
            for (const auto& patch : patches)
            {
                if (patch.thigh || patch.authored || patch.layers.empty()) { continue; }
                compression=(std::max)(compression,.46f*patch.depth);
            }
            if (!(compression>0.f)) { return; }
            const auto& skin=*mesh.skin;
            const auto& bones=skin.skeleton.bones;
            std::vector<bool> trunk(bones.size()), excluded(bones.size());
            for (const auto& spring : springs)
            {
                excluded[spring.axisEnd]=true;
                if (spring.thigh) { continue; }
                support=spring.axisStart;
                for (int j=static_cast<int>(spring.axisStart);j>=0 && bones[j].parent>=0;j=bones[j].parent)
                { trunk[j]=true; }
            }
            // Stop at the first branch leading to a contacting limb. Its
            // sleeve and its helper joints must remain on the driven side.
            for (const auto& touch : rig.touches)
            {
                for (Index j : {touch.shape.a,touch.shape.b})
                {
                    while (j<bones.size() && !trunk[j])
                    {
                        excluded[j]=true;
                        j=static_cast<Index>(bones[j].parent);
                    }
                }
            }
            for (const auto j : skin.evaluationOrder)
            {
                const int parent=bones[j].parent;
                trunk[j]=!excluded[j] && (trunk[j] || (parent>=0 && trunk[parent]));
            }
            for (const auto& part : profile.sections)
            for (Index slot : {part.surface,part.outline})
            {
                if (slot>=mesh.sections.size()) { continue; }
                const auto& draw=mesh.sections[slot];
                // A sewn strap inherits the clavicle branch, but is a
                // recipient of pressure when the arm folds over the torso.
                std::vector<bool> straps;
                for (const auto& piece : profile.fittedPanel)
                {
                    if (!piece.strap || piece.surface!=part.surface ||
                        draw.vertexCount/3!=piece.triangleCount) { continue; }
                    straps.resize(piece.triangleCount);
                    for (auto [first,end] : piece.ranges)
                    { std::fill(straps.begin()+first,straps.begin()+end,true); }
                }
                Region region{part.surface,{}};
                for (Index i=draw.firstVertex;i<draw.firstVertex+draw.vertexCount;++i)
                {
                    const auto& w=skin.influences[i];
                    float weight=0.f;
                    for (int k=0;k<4;++k)
                    {
                        if (w.weights[k]>0.f && trunk[w.joints[k]]) { weight+=w.weights[k]; }
                    }
                    if (weight>.5f || (!straps.empty() && straps[(i-draw.firstVertex)/3]))
                    { region.vertices.push_back(i); }
                }
                if (!region.vertices.empty()) { regions.push_back(std::move(region)); }
            }
        }

        void Update(const std::vector<glm::mat4>& globals,const MotionRig& rig)
        {
            contacts.clear();
            if (regions.empty() || support>=globals.size()) { return; }
            for (const auto& touch : rig.touches)
            {
                const auto& c=touch.shape;
                if (c.a>=globals.size() || c.b>=globals.size()) { continue; }
                const auto& u=globals[c.a];
                const auto& v=globals[c.b];
                // A compressible contact leaves a fraction of the original
                // depth. Compensate within the lining on broad limb contacts.
                const float reserve = .6f * touch.lining * glm::smoothstep(.024f,.033f,c.radius);
                const float r=ContactScale(u,v)*(c.radius+touch.lining+reserve);
                if (!(r>0.f)) { continue; }
                const V a(u*glm::vec4(c.offsetA,1.f)), b(v*glm::vec4(c.offsetB,1.f));
                const V axis=b-a;
                const float inv=1.f/(std::max)(1.e-12f,glm::dot(axis,axis));
                const V core=V(globals[support][3])-a;
                const V inward=Unit(core-axis*glm::clamp(glm::dot(core,axis)*inv,0.f,1.f),V(0));
                contacts.push_back({a,axis,glm::min(a,b)-2.f*r,glm::max(a,b)+2.f*r,inward,inv,r});
            }
        }

        void Apply(SkeletalMeshPose& pose,float fade,std::vector<Index>& dirty,
                   const SkeletalMeshComponent& component, Index owner) const
        {
            if (contacts.empty()) { return; }
            const auto& settings=component.PhysicsSettings(owner);
            const float amount=glm::clamp(fade*settings.collision.recovery,0.f,1.f);
            if (!(amount>0.f)) { return; }
            std::vector<const Capsule*> active;
            for (const auto& region : regions)
            {
                if (region.vertices.empty() || region.vertices.back()>=pose.vertices.size()) { continue; }
                const auto key=component.sectionPhysics.count(region.surface) ? region.surface : UINT32_MAX;
                if (key!=owner || settings.physicsPaint.count(region.surface)) { continue; }
                for (size_t start=0;start<region.vertices.size();start+=48)
                {
                    const size_t end=(std::min)(region.vertices.size(),start+48);
                    V lo(1.e30f), hi(-1.e30f);
                    for (size_t i=start;i<end;++i)
                    {
                        const auto& p=pose.vertices[region.vertices[i]].position;
                        lo=glm::min(p,lo);
                        hi=glm::max(p,hi);
                    }
                    active.clear();
                    for (const auto& c : contacts)
                    {
                        if (glm::all(glm::lessThan(lo,c.hi)) && glm::all(glm::greaterThan(hi,c.lo)))
                        { active.push_back(&c); }
                    }
                    if (active.empty()) { continue; }
                    for (size_t i=start;i<end;++i)
                    {
                        const auto vertex=region.vertices[i];
                        auto& v=pose.vertices[vertex];
                        // Map all layers through one compressible displacement
                        // field. Re-projecting onto a rigid plane would put
                        // the skin, fabric and trim at the same depth.
                        float best=0.f;
                        V move(0.f);
                        M derivative(0.f);
                        for (const auto* c : active)
                        {
                            const V d=v.position-c->start;
                            const float t=glm::clamp(glm::dot(d,c->axis)*c->inv,0.f,1.f);
                            const V radial=d-t*c->axis;
                            const float d2=glm::dot(radial,radial);
                            const float r=c->radius;
                            if (d2>=4.f*r*r) { continue; }
                            const V n=c->inward;
                            const float h=glm::dot(radial,n);
                            const V tangent=radial-h*n;
                            const float gap=r-h-.5f*glm::dot(tangent,tangent)/r;
                            const float band=(std::min)(.005f,.2f*r);
                            if (gap<=-band) { continue; }
                            // Round the contact edge, then retain part of the
                            // original spacing even in the compressed core.
                            const float u=(std::min)(1.f,.5f+.5f*gap/band);
                            const float rise=gap>=band ? gap : band*u*u;
                            const float dist=std::sqrt(d2);
                            const float s=glm::clamp(dist/r-1.f,0.f,1.f);
                            const float fall=1.f-s*s*(3.f-2.f*s);
                            const float lift=.82f*rise*fall;
                            if (lift<1.e-6f || lift+.004f<best) { continue; }
                            V grad=-u*fall*(n+tangent/r);
                            if (s>0.f) { grad-=rise*(6.f*s*(1.f-s)/(r*dist))*radial; }
                            if (t>0.f && t<1.f) { grad-=c->axis*(glm::dot(c->axis,grad)*c->inv); }
                            // Blend neighbouring capsule ends during a slide.
                            // The weights sum to one, so an overlap cannot
                            // multiply the load or flatten the lining twice.
                            const float w=(std::min)({.004f,best,lift});
                            const float a=w>0.f ? glm::smoothstep(-w,w,lift-best) : 1.f;
                            move=glm::mix(move,lift*n,a);
                            derivative=derivative*(1.f-a)+glm::outerProduct(n,grad)*(.82f*a);
                            best=(std::max)(best,lift);
                        }
                        if (best<1.e-6f) { continue; }
                        const float travel=glm::length(move);
                        if (travel>compression)
                        {
                            const V dir=move/travel;
                            derivative=(compression/travel)*(M(1.f)-glm::outerProduct(dir,dir))*derivative;
                            move=dir*compression;
                        }
                        v.position+=amount*move;
                        const M gradient=M(1.f)+amount*derivative;
                        v.normal=Unit(Cofactor(gradient)*v.normal,v.normal);
                        V tangent=gradient*V(v.tangent);
                        tangent-=v.normal*glm::dot(v.normal,tangent);
                        v.tangent=glm::vec4(Unit(tangent,V(v.tangent)),v.tangent.w);
                        const Index block=vertex/MeshSkinning::VerticesPerBlock;
                        if (dirty.empty() || dirty.back()!=block) { dirty.push_back(block); }
                    }
                }
            }
        }
    };
}
