// Isolate one outer link of a real guide. Drive the real finger along
// the common normal of the two spans, then repeat with its mask disabled.
void TestFingerGuide(const MeshSkinning& skin, const MotionRig& source, const MotionCollider& finger)
{
    using V = glm::vec3;
    const auto& rest=skin.referenceGlobals;
    const V a(rest[finger.a]*glm::vec4(finger.offsetA,1)), b(rest[finger.b]*glm::vec4(finger.offsetB,1));
    const V outward(a.x>0 ? 1.f : -1.f,0,0);
    MotionChain chosen;
    float best=0.f;
    V normal(0);
    for (const auto& chain : source.chains)
    {
        for (size_t i=1; i<chain.joints.size(); ++i)
        {
            const auto start=chain.joints[i-1], end=chain.joints[i];
            const V p(rest[start][3]), q(rest[end][3]);
            const float score=glm::dot(outward,q);
            if (score<=best || q.y>1.f || glm::length(q-p)<.035f) { continue; }
            const V perpendicular=glm::cross(q-p,b-a);
            if (glm::length(perpendicular)<.0001f) { continue; }
            const V n=glm::normalize(perpendicular);
            if (std::abs(n.x)<.4f) { continue; }
            best=score;
            normal=glm::dot(n,outward)>0 ? n : -n;
            chosen.joints={start,end};
            chosen.mask=chain.mask;
            chosen.tuning=chain.tuning;
        }
    }
    Check(best>.04f && (finger.mask&chosen.mask),"No compatible outer hair link for the index finger");
    const auto tip=chosen.joints.back();
    const V target(rest[tip][3]);
    const auto drive=[&](bool enabled) {
        MotionRig test;
        test.chains.push_back(chosen);
        test.hairColliders.push_back(finger);
        if (!enabled) { test.hairColliders.front().mask=0; }
        HairSettings settings;
        settings.solver=HairSolver::Hybrid;
        settings.gravityScale=settings.motionAir=0.f;
        HairPlayer player;
        player.Bind(test,skin,settings,nullptr,{},{},{},false);
        Check(player.Status().ready,"Unable to isolate hair contact");
        auto globals=rest;
        std::vector<BonePose> offsets(rest.size());
        Pose solved;
        float peak=0.f;
        for (int i=0;i<=36;++i)
        {
            const float separation=finger.radius+chosen.tuning.limits.y+.014f-.023f*(std::min)(1.f,i/24.f);
            const auto move=glm::translate(glm::mat4(1.f),target+normal*separation-.5f*(a+b));
            globals[finger.a]=move*rest[finger.a];
            globals[finger.b]=move*rest[finger.b];
            player.Step(test,skin,globals,glm::mat4(1.f),i ? 1.f/120.f : 0.f,1,offsets,nullptr);
            skin.ComputeGlobals(offsets,solved);
            const V p(solved.at(tip)[3]);
            Check(std::isfinite(glm::length(p)),"Non-finite finger to guide contact");
            peak=(std::max)(peak,glm::dot(target-p,normal));
        }
        return peak;
    };
    const float active=drive(true), control=drive(false);
    report << skin.skeleton.bones[finger.a].name << " vs " << skin.skeleton.bones[tip].name
           << " active / masked normal travel (mm) " << active*1000.f << '/' << control*1000.f << '\n';
    Check(control<.0001f && active>control+.0005f,"Finger contact did not displace the hair guide");
}

