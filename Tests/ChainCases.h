// Exercise character ornaments and separately skinned follower geometry on
// the stock JumpStudy clip, then repeat with animated weapon bones.
void TestChainDynamics(Fixture& f, const fs::path& file)
{
    auto& world = f.world;
    auto& registry = world.GetEntityRegistry();
    const std::string swordFile = "Characters/Cinderella/CinderellaSwords-Skeletal.gltf";
    f.LoadMesh(swordFile);
    const auto& swords = world.GetAssetManager().GetMeshes().at(swordFile);
    const auto jump = f.LoadClip("Characters/Cinderella/Animations/JumpStudy");
    const auto showcase = f.LoadClip("Characters/Cinderella/Animations/Showcase");
    const auto body = f.Add(jump, true), control = f.Add(jump, true);
    const auto follower = [&](bool on) {
        const auto id = f.Add("", false);
        auto& rig = f.Rig(id);
        rig.SetModel(swordFile);
        rig.followParentPose = true;
        rig.secondaryMotion.enabled = true;
        rig.secondaryMotion.chainDynamics = on;
        Check(registry.SetParent(id, body) && world.GetPoseSource(id) == body, "Missing weapon-chain leader");
        return id;
    };
    const auto weapon = follower(true), plain = follower(false);
    auto& settings = f.Rig(body).secondaryMotion;
    EntityRegistry level;
    std::string error;
    Check(LoadMap(f.content / "Scenes/JumpStudy.map", level, &error, f.content), error);
    for (auto id : level.GetEntities())
    {
        const auto* rig = level.TryGet<SkeletalMeshComponent>(id);
        if (rig && rig->asset == f.key) { settings = rig->secondaryMotion; }
    }
    settings.chainDynamics = true;
    f.Rig(control).secondaryMotion = settings;
    f.Rig(control).secondaryMotion.chainDynamics = false;

    struct Sample
    {
        const MeshAsset& mesh;
        std::uint32_t surface, line;
        SceneEntity live, reference;
        std::vector<float> pins;
        std::vector<ChainDynamics::Path> paths;
        float peak = 0.f, stretch = 0.f, anchor = 0.f, outline = 0.f;
    };
    Sample waist{f.Mesh(), 2, 13, body, control}, sword{swords, 1, 3, weapon, plain};
    for (auto* s : {&waist, &sword})
    {
        Check(ChainDynamics::Layout(s->mesh, s->surface, s->pins, &s->paths), "Unable to find the interlocked links");
        const auto locked = std::count(s->pins.begin(), s->pins.end(), 1.f);
        const auto free = std::count(s->pins.begin(), s->pins.end(), 0.f);
        Check(locked && free > locked && (s != &sword || size_t(free + locked) == s->pins.size()),
              "Missing anchor or missing independent weapon strand");
        report << "Chain " << s->surface << " paths " << s->paths.size() << " corners: " << free << " mobile, "
               << locked << " attached\n";
    }
    std::ofstream log(file);
    Check(bool(log), "Cannot open chain trace");
    log << "clip,frame,group,max_displacement_mm,max_fixed_mm,max_edge_error_mm,outline_peak_mm,"
           "max_joint_extension_mm,source_extension_mm\n";
    const auto read = [&](Sample& s, const char* clip, int frame) {
        const auto& section = s.mesh.sections.at(s.surface);
        const auto& line = s.mesh.sections.at(s.line);
        const auto& live = *world.GetSkeletonPose(s.live).vertices;
        const auto& original = *world.GetSkeletonPose(s.reference).vertices;
        const auto& bind = s.mesh.skin->bindVertices;
        float motion = 0.f, anchor = 0.f, stretch = 0.f, outline = 0.f;
        for (std::uint32_t i = 0; i < section.vertexCount; ++i)
        {
            const auto v = section.firstVertex + i;
            Check(std::isfinite(glm::length(live[v].position)) && std::isfinite(glm::length(live[v].normal)), "Invalid chain pose");
            if (s.pins[i] < 0.f) { continue; }
            const float mm = 1000.f * glm::distance(live[v].position, original[v].position);
            if (s.pins[i] == 1.f) { anchor = (std::max)(anchor, mm); continue; }
            motion = (std::max)(motion, mm);
            if (mm < .0001f) { continue; }
            const auto u = i % 3 == 2 ? v - 2 : v + 1;
            stretch = (std::max)(stretch, 1000.f * std::abs(glm::distance(live[u].position, live[v].position) -
                                                             glm::distance(bind[u].position, bind[v].position)));
        }
        for (auto i = line.firstVertex; i < line.firstVertex + line.vertexCount; ++i)
        {
            outline = (std::max)(outline, 1000.f * glm::distance(live[i].position, original[i].position));
        }
        const auto extension = [&](const auto& vertices) {
            float peak = 0.f;
            for (const auto& chain : s.paths)
            {
                glm::vec3 last{}, rest{};
                float longest = 0.f, length = 0.f, worst = 0.f;
                glm::vec3 start{};
                for (const auto& link : chain)
                {
                    glm::vec3 x(0.f), y(0.f);
                    for (auto v : link) { x += vertices[v].position; y += bind[v].position; }
                    x /= float(link.size());
                    y /= float(link.size());
                    if (&link == &chain.front()) { start = x; }
                    else
                    {
                        const float pitch = glm::distance(y, rest);
                        length += pitch;
                        longest = (std::max)(longest, pitch);
                        worst = (std::max)(worst, glm::distance(x, last) - pitch);
                    }
                    last = x;
                    rest = y;
                }
                peak = (std::max)(peak, worst);
                const float necessary = longest * (std::max)(0.f, glm::distance(last, start) / length - 1.f);
                if (&vertices == &live && frame > 0)
                { Check(worst < necessary + .0002f, "Chain overextended beyond the pinned span"); }
            }
            return peak * 1000.f;
        };
        log << clip << ',' << frame << ',' << (&s == &waist ? "waist" : "weapon") << ','
            << motion << ',' << anchor << ',' << stretch << ',' << outline << ','
            << extension(live) << ',' << extension(original) << '\n';
        s.peak = (std::max)(s.peak, motion);
        s.anchor = (std::max)(s.anchor, anchor);
        s.stretch = (std::max)(s.stretch, stretch);
        s.outline = (std::max)(s.outline, std::abs(motion - outline));
    };
    for (int frame = 0; frame < 120; ++frame)
    {
        Tick(world, 1);
        read(waist, "jump", frame);
        read(sword, "jump", frame);
    }
    for (auto* s : {&waist, &sword})
    {
        report << "JumpStudy chain " << s->surface << " displacement/anchor/rigidity error mm "
               << s->peak << '/' << s->anchor << '/' << s->stretch << " outline delta mm " << s->outline << '\n';
        Check(s->peak > .05f && s->peak < 200.f && s->stretch < .01f && s->anchor < .01f && s->outline < .01f,
              "Invalid JumpStudy chain range, anchor, edge length or outline");
    }
    world.SetAnimationPlaying(body, false);
    const auto before = *world.GetSkeletonPose(weapon).vertices;
    Tick(world, 3);
    const auto& after = *world.GetSkeletonPose(weapon).vertices;
    Check(std::equal(before.begin(), before.end(), after.begin(), SameVertex), "Paused chain drifted");
    const auto& part = swords.sections[sword.surface];
    auto& cfg = f.Rig(weapon).secondaryMotion;
    auto& paint = cfg.physicsPaint[sword.surface];
    paint.kind = PhysicsKind::Chain;
    paint.topology = PhysicsTopology(swords, sword.surface);
    paint.mask.assign(part.vertexCount, 0.f);
    const auto same = [&] {
        const auto& live = *world.GetSkeletonPose(weapon).vertices;
        const auto& original = *world.GetSkeletonPose(plain).vertices;
        return std::equal(live.begin(), live.end(), original.begin(), SameVertex);
    };
    Check(same(), "A zero chain mask left a cached simulation on screen");
    world.SetAnimationPlaying(body, true);
    for (int i = 0; i < 6; ++i) { Tick(world, 1); Check(same(), "A painted link moved"); }
    paint.mask.clear();
    paint.pin.assign(part.vertexCount, 1.f);
    for (int i = 0; i < 3; ++i) { Tick(world, 1); Check(same(), "A pinned link moved"); }
    paint.pin = sword.pins;
    paint.damping.assign(part.vertexCount, .22f);
    paint.thickness.assign(part.vertexCount, .003f);
    paint.angle.assign(part.vertexCount, .45f);
    paint.density.assign(part.vertexCount, 1.5f);
    cfg.chainDynamics = false;
    for (int i = 0; i < 3; ++i) { Tick(world, 1); Check(same(), "A disabled chain retained dynamics"); }
    cfg.chainDynamics = true;
    f.Rig(body).animationClip = showcase;
    sword.peak = sword.stretch = sword.anchor = sword.outline = 0.f;
    for (int i = 0; i < 42; ++i) { Tick(world, 1); read(sword, "showcase", i); }
    report << "Showcase chain displacement/anchor/rigidity error mm "
           << sword.peak << '/' << sword.anchor << '/' << sword.stretch << '\n';
    Check(sword.peak > .05f && sword.peak < 200.f && sword.stretch < .01f && sword.anchor < .01f &&
          sword.outline < .01f, "Animated follower broke its rigid chain");
    world.SetAnimationTime(body, .15f);
    Check(same(), "Chain carried inertia across a seek");
    ++paint.topology;
    for (int i = 0; i < 3; ++i) { Tick(world, 1); Check(same(), "Stale chain paint applied"); }
}
