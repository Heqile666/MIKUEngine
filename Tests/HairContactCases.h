// Include after RunContactCases.h. Work on the actual draw triangles, independently
// of any colliders, proxies or hair simulation particles used by the solvers.
namespace HairContact
{
    using namespace RunContact;
    enum Region { All, Head, Arm, Torso, Other, Regions };
    constexpr const char* regionName[] = {"all", "head_face", "arms", "torso", "other"};

    // The bind topology remains the same for the whole sequence.
    void Refit(Surface& s)
    {
        for (size_t k = s.nodes.size(); k-- > 0;)
        {
            auto& n = s.nodes[k];
            n.box = {};
            if (n.left)
            {
                for (auto i : {n.left, n.right}) { n.box.Add(s.nodes[i].box.lo); n.box.Add(s.nodes[i].box.hi); }
            }
            else for (auto i = n.begin; i < n.end; ++i)
            {
                const auto t = s.Get(s.faces[i].vertex);
                n.box.Add(t.a); n.box.Add(t.b); n.box.Add(t.c);
            }
        }
    }

    // A nearest normal alone can mark the open back of Face as inside. Seek
    // two opposing exits from the same anatomical region along one line.
    struct Line
    {
        V p;
        int axis;
        float distance[2]{1.e6f, 1.e6f};
        bool exit[2]{};
        void Trace(const Surface& s, size_t id, unsigned region)
        {
            const int x = (axis + 1) % 3, y = (axis + 2) % 3;
            const auto& node = s.nodes[id];
            const auto& b = node.box;
            if (p[x] < b.lo[x] || p[x] > b.hi[x] || p[y] < b.lo[y] || p[y] > b.hi[y] ||
                p[axis] - b.hi[axis] > distance[0] || b.lo[axis] - p[axis] > distance[1]) { return; }
            if (node.left) { Trace(s, node.left, region); Trace(s, node.right, region); return; }
            const auto cross = [&](V a, V v) { return a[x] * v[y] - a[y] * v[x]; };
            for (size_t i = node.begin; i < node.end; ++i)
            {
                if (s.faces[i].region != region) { continue; }
                const auto k = s.faces[i].vertex;
                const auto t = s.Get(k);
                const V ab = t.b - t.a, ac = t.c - t.a, ap = p - t.a;
                const float det = cross(ab, ac);
                if (std::abs(det) < 1.e-12f) { continue; }
                const float u = cross(ap, ac) / det, v = cross(ab, ap) / det;
                if (u < 0.f || v < 0.f || u + v > 1.f) { continue; }
                const float d = u * ab[axis] + v * ac[axis] - ap[axis];
                const int side = d >= 0.f;
                if (std::abs(d) >= distance[side]) { continue; }
                distance[side] = std::abs(d);
                const float normal = s.vertices[k].normal[axis] * (1.f-u-v) +
                                     s.vertices[k+1].normal[axis] * u + s.vertices[k+2].normal[axis] * v;
                exit[side] = d * normal > 0.f;
            }
        }
    };

    struct Result
    {
        unsigned crossed = 0, region = 0;
        float depth = 0.f, unsupported = 0.f;
    };
    Result Probe(const Surface& s, Index vertex)
    {
        const auto t = s.Get(vertex);
        Box box;
        box.Add(t.a); box.Add(t.b); box.Add(t.c);
        Hit hit;
        s.Query(0, t, box, t.Center(), hit);
        Result r{hit.crossed, hit.region};
        if (hit.depth > 0.f)
        {
            for (int axis = 0; axis < 3; ++axis)
            {
                Line l{t.Center(), axis};
                l.Trace(s, 0, hit.region);
                if (l.exit[0] && l.exit[1]) { r.depth = hit.depth; return r; }
            }
            r.unsupported = hit.depth;
        }
        return r;
    }
    struct Metrics
    {
        unsigned cuts = 0, deep = 0, uncertain = 0, newCuts = 0, newDeep = 0, resolved = 0;
        float peak = 0.f, added = 0.f;
        int worst = -1;
        void Add(const Result& r, const Result& key, unsigned bit, int face)
        {
            const float d = (r.region & bit) ? r.depth : 0.f, ref = (key.region & bit) ? key.depth : 0.f;
            if (r.crossed & bit) { ++cuts; if (!(key.crossed & bit)) { ++newCuts; } }
            if ((r.region & bit) && r.unsupported > 3.f) { ++uncertain; }
            if (d > 3.f) { ++deep; if (ref <= 3.f) { ++newDeep; } }
            else if (ref > 3.f) { ++resolved; }
            if (d > peak) { peak = d; worst = face; }
            added = (std::max)(added, d - ref);
        }
    };
    struct Summary
    {
        double cuts = 0, deep = 0, newCuts = 0, newDeep = 0, resolved = 0;
        unsigned maxCuts = 0, maxDeep = 0;
        int cutFrame = 0, deepFrame = 0, peakFrame = 0;
        float peak = 0.f;
        void Add(const Metrics& m, int frame)
        {
            cuts += m.cuts; deep += m.deep; newCuts += m.newCuts; newDeep += m.newDeep; resolved += m.resolved;
            if (m.cuts > maxCuts) { maxCuts = m.cuts; cutFrame = frame; }
            if (m.deep > maxDeep) { maxDeep = m.deep; deepFrame = frame; }
            if (m.peak > peak) { peak = m.peak; peakFrame = frame; }
        }
    };
}