// Probe the two high waist folds directly on the rendered mesh. Neither
// fold reaches the skirt lattice. Moving the capsule in bone space leaves
// every skin matrix, including the underlying torso, identical to control.
void TestBilateralWaist(Fixture& f, const SkeletalMeshComponent& component)
{
    using V=glm::vec3;
    using Index=std::uint32_t;
    const auto& mesh=f.Mesh();
    const auto& skin=*mesh.skin;
    SecondaryMotionBinding binding;
    SecondaryMotionDebug debug;
    binding.Load(mesh,component.secondaryMotion,"",nullptr,debug);
    Check(binding.garment!=nullptr,"Missing garment for waist contact "+binding.garmentError);
    const auto& sections=binding.profile.sections;
    const auto skirt=std::find_if(sections.begin(),sections.end(),[](const auto& part) {
        return part.role==ClothRole::Skirt;
    });
    Check(skirt!=sections.end() && skirt->outline!=UINT32_MAX,"Missing skirt and waist outline");
    const auto& part=mesh.sections.at(skirt->surface);
    const auto& line=mesh.sections.at(skirt->outline);
    struct Probe
    {
        V outward{};
        Index tip=UINT32_MAX;
        std::vector<Index> copies;
        MotionTouch touch{};
    };
    std::array<Probe,2> probes;
    const auto& rest=skin.referenceGlobals;
    for (int i=0;i<2;++i)
    {
        auto& probe=probes[i];
        const auto finger=f.Index(i ? "index_02_r" : "index_02_l");
        const auto tip=f.Index(i ? "index_03_r" : "index_03_l");
        const auto& touches=binding.rig.touches;
        const auto it=std::find_if(touches.begin(),touches.end(),[&](const MotionTouch& t) {
            return t.shape.a==finger && t.shape.b==tip;
        });
        Check(it!=touches.end(),"Missing distal finger for waist test");
        probe.touch=*it;
        auto& c=probe.touch.shape;
        const V a(rest[c.a]*glm::vec4(c.offsetA,1)), b(rest[c.b]*glm::vec4(c.offsetB,1));
        probe.outward=V(a.x>0.f ? 1.f : -1.f,0,0);
        // The upper loops have different joint weights and heights. Pick
        // the protruding tip on each side, independent of triangle order.
        float furthest=.13f;
        for (Index v=part.firstVertex;v<part.firstVertex+part.vertexCount;++v)
        {
            const V p=skin.bindVertices[v].position;
            if (p.y<1.17f || p.y>1.21f || std::abs(p.x)>.2f) { continue; }
            const float reach=glm::dot(p,probe.outward);
            if (reach>furthest) { furthest=reach; probe.tip=v; }
        }
        Check(probe.tip!=UINT32_MAX,"No protruding waist fold");
        for (const auto* section : {&part,&line})
        {
            const auto before=probe.copies.size();
            for (Index v=section->firstVertex;v<section->firstVertex+section->vertexCount;++v)
            {
                if (skin.bindVertices[v].position==skin.bindVertices[probe.tip].position)
                { probe.copies.push_back(v); }
            }
            Check(probe.copies.size()>before,"Missing welded waist tip or outline");
        }
        const V nearEnd=glm::dot(a-b,probe.outward)<0.f ? a : b;
        const V move=skin.referenceVertices[probe.tip].position+probe.outward*(c.radius-.004f)-nearEnd;
        c.offsetA+=V(glm::inverse(rest[c.a])*glm::vec4(move,0));
        c.offsetB+=V(glm::inverse(rest[c.b])*glm::vec4(move,0));
    }
    std::array<V,2> single{};
    std::array<std::vector<V>,2> baseline;
    SkeletalMeshPose pose;
    pose.asset=&mesh;
    pose.modelTransforms=rest;
    for (unsigned mask : {0u,1u,2u,3u,0u})
    {
        pose.vertices=skin.referenceVertices;
        std::vector<MotionTouch> active;
        std::vector<Index> dirty;
        for (int i=0;i<2;++i) { if (mask&(1u<<i)) { active.push_back(probes[i].touch); } }
        binding.garment->ResolveContacts(pose,component,UINT32_MAX,1.f,dirty,active);
        for (int i=0;i<2;++i)
        {
            const auto& probe=probes[i];
            if (baseline[i].empty())
            {
                for (auto v : probe.copies) { baseline[i].push_back(pose.vertices[v].position); }
                continue;
            }
            const bool pressed=(mask&(1u<<i))!=0;
            const V displacement=pose.vertices[probe.copies[0]].position-baseline[i][0];
            const float inward=-glm::dot(displacement,probe.outward);
            report << "Waist " << (i ? "right" : "left") << " mask " << mask
                   << " inward (mm) " << 1000.f*inward << '\n';
            if (!pressed) { Check(glm::length(displacement)<.00001f,"Inactive waist fold moved"); }
            else
            {
                Check(inward>.002f && inward<.02f,"Waist fold did not yield to its fingertip");
                if (mask!=3u) { single[i]=displacement; }
                else { Check(glm::distance(single[i],displacement)<.00001f,"Waist contacts coupled across sides"); }
            }
            for (size_t j=0;j<probe.copies.size();++j)
            {
                const auto v=probe.copies[j];
                Check(glm::distance(pose.vertices[v].position-baseline[i][j],displacement)<.00001f,
                      "Waist seam or outline separated under fingertip contact");
                Check(!pressed || std::find(dirty.begin(),dirty.end(),v/MeshSkinning::VerticesPerBlock)!=dirty.end(),
                      "Waist contact did not mark its surface or outline for upload");
            }
        }
    }
}

