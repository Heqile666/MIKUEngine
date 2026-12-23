// Sample the source clip through the same FK path as the garment substeps.
// No actors or animation assets are changed by this estimator test.
void TestGarmentAir(Fixture& f)
{
    const auto& skin=*f.Mesh().skin;
    std::vector<std::string> names;
    for (const auto& joint : skin.skeleton.bones) { names.push_back(joint.name); }
    constexpr float dt=1.f/120.f;
    const glm::mat4 identity(1.f);
    GarmentAir estimator;
    estimator.Bind(skin);
    const auto checkClip=[&](const char* name,bool locomotion) {
        AnimationClip source;
        std::string error;
        Check(source.Load(f.content/"Characters/Cinderella/Animations"/name,&error),error);
        const auto clip=CompiledAnimation::Build(source,names,&error);
        Check(bool(clip),error);
        AnimationSampler sampler;
        std::vector<BonePose> local;
        Pose globals;
        // A second instance moves forward at the stance speed of this clip.
        // Its actual root motion must cancel the inferred headwind.
        const auto movingRoot=glm::translate(identity,glm::vec3(0,0,-4.5f*dt));
        GarmentAir translated=estimator;
        const int steps=int(std::lround(clip->Duration()/dt));
        Check(steps>0,"Missing airflow test frames");
        float sum=0.f,peak=0.f,rootPeak=0.f,weakest=100.f;
        for (int i=0;i<=steps;++i)
        {
            Check(sampler.Sample(*clip,(std::min)(i*dt,clip->Duration()),local),"Cannot sample airflow test");
            skin.ComputeGlobals(skin.ComposePose(local,{},clip->HasBakedConstraints()),globals);
            const auto wind=estimator.Sample(globals,identity,i>0 ? dt : 0.f);
            const auto moving=translated.Sample(globals,movingRoot,i>0 ? dt : 0.f);
            Check(std::isfinite(glm::length(wind)) && std::isfinite(glm::length(moving)) &&
                  wind.y==0.f && moving.y==0.f,"Invalid estimated air velocity");
            if (i==0) { Check(glm::length(wind)==0.f,"Reset retained airflow"); }
            if (i>steps/4) { weakest=(std::min)(weakest,-wind.z); }
            sum-=wind.z;
            peak=(std::max)(peak,glm::length(wind));
            rootPeak=(std::max)(rootPeak,glm::length(moving));
        }
        report<<"Garment air "<<name<<" mean backward / peak / root compensated (m/s) "
              <<sum/steps<<'/'<<peak<<'/'<<rootPeak<<'\n';
        if (locomotion)
        {
            Check(sum/steps>3.f && weakest>2.f && peak<6.f,"Stance estimate lost the running direction or flight phase");
            Check(rootPeak<.6f,"Actual root movement doubled the oncoming air");
            auto jumped=globals;
            for (auto& t : jumped) { t[3].x+=10.f; }
            Check(glm::length(estimator.Sample(jumped,identity,dt))==0.f,"Teleport left wind history");
        }
        else { Check(peak<.15f && rootPeak<.15f,"Vertical jump produced a running headwind"); }
    };
    checkClip("Run.anim",true);
    checkClip("JumpStudy.anim",false);

    const auto platform=glm::translate(identity,glm::vec3(2.f*dt,0.f,0.f));
    auto stationary=skin.referenceGlobals;
    estimator.Sample(stationary,identity,0.f);
    for (int i=0;i<60;++i)
    {
        Check(glm::length(estimator.Sample(stationary,platform,dt))==0.f,"Platform movement added wind to a static pose");
        for (auto& t : stationary) { t[3].z-=dt; }
        Check(glm::length(estimator.Sample(stationary,identity,dt))==0.f,"Common translation looked like a gait");
    }
}