// Use one optional sidecar for both the body and garment probes, so a
// contact comparison uses the same settings for all solvers.
void ConfigureHairProbe(SecondaryMotionSettings& cfg, HairSolver solver, const fs::path& file)
{
    cfg.quality = MotionQuality::Near;
    cfg.hair.mode = MotionMode::Replace;
    cfg.hairPhysics.solver = solver;
    auto path = file;
    path.replace_extension(".settings");
    if (std::ifstream settings{path})
    {
        Check(bool(settings >> cfg.hair.frequency >> cfg.hair.damping >> cfg.hair.gain >> cfg.hair.limits.x
                  >> cfg.hair.limits.y >> cfg.hairPhysics.twist >> cfg.hairPhysics.motionAir
                  >> cfg.hairPhysics.gravityScale >> cfg.hairPhysics.drag >> cfg.hairPhysics.surfaceGap),
              "Expected at least ten hair probe settings");
        auto& h = cfg.hairPhysics;
        if (!(settings >> std::ws).eof())
        {
            std::string collision;
            settings >> collision;
            Check(collision == "0" || collision == "1", "Expected 0 or 1 for surfaceCollision");
            h.surfaceCollision = collision == "1";
            if (!(settings >> std::ws).eof())
            {
                Check(bool(settings >> h.cohesion >> h.shapeMemory >> h.friction >> h.responseTime),
                      "Expected 10, 11, 15, 17 or 19 hair probe settings");
                if (!(settings >> std::ws).eof())
                {
                    Check(bool(settings >> h.sheetStrength >> h.shearDamping),
                          "Append both sheetStrength and shearDamping to the 15 hair probe settings");
                    if (!(settings >> std::ws).eof())
                    {
                        Check(bool(settings >> h.flowShelter >> h.flowLift) && (settings >> std::ws).eof(),
                              "Expected flowShelter and flowLift after the 17 hair probe settings");
                    }
                }
            }
        }
        Check(ValidMotionTuning(cfg.hair) && ValidHairSettings(h), "Invalid hair probe settings");
    }
    cfg.chest.enabled = cfg.thigh.enabled = cfg.skirt.enabled = cfg.train.enabled = false;
    cfg.garment = GarmentMode::Proxy;
}

namespace HairContact
{
    constexpr HairSolver solvers[] = {HairSolver::Realtime, HairSolver::Baked, HairSolver::Pmx, HairSolver::Hybrid};
    constexpr size_t modeCount = 1 + std::size(solvers);
    constexpr const char* modes[] = {"Animation", "Realtime", "Baked", "Pmx", "Hybrid"};
    static_assert(std::size(modes) == modeCount);

