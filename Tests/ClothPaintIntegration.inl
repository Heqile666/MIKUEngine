// Real render corners -> garment lattice -> GPU and baked render corners.
void TestClothPaint(Fixture& f, const fs::path& file)
{
    auto& world = f.world;
    const auto clip = f.LoadClip("Characters/Cinderella/Animations/Run");
    const auto reference = f.Add(clip, false), live = f.Add(clip, true), baked = f.Add(clip, false);
    const auto& mesh = f.Mesh();
    auto settings = f.Rig(live).secondaryMotion;
    f.Rig(live).secondaryMotion = {};
    settings.garment = GarmentMode::Realtime;
    settings.quality = MotionQuality::Near;
    settings.hair.enabled = settings.chest.enabled = settings.thigh.enabled = settings.skirt.enabled = false;
    settings.train.enabled = true;
    settings.train.mode = MotionMode::Blend;
    const auto* animation = world.GetBoundAnimation(live);
    Check(animation != nullptr, "Cannot bind Run for cloth paint");
    SecondaryMotionBinding binding;
    SecondaryMotionDebug debug;
    const auto bind = [&] { binding.Load(mesh, settings, clip, animation, debug); };
    bind();
    Check(binding.garment && binding.profile.trainBound, "Missing paintable train: " + binding.garmentError);
    const auto found = std::find_if(binding.profile.sections.begin(), binding.profile.sections.end(),
        [](const auto& panel) { return panel.role == ClothRole::Train; });
    Check(found != binding.profile.sections.end(), "Missing paint target");
    const auto surface = found->surface, outline = found->outline;
    const auto& part = mesh.sections.at(surface);
    std::string error;
    ClothPaintLayout layout;
    Check(GarmentBinding::BuildPaintLayout(mesh, settings, surface, layout, error), error);
    const auto count = layout.positions.size();
    Check(layout.topology && count == part.vertexCount && count == layout.pin.size() && layout.thickness > 0.f &&
          layout.maxDistance > 0.f, "Invalid cloth paint layout");
    const auto initialSignature = binding.garment->Signature();
    auto& paint = settings.clothPaint[surface];
    paint.topology = layout.topology;
    paint.mask.assign(count, -1.f);
    paint.pin.assign(count, -1.f);
    paint.maxDistance.assign(count, -1.f);
    paint.thickness.assign(count, -1.f);
    size_t excluded = 0, fixed = 0, painted = 0, half = 0, free = 0, automatic = 0;
    for (size_t i = 0; i < count; ++i)
    {
        if (layout.pin[i] < 0.f) { ++excluded; continue; }
        if (layout.pin[i] > .95f) { ++automatic; }
        const float x = layout.positions[i].x;
        if (x < 0.f) { paint.mask[i] = 0.f; ++fixed; }
        else if (x < .09f) { paint.pin[i] = 1.f; ++painted; }
        else if (x < .17f) { paint.mask[i] = .5f; ++half; }
        else { ++free; }
        paint.maxDistance[i] = .006f;
        paint.thickness[i] = .005f;
    }
    Check(automatic && excluded && fixed && painted && half && free, "Missing painted comparison regions");
    const auto topology = paint.topology;
    ++paint.topology;
    bind();
    Check(!binding.garment && binding.garmentError.find("does not match") != std::string::npos,
          "Paint was applied to a different topology");
    paint.topology = topology;
    bind();
    Check(binding.garment && binding.garment->Signature() != initialSignature, "Paint did not invalidate the bake");
    const auto& lattice = binding.garment->Mesh();
    const auto mapped = std::count_if(lattice.thickness.begin(), lattice.thickness.end(), [](float t) {
        return std::abs(t - .005f) < 1.e-6f;
    });
    Check(lattice.ValidPaint() && size_t(mapped) > lattice.rest.size() / 2 && lattice.maxDistance.size() == lattice.rest.size(),
          "Material channels were not transferred to the lattice");
    size_t pinned = 0, partial = 0, mobile = 0;
    for (size_t i = 0; i < lattice.rest.size(); ++i)
    {
        if (lattice.rest[i].x < -.03f && lattice.rest[i].y < .6f)
        { Check(lattice.mobility[i] == 0.f, "Painted mask leaked on the lattice"); ++pinned; }
        else if (lattice.rest[i].x > .11f && lattice.rest[i].x < .15f && lattice.rest[i].y < .6f &&
                 std::abs(lattice.mobility[i] - .5f) < .001f)
        { ++partial; }
        else if (lattice.rest[i].x > .2f && lattice.rest[i].y < .6f && lattice.mobility[i] > .99f)
        { ++mobile; }
    }
    Check(pinned && partial && mobile, "No mapped test points");
    f.Rig(live).sectionPhysics[surface] = {settings, outline};
    settings.garment = GarmentMode::Baked;
    auto& local = f.Rig(baked).sectionPhysics[surface];
    local = {settings, outline};
    const auto mapFile = file.parent_path() / (file.stem().wstring() + L"-paint.map");
    EntityRegistry reopened;
    Check(SaveMap(mapFile, world.GetEntityRegistry(), &error), error);
    Check(LoadMap(mapFile, reopened, &error, f.content), error);
    const auto saved = reopened.GetEntities();
    Check(saved.size() == 3 && reopened.TryGet<SkeletalMeshComponent>(saved[1]) &&
          reopened.TryGet<SkeletalMeshComponent>(saved[2]) &&
          reopened.TryGet<SkeletalMeshComponent>(saved[1])->sectionPhysics == f.Rig(live).sectionPhysics &&
          reopened.TryGet<SkeletalMeshComponent>(saved[2])->sectionPhysics == f.Rig(baked).sectionPhysics,
          "Full-resolution cloth masks changed during save/reopen");
    f.Rig(live).sectionPhysics = reopened.TryGet<SkeletalMeshComponent>(saved[1])->sectionPhysics;
    local = reopened.TryGet<SkeletalMeshComponent>(saved[2])->sectionPhysics.at(surface);
    const auto key = world.GetGarmentStatus(baked, surface).cache;
    Check(!key.empty() && world.GetGarmentStatus(baked, outline).cache == key, "Outline did not share paint cache");
    local.settings.clothPaint.at(surface).thickness = {};
    Check(world.GetGarmentStatus(baked, surface).cache != key, "Clearing only thickness kept an obsolete cache");
    local.settings = settings;
    auto status = world.GetGarmentStatus(baked, outline);
    if (!status.ready)
    {
        Check(world.BakeGarment(baked, error, surface), error);
        do
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            status = world.GetGarmentStatus(baked, outline);
        } while (status.baking);
    }
    Check(status.ready && status.cache == key, "Painted bake failed: " + status.message);
    std::ofstream out(file);
    Check(bool(out), "Cannot write cloth paint comparison");
    out << "frame,mode,max_mask_mm,max_pin_mm,max_half_mm,max_mobile_mm,max_outline_mm\n";
    std::array<float, 2> peak{}, halfPeak{};
    const std::array<SceneEntity, 2> actors{live, baked};
    for (unsigned frame = 1; frame <= 36; ++frame)
    {
        Tick(world, 1);
        const auto& control = *world.GetSkeletonPose(reference).vertices;
        if (frame < 8) { continue; }
        for (size_t mode = 0; mode < actors.size(); ++mode)
        {
            const auto id = actors[mode];
            Check(world.GetGarmentStatus(id, surface).ready, "Painted garment was not ready");
            const auto& vertices = *world.GetSkeletonPose(id).vertices;
            float mask = 0.f, pin = 0.f, mid = 0.f, travel = 0.f, line = 0.f;
            for (size_t i = 0; i < count; ++i)
            {
                if (layout.pin[i] < 0.f) { continue; }
                const auto v = part.firstVertex + i;
                const float mm = 1000.f * glm::distance(control[v].position, vertices[v].position);
                Check(std::isfinite(mm), "Non-finite cloth position");
                if (paint.mask[i] == 0.f) { mask = (std::max)(mask, mm); }
                else if (paint.pin[i] == 1.f) { pin = (std::max)(pin, mm); }
                else if (paint.mask[i] == .5f) { mid = (std::max)(mid, mm); }
                else { travel = (std::max)(travel, mm); }
            }
            const auto& edge = mesh.sections.at(outline);
            for (auto i = edge.firstVertex; i < edge.firstVertex + edge.vertexCount; ++i)
            {
                const float mm = 1000.f * glm::distance(control[i].position, vertices[i].position);
                if (mesh.skin->bindVertices[i].position.x < 0.f)
                { Check(mm < .001f, "Outline moved in the painted mask"); }
                line = (std::max)(line, mm);
            }
            out << frame << ',' << (mode ? "Baked" : "Realtime") << ',' << mask << ',' << pin << ',' << mid << ',' << travel << ',' << line << '\n';
            Check(mask < .001f && pin < .001f && mid < 3.01f && travel < 6.01f && std::abs(travel - line) < .001f,
                  "Painted render vertices or outline exceeded their limits");
            halfPeak[mode] = (std::max)(halfPeak[mode], mid);
            peak[mode] = (std::max)(peak[mode], travel);
        }
    }
    Check(peak[0] > .5f && peak[1] > .5f, "No motion in the active painted area");
    Check(halfPeak[0] > 2.9f && halfPeak[1] > 2.9f, "Half mask was applied twice");
    report << "Cloth paint: " << excluded << " excluded, " << fixed << " masked, " << painted
           << " pinned, " << half << " half, " << free << " mobile corners. Lattice " << mapped << "/" << lattice.rest.size()
           << ". Half mask mm: " << halfPeak[0] << "/" << halfPeak[1]
           << ". GPU/baked peak mm: " << peak[0] << "/" << peak[1] << "\n";
}