// Use the live mount, solver and render embedding together. Compare with the
// same stationary actor, arms clear, microphones hidden, at the same elapsed
// time. Changing only the child's relative transform must move the contact.
void TestBilateralGarment(Fixture& f, SceneEntity actor, const SecondaryMotionBinding& binding,
                          const std::map<std::string,SceneEntity>& props)
{
    using V = glm::vec3;
    auto& world=f.world;
    auto& entities=world.GetEntityRegistry();
    auto& rig=f.Rig(actor);
    auto& settings=rig.secondaryMotion;
    settings.debug=settings.hair.enabled=settings.fittedTissue=false;
    settings.chest.enabled=settings.thigh.enabled=false;
    settings.skirt.enabled=settings.train.enabled=true;
    settings.garment=GarmentMode::Realtime;
    settings.garmentDrive=GarmentDrive::Replace;
    TestBilateralWaist(f,rig);
    const auto& mesh=f.Mesh();
    const auto slot=mesh.info.FindSlot("DressTrain");
    Check(slot.has_value(),"Missing train for bilateral garment contact");
    const auto& ids=mesh.info.sectionSlots;
    const auto& train=mesh.sections.at(std::find(ids.begin(),ids.end(),*slot)-ids.begin());
    const auto& skin=*mesh.skin;
    const std::array<std::string,2> arms={"upperarm_l","upperarm_r"};
    // Lower the relaxed arms to just outside the two side panels. This pose
    // is shared by all microphone trials, including the hidden control.
    for (const auto& arm : arms) { rig.boneRotations[arm]={0.f,6.f,-27.f}; }
    Pose rest;
    skin.ComputeGlobals(skin.ComposePose({},rig.boneRotations),rest);
    struct Probe
    {
        SceneEntity child=NullSceneEntity;
        V outward{}, grille{}, target{};
        std::vector<std::uint32_t> vertices;
    };
    std::array<Probe,2> sides;
    for (int i=0;i<2;++i)
    {
        auto& p=sides[i];
        const auto hand=f.Index(i ? "hand_r" : "hand_l");
        p.outward=V(rest[hand][3].x>0.f ? 1.f : -1.f,0,0);
        for (const auto& [asset,attachment] : binding.attachments)
        {
            const auto& touches=attachment.touches;
            const auto& c=std::max_element(touches.begin(),touches.end(),[](const auto& a,const auto& b) {
                return a.shape.radius<b.shape.radius;
            })->shape;
            if (c.a!=hand) { continue; }
            p.child=props.at(asset);
            p.grille=V(rest[c.b]*glm::vec4(c.offsetB,1.f));
        }
        Check(p.child!=NullSceneEntity,"Missing hand-mounted grille");
        for (auto v=train.firstVertex;v<train.firstVertex+train.vertexCount;++v)
        {
            const auto q=skin.referenceVertices[v].position;
            if (glm::dot(q,p.outward)<.13f || q.y<.76f || q.y>.99f || std::abs(q.z)>.115f) { continue; }
            p.vertices.push_back(v);
            // Probe the outer edge below the pinned belt, away from the thigh.
            if (q.y>.80f && q.y<.88f && glm::dot(q-p.target,p.outward)>0.f) { p.target=q; }
        }
        Check(p.target.y>0.f,"No mobile side panel for microphone");
    }
    const auto measure=[&](unsigned hands,unsigned microphones) {
        world.ResetSecondaryMotion(actor);
        for (int i=0;i<2;++i)
        { entities.TryGet<VisibilityComponent>(sides[i].child)->visible=(microphones&(1u<<i))!=0; }
        constexpr int steps=10;
        for (int k=0;k<=steps;++k)
        {
            const float t=float(k)/steps;
            for (int i=0;i<2;++i)
            {
                const auto& p=sides[i];
                rig.boneRotations[arms[i]].z=-27.f-((hands&(1u<<i)) ? 7.f*t : 0.f);
                auto& mount=*entities.TryGet<TransformComponent>(p.child);
                mount={};
                mount.scale=V(.75f);
                mount.rotationDegrees.z=-40.f*p.outward.x;
                const V tip(mount.GetRelativeTransform()*glm::vec4(p.grille,1.f));
                mount.position=p.target+p.outward*(.042f-.038f*t)-tip;
            }
            Tick(world,1,120);
        }
        const auto status=world.GetGarmentStatus(actor);
        Check(status.ready && status.vertices>0 && status.stats.iterations>0,
              "No realtime GPU cloth result: "+status.message);
        const auto* vertices=world.GetSkeletonPose(actor).vertices;
        Check(vertices!=nullptr,"Missing deformed train");
        std::array<std::vector<V>,2> positions;
        for (int i=0;i<2;++i)
        {
            for (const auto v : sides[i].vertices)
            {
                const V pos=vertices->at(v).position;
                Check(std::isfinite(glm::length(pos)),"Non-finite train vertex");
                positions[i].push_back(pos);
            }
        }
        return positions;
    };
    const auto control=measure(0,0);
    for (bool prop : {false,true})
    {
        std::array<float,2> single{};
        for (unsigned mask : {1u,2u,3u})
        {
            const auto live=measure(prop ? 0u : mask,prop ? mask : 0u);
            for (int i=0;i<2;++i)
            {
                float inward=0.f, travel=0.f;
                for (size_t j=0;j<live[i].size();++j)
                {
                    const V d=control[i][j]-live[i][j];
                    inward=(std::max)(inward,glm::dot(d,sides[i].outward));
                    travel=(std::max)(travel,glm::length(d));
                }
                const std::string label=std::string(prop ? "microphone" : "hand")+" mask "+
                                        std::to_string(mask)+(i ? " right" : " left");
                report << "GPU DressTrain " << label << " inward (mm) " << inward*1000.f << '\n';
                if (!(mask&(1u<<i)))
                {
                    Check(travel<.0005f,"Unloaded train moved under "+label+" (mm) "+std::to_string(1000.f*travel));
                    continue;
                }
                Check(inward>.0005f,"No GPU train response to "+label+" (mm) "+std::to_string(1000.f*inward));
                if (mask!=3u) { single[i]=inward; }
                else { Check(std::abs(single[i]-inward)<.001f,"Coupled contact lost its independent response: "+label); }
            }
        }
    }
}

