// Included by SecondaryMotionTests.cpp in the fixture namespace.
void CheckHairDynamics()
{
    using V = glm::vec3;
    const float dt = 1.f / 120.f;
    HairSettings settings;
    const auto goal = glm::angleAxis(.52f, V(0, 0, 1));
    const glm::quat rest(1, 0, 0, 0);
    const auto half = HairFrame(rest, goal, .5f * dt, settings.responseTime);
    Check(glm::length(HairFrame(half, goal, .5f * dt, settings.responseTime) -
                      HairFrame(rest, goal, dt, settings.responseTime)) < 1.e-5f &&
          HairFrame(rest, goal, dt, 0.f) == goal, "Hair filtering changed with substep count");
    const auto impulse = HairContactStep(V(0, 1, 0), .01f, V(.1f, -.1f, 0), .25f);
    Check(glm::distance(impulse, V(-.0025f, .01f, 0)) < 1.e-6f, "Hair contact friction exceeded its limit");

    // Parallel locks should exchange tangential speed without translating
    // their centre. Disabling coupling must restore independent behaviour.
    for (const float coupling : {0.f, 1.f})
    {
        HairBundle bundle;
        settings.cohesion = coupling;
        V a(-.01f, 0, 0), b = -a;
        const V axis(0, -1, 0), step(0, 0, .001f);
        bundle.Add(a, a - step, a, axis, 0, .1f, .008f, 1.f);
        bundle.Add(b, b + step, b, axis, 1, .1f, .008f, 1.f);
        bundle.Solve(dt, settings);
        Check(glm::length(a + b) < 1.e-6f && (coupling > 0.f ? a.z < 0 && a.z > -step.z : a.z == 0.f),
              "Invalid hair bundle momentum transfer");
    }
}

