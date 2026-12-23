// Compare the rendered skin against the same animation, dress and torso with
// thigh simulation disabled. Measure along the current knee-to-hip direction.
void TestThighLayers(Fixture& f, const fs::path& file, bool xpbd)
{
    using V = glm::vec3;
    EntityRegistry map;
    std::string error;
    Check(LoadMap(f.content / "Scenes/JumpStudy.map", map, &error, f.content), error);
    SecondaryMotionSettings cfg;
    for (auto id : map.GetEntities())
    {
        const auto* rig = map.TryGet<SkeletalMeshComponent>(id);
        if (rig && rig->asset == f.key)
        {
            cfg = rig->secondaryMotion;
        }
    }
    Check(cfg.thigh.enabled && cfg.thigh.weight > 0.f && cfg.fittedTissue, "Missing fitted thigh");
    if (xpbd)
    {
        cfg.solver = MotionSolver::XPBD;
    }
    const auto& mesh = f.Mesh();
    const auto& skin = *mesh.skin;
    const auto slot = mesh.info.FindSlot("Skin");
    Check(slot.has_value(), "Missing thigh skin");
    const auto& slots = mesh.info.sectionSlots;
    const auto& part = mesh.sections.at(std::find(slots.begin(), slots.end(), *slot) - slots.begin());
    const std::array<size_t, 2> hip{f.Index("thigh_l"), f.Index("thigh_r")};
    const std::array<size_t, 2> knee{f.Index("calf_l"), f.Index("calf_r")};
    struct Sample
    {
        size_t vertex, side;
    };
    std::array<std::vector<Sample>, 3> region;
    std::vector<size_t> pinned;
    const auto bind = [&](size_t j) { return V(skin.referenceGlobals[j][3]); };
    for (size_t side = 0; side < 2; ++side)
    {
        const auto pinnedBefore = pinned.size();
        const V top = bind(hip[side]), span = bind(knee[side]) - top;
        const V outer = glm::normalize(top - bind(hip[1 - side]));
        for (size_t i = part.firstVertex; i < part.firstVertex + part.vertexCount; ++i)
        {
            const auto& v = skin.referenceVertices[i];
            const float t = glm::dot(v.position - top, span) / glm::dot(span, span);
            const V r = v.position - top - t * span;
            if (glm::length(r) > .34f * glm::length(span) ||
                glm::distance(v.position, top) > glm::distance(v.position, bind(hip[1 - side])))
            {
                continue;
            }
            if (t >= .95f && t < 1.06f)
            {
                pinned.push_back(i);
            }
            if (t < .26f || t > .72f)
            {
                continue;
            }
            if (v.normal.z > .60f)
            {
                region[0].push_back({i, side});
            }
            if (glm::dot(outer, v.normal) > .60f)
            {
                region[1].push_back({i, side});
            }
            if (v.normal.z < -.60f)
            {
                region[2].push_back({i, side});
            }
        }
        Check(pinned.size() > pinnedBefore, "Missing knee samples");
    }
    std::array<std::array<size_t, 2>, 3> counts{};
    for (int k = 0; k < 3; ++k)
    {
        for (const auto& s : region[k])
        {
            ++counts[k][s.side];
        }
        Check(counts[k][0] && counts[k][1], "Missing left or right thigh samples");
    }
    auto& world = f.world;
    const auto clip = f.LoadClip("Characters/Cinderella/Animations/JumpStudy");
    const auto off = f.Add(clip, false), on = f.Add(clip, false);
    cfg.debug = true;
    f.Rig(on).secondaryMotion = cfg;
    f.Rig(off).secondaryMotion = cfg;
    f.Rig(off).secondaryMotion.thigh.enabled = false;
    // Keep the cinematic pair intact. A second, inexpensive pair checks
    // the panel's weight on isolated thigh motion, without cloth or chest.
    const auto plain = f.Add(clip, false), half = f.Add(clip, false);
    auto isolated = cfg;
    isolated.garment = GarmentMode::Proxy;
    isolated.chainDynamics = isolated.hair.enabled = isolated.skirt.enabled = isolated.train.enabled = false;
    isolated.chest.enabled = false;
    isolated.thigh.weight *= .5f;
    f.Rig(half).secondaryMotion = isolated;
    std::ofstream csv;
    if (!file.empty())
    {
        csv.open(file);
        Check(bool(csv), "Cannot open thigh CSV");
    }
    std::ostringstream buffer;
    std::ostream& out = file.empty() ? static_cast<std::ostream&>(buffer) : static_cast<std::ostream&>(csv);
    out << "frame,front_y,outer_y,back_y,front_peak,outer_peak,back_peak,volume_error,contacts\n";
    std::array<float, 3> down{}, up{}, second{}, tail{}, peak{}, weightError{};
    std::array<int, 3> landing{}, reversal{}, fall{};
    std::array<std::array<float, 2>, 3> sideDown{}, sideUp{};
    std::array<float, 2> outward{}, inward{}, radiusGain{}, radiusLoss{};
    float kneePeak = 0.f, volume = 0.f, legVolume = 0.f;
    std::array<glm::vec2, 2> previous{}, crossing{};
    for (int frame = 1; frame <= 128; ++frame)
    {
        Tick(world, 1);
        const auto& ref = *world.GetSkeletonPose(off).vertices;
        const auto& rendered = *world.GetSkeletonPose(on).vertices;
        const auto& base = *world.GetSkeletonPose(plain).vertices;
        const auto& scaled = *world.GetSkeletonPose(half).vertices;
        const auto& pose = ReadPose(world, on);
        Check(pose == ReadPose(world, off), "Fitted thigh changed the source pose");
        const auto& debug = Debug(world, on);
        Check(debug.tissueTets == 2304 && debug.points.size() == 4, "Thigh volume missing or inverted");
        const auto& legs = Debug(world, half);
        Check(legs.points.size() == 2 && legs.tissueTets > 0 && std::isfinite(legs.tissueVolumeError) &&
                  std::isfinite(debug.tissueVolumeError),
              "Missing or invalid isolated thigh volume");
        legVolume = (std::max)(legVolume, legs.tissueVolumeError);
        // Compare zero crossing times, independent of layer amplitude.
        for (const auto& point : legs.points)
        {
            const int side = point.side < 0 ? 0 : 1;
            const auto& layers = point.axialLayers;
            for (int i = 0; i < 2; ++i)
            {
                const float before = previous[side][i];
                if (frame >= 70 && frame <= 85 && before < 0.f && layers[i] >= 0.f && !crossing[side][i])
                {
                    crossing[side][i] = float(frame - 1) - before / (layers[i] - before);
                }
            }
            previous[side] = layers;
        }
        std::array<V, 2> axis, lateral;
        for (size_t side = 0; side < 2; ++side)
        {
            axis[side] = glm::normalize(V(pose[hip[side]][3] - pose[knee[side]][3]));
            const V across(pose[hip[side]][3] - pose[hip[1 - side]][3]);
            lateral[side] = glm::normalize(across - glm::dot(axis[side], across) * axis[side]);
        }
        std::array<float, 3> mean{}, maxD{};
        for (int k = 0; k < 3; ++k)
        {
            std::array<float, 2> axial{}, width{}, radius{};
            for (auto [v, side] : region[k])
            {
                const auto delta = 1000.f * (rendered[v].position - ref[v].position);
                const auto halfDelta = 1000.f * (scaled[v].position - base[v].position);
                Check(std::isfinite(glm::length(delta) + glm::length(halfDelta) + glm::length(rendered[v].normal)),
                      "Invalid thigh surface");
                weightError[k] = (std::max)(weightError[k], glm::length(halfDelta - .5f * delta));
                const float along = glm::dot(axis[side], delta);
                mean[k] += along;
                axial[side] += along;
                if (k == 1)
                {
                    // A displacement along the femur hardly changes the
                    // silhouette. Measure outward travel and the change in
                    // distance to the posed bone line at matching corners.
                    const auto distance = [&](V p) {
                        return glm::length(glm::cross(p - V(pose[hip[side]][3]), axis[side]));
                    };
                    width[side] += glm::dot(lateral[side], delta);
                    radius[side] += 1000.f * (distance(rendered[v].position) - distance(ref[v].position));
                }
                maxD[k] = (std::max)(maxD[k], glm::length(delta));
            }
            mean[k] /= float(region[k].size());
            for (int side = 0; side < 2; ++side)
            {
                const float scale = 1.f / float(counts[k][side]);
                const float y = axial[side] * scale;
                if (frame >= 60 && frame <= 74)
                {
                    sideDown[k][side] = (std::min)(sideDown[k][side], y);
                }
                if (frame >= 73 && frame <= 85)
                {
                    sideUp[k][side] = (std::max)(sideUp[k][side], y);
                }
                if (k == 1 && frame >= 60 && frame <= 92)
                {
                    outward[side] = (std::max)(outward[side], width[side] * scale);
                    inward[side] = (std::min)(inward[side], width[side] * scale);
                    radiusGain[side] = (std::max)(radiusGain[side], radius[side] * scale);
                    radiusLoss[side] = (std::min)(radiusLoss[side], radius[side] * scale);
                }
            }
            if (frame >= 60 && frame <= 74 && mean[k] < down[k])
            {
                down[k] = mean[k];
                landing[k] = frame;
            }
            if (frame >= 73 && frame <= 85 && mean[k] > up[k])
            {
                up[k] = mean[k];
                reversal[k] = frame;
                second[k] = 0.f;
                fall[k] = 0;
            }
            // Stop before the character rises again. Only count a negative
            // excursion after the first positive response to ground contact.
            if (reversal[k] && frame <= 93 && mean[k] < second[k])
            {
                second[k] = mean[k];
                fall[k] = frame;
            }
            if (frame >= 119)
            {
                tail[k] = (std::max)(tail[k], std::abs(mean[k]));
            }
            peak[k] = (std::max)(peak[k], maxD[k]);
        }
        for (auto i : pinned)
        {
            kneePeak = (std::max)(kneePeak, 1000.f * glm::distance(rendered[i].position, ref[i].position));
        }
        volume = (std::max)(volume, debug.tissueVolumeError);
        out << frame;
        for (auto v : mean)
        {
            out << ',' << v;
        }
        for (auto v : maxD)
        {
            out << ',' << v;
        }
        out << ',' << debug.tissueVolumeError << ',' << debug.tissueContacts << '\n';
    }
    const char* name[] = {"front", "outer", "back"};
    for (int k = 0; k < 3; ++k)
    {
        report << "Thigh " << name[k] << " (" << region[k].size() << " corners) down/up/second/tail mm " << down[k]
               << "/" << up[k] << "/" << second[k] << "/" << tail[k] << " frames " << landing[k] << "/" << reversal[k]
               << "/" << fall[k] << " peak " << peak[k] << " L/R landing " << sideDown[k][0] << "/" << sideDown[k][1]
               << " rebound " << sideUp[k][0] << "/" << sideUp[k][1] << " half-weight error " << weightError[k]
               << " mm\n";
    }
    for (int side = 0; side < 2; ++side)
    {
        report << (side ? "Right" : "Left") << " outer mean travel min/max mm " << inward[side] << "/" << outward[side]
               << " radius change " << radiusLoss[side] << "/" << radiusGain[side] << "\n";
    }
    const auto& limits = cfg.thigh.limits;
    for (const auto t : crossing)
    {
        report << "Thigh midsection deep/surface zero crossing frame " << t.x << "/" << t.y << " lag "
               << (t.y - t.x) * (1000.f / 60.f) << " ms\n";
    }
    const float limitMm = 1000.f * cfg.thigh.weight * (std::max)({limits.x, limits.y, limits.z});
    report << "Knee " << kneePeak << " mm, motion limit " << limitMm << " mm, volume error (all/legs) " << volume << "/"
           << legVolume << "\n";
    for (int k = 0; k < 3; ++k)
    {
        Check(down[k] < (k == 1 ? -10.f : -4.f) && up[k] > (k == 1 ? 2.f : .4f) && tail[k] < 1.5f &&
                  peak[k] <= limitMm + .01f,
              "Thigh landing, reversal, settling or displacement limit failed");
        Check(landing[k] < reversal[k] && reversal[k] < fall[k] && second[k] < -.1f,
              "Missing second thigh reversal after landing");
        Check(weightError[k] < .01f, "Thigh weight does not scale the rendered displacement linearly");
        for (int side = 0; side < 2; ++side)
        {
            Check(sideDown[k][side] < -1.f && sideUp[k][side] > 0.f, "Missing unilateral thigh response");
        }
    }
    for (int side = 0; side < 2; ++side)
    {
        Check(radiusGain[side] > .25f && radiusLoss[side] < -.1f, "Missing thigh expansion or contraction");
        Check(crossing[side].x > 0.f && crossing[side].y > crossing[side].x, "Missing deep-to-surface thigh response");
    }
    Check(kneePeak < .001f && volume < .10f && legVolume < .10f, "Unstable thigh volume or drifting knee");
}
