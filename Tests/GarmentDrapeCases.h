// Compare fixed patches of the rendered garment, rather than picking whichever
// vertex happens to be lowest each frame. Skip the video warmup and sample two cycles.
void TestGarmentDrape(Fixture& f, const fs::path& file)
{
    using V = glm::vec3;
    using Index = std::uint32_t;
    auto& world = f.world;
    const auto clip = f.LoadClip("Characters/Cinderella/Animations/Run");
    const auto keyed = f.Add(clip, false), physics = f.Add(clip, true);
    auto& cfg = f.Rig(physics).secondaryMotion;
    EntityRegistry map;
    std::string error;
    Check(LoadMap(f.content / "Scenes/JumpStudy.map", map, &error, f.content), error);
    for (const auto id : map.GetEntities())
    {
        const auto* rig = map.TryGet<SkeletalMeshComponent>(id);
        if (rig && rig->asset == f.key) { cfg = rig->secondaryMotion; }
    }
    Check(cfg.enabled && cfg.fittedTissue && cfg.solver == MotionSolver::VBD, "Missing fitted VBD profile");
    cfg.garment = GarmentMode::Realtime;
    cfg.garmentDrive = GarmentDrive::Replace;
    cfg.quality = MotionQuality::Near;
    cfg.hair.enabled = cfg.skirt.enabled = cfg.train.enabled = cfg.chainDynamics = false;
    cfg.chest.enabled = cfg.thigh.enabled = cfg.debug = true;
    cfg.chest.mode = cfg.thigh.mode = MotionMode::Replace;

    const auto& mesh = f.Mesh();
    const auto* profile = world.GetSectionPhysicsProfile(physics);
    Check(profile && profile->skirtBound && profile->trainBound, "Missing Run garment profile");
    const auto* animation = world.GetBoundAnimation(physics);
    Check(animation && animation->Duration() > 0.f, "Missing Run animation");
    const int cycle = int(std::lround(animation->Duration() * 60.f));
    const auto pelvis = f.Index("pelvis"), left = f.Index("thigh_l"), right = f.Index("thigh_r");
    const auto& rest = mesh.skin->referenceGlobals;
    const auto hip = [&](const Pose& pose) { return .5f * (V(pose[left][3]) + V(pose[right][3])); };
    const V origin = hip(rest);
    const float halfWidth = .5f * glm::distance(V(rest[left][3]), V(rest[right][3]));
    const auto& bind = mesh.skin->referenceVertices;
    struct Patch { Index first; float area; V center, lengths; };
    struct Band
    {
        Index section = 0;
        std::vector<Patch> panels;
        float bottom = 0.f, area = 0.f, hem = 0.f, height = 0.f;
    };
    Band bands[2];
    const auto sample = [](const auto& v, Index i) {
        const V a = v[i].position, b = v[i+1].position, c = v[i+2].position;
        return Patch{i, .5f * glm::length(glm::cross(b-a, c-a)), (a+b+c)/3.f,
                     V(glm::distance(a,b), glm::distance(b,c), glm::distance(c,a))};
    };
    for (const auto& part : profile->sections)
    {
        if (part.role != ClothRole::Skirt && part.role != ClothRole::Train) { continue; }
        const bool front = part.role == ClothRole::Skirt;
        auto& band = bands[front ? 0 : 1];
        band.section = part.surface;
        ClothPaintLayout layout;
        Check(GarmentBinding::BuildPaintLayout(mesh, cfg, part.surface, layout, error), error);
        const auto& section = mesh.sections.at(part.surface);
        for (Index j = 0; j < section.vertexCount; j += 3)
        {
            // Exclude unbound decoration and the fixed band. On this asset the
            // front material also contains long side ribbons and rear trim.
            const auto* pin = &layout.pin.at(j);
            if ((std::min)({pin[0],pin[1],pin[2]}) < 0.f || (std::max)({pin[0],pin[1],pin[2]}) >= 1.f) { continue; }
            const auto p = sample(bind, section.firstVertex+j);
            const V d = p.center - origin;
            if (d.y >= 0.f || (front ? (d.z <= 0.f || std::abs(d.x) > halfWidth) : d.z >= 0.f)) { continue; }
            if (p.area < 1.e-12f || (std::min)({p.lengths.x,p.lengths.y,p.lengths.z}) < 1.e-6f) { continue; }
            band.panels.push_back(p);
            band.area += p.area;
            band.bottom = (std::min)(band.bottom, d.y);
        }
    }
    const auto atHem = [&](const Band& band, const Patch& p) {
        return p.center.y - origin.y <= .75f * band.bottom;
    };
    for (auto& band : bands)
    {
        unsigned faces = 0;
        for (const auto& p : band.panels)
        {
            if (!atHem(band,p)) { continue; }
            ++faces;
            band.hem += p.area;
            band.height += p.area * (p.center.y - origin.y);
        }
        Check(band.hem > 0.f, "Missing mobile hem in Run geometry");
        band.height /= band.hem;
        report << "Drape section " << band.section << ": hem " << faces << "/" << band.panels.size()
               << " active faces, " << 100.f*band.hem/band.area << "% of selected bind area, drop "
               << -1000.f*band.height << " mm\n";
    }
    std::ofstream out(file);
    Check(bool(out), "Cannot open Run drape CSV");
    out << "frame,mode,part,section,drop_mm,lift_mm,reach_mm,height_mm,overstretch_area_pct,peak_stretch\n";
    struct Stats
    {
        double drop = 0, lift = 0, reach = 0, height = 0, stretch = 0;
        float loY = 1.e9f, hiY = -1.e9f, loZ = 1.e9f, hiZ = -1.e9f, peak = 0;
    } stats[2][2];
    const char* modes[] = {"keyed","physics"};
    const char* parts[] = {"front","train"};
    const int start = 19, count = (std::min)(120-start+1, 2*cycle);
    Check(count > 0, "Missing Run sampling period");
    for (int frame = 1; frame < start+count; ++frame)
    {
        Tick(world,1);
        if (frame < start) { continue; }
        const auto status = world.GetGarmentStatus(physics);
        const auto& d = Debug(world,physics);
        Check(status.ready && status.replacedClothTracks && d.blend>.999f && d.nearBlend>.999f &&
              d.tissueTets && d.points.size()==4, "Missing Run simulation");
        for (int m = 0; m < 2; ++m)
        {
            const auto view = world.GetSkeletonPose(m ? physics : keyed);
            Check(view.vertices && view.modelTransforms, "Missing Run vertices");
            const auto& pose = *view.modelTransforms;
            // Remove hip tilt and yaw using bind axes. Keep absolute Y too
            // so a trailing hem near the ground can be distinguished.
            const glm::mat3 turn(pose[pelvis]*glm::inverse(rest[pelvis]));
            const auto up = glm::normalize(turn[1]), forward = glm::normalize(turn[2]);
            for (int b = 0; b < 2; ++b)
            {
                const auto& band = bands[b];
                V center(0.f);
                float over = 0.f, peak = 0.f;
                for (const auto& p : band.panels)
                {
                    const auto q = sample(*view.vertices,p.first);
                    if (atHem(band,p)) { center += q.center * p.area; }
                    const auto r = q.lengths / p.lengths;
                    const float strain = (std::max)({r.x,r.y,r.z});
                    if (strain > 1.15f) { over += p.area; }
                    peak = (std::max)(peak,strain);
                }
                center /= band.hem;
                const V delta = center-hip(pose);
                const float drop = -1000.f*glm::dot(delta,up);
                const float lift = -1000.f*band.height-drop;
                const float reach = (b ? -1000.f : 1000.f)*glm::dot(delta,forward);
                const float height = 1000.f*center.y, stretch = 100.f*over/band.area;
                Check(std::isfinite(drop+reach+height+peak), "Non-finite Run hem");
                auto& s = stats[m][b];
                s.drop += drop; s.lift += lift; s.reach += reach; s.height += height; s.stretch += stretch;
                s.loY = (std::min)(s.loY,height); s.hiY = (std::max)(s.hiY,height);
                s.loZ = (std::min)(s.loZ,reach); s.hiZ = (std::max)(s.hiZ,reach);
                s.peak = (std::max)(s.peak,peak);
                out << frame << ',' << modes[m] << ',' << parts[b] << ',' << band.section << ',' << drop << ','
                    << lift << ',' << reach << ',' << height << ',' << stretch << ',' << peak << '\n';
            }
        }
    }
    for (int m = 0; m < 2; ++m)
    for (int b = 0; b < 2; ++b)
    {
        const auto& s = stats[m][b];
        report << "Run " << modes[m] << "/" << parts[b] << " mean drop/lift/reach/Y mm "
               << s.drop/count << '/' << s.lift/count << '/' << s.reach/count << '/' << s.height/count
               << ", Y/reach ranges " << s.hiY-s.loY << '/' << s.hiZ-s.loZ
               << ", >15% stretched area " << s.stretch/count << "%, peak " << s.peak << "x\n";
    }
}