void TestHairSolvers(Fixture& f, const fs::path& file)
{
    CheckHairDynamics();
    auto& world = f.world;
    const auto& mesh = f.Mesh();
    const auto slot = mesh.info.FindSlot("Hair");
    Check(bool(slot), "Missing hair surface");
    const auto& slots = mesh.info.sectionSlots;
    const auto& part = mesh.sections.at(std::find(slots.begin(), slots.end(), *slot) - slots.begin());
    Check(part.vertexCount != 0, "Empty hair surface");
    // Copy the final skinned draw corners. A seek may invalidate the pose's vertex buffer.
    using Surface = std::vector<glm::vec3>;
    const auto capture = [&](SceneEntity id) {
        const auto* vertices = world.GetSkeletonPose(id).vertices;
        Check(vertices && vertices->size() >= part.firstVertex + part.vertexCount, "Missing skinned hair");
        Surface result;
        result.reserve(part.vertexCount);
        for (size_t i = 0; i < part.vertexCount; ++i)
        {
            const auto p = vertices->at(part.firstVertex + i).position;
            if (!std::isfinite(glm::dot(p, p))) { throw std::runtime_error("Non-finite hair vertex"); }
            result.push_back(p);
        }
        return result;
    };
    const auto difference = [](const Surface& a, const Surface& b) {
        double sum = 0.;
        float peak = 0.f;
        for (size_t i = 0; i < a.size(); ++i)
        {
            const float d = 1000.f * glm::distance(a[i], b[i]);
            sum += d;
            peak = (std::max)(peak, d);
        }
        return std::make_pair(sum / a.size(), peak);
    };
    std::ofstream out(file);
    Check(bool(out), "Cannot write hair solver comparison");
    out << "clip,frame,time_s,live_vs_key_mean_mm,live_vs_key_peak_mm,baked_vs_key_mean_mm,"
           "baked_vs_key_peak_mm,live_vs_baked_peak_mm,span_error_mm,live_step_mm,baked_step_mm,key_step_mm\n";
    fs::path previousCache;
    for (const std::string name : {"Run", "JumpStudy"})
    {
        const auto clip = f.LoadClip("Characters/Cinderella/Animations/" + name);
        const auto original = f.Add(clip, false), live = f.Add(clip, true), baked = f.Add(clip, true);
        auto settings = f.Rig(live).secondaryMotion;
        settings.quality = MotionQuality::Near;
        settings.hair.mode = MotionMode::Replace;
        settings.chest.enabled = settings.thigh.enabled = settings.skirt.enabled = settings.train.enabled = false;
        settings.garment = GarmentMode::Proxy;
        settings.hairPhysics.solver = HairSolver::Realtime;
        f.Rig(live).secondaryMotion = settings;
        settings.hairPhysics.solver = HairSolver::Baked;
        f.Rig(baked).secondaryMotion = settings;

        const auto* animation = world.GetBoundAnimation(live);
        Check(animation && animation->Duration() > 0.f, name + " animation binding failed");
        SecondaryMotionBinding binding;
        SecondaryMotionDebug info;
        binding.Load(mesh, f.Rig(live).secondaryMotion, clip, animation, info);
        size_t joints = 0, replaced = 0;
        for (const auto& c : binding.rig.chains) { joints += c.joints.size(); }
        const auto& controlled = binding.hairReplaced;
        for (auto j : animation->TargetBoneIndices())
        {
            if (std::find(controlled.begin(), controlled.end(), j) != controlled.end()) { ++replaced; }
        }
        Check(joints > 0 && !controlled.empty() && (replaced > 0) == (name == "Run"),
              name + " unexpected authored hair tracks or missing guides");
        const auto rt = world.GetHairStatus(live);
        auto bake = world.GetHairStatus(baked);
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(120);
        while (bake.baking && std::chrono::steady_clock::now() < deadline)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            bake = world.GetHairStatus(baked);
        }
        for (const auto& status : {rt, bake})
        {
            Check(status.ready && !status.baking, name + " solver unavailable: " + status.message);
            Check(status.chains == binding.rig.chains.size() && status.joints == joints &&
                  status.replacedTracks == replaced, name + " guide or replaced track mismatch");
        }
        Check(bake.frames > 1 && bake.completed == bake.frames && fs::is_regular_file(bake.cache) &&
              bake.cache != previousCache, name + " incomplete or aliased hair cache");
        previousCache = bake.cache;

        const int frames = static_cast<int>(std::lround(animation->Duration() * 60.f)) - 1;
        Check(frames > 1, "Need a full hair motion cycle");
        double liveMean = 0., bakedMean = 0.;
        float livePeak = 0.f, bakedPeak = 0.f, solverPeak = 0.f, spanPeak = 0.f;
        Surface prevA, prevB, prevKey;
        float maxLiveStep=0.f, maxBakeStep=0.f;
        for (int frame = 1; frame <= frames; ++frame)
        {
            Tick(world, 1);
            const float seconds = world.GetAnimationTime(original);
            Check(seconds == world.GetAnimationTime(live) && seconds == world.GetAnimationTime(baked),
                  name + " hair clocks diverged");
            const auto key = capture(original), a = capture(live), b = capture(baked);
            const auto da = difference(key, a), db = difference(key, b);
            const auto gap = difference(a, b).second;
            liveMean += da.first;
            bakedMean += db.first;
            livePeak = (std::max)(livePeak, da.second);
            bakedPeak = (std::max)(bakedPeak, db.second);
            solverPeak = (std::max)(solverPeak, gap);
            // Both solvers replace authored local tracks, so compare their segment lengths
            // to each other. The authored pose can itself contain translations.
            const auto& pa = ReadPose(world, live);
            const auto& pb = ReadPose(world, baked);
            float spanError = 0.f;
            for (const auto& c : binding.rig.chains)
            {
                for (size_t j = 1; j < c.joints.size(); ++j)
                {
                    const auto length = [&](const Pose& p) {
                        return glm::distance(glm::vec3(p[c.joints[j-1]][3]), glm::vec3(p[c.joints[j]][3]));
                    };
                    spanError = (std::max)(spanError, 1000.f * std::abs(length(pa) - length(pb)));
                }
            }
            spanPeak = (std::max)(spanPeak, spanError);
            const float liveStep=frame==1 ? 0.f : difference(a,prevA).second;
            const float bakeStep=frame==1 ? 0.f : difference(b,prevB).second;
            const float keyStep=frame==1 ? 0.f : difference(key,prevKey).second;
            maxLiveStep=(std::max)(maxLiveStep,liveStep);
            maxBakeStep=(std::max)(maxBakeStep,bakeStep);
            prevA=a; prevB=b; prevKey=key;
            out << name << ',' << frame << ',' << seconds << ',' << da.first << ',' << da.second << ','
                << db.first << ',' << db.second << ',' << gap << ',' << spanError << ','
                << liveStep << ',' << bakeStep << ',' << keyStep << '\n';
        }
        for (auto id : {original, live, baked}) { world.SetAnimationPlaying(id, false); }
        const auto time = world.GetAnimationTime(baked);
        const auto paused = capture(baked);
        Tick(world, 2);
        const float pauseError = difference(paused, capture(baked)).second;
        Check(world.GetAnimationTime(baked) == time, name + " paused bake advanced");
        world.SetAnimationTime(baked, time * .37f);
        Check(difference(paused, capture(baked)).second > .01f, name + " baked pose ignored seek");
        world.SetAnimationTime(baked, time);
        const float seekError = difference(paused, capture(baked)).second;
        const auto reload = f.Add(clip, false);
        f.Rig(reload).secondaryMotion = settings;
        world.SetAnimationPlaying(reload, false);
        const auto cached = world.GetHairStatus(reload);
        Check(cached.ready && !cached.baking && cached.cache == bake.cache && cached.frames == bake.frames,
              name + " cache did not load immediately");
        world.SetAnimationTime(reload, time);
        const float cacheError = difference(paused, capture(reload)).second;
        report << name << " hair guides " << rt.chains << ", joints " << joints << ", replaced tracks "
               << replaced << ", baked samples " << bake.frames << ", mean/peak vs animation (mm) XPBD "
               << liveMean / frames << "/" << livePeak << ", baked " << bakedMean / frames << "/" << bakedPeak
               << ", solver peak " << solverPeak << ", span error " << spanPeak << ", pause/seek/reload errors "
               << pauseError << "/" << seekError << "/" << cacheError
               << ", peak step live/baked (mm) " << maxLiveStep << "/" << maxBakeStep << "\n";
        Check(livePeak > .1f && bakedPeak > .1f && solverPeak > .01f, name + " inactive hair solver");
        Check(livePeak < 2000.f && bakedPeak < 2000.f && spanPeak < .1f, name + " unstable hair guides");
        Check((std::max)({pauseError, seekError, cacheError}) < .01f, name + " inconsistent baked playback");
    }
    Check(bool(out), "Failed to write hair solver comparison");
}