// Exercise the character's own contacts separately from the uniform-friction
// control. Neither a reference skeleton nor a declared asset alone proves
// that a visible prop is actually bound to the running hair solver.
void TestBilateralContacts(Fixture& f)
{
    using V = glm::vec3;
    auto& world = f.world;
    auto& entities = world.GetEntityRegistry();
    const auto actor = f.Add("",true);
    auto settings = f.Rig(actor).secondaryMotion;
    settings.debug = settings.fittedTissue = true;
    settings.quality = MotionQuality::Near;
    settings.solver = MotionSolver::VBD;
    settings.skirt.enabled = settings.train.enabled = false;
    settings.hair.mode = settings.chest.mode = settings.thigh.mode = MotionMode::Replace;
    settings.hairPhysics.solver = HairSolver::Hybrid;
    settings.hairPhysics.surfaceCollision = false; // Inspect physical guides alone.
    settings.chest.limits = {.033f,.016f,.021f};
    settings.thigh.limits = {.026f,.02f,.02f};
    f.Rig(actor).secondaryMotion = settings;
    SecondaryMotionBinding binding;
    SecondaryMotionDebug dbg;
    binding.Load(f.Mesh(),settings,"",nullptr,dbg);
    Check(binding.attachments.size()==2 && !binding.rig.chains.empty(),"Missing microphone or hair binding");
    std::map<std::string,SceneEntity> props;
    for (const auto& [asset,attachment] : binding.attachments)
    {
        Check(attachment.touches.size()==2,"Expected a handle and grille");
        f.LoadMesh(asset);
        const auto child = f.Add("",false);
        props.emplace(asset,child);
        f.Rig(child).SetModel(asset);
        f.Rig(child).followParentPose = true;
        entities.TryGet<VisibilityComponent>(child)->visible = false;
        Check(entities.SetParent(child,actor) && world.GetPoseSource(child)==actor,
              "Microphone does not share the actor's pose: "+asset);
    }
    const auto& mesh = f.Mesh();
    const auto& skin = *mesh.skin;
    auto& rig = binding.rig;
    const auto present = [&](const MotionCollider& c, glm::mat4 placement=glm::mat4(1.f)) {
        const auto& segments = Debug(world,actor).segments;
        const auto& rest = skin.referenceGlobals;
        const auto ma=placement*rest[c.a], mb=placement*rest[c.b];
        const V a(ma*glm::vec4(c.offsetA,1)), b(mb*glm::vec4(c.offsetB,1));
        float scale = 0.f;
        for (int k=0; k<3; ++k)
        { scale=(std::max)({scale,glm::length(V(ma[k])),glm::length(V(mb[k]))}); }
        return std::count_if(segments.begin(),segments.end(),[&](const auto& s) {
            return std::abs(s.radius-c.radius*scale)<.00001f &&
                   glm::distance(s.a,a)<.00001f && glm::distance(s.b,b)<.00001f;
        });
    };
    const auto checkProps = [&](SceneEntity expected, bool both=false) {
        Tick(world,1);
        Check(Debug(world,actor).simulatedChains>0,"No active hair guides");
        for (const auto& [asset,attachment] : binding.attachments)
        {
            const auto child=props.at(asset);
            const auto placement=entities.TryGet<TransformComponent>(child)->GetRelativeTransform();
            for (const auto& touch : attachment.touches)
            {
                Check(present(touch.shape,placement)==(both || child==expected ? 1 : 0),
                      "Missing, duplicated or stale microphone contact: "+asset);
            }
        }
    };
    checkProps(NullSceneEntity);
    for (const auto& prop : props) { entities.TryGet<VisibilityComponent>(prop.second)->visible=true; }
    checkProps(NullSceneEntity,true);
    for (const auto& [asset,child] : props)
    {
        auto& t=*entities.TryGet<TransformComponent>(child);
        const float sign=binding.attachments.at(asset).touches.front().shape.a==f.Index("hand_l") ? 1.f : -1.f;
        t.position={.033f*sign,-.017f,.041f};
        t.rotationDegrees={9.f,17.f*sign,-6.f*sign};
        t.scale=V(.75f);
    }
    checkProps(NullSceneEntity,true);
    for (const auto& [asset,attachment] : binding.attachments)
    {
        for (const auto& t : attachment.touches)
        { Check(!present(t.shape),"Untransformed microphone contact retained: "+asset); }
        *entities.TryGet<TransformComponent>(props.at(asset))={};
    }
    checkProps(NullSceneEntity,true);
    for (const auto& prop : props) { entities.TryGet<VisibilityComponent>(prop.second)->visible=false; }
    checkProps(NullSceneEntity);
    for (const auto& [asset,child] : props)
    {
        auto& visible = entities.TryGet<VisibilityComponent>(child)->visible;
        visible=true;
        checkProps(child);
        Check(entities.SetParent(child,NullSceneEntity),"Cannot detach "+asset);
        checkProps(NullSceneEntity);
        Check(entities.SetParent(child,actor),"Cannot reattach "+asset);
        checkProps(child);
        visible=false;
        checkProps(NullSceneEntity);
    }
    report << "Left, right and simultaneous microphones: live handle and grille, TRS, hide, detach and reattach OK\n";

    // Place one real distal finger or microphone capsule at a time over
    // a weighted skin vertex. Translate both bones together so the original
    // radius, offsets, articulation and length of the capsule are preserved.
    FittedTissue tissue;
    tissue.Bind(mesh,settings,UINT32_MAX,rig,dbg,&binding.profile);
    Check(tissue.Active() && rig.springs.empty() && dbg.activeSprings==4,"Missing fitted tissue patches");
    const auto touches = rig.touches;
    const auto slot = mesh.info.FindSlot("Skin");
    Check(slot.has_value(),"Missing skin for pressure probes");
    const auto& ids = mesh.info.sectionSlots;
    const auto& skinPart = mesh.sections.at(std::find(ids.begin(),ids.end(),*slot)-ids.begin());
    const auto& rest = skin.referenceGlobals;
    for (int side : {-1,1})
    {
        const std::string suffix = side<0 ? "_l" : "_r";
        std::vector<MotionTouch> probes;
        for (const auto* digit : {"thumb","index","middle","ring","pinky"})
        {
            const auto first = f.Index(digit+std::string("_02")+suffix);
            const auto tip = f.Index(digit+std::string("_03")+suffix);
            const auto it = std::find_if(touches.begin(),touches.end(),[&](const auto& t) {
                return t.shape.a==first && t.shape.b==tip;
            });
            Check(it!=touches.end() && it->shape.mask && present(it->shape)==1,
                  "Missing finger on live hair guides: "+std::string(digit)+suffix);
            if (std::string(digit)=="index") { TestFingerGuide(skin,rig,it->shape); }
            probes.push_back(*it);
        }
        for (const auto& [asset,attachment] : binding.attachments)
        {
            for (const auto& t : attachment.touches)
            { if (t.shape.a==f.Index("hand"+suffix)) { probes.push_back(t); } }
        }
        Check(probes.size()==7,"Incorrect prop hand "+suffix);
        for (bool thigh : {false,true})
        {
            const auto bone = f.Index((thigh ? "thigh" : "chest_2")+suffix);
            const float mid = .5f*(rest[bone][3].y+rest[f.Index("calf"+suffix)][3].y);
            V target(0,0,-1);
            for (auto v=skinPart.firstVertex; v<skinPart.firstVertex+skinPart.vertexCount; ++v)
            {
                const auto& w = skin.influences[v];
                const V p = skin.referenceVertices[v].position;
                if (thigh && std::abs(p.y-mid)>.035f) { continue; }
                for (int k=0; k<4; ++k)
                { if (w.joints[k]==bone && w.weights[k]>.4f && p.z>target.z) { target=p; } }
            }
            Check(target.z>0,"No weighted skin target "+suffix);
            float weakest=1.f;
            for (const auto& t : probes)
            {
                rig.touches.assign(1,t);
                const auto& c = t.shape;
                auto globals = rest;
                const V a(rest[c.a]*glm::vec4(c.offsetA,1)), b(rest[c.b]*glm::vec4(c.offsetB,1));
                const V nearEnd = a.z<b.z ? a : b;
                float peak=0.f;
                for (int i=0; i<=24; ++i)
                {
                    const float press=glm::clamp((std::min)(i,22-i)/9.f,0.f,1.f);
                    const V center = target+V(0,0,c.radius+t.lining+.027f-.029f*press);
                    const auto move = glm::translate(glm::mat4(1.f),center-nearEnd);
                    globals[c.a]=move*rest[c.a];
                    globals[c.b]=move*rest[c.b];
                    dbg.points.clear();
                    dbg.tissueContacts=dbg.tissueTets=0;
                    dbg.tissueVolumeError=0;
                    tissue.Step(globals,glm::mat4(1.f),i ? 1.f/120.f : 0.f,rig,&dbg);
                    if (!i) { continue; }
                    Check(dbg.points.size()==4,"Missing tissue patch after contact");
                    const auto p=std::find_if(dbg.points.begin(),dbg.points.end(),[&](const auto& pt) {
                        return pt.side==side && pt.thigh==thigh;
                    });
                    Check(p!=dbg.points.end(),"Wrong side of tissue "+suffix);
                    if (i==24) { Check(p->touch.x==0.f,"Finger or microphone retained pressure after release"); }
                    peak=(std::max)(peak,p->touch.x);
                }
                Check(peak>1.e-6f,"No fitted contact for "+mesh.info.boneNames[c.a]+
                      (thigh ? " against thigh" : " against chest"));
                weakest=(std::min)(weakest,peak);
            }
            report << "5 fingertips and both microphone capsules vs " << mesh.info.boneNames[bone]
                   << " minimum peak pressure correction " << 1000.f*weakest << " mm\n";
        }
    }
    TestBilateralGarment(f,actor,binding,props);
    world.NewMap();
}
