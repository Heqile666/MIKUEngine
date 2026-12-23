// Exercise contact geometry independently of gravity, pose filtering and
// the surface cleanup pass. The plate has no thickness and no reverse faces.
void TestHairObstacleQueries(const SceneAsset& box)
{
    using V = glm::vec3;
    const glm::mat4 identity(1.f);
    constexpr float gap=.008f;
    HairObstacles objects;
    const auto plate = [&](float x, float y, bool reset) {
        objects.Begin(identity, reset);
        objects.Add(7, 1, glm::translate(identity,V(x,y,0)), V(-1.f), V(1.f),
                    V(0,-.5f,-.5f), V(0,.5f,.5f), [](auto triangle) {
            const V a(0,-.5f,-.5f), b(0,.5f,-.5f), c(0,.5f,.5f), d(0,-.5f,.5f);
            triangle(a,b,c);
            triangle(a,c,d);
        });
        objects.Interval(0.f,1.f);
    };
    const auto matches = [](V actual, V expected) { return glm::distance(actual,expected)<2.e-6f; };
    const V p(0,.07f,-.11f);
    plate(0,0,true);
    for (float side : {-1.f,1.f})
    {
        const V start=p+V(side*.03f,0,0), end=p+V(side*.002f,0,0);
        Check(matches(end+objects.Push(start,end,gap,0.f),p+V(side*gap,0,0)),
              "Static plate failed to preserve the approach side");
    }

    // The strand stays still while the plate slides. The normal correction
    // is 6 mm, so Coulomb friction at 0.5 can carry at most 3 mm of the slide.
    const V point=p+V(.002f,0,0);
    plate(0,.01f,false);
    Check(matches(objects.Push(point,point,gap,0.f),V(.006f,0,0)) &&
          matches(objects.Push(point,point,gap,.5f),V(.006f,.003f,0)),
          "Moving plate lost relative friction or dragged a frictionless strand");
    plate(-.1f,0,false);
    Check(matches(objects.Push(point,point,gap,1.f),V(0)), "Withdrawing plate retained contact");

    // Both endpoints miss the strand by 100 mm. A nearest-point check at
    // the final position alone cannot see this crossing.
    plate(.1f,0,false);
    Check(matches(objects.Push(p,p,gap,0.f),V(.108f,0,0)), "Thin plate crossed a stationary strand in one step");
    objects.Interval(0.f,.25f);
    Check(matches(objects.Push(p,p,gap,0.f),V(0)), "Swept contact arrived before the plate");
    objects.Interval(.375f,.625f);
    Check(matches(objects.Push(p,p,gap,0.f),V(.033f,0,0)), "Substep used the wrong plate transform");
    plate(-.1f,0,true);
    Check(matches(objects.Push(p,p,gap,0.f),V(0)), "Reset replayed a stale plate sweep");

    objects.Begin(identity,true);
    objects.Add(9,0,identity,V(-1.f),V(1.f),box.boundsMin,box.boundsMax,[&](auto triangle) {
        for (size_t i=0;i<box.vertices.size();i+=3)
        { triangle(box.vertices[i].position,box.vertices[i+1].position,box.vertices[i+2].position); }
    });
    objects.Interval(0.f,1.f);
    const V inside=p+V(.44f,0,0);
    Check(matches(objects.Push(inside,inside,gap,0.f),V(.068f,0,0)),
          "Stationary strand inside a closed box did not exit through its nearest face");
    Check(matches(objects.Push(inside,p+V(.55f,0,0),gap,0.f),V(0)), "Closed box blocked an outward exit");
    objects.Begin(identity,false);
    Check(objects.Empty() && matches(objects.Push(inside,inside,gap,1.f),V(0)), "Removed prop retained contact");
    // The same static asset contains distant scenery and a close panel.
    // Moving the actor must refresh the local bounds without rebuilding it.
    auto asset=std::make_shared<int>(1);
    int builds=0;
    for (float x : {0.f,5.f})
    {
        objects.Begin(identity,false);
        objects.Add(10,0,identity,V(x-1,-1,-1),V(x+1,1,1),V(0,-1,-1),V(40,1,1),[&](auto triangle) {
            ++builds;
            for (float at=0;at<40;at+=1.f)
            { triangle(V(at,-1,-1),V(at,1,-1),V(at,0,1)); }
        },asset,{0});
        objects.Interval(0.f,1.f);
        const V probe=p+V(x+.002f,0,0);
        Check(matches(objects.Push(probe,probe,gap,0.f),V(.006f,0,0)), "Lost contact after changing the cached area");
        Check(matches(objects.Push(p+V(x+2.2f,0,0),p+V(x+1.8f,0,0),gap,0.f),V(.208f,0,0)),
              "Clipped a long sweep outside the cached area");
    }
    Check(builds==1,"Unchanged static scene was rebuilt");
    report << "Hair obstacles: two-sided clearance, moving friction, sweep, substeps, reset, volume exit and static cache OK\n";
}

