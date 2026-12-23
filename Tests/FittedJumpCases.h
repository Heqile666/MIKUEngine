// Compare final skinned positions, not the helper bones (which remain untouched).
void TestFittedJump(Fixture& f, const fs::path& file)
{
    EntityRegistry level;
    std::string error;
    Check(LoadMap(f.content / "Scenes/JumpStudy.map", level, &error, f.content), error);
    SecondaryMotionSettings cfg;
    for (auto id : level.GetEntities())
    {
        auto* rig = level.TryGet<SkeletalMeshComponent>(id);
        if (rig && rig->asset == f.key)
        {
            cfg = rig->secondaryMotion;
        }
    }
    Check(cfg.fittedTissue && cfg.chainDynamics && cfg.enabled, "Jump physics not enabled");
    const auto clip = f.LoadClip("Characters/Cinderella/Animations/JumpStudy");
    auto& world = f.world;
    const auto& mesh = f.Mesh();
    const auto& skin = *mesh.skin;
    const auto sectionFor = [&](const char* name) {
        const auto slot = mesh.info.FindSlot(name);
        Check(slot.has_value(), "Missing jump section");
        const auto& slots = mesh.info.sectionSlots;
        return static_cast<std::uint32_t>(std::find(slots.begin(), slots.end(), *slot) - slots.begin());
    };
    const auto surface = sectionFor("Skin"), outline = sectionFor("SkinOutline");
    const auto& part = mesh.sections.at(surface);
    const auto root = f.Index("chest_1_l"), tip = f.Index("chest_2_l");
    std::vector<std::pair<size_t, float>> skinSample;
    PhysicsPaint paint;
    paint.topology = PhysicsTopology(mesh, surface);
    for (const auto& c : PhysicsPaintChannels)
    {
        if (c.Applies(paint.kind))
        {
            (paint.*c.values).assign(part.vertexCount, -1.f);
        }
    }
    for (size_t i = 0; i < part.vertexCount; ++i)
    {
        const auto v = part.firstVertex + i;
        const auto& w = skin.influences[v];
        float weight = 0;
        for (int k = 0; k < 4; ++k)
        {
            if (w.joints[k] == root || w.joints[k] == tip)
            {
                weight += w.weights[k];
            }
        }
        if (weight < .1f)
        {
            continue;
        }
        skinSample.emplace_back(v, weight);
        paint.mask[i] = weight;
        paint.pin[i] = weight < .3f ? 1.f : 0.f;
        paint.thickness[i] = .003f;
        paint.maxDistance[i] = .006f;
        paint.stiffness[i] = .42f;
        paint.volume[i] = .8f;
        paint.damping[i] = .22f;
        paint.density[i] = 1.1f;
    }
    Check(!skinSample.empty() && ValidPhysicsPaint(paint), "Missing reference skin vertices");
    // A second asset with exactly one trunk joint. Drive that joint from
    // JumpStudy and verify inertia with no chest helper or motion preset.
    MeshAsset single;
    single.skin = std::make_unique<MeshSkinning>();
    const auto trunk = f.Index("spine_03");
    auto& pad = *single.skin;
    pad.skeleton.bones.resize(1);
    pad.referenceGlobals.push_back(skin.referenceGlobals[trunk]);
    const auto origin = glm::vec3(pad.referenceGlobals[0][3]);
    for (int corner : {0, 1, 4, 1, 2, 4, 2, 3, 4, 3, 0, 4})
    {
        const glm::vec3 shape[] = {{-.06f,-.06f,.05f}, {.06f,-.06f,.05f}, {.06f,.06f,.05f},
                                   {-.06f,.06f,.05f}, {0,0,.095f}};
        auto& v = pad.bindVertices.emplace_back();
        v.position = origin + shape[corner];
        v.normal = {0,0,1};
        v.tangent = {1,0,0,1};
        pad.influences.emplace_back().weights.x = 1.f;
    }
    pad.referenceVertices = pad.bindVertices;
    single.sections.emplace_back().vertexCount = 12;
    SecondaryMotionSettings plain;
    plain.enabled = true;
    plain.solver = MotionSolver::VBD;
    auto& zone = plain.physicsPaint[0];
    zone.topology = PhysicsTopology(single,0);
    zone.mask.assign(12,1.f);
    MotionRig bare;
    SecondaryMotionDebug one;
    FittedTissue solver;
    solver.Bind(single,plain,UINT32_MAX,bare,one);
    Check(solver.Active() && bare.springs.empty(), "Painted region required a helper");
    float singlePeak = 0.f;
    const auto control = f.Add(clip, false), xpbd = f.Add(clip, false), vbd = f.Add(clip, false),
               manual = f.Add(clip, false);
    // Isolate the material solver from garments, helper springs and hair.
    cfg.debug = true;
    cfg.chainDynamics = false;
    cfg.garment = GarmentMode::Proxy;
    cfg.hair.enabled = cfg.train.enabled = cfg.skirt.enabled = false;
    cfg.solver = MotionSolver::XPBD;
    f.Rig(xpbd).secondaryMotion = cfg;
    cfg.solver = MotionSolver::VBD;
    f.Rig(vbd).secondaryMotion = cfg;
    auto& override = f.Rig(manual).sectionPhysics[surface];
    override.outline = outline;
    auto& local = override.settings;
    local.enabled = local.debug = true;
    local.solver = MotionSolver::VBD;
    local.physicsPaint[surface] = paint;
    const auto mapFile = file.parent_path() / "Authored.map";
    EntityRegistry restored;
    Check(SaveMap(mapFile, world.GetEntityRegistry(), &error), error);
    Check(LoadMap(mapFile, restored, &error, f.content), error);
    const auto& reopened =
        restored.TryGet<SkeletalMeshComponent>(restored.GetEntities().back())->sectionPhysics.at(surface);
    Check(reopened.settings == local && reopened.settings.asset.empty(),
          "Painted soft body did not round-trip without a preset");
    override = reopened;
    std::ofstream out(file);
    out << "frame,XPBD_skin_y_mm,VBD_skin_y_mm,XPBD_peak_mm,VBD_peak_mm,mask_peak_mm,pinned_mm,XPBD_volume_error,VBD_"
           "volume_error\n";
    float peak[2]{}, down[2]{}, up[2]{}, tail[2]{}, errorPeak[2]{}, masked = 0.f, locked = 0.f;
    const std::array<SceneEntity, 2> actors{xpbd, vbd};
    for (int frame = 1; frame <= 128; ++frame)
    {
        Tick(world, 1);
        one.points.clear();
        solver.Step({ReadPose(world,control)[trunk]},glm::mat4(1.f),frame==1 ? 0.f : 1.f/60.f,bare,&one);
        if (frame > 1)
        {
            Check(one.points.size()==1,"Invalid single-joint volume");
            singlePeak = (std::max)(singlePeak,1000.f*glm::distance(one.points[0].anchor,one.points[0].solved));
        }
        const auto& ref = *world.GetSkeletonPose(control).vertices;
        float y[2]{}, maxD[2]{}, volume[2]{};
        for (int k = 0; k < 2; ++k)
        {
            const auto id = actors[k];
            const auto& debug = Debug(world, id);
            Check(debug.tissueTets == 2304 && debug.points.size() == 4, "Missing fitted volume or inverted elements");
            Check(ReadPose(world, id) == ReadPose(world, control), "Fitted tissue wrote helper bones");
            const auto& vertices = *world.GetSkeletonPose(id).vertices;
            float sum = 0.f;
            for (const auto& [v, w] : skinSample)
            {
                const auto delta = 1000.f * (vertices[v].position - ref[v].position);
                Check(std::isfinite(glm::length(delta) + glm::length(vertices[v].normal)),
                      "Invalid tissue render vertex");
                y[k] += delta.y * w;
                sum += w;
                maxD[k] = (std::max)(maxD[k], glm::length(delta));
            }
            y[k] /= sum;
            volume[k] = debug.tissueVolumeError;
            peak[k] = (std::max)(peak[k], maxD[k]);
            errorPeak[k] = (std::max)(errorPeak[k], volume[k]);
            if (frame >= 59 && frame <= 83)
            {
                down[k] = (std::min)(down[k], y[k]);
            }
            if (frame >= 78 && frame <= 108)
            {
                up[k] = (std::max)(up[k], y[k]);
            }
            if (frame >= 119)
            {
                tail[k] = (std::max)(tail[k], std::abs(y[k]));
            }
        }
        const auto& target = *world.GetSkeletonPose(manual).vertices;
        float mobile = 0.f, fixed = 0.f;
        for (size_t i = 0; i < part.vertexCount; ++i)
        {
            const auto v = part.firstVertex + i;
            const float d = 1000.f * glm::distance(target[v].position, ref[v].position);
            if (paint.mask[i] <= 0.f || paint.pin[i] == 1.f)
            {
                fixed = (std::max)(fixed, d);
            }
            else
            {
                mobile = (std::max)(mobile, d);
            }
        }
        masked = (std::max)(masked, mobile);
        locked = (std::max)(locked, fixed);
        out << frame << ',' << y[0] << ',' << y[1] << ',' << maxD[0] << ',' << maxD[1] << ',' << mobile << ',' << fixed
            << ',' << volume[0] << ',' << volume[1] << '\n';
    }
    for (int k = 0; k < 2; ++k)
    {
        report << "Fitted jump " << (k ? "VBD" : "XPBD") << " 2304 tets, skin peak " << peak[k] << " mm, down/up/tail "
               << down[k] << "/" << up[k] << "/" << tail[k] << " volume error " << errorPeak[k] << "\n";
        Check(peak[k] > .5f && peak[k] < 24.1f && down[k] < -.25f && up[k] > .1f && tail[k] < -down[k] &&
                  errorPeak[k] < .15f,
              "Missing landing reversal, excessive volume change or unstable tissue");
    }
    report << "Single-joint material response " << singlePeak << " mm; no chest helpers\n";
    Check(singlePeak > .25f && singlePeak < 35.01f, "Missing single-joint material response");
    report << "Soft paint without motion preset: pinned/mobile " << locked << "/" << masked << " mm\n";
    Check(masked > .1f && masked < 6.01f && locked < .001f,
          "Manual mask, pin or travel did not reach the render surface");
    // Relinking only changes the outline index. Neither the surface nor its
    // override data changes. Verify both detach and reattach without a seek.
    const auto outlinePeak = [&]() {
        const auto& a = *world.GetSkeletonPose(control).vertices;
        const auto& b = *world.GetSkeletonPose(manual).vertices;
        const auto& line = mesh.sections.at(outline);
        float peakMm = 0.f;
        for (auto v=line.firstVertex; v<line.firstVertex+line.vertexCount; ++v)
        { peakMm = (std::max)(peakMm,1000.f*glm::distance(a[v].position,b[v].position)); }
        return peakMm;
    };
    override.outline = UINT32_MAX;
    Tick(world, 24);
    Check(outlinePeak() < .001f, "Unlinked outline received surface paint");
    override.outline = outline;
    Tick(world, 44);
    Check(outlinePeak() > .01f, "Relinked outline missed surface paint");
    ++local.physicsPaint.at(surface).topology;
    Tick(world, 1);
    Check(!world.GetSecondaryMotionDebug(manual, surface)->activeSprings, "Stale soft body accepted");
}
