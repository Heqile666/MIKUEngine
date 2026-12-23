// Included by SecondaryMotionTests.cpp in the fixture namespace.
void TestHairPaint(Fixture& f, const fs::path& file)
{
    EntityRegistry map;
    std::string error;
    Check(LoadMap(f.content / "Scenes/JumpStudy.map", map, &error, f.content), error);
    const SkeletalMeshComponent* body = nullptr;
    for (auto actor : map.GetEntities())
    {
        const auto* rig = map.TryGet<SkeletalMeshComponent>(actor);
        if (rig && rig->asset == f.key) { body = rig; break; }
    }
    Check(body && body->secondaryMotion.hair.enabled, "JumpStudy needs a hair preset");
    const auto& mesh = f.Mesh();
    const auto slot = mesh.info.FindSlot("Hair"), edgeSlot = mesh.info.FindSlot("HairOutline");
    Check(slot && edgeSlot, "Missing JumpStudy hair pair");
    const auto sectionFor = [&](size_t id) {
        const auto& slots = mesh.info.sectionSlots;
        return static_cast<std::uint32_t>(std::find(slots.begin(), slots.end(), id) - slots.begin());
    };
    const auto surface = sectionFor(*slot), outline = sectionFor(*edgeSlot);
    const auto& part = mesh.sections.at(surface);
    const auto& edge = mesh.sections.at(outline);
    const auto clip = f.LoadClip("Characters/Cinderella/Animations/JumpStudy");
    auto& world = f.world;
    const auto clean = f.Add(clip, false), old = f.Add(clip, false), dynamic = f.Add(clip, false), actor = f.Add(clip, false);
    auto settings = body->secondaryMotion;
    settings.debug = true;
    settings.chest.enabled = settings.thigh.enabled = settings.skirt.enabled = settings.train.enabled = false;
    settings.chainDynamics = settings.fittedTissue = false;
    settings.physicsPaint.clear();
    settings.garment = GarmentMode::Proxy;
    settings.solver = MotionSolver::Legacy;
    f.Rig(old).secondaryMotion = settings;
    settings.solver = MotionSolver::XPBD;
    f.Rig(dynamic).secondaryMotion = settings;
    std::vector<float> layout;
    Check(BuildHairPaintLayout(mesh, surface, settings, layout) && layout.size() == part.vertexCount &&
          FindHairOutline(mesh, surface) == outline, "Invalid hair paint domain or matched outline");
    auto& paint = settings.physicsPaint[surface];
    paint.kind = PhysicsKind::Hair;
    paint.topology = PhysicsTopology(mesh, surface);
    paint.mask.assign(part.vertexCount, 1.f);
    paint.pin.assign(part.vertexCount, 0.f);
    paint.stiffness.assign(part.vertexCount, .22f);
    paint.inertia.assign(part.vertexCount, 1.45f);
    paint.thickness.assign(part.vertexCount, .006f);
    const auto x = [&](std::uint32_t v) { return mesh.skin->bindVertices[v].position.x; };
    for (std::uint32_t i = 0; i < part.vertexCount; ++i)
    {
        if (layout[i] < 0.f)
        {
            paint.mask[i] = paint.pin[i] = paint.stiffness[i] = paint.inertia[i] = paint.thickness[i] = -1.f;
            continue;
        }
        const float side = x(part.firstVertex + i);
        if (side < -.02f) { paint.mask[i] = 0.f; }
        else if (side < .02f) { paint.pin[i] = 1.f; }
    }
    SecondaryMotionBinding binding;
    SecondaryMotionDebug info;
    const auto bind = [&] { binding.Load(mesh, settings, clip, world.GetBoundAnimation(dynamic), info, surface); };
    ++paint.topology;
    bind();
    Check(binding.hairMask.empty(), "Stale hair topology accepted");
    --paint.topology;
    bind();
    Check(!binding.hairMask.empty() && !binding.rig.chains.empty(), "Missing active hair mask");
    std::size_t spans = 0;
    for (const auto& chain : binding.rig.chains)
    {
        for (const auto& segment : chain.segments)
        {
            if (segment.radius < 0.f) { continue; }
            Check(std::abs(segment.radius - .006f) < 1.e-6f && std::abs(segment.inertia - 1.45f) < 1.e-5f &&
                  std::abs(segment.bending - .22f) < 1.e-5f, "Hair parameter transfer failed");
            ++spans;
        }
    }
    Check(spans > 0, "No painted hair guides");
    f.Rig(actor).sectionPhysics[surface] = {settings, outline};
    std::ofstream out(file);
    Check(bool(out), "Cannot write hair comparison");
    out << "frame,legacy_mm,dftl_mm,painted_mm,masked_mm,pinned_mm,outline_pinned_mm,guide_length_error_mm,contacts\n";
    float maxLengthError = 0.f, maxFree = 0.f, maxOldDelta = 0.f, maxPaintDelta = 0.f, maxLocked = 0.f;
    std::size_t spanContacts = 0;
    for (int frame = 1; frame <= 127; ++frame)
    {
        Tick(world, 1);
        const auto& pose = ReadPose(world, dynamic);
        const auto& base = ReadPose(world, clean);
        const auto& original = *world.GetSkeletonPose(clean).vertices;
        const auto& legacy = *world.GetSkeletonPose(old).vertices;
        const auto& guided = *world.GetSkeletonPose(dynamic).vertices;
        const auto& deformed = *world.GetSkeletonPose(actor).vertices;
        const auto* debug = world.GetSecondaryMotionDebug(actor, surface);
        Check(debug && debug->simulatedChains, "Hair did not survive the local solution");
        std::size_t hits = 0;
        for (const auto& line : debug->segments) { if (line.radius == 0.f && line.hit) { ++hits; } }
        spanContacts += hits;
        float lengthError = 0.f;
        for (const auto& chain : binding.rig.chains)
        {
            for (size_t i = 1; i < chain.joints.size(); ++i)
            {
                const auto span = [&](const Pose& p) {
                    return glm::distance(glm::vec3(p[chain.joints[i-1]][3]), glm::vec3(p[chain.joints[i]][3]));
                };
                lengthError = (std::max)(lengthError, 1000.f * std::abs(span(pose) - span(base)));
            }
        }
        const auto mm = [](const auto& a, const auto& b) {
            const float value = 1000.f * glm::distance(a.position, b.position);
            if (!std::isfinite(value)) { throw std::runtime_error("Non-finite hair corner"); }
            return value;
        };
        float mask = 0.f, pin = 0.f, line = 0.f, free = 0.f, oldPeak = 0.f, newPeak = 0.f;
        for (std::uint32_t i = 0; i < part.vertexCount; ++i)
        {
            if (layout[i] < 0.f) { continue; }
            const auto v = part.firstVertex + i;
            const float d = mm(original[v], deformed[v]);
            if (paint.mask[i] == 0.f) { mask = (std::max)(mask, d); }
            else if (paint.pin[i] == 1.f) { pin = (std::max)(pin, d); }
            else
            {
                free = (std::max)(free, d);
                maxPaintDelta = (std::max)(maxPaintDelta, mm(guided[v], deformed[v]));
            }
            oldPeak = (std::max)(oldPeak, mm(original[v], legacy[v]));
            newPeak = (std::max)(newPeak, mm(original[v], guided[v]));
            maxOldDelta = (std::max)(maxOldDelta, mm(legacy[v], guided[v]));
        }
        for (auto i = edge.firstVertex; i < edge.firstVertex + edge.vertexCount; ++i)
        { if (x(i) < .02f) { line = (std::max)(line, mm(original[i], deformed[i])); } }
        maxLocked = (std::max)({maxLocked, mask, pin, line});
        maxFree = (std::max)(maxFree, free);
        maxLengthError = (std::max)(maxLengthError, lengthError);
        out << frame << ',' << oldPeak << ',' << newPeak << ',' << free << ',' << mask << ',' << pin
            << ',' << line << ',' << lengthError << ',' << hits << '\n';
    }
    report << "JumpStudy hair: " << spans << " painted spans, " << spanContacts << " segment contacts, mm pinned/free "
           << maxLocked << "/" << maxFree << ", length error " << maxLengthError << ", DFTL vs legacy "
           << maxOldDelta << ", paint vs DFTL " << maxPaintDelta << "\n";
    Check(maxLocked < .001f && maxLengthError < .01f, "Painted hair lost an anchor or changed length");
    Check(maxFree > .5f && maxFree < 400.f && maxOldDelta > .01f && maxPaintDelta > .01f, "Hair controls ineffective");
}
