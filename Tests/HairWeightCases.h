// Compare three simultaneous instances with identical guide motion. Unequal
// weights on one joint must not leak into each other through the guide solve.
void TestHairWeights(Fixture& f,const fs::path& file)
{
    auto& world=f.world;
    const auto& mesh=f.Mesh();
    const auto index=[&](const char* name) {
        const auto& slots=mesh.info.sectionSlots;
        const auto id=mesh.info.FindSlot(name);
        Check(bool(id),std::string("Missing ")+name);
        return std::uint32_t(std::find(slots.begin(),slots.end(),*id)-slots.begin());
    };
    const auto section=index("Bangs"), outline=index("BangsOutline"), transmission=index("BangsTransmission");
    const auto& part=mesh.sections.at(section);
    const auto& hair=mesh.sections.at(index("Hair"));
    const auto clip=f.LoadClip("Characters/Cinderella/Animations/Run");
    SecondaryMotionSettings settings;
    settings.asset=fs::path(f.key).replace_extension(".secondarymotion").generic_u8string();
    settings.enabled=true;
    settings.quality=MotionQuality::Near;
    settings.hair.mode=MotionMode::Replace;
    settings.chest.enabled=settings.thigh.enabled=settings.skirt.enabled=settings.train.enabled=false;
    settings.hairPhysics.surfaceCollision=false; // isolate the blend from the contact pass
    using Key=std::array<float,3>;
    const auto key=[&](unsigned v) {
        const auto p=mesh.skin->bindVertices[v].position;
        return Key{p.x,p.y,p.z};
    };
    std::map<Key,unsigned> vertex;
    for (unsigned i=0;i<part.vertexCount;++i)
    { vertex.emplace(key(part.firstVertex+i),part.firstVertex+i); }
    std::ofstream out(file);
    out<<"solver,frame,max_error_mm,max_layer_error_mm,peak_displacement_mm,shared_joints\n";
    for (auto mode : {HairSolver::Realtime,HairSolver::Baked,HairSolver::Pmx,HairSolver::Hybrid})
    {
        settings.hairPhysics.solver=mode;
        std::vector<float> domain;
        Check(BuildHairPaintLayout(mesh,section,settings,domain),"Cannot paint fringe");
        std::vector<float> values(part.vertexCount,-1.f);
        std::map<unsigned,int> regions;
        for (unsigned i=0;i<part.vertexCount;++i)
        {
            if (domain[i]<0.f) { continue; }
            const auto v=part.firstVertex+i;
            const bool side=std::sin(key(v)[0]*320.f)>0.f;
            values[i]=side ? .15f : .9f;
            const auto& w=mesh.skin->influences[v];
            for (int k=0;k<4;++k) { if (w.weights[k]>.5f) { regions[w.joints[k]]|=side?1:2; } }
        }
        const auto shared=std::count_if(regions.begin(),regions.end(),[](const auto& pair) { return pair.second==3; });
        Check(shared>0,"Weights must vary within a single joint");
        fs::path cache;
        const auto make=[&](int kind) {
            const auto actor=f.Add(clip,false);
            auto& local=f.Rig(actor).sectionPhysics[section];
            local.settings=settings;
            local.outline=outline;
            if (kind!=1)
            {
                auto& p=local.settings.physicsPaint[section];
                p.kind=PhysicsKind::Hair;
                p.topology=PhysicsTopology(mesh,section);
                p.motionWeight=values;
                if (!kind) { std::fill(p.motionWeight.begin(),p.motionWeight.end(),0.f); }
            }
            auto status=world.GetHairStatus(actor,section);
            const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(60);
            while (status.baking && std::chrono::steady_clock::now()<deadline)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
                status=world.GetHairStatus(actor,section);
            }
            Check(status.ready && status.replacedTracks,"Missing hair solution: "+status.message);
            if (kind==1) { cache=status.cache; }
            else { Check(cache==status.cache,"Local weights unexpectedly changed the guide bake"); }
            return actor;
        };
        const auto original=f.Add(clip,false), full=make(1), off=make(0), mixed=make(2);
        float peak=0.f,authoredDelta=0.f;
        for (int frame=1;frame<=40;++frame)
        {
            Tick(world,1);
            const auto& a=*world.GetSkeletonPose(off).vertices;
            const auto& b=*world.GetSkeletonPose(full).vertices;
            const auto& m=*world.GetSkeletonPose(mixed).vertices;
            const auto& base=*world.GetSkeletonPose(original).vertices;
            float error=0.f,layerError=0.f;
            for (unsigned i=0;i<part.vertexCount;++i)
            {
                const auto v=part.firstVertex+i;
                if (!std::isfinite(glm::dot(a[v].position,a[v].position)+glm::dot(b[v].position,b[v].position)+
                                   glm::dot(m[v].position,m[v].position)))
                { throw std::runtime_error("Non-finite hair weight result"); }
                const float t=values[i]<0.f ? 1.f : values[i];
                const auto expected=glm::mix(a[v].position,b[v].position,t);
                error=(std::max)(error,glm::distance(m[v].position,expected));
                peak=(std::max)(peak,glm::distance(b[v].position,a[v].position));
                authoredDelta=(std::max)(authoredDelta,glm::distance(base[v].position,a[v].position));
            }
            for (const auto s : {outline,transmission})
            {
                const auto& draw=mesh.sections.at(s);
                for (unsigned i=0;i<draw.vertexCount;++i)
                {
                    const auto v=draw.firstVertex+i;
                    layerError=(std::max)(layerError,glm::distance(m[v].position,m[vertex.at(key(v))].position));
                }
            }
            out<<HairSolverNames[static_cast<unsigned>(mode)]<<','<<frame<<','<<1000.f*error<<','
               <<1000.f*layerError<<','<<1000.f*peak<<','<<shared<<std::endl;
            Check(error<1.e-6f && layerError<1.e-6f,"Incorrect per-corner weight or detached fringe layer");
            Check(std::equal(m.begin()+hair.firstVertex,m.begin()+hair.firstVertex+hair.vertexCount,
                             base.begin()+hair.firstVertex,SameVertex),"Fringe paint changed another section");
        }
        Check(peak>.0001f && authoredDelta>.0001f,"Inactive guide or Replace restored clip keys");
        for (auto actor : {original,full,off,mixed}) { world.SetAnimationPlaying(actor,false); }
    }
    Check(bool(out),"Cannot write hair weight results");
}
