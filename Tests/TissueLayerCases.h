// Measure the *rendered* garment and ornaments with only chest motion toggled.
// Sample the same vertices throughout the jump, including the landing tail.
void TestTissueLayers(Fixture& f, const fs::path& file)
{
    EntityRegistry map;
    std::string error;
    Check(LoadMap(f.content / "Scenes/JumpStudy.map", map, &error, f.content), error);
    SecondaryMotionSettings settings;
    for (auto id : map.GetEntities())
    {
        const auto* rig = map.TryGet<SkeletalMeshComponent>(id);
        if (rig && rig->asset == f.key)
        {
            settings = rig->secondaryMotion;
        }
    }
    Check(settings.chest.enabled && settings.fittedTissue, "Missing fitted chest");
    const auto& mesh = f.Mesh();
    const auto& skin = *mesh.skin;
    const auto section = [&](const std::string& name) {
        for (std::uint32_t i = 0; i < mesh.sections.size(); ++i)
        {
            if (mesh.info.slots[mesh.info.sectionSlots[i]].name == name)
            {
                return i;
            }
        }
        throw std::runtime_error("Missing section " + name);
    };
    const auto a = f.Index("chest_1_l"), b = f.Index("chest_2_l");
    const auto rightRoot = f.Index("chest_1_r"), rightTip = f.Index("chest_2_r");
    const std::array<std::string, 3> names{"Skin", "Dress", "GoldLeaves"};
    struct Sample
    {
        std::uint32_t v;
        float weight;
    };
    std::array<std::vector<Sample>, 3> surface, right;
    for (unsigned k = 0; k < 3; ++k)
    {
        const auto& part = mesh.sections.at(section(names[k]));
        for (auto v = part.firstVertex; v < part.firstVertex + part.vertexCount; ++v)
        {
            const auto& w = skin.influences[v];
            float amount = 0.f, other = 0.f;
            for (int i = 0; i < 4; ++i)
            {
                if (w.joints[i] == a || w.joints[i] == b)
                {
                    amount += w.weights[i];
                }
                if (w.joints[i] == rightRoot || w.joints[i] == rightTip) { other += w.weights[i]; }
            }
            if (amount >= .1f)
            {
                surface[k].push_back({v, amount});
            }
            if (other >= .1f) { right[k].push_back({v, other}); }
        }
        Check(!surface[k].empty() && !right[k].empty(), "Missing left or right samples in " + names[k]);
    }
    // Material sections have different tessellation and different skinning
    // weights. To measure slip, compare the same physical locations on both
    // layers rather than subtracting two differently sampled region means.
    struct Contact { std::uint32_t garment, triangle; glm::vec3 bary; };
    std::vector<Contact> contacts;
    const auto& body = mesh.sections.at(section("Skin"));
    const auto& rest = skin.referenceVertices;
    for (const auto* side : {&surface[1], &right[1]})
    {
        for (const auto& sample : *side)
        {
            const auto p = rest[sample.v].position;
            float distance = 1.f;
            Contact nearest{sample.v, 0, {}};
            for (auto t = body.firstVertex; t + 2 < body.firstVertex + body.vertexCount; t += 3)
            {
                const auto x = rest[t].position, y = rest[t+1].position, z = rest[t+2].position;
                const auto n = glm::cross(y-x, z-x);
                if (glm::dot(n,n) < 1.e-20f) { continue; }
                const auto w = ClosestTriangleWeights(p, x, y, z);
                const float d = glm::distance(p, w.x*x + w.y*y + w.z*z);
                if (d < distance)
                {
                    distance = d;
                    nearest = {sample.v, t, w};
                }
            }
            Check(distance < .024f, "Unexpected rest gap in the fitted garment");
            contacts.push_back(nearest);
        }
    }
    auto& world = f.world;
    const auto clip = f.LoadClip("Characters/Cinderella/Animations/JumpStudy");
    const auto off = f.Add(clip, false), on = f.Add(clip, false);
    settings.debug = true;
    f.Rig(on).secondaryMotion = settings;
    f.Rig(off).secondaryMotion = settings;
    f.Rig(off).secondaryMotion.chest.enabled = false;
    // On a separate actor, a fabric edit should still follow the half-weight
    // body. A quarter-weight trim override should win exactly once.
    const auto authored = f.Add(clip, false), custom = f.Add(clip, false);
    auto cfg = settings;
    cfg.garment = GarmentMode::Proxy;
    cfg.chainDynamics = cfg.hair.enabled = cfg.thigh.enabled = cfg.train.enabled = cfg.skirt.enabled = false;
    auto& rig = f.Rig(custom);
    rig.secondaryMotion = cfg;
    auto local = [&](unsigned i) -> SecondaryMotionSettings& {
        auto& part = rig.sectionPhysics[section(names[i])];
        part.outline = section(names[i] + "Outline");
        return part.settings = cfg;
    };
    local(0).chest.weight = .5f;
    local(1).fabric = GarmentFabric::Denim;
    local(2).chest.weight = .25f;
    std::ofstream csv;
    if (!file.empty())
    {
        csv.open(file);
        Check(bool(csv), "Cannot open layers CSV");
    }
    std::ostringstream scratch;
    std::ostream& out = file.empty() ? static_cast<std::ostream&>(scratch) : static_cast<std::ostream&>(csv);
    out << "frame,skin_y,dress_y,trim_y,skin_peak,dress_peak,trim_peak,volume_error,contacts\n";
    std::array<float, 3> down{}, up{}, second{}, tail{}, peak{}, overrideError{};
    float drift = 0.f, rightDrift = 0.f, rightDown = 0.f, rightUp = 0.f, slip = 0.f;
    std::array<float, 128> dressTrace{};
    for (int frame = 1; frame <= 128; ++frame)
    {
        Tick(world, 1);
        const auto& ref = *world.GetSkeletonPose(off).vertices;
        const auto& actual = *world.GetSkeletonPose(on).vertices;
        const auto& base = *world.GetSkeletonPose(authored).vertices;
        const auto& mixed = *world.GetSkeletonPose(custom).vertices;
        const auto deltaMm = [&](std::uint32_t v) { return 1000.f * (actual[v].position - ref[v].position); };
        for (const auto& c : contacts)
        {
            glm::vec3 offset = deltaMm(c.garment);
            for (int k = 0; k < 3; ++k) { offset -= c.bary[k] * deltaMm(c.triangle + k); }
            slip = (std::max)(slip, glm::length(offset));
        }
        Check(ReadPose(world, on) == ReadPose(world, off), "Fitted tissue changed the sampled bones");
        std::array<float, 3> y{}, length{}, other{};
        const auto& dbg = Debug(world, on);
        Check(dbg.tissueTets == 2304 && dbg.points.size() == 4 && dbg.tissueVolumeError < .1f,
              "Unstable or missing material grid");
        for (unsigned k = 0; k < 3; ++k)
        {
            float sum = 0.f;
            for (const auto [v, w] : surface[k])
            {
                const auto delta = 1000.f * (actual[v].position - ref[v].position);
                const auto scaled = 1000.f * (mixed[v].position - base[v].position);
                overrideError[k] = (std::max)(overrideError[k], glm::length(scaled - (k == 2 ? .25f : .5f) * delta));
                Check(
                    std::isfinite(glm::length(delta) + glm::length(actual[v].normal) + glm::length(actual[v].tangent)),
                    "Invalid layer vertices");
                y[k] += w * delta.y;
                sum += w;
                length[k] = (std::max)(length[k], glm::length(delta));
            }
            y[k] /= sum;
            sum = 0.f;
            for (const auto [v, w] : right[k])
            {
                const auto delta = 1000.f * (actual[v].position - ref[v].position);
                Check(std::isfinite(glm::length(delta)) && glm::length(delta) < 24.f, "Invalid right-side layer");
                other[k] += w * delta.y;
                sum += w;
            }
            other[k] /= sum;
            if (frame >= 63 && frame <= 73)
            {
                down[k] = (std::min)(down[k], y[k]);
            }
            if (frame >= 74 && frame <= 82)
            {
                up[k] = (std::max)(up[k], y[k]);
            }
            if (frame >= 83 && frame <= 90)
            {
                second[k] = (std::min)(second[k], y[k]);
            }
            if (frame >= 119)
            {
                tail[k] = (std::max)(tail[k], std::abs(y[k]));
            }
            peak[k] = (std::max)(peak[k], length[k]);
        }
        drift = (std::max)(drift, std::abs(y[0] - y[1]));
        rightDrift = (std::max)(rightDrift, std::abs(other[0] - other[1]));
        if (frame >= 63 && frame <= 73) { rightDown = (std::min)(rightDown, other[1]); }
        if (frame >= 74 && frame <= 82) { rightUp = (std::max)(rightUp, other[1]); }
        dressTrace[frame - 1] = y[1];
        out << frame;
        for (float d : y)
        {
            out << ',' << d;
        }
        for (float d : length)
        {
            out << ',' << d;
        }
        out << ',' << dbg.tissueVolumeError << ',' << dbg.tissueContacts << '\n';
    }
    for (unsigned k = 0; k < 3; ++k)
    {
        report << names[k] << " chest sample count " << surface[k].size() << " down/up/second/tail mm " << down[k]
               << "/" << up[k] << "/" << second[k] << "/" << tail[k] << " peak " << peak[k] << " override error mm "
               << overrideError[k] << "\n";
        Check(down[k] < (k == 2 ? -1.f : -8.f) && up[k] > (k == 2 ? .2f : 2.f) && second[k] < -.1f && peak[k] < 24.f &&
                  tail[k] < 1.2f,
              "Missing early landing rebound or unstable layer");
        Check(overrideError[k] < .01f, "Layer ignored or doubled a section override");
    }
    report << "Mean Y, maximum difference between dress and skin, left/right mm " << drift << "/" << rightDrift
           << ". Right dress landing/rebound mm " << rightDown << "/" << rightUp << "\n";
    report << contacts.size() << " dress samples, maximum slip at matched skin points " << slip << " mm\n";
    Check(slip < .01f && rightDown < -8.f && rightUp > 2.f,
          "Close-fitting dress diverged from the skin or failed to rebound");
    const auto dress = section("Dress"), dressOutline = section("DressOutline");
    for (int fps : {30, 120})
    {
        world.NewMap();
        const auto plain = f.Add(clip, false), fitted = f.Add(clip, false);
        f.Rig(fitted).secondaryMotion = cfg;
        if (fps == 30)
        {
            // Also cover the editor's independent, garment-only activation.
            f.Rig(fitted).secondaryMotion.enabled = false;
            f.Rig(fitted).sectionPhysics[dress] = {cfg, dressOutline};
        }
        float errorMm = 0.f;
        for (int frame = 2; frame <= 128; frame += 2)
        {
            Tick(world, fps / 30, fps);
            const auto& a = *world.GetSkeletonPose(plain).vertices;
            const auto& b = *world.GetSkeletonPose(fitted).vertices;
            float y = 0.f, sum = 0.f;
            for (const auto [v, w] : surface[1])
            {
                y += w * 1000.f * (b[v].position.y - a[v].position.y);
                sum += w;
            }
            errorMm = (std::max)(errorMm, std::abs(dressTrace[frame - 1] - y / sum));
        }
        report << "Fitted dress " << fps << " fps vs live 60 fps, max delta " << errorMm << " mm\n";
        Check(errorMm < .5f, "Fitted dress response depends on frame rate");
    }
}
