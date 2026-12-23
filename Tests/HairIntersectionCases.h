// Include after HairContactCases.h. Keep the bind pose as an independent
// reference. In particular, a hair cap can already extend inside the head.
void TestHairIntersections(Fixture& f, const fs::path& file)
{
    using namespace RunContact;
    // Exercise the contact *after* the root blend and stretch pass.
    // A mirrored patch may advance through a pinned point, or retreat
    // behind an inset point. Neither case should add tangential drag.
    for (float side : {-1.f,1.f})
    {
        const V n(side,0,0);
        const auto separate=[&](V p,float bindHeight,float weight) {
            return HairRootSeparation(p,n*2.f,bindHeight,weight,.003f);
        };
        const V outside=-.0002f*n+V(0,.0001f,0);
        const V pin=outside+separate(outside,.00005f,1.f);
        Check(glm::dot(pin,n)>0.f && pin.y==outside.y,"A full root pin overrode a moving facial contact");
        const V inside=.0004f*n;
        const V inset=inside+separate(inside,-.001f,.45f);
        Check(glm::dot(inset,n)<0.f && glm::dot(inset,n)>=-.001f,"A shallow hair root exited the scalp");
        Check(glm::length(separate(inset,-.001f,.45f))<1.e-7f,"A seated contact accumulated drift");
        const V free=outside+separate(outside,.02f,0.f);
        Check(std::abs(glm::dot(free,n)-.003f)<1.e-7f,"Strain pulled a free lock into the face");
        Check(glm::length(separate(V(0,.009f,0),.002f,0.f))==0.f,"A lock stuck to an open facial edge");
        Check(HairBindHeight(-.0002f,.0036f*.0036f)==0.f &&
              HairBindHeight(-.0004f,.0005f*.0005f)<0.f,"A grazing edge was treated as an embedded root");
        const V edge=V(0,.002f,0);
        const V lift=separate(edge,.002f,0.f);
        Check(glm::dot(lift,n)>0.f && lift.y==0.f && std::abs(glm::length(edge+lift)-.003f)<1.e-7f,
              "A grazing lock lost contact inside the edge radius");
    }
    EntityRegistry map;
    std::string error;
    Check(LoadMap(f.content / "Scenes/HairStudy.map", map, &error, f.content), error);
    const SkeletalMeshComponent* body = nullptr;
    for (const auto id : map.GetEntities())
    {
        const auto* part = map.TryGet<SkeletalMeshComponent>(id);
        if (part && part->asset == f.key) { body = part; break; }
    }
    Check(body && body->secondaryMotion.enabled && body->secondaryMotion.hair.enabled &&
          body->secondaryMotion.hair.mode == MotionMode::Replace &&
          body->secondaryMotion.hairPhysics.solver == HairSolver::Hybrid &&
          body->secondaryMotion.hairPhysics.surfaceCollision, "Missing HairStudy live collision setup");

    const auto& mesh = f.Mesh();
    const auto& skin = *mesh.skin;
    const auto head = f.Index("head");
    enum Target : unsigned { Face, Scalp, Arms, Torso, OtherSkin, Dress, Train, Gold, Targets };
    const char* names[] = {"Face", "SkinHeadNeck", "SkinArms", "SkinTorso", "SkinOther",
                           "Dress", "DressTrain", "GoldLeaves"};
    std::vector<Target> region(skin.skeleton.bones.size(), OtherSkin);
    for (const auto j : skin.evaluationOrder)
    {
        const auto& b = skin.skeleton.bones[j];
        if (b.parent >= 0) { region[j] = region[b.parent]; }
        if (j == head || b.name.find("neck") == 0) { region[j] = Scalp; }
        else if (b.name.find("upperarm") == 0) { region[j] = Arms; }
        else if (b.name.find("spine") == 0) { region[j] = Torso; }
    }
    // Separate the closed-body depth test from open garment panels. Use the
    // same anatomical regions as HairContacts for the two-sided exit test.
    Surface anatomy{skin.referenceVertices, {}, {}}, targets{skin.referenceVertices, {}, {}};
    struct Sample
    {
        Index vertex, local;
        const char* layer;
        float headWeight, hairWeight;
    };
    std::vector<Sample> samples;
    unsigned found = 0;
    for (size_t k = 0; k < mesh.sections.size(); ++k)
    {
        const auto& draw = mesh.sections[k];
        const auto& slot = mesh.info.slots.at(mesh.info.sectionSlots.at(k)).name;
        const bool hair = slot == "Hair" || slot == "Bangs";
        if (!hair && slot != "Face" && slot != "Skin" && slot != "Dress" &&
            slot != "DressTrain" && slot != "GoldLeaves") { continue; }
        for (Index v = draw.firstVertex; v + 2 < draw.firstVertex + draw.vertexCount; v += 3)
        {
            float mass[Targets]{}, headWeight = 0.f, hairWeight = 0.f;
            for (Index i = v; i < v + 3; ++i)
            {
                const auto& w = skin.influences[i];
                for (int l = 0; l < 4; ++l)
                {
                    if (!(w.weights[l] > 0.f)) { continue; }
                    const auto j = w.joints[l];
                    mass[region[j]] += w.weights[l];
                    if (j == head) { headWeight += w.weights[l]; }
                    if (skin.skeleton.bones[j].name.find("dyn_hair") == 0) { hairWeight += w.weights[l]; }
                }
            }
            if (hair)
            {
                samples.push_back({v, (v - draw.firstVertex) / 3, slot == "Hair" ? "Hair" : "Bangs",
                                   headWeight / 3.f, hairWeight / 3.f});
                found |= slot == "Hair" ? 1u : 2u;
                continue;
            }
            const auto target = slot == "Face" ? Face : slot == "Dress" ? Dress : slot == "DressTrain" ? Train :
                                slot == "GoldLeaves" ? Gold :
                                Target(std::max_element(mass + Scalp, mass + Dress) - mass);
            const V center = targets.Get(v).Center();
            targets.faces.push_back({v, 1u << target, center});
            if (target < Dress)
            {
                const unsigned area = target <= Scalp ? HairContact::Head : target == Arms ? HairContact::Arm :
                                      target == Torso ? HairContact::Torso : HairContact::Other;
                anatomy.faces.push_back({v, 1u | (1u << area), center});
            }
            found |= 1u << (target + 2);
        }
    }
    constexpr unsigned required = 3u | (1u << (Face + 2)) | (1u << (Scalp + 2)) |
        (1u << (Torso + 2)) | (1u << (Arms + 2)) | (1u << (Dress + 2)) | (1u << (Train + 2)) | (1u << (Gold + 2));
    Check((found & required) == required, "Missing HairStudy draw surfaces");
    anatomy.Build(0, anatomy.faces.size());
    targets.Build(0, targets.faces.size());
    struct Contact { unsigned cuts, region; float depth; };
    const auto scan = [&](const Surface& draw, const Surface& skinDraw, std::vector<Contact>& hits) {
        // The render pose is immutable until all workers have returned.
        const size_t workers = std::clamp(std::thread::hardware_concurrency(), 1u, 8u);
        const auto task = [&](size_t lane) {
            for (size_t start = lane * 64; start < samples.size(); start += workers * 64)
            {
                for (auto i = start; i < (std::min)(start + 64, samples.size()); ++i)
                {
                    const auto v = samples[i].vertex;
                    const auto t = draw.Get(v);
                    Box b;
                    b.Add(t.a); b.Add(t.b); b.Add(t.c);
                    Hit hit;
                    hit.nearest2 = 0.f;
                    draw.Query(0, t, b, t.Center(), hit);
                    const auto inside = HairContact::Probe(skinDraw, v);
                    hits[i] = {hit.crossed, inside.region, inside.depth};
                }
            }
        };
        std::vector<std::thread> jobs;
        for (size_t lane = 1; lane < workers; ++lane) { jobs.emplace_back(task, lane); }
        task(0);
        for (auto& job : jobs) { job.join(); }
    };
    std::vector<Contact> bind(samples.size()), live(samples.size());
    scan(targets, anatomy, bind);
    std::ofstream out(file);
    Check(bool(out), "Cannot open hair intersections CSV");
    out << "clip,cycle,frame,time_s,part,local_face,target,crossing,bind_crossing,bind_head_inset,"
           "depth_mm,bind_depth_mm,bind_x_mm,bind_y_mm,bind_z_mm,head_weight,hair_weight\n";
    auto& world = f.world;
    for (const std::string name : {"Run", "JumpStudy"})
    {
        const auto clip = f.LoadClip("Characters/Cinderella/Animations/" + name);
        const auto actor = f.Add(clip, true);
        f.Rig(actor).secondaryMotion = body->secondaryMotion;
        const auto status = world.GetHairStatus(actor);
        const auto* animation = world.GetBoundAnimation(actor);
        Check(animation && status.ready && status.chains && (name != "Run" || status.replacedTracks),
              "HairStudy guides not active for " + name);
        const auto period = int(std::lround(animation->Duration() * 60.f));
        const int frames = name == "Run" ? 2 * period : period - 1;
        Check(frames > 1, "Empty HairStudy clip");
        unsigned totals[Targets]{}, newCuts[Targets]{};
        unsigned exposedCuts=0, exposedDeep=0;
        auto local=skin.referenceVertices;
        for (int i = 0; i < frames; ++i)
        {
            Tick(world, 1);
            const auto pose = world.GetSkeletonPose(actor);
            Check(pose.vertices && pose.vertices->size() == skin.referenceVertices.size(), "Missing HairStudy pose");
            Surface draw{*pose.vertices, targets.faces, targets.nodes};
            // World axes rotate through open scalp seams as the head turns.
            // Keep the paired depth rays aligned with the bind head, while
            // testing the actual triangle crossings in the original draw.
            Check(pose.modelTransforms!=nullptr,"Missing head pose");
            const auto toBind=skin.referenceGlobals[head]*glm::inverse(pose.modelTransforms->at(head));
            for (size_t v=0;v<local.size();++v)
            {
                const auto& src=pose.vertices->at(v);
                local[v].position=V(toBind*glm::vec4(src.position,1.f));
                local[v].normal=glm::mat3(toBind)*src.normal;
            }
            Surface skinDraw{local, anatomy.faces, anatomy.nodes};
            HairContact::Refit(draw);
            HairContact::Refit(skinDraw);
            scan(draw, skinDraw, live);
            const auto seconds = world.GetAnimationTime(actor);
            for (size_t j = 0; j < samples.size(); ++j)
            {
                const auto& a = bind[j];
                const auto& b = live[j];
                if (!b.cuts && b.depth <= 3.f) { continue; }
                const auto& s = samples[j];
                const V center = targets.Get(s.vertex).Center() * 1000.f;
                // Mark original scalp intersections explicitly. Never waive
                // a new garment or limb crossing on account of this flag.
                const bool inset = (a.cuts & 3u) || ((a.region & (1u << HairContact::Head)) && a.depth > 0.f);
                const auto row = [&](const char* label, bool crosses, bool original) {
                    out << name << ',' << i / period + 1 << ',' << i % period + 1 << ',' << seconds << ','
                        << s.layer << ',' << s.local << ',' << label << ',' << crosses << ',' << original << ','
                        << inset << ',' << b.depth << ',' << a.depth << ',' << center.x << ',' << center.y << ','
                        << center.z << ',' << s.headWeight << ',' << s.hairWeight << '\n';
                };
                for (unsigned r = 0; r < Targets; ++r)
                {
                    if (!(b.cuts & (1u << r))) { continue; }
                    const bool original = (a.cuts & (1u << r)) != 0;
                    row(names[r], true, original);
                    ++totals[r];
                    if (r>Scalp || !inset) { ++exposedCuts; }
                    if (!original) { ++newCuts[r]; }
                }
                // Depth refers to the nearest anatomical region, which may
                // differ from a crossed panel or be entirely submerged.
                if (b.depth > 3.f)
                {
                    if (!inset || !(b.region & (1u << HairContact::Head))) { ++exposedDeep; }
                    for (int r = 1; r < HairContact::Regions; ++r)
                    { if (b.region & (1u << r)) { row(HairContact::regionName[r], false, false); } }
                }
            }
        }
        world.SetAnimationPlaying(actor, false);
        out.flush();
        Check(bool(out), "Cannot write hair intersections CSV");
        report << name << " drawn hair crossings / absent in bind pose across " << frames << " frames";
        for (unsigned r = 0; r < Targets; ++r) { report << " " << names[r] << " " << totals[r] << "/" << newCuts[r]; }
        report << " outside original head insets: crossings " << exposedCuts << ", >3 mm " << exposedDeep << '\n';
        Check(!exposedCuts && !exposedDeep,name+" exposed hair crossed the body or clothing");
    }
}
