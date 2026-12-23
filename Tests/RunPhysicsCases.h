// Exercise the exact Run comparison with an independent stripped-clip control.
// The source clip stays on disk unchanged. The control has no secondary keys
// available, so any leak of authored motion will produce a pose difference.
void TestRunPhysics(Fixture& f, const fs::path& file)
{
    auto& world=f.world;
    const auto clip=f.LoadClip("Characters/Cinderella/Animations/Run");
    EntityRegistry map;
    std::string error;
    Check(LoadMap(f.content/"Scenes/JumpStudy.map",map,&error,f.content),error);
    SecondaryMotionSettings settings;
    for (auto id : map.GetEntities())
    {
        const auto* rig=map.TryGet<SkeletalMeshComponent>(id);
        if (rig && rig->asset==f.key) { settings=rig->secondaryMotion; }
    }
    Check(settings.enabled && settings.fittedTissue && settings.solver==MotionSolver::VBD,
          "Run comparison needs the fitted VBD profile");
    settings.garment=GarmentMode::Realtime;
    settings.garmentDrive=GarmentDrive::Replace;
    settings.quality=MotionQuality::Near;
    settings.hair.enabled=settings.skirt.enabled=settings.train.enabled=settings.chainDynamics=false;
    settings.chest.enabled=settings.thigh.enabled=settings.debug=true;
    settings.chest.mode=settings.thigh.mode=MotionMode::Replace;
    const auto keyed=f.Add(clip,false), physics=f.Add(clip,true), control=f.Add(clip,true);
    f.Rig(physics).secondaryMotion=settings;
    f.Rig(control).secondaryMotion=settings;
    const auto& mesh=f.Mesh();
    const auto* compiled=world.GetBoundAnimation(physics);
    Check(compiled!=nullptr,"Run clip not bound");
    SecondaryMotionBinding binding;
    SecondaryMotionDebug debug;
    binding.Load(mesh,settings,clip,compiled,debug);
    Check(binding.garment && binding.rig.springs.size()==4,"Missing physical groups: "+binding.garmentError);
    std::set<std::string> mask;
    for (auto i : binding.replaced) { mask.insert(mesh.skin->skeleton.bones.at(i).name); }
    AnimationClip preview;
    Check(preview.Load(f.content/clip,&error),error);
    unsigned cloth=0,chest=0,thigh=0;
    preview.tracks.erase(std::remove_if(preview.tracks.begin(),preview.tracks.end(),[&](const auto& track) {
        if (!mask.count(track.bone)) { return false; }
        if (track.bone.rfind("dyn_skirt",0)==0) { ++cloth; }
        else if (track.bone.rfind("chest_",0)==0) { ++chest; }
        else if (track.bone.rfind("dyn_body_thigh",0)==0) { ++thigh; }
        else { throw std::runtime_error("Unexpected Run track replacement: "+track.bone); }
        return true;
    }),preview.tracks.end());
    Check(cloth==57 && chest==4 && thigh==2,"Run did not remove all three sets of secondary tracks");
    Check(world.PreviewAnimationClip(control,preview,&error),error);
    const auto section=[&](ClothRole role) {
        for (const auto& p : binding.profile.sections) { if (p.role==role) { return p; } }
        throw std::runtime_error("Missing cloth section");
    };
    const auto dress=section(ClothRole::Skirt), body=section(ClothRole::Collider);
    const auto& panel=mesh.sections.at(dress.surface);
    std::ofstream out(file);
    Check(bool(out),"Cannot write Run physics trace");
    out<<"frame,blend,replaced_cloth_tracks,chest_mm,thigh_mm,cloth_node_peak_mm,skirt_mean_change_mm,control_max_error_mm\n";
    float chestPeak=0,thighPeak=0,clothPeak=0,controlMax=0;
    for (int frame=1;frame<=62;++frame)
    {
        Tick(world,1);
        if (frame<19) { continue; }
        const auto status=world.GetGarmentStatus(physics);
        const auto& d=Debug(world,physics);
        Check(status.ready && status.replacedClothTracks==cloth && d.blend>.999f && d.nearBlend>.999f &&
              d.tissueTets>0 && d.points.size()==4, "Not all physical groups have taken over");
        float chestMove=0, thighMove=0;
        for (const auto& point : d.points)
        {
            auto& dist=point.thigh ? thighMove : chestMove;
            dist=(std::max)(dist,glm::distance(point.solved,point.anchor)*1000.f);
        }
        const auto a=world.GetSkeletonPose(keyed), b=world.GetSkeletonPose(physics), c=world.GetSkeletonPose(control);
        Check(a.vertices && b.vertices && c.vertices,"Run poses unavailable");
        float difference=0;
        double sum=0;
        for (size_t i=0;i<b.vertices->size();++i)
        {
            const auto p=b.vertices->at(i).position;
            difference=(std::max)(difference,glm::distance(p,c.vertices->at(i).position)*1000.f);
            if (i>=panel.firstVertex && i<panel.firstVertex+panel.vertexCount)
            { sum+=glm::distance(p,a.vertices->at(i).position)*1000.f; }
        }
        const float mean=float(sum/panel.vertexCount);
        controlMax=(std::max)(controlMax,difference);
        chestPeak=(std::max)(chestPeak,chestMove);
        thighPeak=(std::max)(thighPeak,thighMove);
        clothPeak=(std::max)(clothPeak,mean);
        out<<frame<<','<<d.blend<<','<<status.replacedClothTracks<<','<<chestMove<<','<<thighMove<<','
           <<status.peakMm<<','<<mean<<','<<difference<<'\n';
    }
    report<<"Run replaced skirt/chest/thigh "<<cloth<<'/'<<chest<<'/'<<thigh
          <<", peak chest/thigh/skirt mean change (mm) "<<chestPeak<<'/'<<thighPeak<<'/'<<clothPeak
          <<", maximum error vs stripped control (mm) "<<controlMax<<'\n';
    Check(chestPeak>.1f && thighPeak>.1f && clothPeak>1.f && controlMax<.01f,
          "Run response was missing or retained authored secondary tracks");

    // Change only the dress. A local explicit target uses the entire selected
    // surface, while the shared simulation retains its cropped preset.
    auto& rig=f.Rig(physics);
    rig.sectionPhysics[dress.surface]={settings,dress.outline};
    auto& local=rig.sectionPhysics.at(dress.surface).settings;
    local.collision.target=body.surface;
    local.collision.selfCollision=false;
    local.collision.continuous=false;
    local.collision.iterations=3;
    local.collision.distance=.008f;
    local.collision.recovery=.6f;
    Tick(world,10);
    const auto base=world.GetGarmentStatus(physics);
    const auto custom=world.GetGarmentStatus(physics,dress.surface);
    Check(custom.ready && custom.stats.iterations==6 && custom.stats.selfContacts==0 &&
          custom.bodyTriangles>base.bodyTriangles && base.stats.iterations==16,
          "Collision target, iterations or self contacts did not respect section settings: "+custom.message);
    const auto before=world.GetSkeletonPose(physics);
    Check(!before.clothContacts,"Collision display must start disabled");
    const auto snapshot=*before.vertices;
    local.collisionDebug=true;
    const auto inspected=world.GetSkeletonPose(physics);
    Check(inspected.clothContacts && !inspected.clothContacts->empty(),"No contact samples while paused");
    for (const auto& point : *inspected.clothContacts)
    { Check(point.section==dress.surface && std::isfinite(point.depth),"Foreign or invalid contact sample"); }
    report<<"Run local contacts "<<inspected.clothContacts->size()<<", full/preset collider faces "
          <<custom.bodyTriangles<<'/'<<base.bodyTriangles<<'\n';
    local.collisionDebug=false;
    const auto after=world.GetSkeletonPose(physics);
    Check(!after.clothContacts && std::equal(snapshot.begin(),snapshot.end(),after.vertices->begin(),SameVertex),
          "Collision inspection changed a paused pose");
    local.collision.target=dress.surface;
    Check(!world.GetGarmentStatus(physics,dress.surface).ready,"Accepted garment as its own body collider");
    local.collision={};
    local.garment=GarmentMode::Baked;
    const auto originalKey=world.GetGarmentStatus(physics,dress.surface).cache;
    local.collisionDebug=true;
    local.collision.distance=.01f;
    Check(!originalKey.empty() && originalKey==world.GetGarmentStatus(physics,dress.surface).cache,
          "Render-only collision settings invalidated offline particles");
    local.collision.iterations=12;
    const auto newKey=world.GetGarmentStatus(physics,dress.surface).cache;
    Check(!newKey.empty() && newKey!=originalKey,"Offline collision settings reused a stale bake");
}