    std::array<SceneEntity, modeCount> AddActors(Fixture& f, const std::string& clip, const fs::path& file,
                                                size_t first = 0)
    {
        std::array<SceneEntity, modeCount> actors{};
        if (!first) { actors[0] = f.Add(clip, false); }
        for (size_t m = first ? first : 1; m < modeCount; ++m)
        {
            const auto solver = solvers[m-1];
            actors[m] = f.Add(clip, true);
            ConfigureHairProbe(f.Rig(actors[m]).secondaryMotion, solver, file);
            auto status = f.world.GetHairStatus(actors[m]);
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(120);
            while (status.baking && std::chrono::steady_clock::now() < deadline)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
                status = f.world.GetHairStatus(actors[m]);
            }
            Check(status.ready && status.chains, clip + " " + modes[m] + " unavailable: " + status.message);
            Check(!IsLiveHair(solver) || status.cache.empty(), clip + " live hair used a baked cache");
        }
        return actors;
    }

    // Check live hair deformation relative to the head, after the startup
    // blend. A stationary simulation can still follow a moving character.
    struct LiveCheck
    {
        const MeshSection& part;
        size_t head;
        std::array<std::vector<V>, modeCount> reference;
        std::array<float, modeCount> peak2{};

        explicit LiveCheck(Fixture& f) : part(f.Mesh().sections.at([&] {
            const auto& info = f.Mesh().info;
            const auto& slots = info.sectionSlots;
            const auto slot = info.FindSlot("Hair");
            Check(bool(slot), "Missing hair surface");
            return std::find(slots.begin(), slots.end(), *slot) - slots.begin();
        }())), head(f.Index("head")) {}

        void Sample(size_t mode, const SkeletonPoseView& pose, unsigned frame)
        {
            if (!mode || !IsLiveHair(solvers[mode-1])) { return; }
            Check(pose.vertices && pose.modelTransforms, "Missing live hair pose");
            const auto inv = glm::inverse(pose.modelTransforms->at(head));
            if (frame == 8) { reference[mode].resize(part.vertexCount); }
            for (Index j = 0; j < part.vertexCount; ++j)
            {
                const V p(inv * glm::vec4(pose.vertices->at(part.firstVertex + j).position, 1.f));
                if (!std::isfinite(glm::dot(p,p))) { throw std::runtime_error("Non-finite live hair vertex"); }
                if (frame == 8) { reference[mode][j] = p; }
                else if (frame > 8)
                {
                    const V d = p - reference[mode][j];
                    peak2[mode] = (std::max)(peak2[mode], glm::dot(d,d));
                }
            }
        }

        void Verify(fs::path file, size_t first = 0) const
        {
            file.replace_extension(".settings");
            if (fs::exists(file)) { return; } // A custom probe may deliberately pin all movement.
            for (size_t m = first ? first : 1; m < modeCount; ++m)
            {
                if (IsLiveHair(solvers[m-1]))
                { Check(peak2[m] > 1.e-10f, std::string(modes[m]) + " hair stayed rigid relative to the head"); }
            }
        }
    };
}