// A moving closed prop and an independent analytic distance probe. Measure
// the actual draw corners and bone positions, never solver contact flags.
void TestHairObjects(Fixture& f, const fs::path& file)
{
    using V = glm::vec3;
    EntityRegistry level;
    std::string error;
    Check(LoadMap(f.content / "Scenes/HairStudy.map", level, &error, f.content), error);
    const SkeletalMeshComponent* body = nullptr;
    for (auto id : level.GetEntities())
    {
        const auto* m = level.TryGet<SkeletalMeshComponent>(id);
        if (m && m->asset == f.key) { body = m; break; }
    }
    Check(body && body->secondaryMotion.enabled && body->secondaryMotion.hair.enabled &&
          body->secondaryMotion.hair.mode == MotionMode::Replace &&
          body->secondaryMotion.hairPhysics.solver == HairSolver::Hybrid &&
          body->secondaryMotion.hairPhysics.surfaceCollision, "Missing live HairStudy configuration");
    auto& world = f.world;
    auto& registry = world.GetEntityRegistry();
    const auto actor = f.Add("", true); // allow settling without any clip drive
    f.Rig(actor).secondaryMotion = body->secondaryMotion;
    TransformComponent space;
    space.position = {1.2f, .15f, -.75f};
    space.rotationDegrees.y = -37.f;
    *registry.TryGet<TransformComponent>(actor) = space;

    SceneAsset box{};
    box.boundsMin = V(-.5f);
    box.boundsMax = V(.5f);
    for (int axis = 0; axis < 3; ++axis)
    {
        for (float sign : {-1.f, 1.f})
        {
            V n(0), u(0), v(0);
            n[axis] = sign;
            u[(axis+1)%3] = sign;
            v[(axis+2)%3] = 1.f;
            for (V p : {n-u-v, n+u-v, n+u+v, n-u-v, n+u+v, n-u+v})
            { box.vertices.push_back({.5f*p, n, {}}); }
        }
    }
    box.sections = {{0, 36, 0, "Box"}};
    box.slots = {{"Box", {}}};
    TestHairObstacleQueries(box);
    const std::string key = "HairObjectTest.gltf";
    Check(world.GetAssetManager().RegisterMeshAsset(key, box, &error), error);
    const auto prop = registry.CreateEntity("Moving box");
    auto& obstacle = registry.Add<StaticMeshComponent>(prop);
    obstacle.SetModel(key);
    *registry.TryGet<TransformComponent>(prop) = space;
    auto& visible = registry.TryGet<VisibilityComponent>(prop)->visible;
    visible = false;
    // Give the mesh a distant first instance. Only the second intersects.
    obstacle.instances.resize(2);
    obstacle.instances[0].transform.position = V(5.f);
    auto& moving = obstacle.instances[1].transform;
    const V half(.100f, .180f, .175f);
    moving.scale = 2.f*half;

    const auto& mesh = f.Mesh();
    const auto section = [&](const char* name) -> const MeshSection& {
        const auto slot = mesh.info.FindSlot(name);
        const auto& slots = mesh.info.sectionSlots;
        Check(bool(slot), std::string("Missing ") + name);
        return mesh.sections.at(std::find(slots.begin(),slots.end(),*slot)-slots.begin());
    };
    const auto& hair = section("Hair");
    const auto& outline = section("HairOutline");
    const auto bindKey = [&](unsigned v) {
        const auto p = mesh.skin->bindVertices[v].position;
        return std::array<float,3>{p.x,p.y,p.z};
    };
    std::map<std::array<float,3>,unsigned> welded;
    for (unsigned j=0; j<hair.vertexCount; ++j)
    { welded.emplace(bindKey(hair.firstVertex+j),hair.firstVertex+j); }
    std::vector<unsigned> match;
    for (unsigned j=0; j<outline.vertexCount; ++j)
    { match.push_back(welded.at(bindKey(outline.firstVertex+j))); }

    std::ofstream out(file);
    Check(bool(out), "Cannot write object contact trace");
    out << "frame,phase,visible,inner_face_x_mm,reference_depth_mm,hair_depth_mm,outline_depth_mm,"
           "centroid_depth_mm,corners_deeper_than_1mm,outline_error_mm,bone_push_mm,peak_displacement_mm,side_x\n";
    unsigned frame=0;
    // Reacquire the opposite outer lock from its own settled pose. The
    // strands are asymmetric, so reflecting just one rest position can miss.
    for (float side : {1.f,-1.f})
    {
        visible=false;
        Tick(world, 150);
        frame+=150;
        const auto initial = world.GetSkeletonPose(actor);
        Check(initial.vertices && initial.modelTransforms && Debug(world,actor).simulatedChains,
              "HairStudy did not settle with live guides");
        // Aim at an outer, freely moving back lock. Match the box to this
        // measured pose rather than assuming bind coordinates after gravity.
        size_t target = 0;
        V anchor(0.f);
        for (size_t i=0; i<mesh.info.boneNames.size(); ++i)
        {
            const auto& name = mesh.info.boneNames[i];
            const V p(initial.modelTransforms->at(i)[3]);
            if (name.find("dyn_hair")==0 && name.find("_b")!=std::string::npos &&
                p.y>.4f && p.y<.95f && side*p.x>side*anchor.x) { target=i; anchor=p; }
        }
        Check(side*anchor.x>.08f, "No exposed long lock to test");
        std::vector<V> reference;
        for (unsigned j=0; j<hair.vertexCount; ++j)
        { reference.push_back(initial.vertices->at(hair.firstVertex+j).position); }
        const auto depth = [&](V p) {
            const V d = half-glm::abs(p-moving.position);
            return (std::max)(0.f, (std::min)({d.x,d.y,d.z}))*1000.f;
        };
        float heldDepth=0, heldPush=0, hiddenPush=0, returnedPush=0, layerError=0, activeDepth=0;
        float hiddenDepth=0, recoveredDepth=0, referenceDepth=0, peakMove=0;
        const auto sample = [&](const std::string& phase,float compression) {
            moving.position = anchor + V(side*(half.x + glm::mix(.15f,-.035f,compression)),0,0);
            Tick(world,1);
            const auto pose = world.GetSkeletonPose(actor);
            Check(pose.vertices && pose.modelTransforms, "Lost pose during object contact");
            const auto& vertices = *pose.vertices;
            const float push = 1000.f*side*(anchor.x-pose.modelTransforms->at(target)[3].x);
            float free=0, surface=0, copy=0, center=0, gap=0, moved=0;
            unsigned deep=0;
            for (unsigned j=0; j<hair.vertexCount; ++j)
            {
                const unsigned k=hair.firstVertex+j;
                const auto p=vertices[k].position;
                if (!std::isfinite(glm::dot(p,p))) { throw std::runtime_error("Non-finite object contact"); }
                const float inside=depth(p);
                deep+=inside>1.f;
                surface=(std::max)(surface,inside);
                free=(std::max)(free,depth(reference[j]));
                moved=(std::max)(moved,1000.f*glm::distance(p,reference[j]));
                if (j%3==2)
                { center=(std::max)(center,depth((p+vertices[k-1].position+vertices[k-2].position)/3.f)); }
            }
            for (unsigned j=0; j<outline.vertexCount; ++j)
            {
                const auto p=vertices[outline.firstVertex+j].position;
                if (!std::isfinite(glm::dot(p,p))) { throw std::runtime_error("Non-finite outline contact"); }
                copy=(std::max)(copy,depth(p));
                gap=(std::max)(gap,1000.f*glm::distance(p,vertices[match[j]].position));
            }
            out << ++frame << ',' << phase << ',' << visible << ',' << 1000.f*(moving.position.x-side*half.x)
                << ',' << free << ',' << surface << ',' << copy << ',' << center << ',' << deep << ','
                << gap << ',' << push << ',' << moved << ',' << side << '\n';
            layerError=(std::max)(layerError,gap);
            if (visible) { activeDepth=(std::max)({activeDepth,surface,copy,center}); }
            if (phase=="hidden") { hiddenPush=(std::max)(hiddenPush,std::abs(push)); hiddenDepth=surface; }
            if (phase=="outside") { hiddenPush=(std::max)(hiddenPush,std::abs(push)); }
            if (phase=="hold")
            {
                heldDepth=(std::max)({heldDepth,surface,copy,center});
                referenceDepth=free;
                heldPush+=push;
                peakMove=(std::max)(peakMove,moved);
            }
            if (phase=="recovered" || phase=="hidden_again") { returnedPush=(std::max)(returnedPush,std::abs(push)); }
            if (phase=="hidden_again") { recoveredDepth=surface; }
        };
        for (int i=0;i<6;++i) { sample("hidden",1.f); }
        visible=true;
        for (int i=0;i<6;++i) { sample("outside",0.f); }
        for (int i=1;i<=42;++i) { sample("approach",float(i)/42.f); }
        for (int i=0;i<24;++i) { sample("hold",1.f); }
        heldPush/=24.f;
        for (int i=1;i<=42;++i) { sample("withdraw",1.f-float(i)/42.f); }
        Tick(world,120);
        frame+=120;
        for (int i=0;i<6;++i) { sample("recovered",0.f); }
        visible=false;
        for (int i=0;i<6;++i) { sample("hidden_again",1.f); }
        out.flush();
        Check(bool(out), "Object contact trace incomplete");
        report << "Moving box X " << side << " vs " << mesh.info.boneNames[target] << " (mm), frozen/held depth "
               << referenceDepth << '/' << heldDepth << ", peak during sweep " << activeDepth << ", mean bone push " << heldPush
               << ", outline error " << layerError << ", residual " << returnedPush << '\n';
        Check(referenceDepth>12.f && hiddenDepth>12.f && hiddenPush<3.f, "Hidden box displaced hair or missed the lock");
        Check(heldPush>4.f && peakMove>10.f, "Moving box did not drive live hair guides and surface");
        Check(activeDepth<5.f, "Hair tunneled through the moving box");
        Check(heldDepth<3.f && heldDepth<.2f*referenceDepth, "Hair or outline passed through the box");
        Check(layerError<.01f, "Hair outline detached at prop contact");
        Check(returnedPush<5.f && recoveredDepth>12.f, "Hair retained contact after the prop left");
    }
}