void TestHairContacts(Fixture& f, const fs::path& file)
{
    using namespace HairContact;
    const auto& mesh = f.Mesh();
    const auto& skin = *mesh.skin;
    auto& world = f.world;
    std::vector<unsigned> bone(skin.skeleton.bones.size(), Other);
    for (const auto id : skin.evaluationOrder)
    {
        const auto& b = skin.skeleton.bones[id];
        if (b.parent >= 0) { bone[id] = bone[b.parent]; }
        if (b.name == "head" || b.name.find("neck") == 0) { bone[id] = Head; }
        else if (b.name.find("upperarm") == 0) { bone[id] = Arm; }
        else if (b.name.find("spine") == 0) { bone[id] = Torso; }
    }
    Surface tree{skin.referenceVertices, {}, {}};
    struct Patch { Index vertex; size_t part; int local; };
    std::vector<Patch> patches;
    std::vector<std::string> parts;
    std::vector<size_t> counts;
    for (size_t k = 0; k < mesh.sections.size(); ++k)
    {
        const auto& label = mesh.info.slots.at(mesh.info.sectionSlots.at(k)).name;
        const auto& draw = mesh.sections[k];
        if (label == "Skin" || label == "Face")
        {
            for (Index v = draw.firstVertex; v + 2 < draw.firstVertex + draw.vertexCount; v += 3)
            {
                float weights[Regions]{};
                for (Index j = v; j < v + 3; ++j)
                {
                    const auto& w = skin.influences[j];
                    for (int i = 0; i < 4; ++i)
                    { if (w.weights[i] > 0.f) { weights[bone[w.joints[i]]] += w.weights[i]; } }
                }
                const auto region = label == "Face" ? int(Head) :
                    int(std::max_element(weights + 1, weights + Regions) - weights);
                tree.faces.push_back({v, 1u | (1u << region), tree.Get(v).Center()});
            }
        }
        // Outline and transmission passes duplicate the same surface.
        else if ((label.find("Hair") != std::string::npos || label.find("Bangs") != std::string::npos) &&
                 label.find("Outline") == std::string::npos && label.find("Transmission") == std::string::npos)
        {
            for (Index v = draw.firstVertex; v + 2 < draw.firstVertex + draw.vertexCount; v += 3)
            { patches.push_back({v, parts.size(), int((v - draw.firstVertex) / 3)}); }
            parts.push_back(label);
            counts.push_back(draw.vertexCount / 3);
        }
    }
    Check(!tree.faces.empty() && !patches.empty() && mesh.info.FindSlot("Skin") && mesh.info.FindSlot("Face") &&
          std::find(parts.begin(), parts.end(), "Hair") != parts.end() &&
          std::find(parts.begin(), parts.end(), "Bangs") != parts.end(), "Missing body, face, hair or bangs");
    tree.Build(0, tree.faces.size());
    std::ofstream out(file);
    Check(bool(out), "Cannot open hair contact CSV");
    out << "clip,frame,time_s,mode,part,region,faces,crossing_faces,over_3mm,unconfirmed_over_3mm,"
           "new_crossings,new_over_3mm,resolved_over_3mm,peak_mm,peak_local_face,max_increase_mm\n";
    for (const std::string name : {"Run", "JumpStudy"})
    {
        const auto clip = f.LoadClip("Characters/Cinderella/Animations/" + name);
        const auto actors = AddActors(f, clip, file);
        LiveCheck live(f);
        const auto* animation = world.GetBoundAnimation(actors[0]);
        Check(animation && animation->Duration() > 0.f, name + " animation binding failed");
        const int frames = int(std::lround(animation->Duration() * 60.f)) - 1;
        std::vector<std::array<std::array<Summary, Regions>, modeCount>> totals(parts.size());
        std::vector<std::array<Result, modeCount>> hits(patches.size());
        const size_t workers = std::clamp(std::thread::hardware_concurrency(), 1u, 8u);
        for (int frame = 1; frame <= frames; ++frame)
        {
            Tick(world, 1);
            const float time = world.GetAnimationTime(actors[0]);
            std::vector<Surface> surfaces;
            surfaces.reserve(modeCount);
            for (size_t m = 0; m < modeCount; ++m)
            {
                const auto pose = world.GetSkeletonPose(actors[m]);
                live.Sample(m, pose, frame);
                const auto* v = pose.vertices;
                Check(v && v->size() == skin.referenceVertices.size() && world.GetAnimationTime(actors[m]) == time,
                      name + " missing or unsynchronized skinned pose");
                surfaces.push_back(Surface{*v, tree.faces, tree.nodes});
                Refit(surfaces.back());
            }
            // All world access stays on the main thread. Workers query immutable
            // render snapshots and each owns a disjoint range of output faces.
            const auto scan = [&](size_t worker) {
                constexpr size_t block = 64;
                for (size_t start = worker * block; start < patches.size(); start += workers * block)
                {
                    const auto end = (std::min)(patches.size(), start + block);
                    for (size_t m = 0; m < modeCount; ++m) for (size_t i = start; i < end; ++i)
                    { hits[i][m] = Probe(surfaces[m], patches[i].vertex); }
                }
            };
            std::vector<std::thread> jobs;
            for (size_t j = 1; j < workers; ++j) { jobs.emplace_back(scan, j); }
            scan(0);
            for (auto& job : jobs) { job.join(); }
            std::vector<std::array<std::array<Metrics, Regions>, modeCount>> stats(parts.size());
            for (size_t i = 0; i < patches.size(); ++i)
            {
                const auto& p = patches[i];
                for (size_t m = 0; m < modeCount; ++m) for (int r = 0; r < Regions; ++r)
                { stats[p.part][m][r].Add(hits[i][m], hits[i][0], 1u << r, p.local); }
            }
            for (size_t k = 0; k < parts.size(); ++k) for (size_t m = 0; m < modeCount; ++m) for (int r = 0; r < Regions; ++r)
            {
                const auto& a = stats[k][m][r];
                totals[k][m][r].Add(a, frame);
                out << name << ',' << frame << ',' << time << ',' << modes[m] << ',' << parts[k] << ','
                    << regionName[r] << ',' << counts[k] << ',' << a.cuts << ',' << a.deep << ',' << a.uncertain
                    << ',' << a.newCuts << ',' << a.newDeep << ',' << a.resolved << ',' << a.peak << ','
                    << a.worst << ',' << a.added << '\n';
            }
        }
        live.Verify(file);
        for (auto id : actors) { world.SetAnimationPlaying(id, false); }
        for (size_t k = 0; k < parts.size(); ++k) for (size_t m = 0; m < modeCount; ++m) for (int r = 0; r < Regions; ++r)
        {
            const auto& a = totals[k][m][r];
            if (!r && m && parts[k]=="Bangs")
            { Check(!a.maxDeep,name+" "+modes[m]+" fringe entered the face by more than 3 mm"); }
            if (r && !a.cuts && !a.deep && !a.resolved) { continue; }
            report << name << " " << modes[m] << " " << parts[k] << " " << regionName[r]
                   << " cuts mean/max@frame " << a.cuts/frames << "/" << a.maxCuts << "@" << a.cutFrame
                   << ", >3mm mean/max@frame " << a.deep/frames << "/" << a.maxDeep << "@" << a.deepFrame
                   << ", peak mm " << a.peak << "@" << a.peakFrame << ", mean new cuts/new deep/resolved deep "
                   << a.newCuts/frames << "/" << a.newDeep/frames << "/" << a.resolved/frames << "\n";
        }
        out.flush();
        Check(bool(out), "Cannot write hair contact CSV");
    }
}
