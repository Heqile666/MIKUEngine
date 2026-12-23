// Independent of the solver's collision mesh. Count each drawn cloth triangle
// crossing Skin once, even if it cuts multiple body triangles. Also sample
// signed clearance at cloth centroids to detect fully submerged patches.
namespace RunContact
{
    using V = glm::vec3;
    using Index = std::uint32_t;
    struct Triangle
    {
        V a, b, c;
        V Center() const { return (a + b + c) / 3.f; }
    };

    struct Box
    {
        V lo{1.e10f}, hi{-1.e10f};
        void Add(V p) { lo = glm::min(lo, p); hi = glm::max(hi, p); }
        float Distance2(V p) const
        {
            const auto d = p - glm::clamp(p, lo, hi);
            return glm::dot(d, d);
        }
        bool Overlaps(const Box& b) const
        {
            return glm::all(glm::lessThanEqual(lo, b.hi)) && glm::all(glm::lessThanEqual(b.lo, hi));
        }
    };

    // Strict, transverse edge/face intersections. Grazing or coplanar
    // triangles are not evidence that one surface pierced the other.
    bool Cuts(const Triangle& t, const Triangle& f)
    {
        const V u = f.b - f.a, v = f.c - f.a, n = glm::cross(u, v);
        const auto edge = [&](V a, V b) {
            const float x = glm::dot(a - f.a, n), y = glm::dot(b - f.a, n);
            if (x * y >= 0.f) { return false; }
            const V p = a + (b - a) * (x / (x - y));
            return glm::dot(glm::cross(u, p - f.a), n) >= 0.f &&
                   glm::dot(glm::cross(f.c - f.b, p - f.b), n) >= 0.f &&
                   glm::dot(glm::cross(p - f.c, v), n) >= 0.f;
        };
        return edge(t.a, t.b) || edge(t.b, t.c) || edge(t.c, t.a);
    }

    struct Hit
    {
        // Bit 0 = whole body, bit 1 = thigh, bit 2 = mid-thigh to knee.
        unsigned crossed = 0, region = 0;
        float nearest2 = .1f * .1f, depth = 0.f;
    };

    struct Surface
    {
        struct Face { Index vertex; unsigned region; V center; };
        struct Node { Box box; size_t begin, end, left, right; };
        const std::vector<SceneVertex>& vertices;
        std::vector<Face> faces;
        std::vector<Node> nodes;

        Triangle Get(Index i) const
        {
            return {vertices[i].position, vertices[i + 1].position, vertices[i + 2].position};
        }

        size_t Build(size_t begin, size_t end)
        {
            const auto id = nodes.size();
            nodes.push_back({{}, begin, end, 0, 0});
            Box box;
            for (auto j = begin; j < end; ++j)
            {
                const auto t = Get(faces[j].vertex);
                box.Add(t.a); box.Add(t.b); box.Add(t.c);
            }
            nodes[id].box = box;
            if (end - begin > 6)
            {
                const V span = box.hi - box.lo;
                int axis = span.y > span.x ? 1 : 0;
                if (span.z > span[axis]) { axis = 2; }
                const auto mid = (begin + end) / 2;
                std::nth_element(faces.begin() + begin, faces.begin() + mid, faces.begin() + end,
                    [axis](const Face& a, const Face& b) { return a.center[axis] < b.center[axis]; });
                nodes[id].left = Build(begin, mid);
                nodes[id].right = Build(mid, end);
            }
            return id;
        }

        void Query(size_t id, const Triangle& cloth, const Box& bounds, V p, Hit& hit) const
        {
            const auto& node = nodes[id];
            const bool overlap = node.box.Overlaps(bounds);
            if (!overlap && node.box.Distance2(p) >= hit.nearest2) { return; }
            if (node.left)
            {
                const bool left = nodes[node.left].box.Distance2(p) < nodes[node.right].box.Distance2(p);
                Query(left ? node.left : node.right, cloth, bounds, p, hit);
                Query(left ? node.right : node.left, cloth, bounds, p, hit);
                return;
            }
            for (auto j = node.begin; j < node.end; ++j)
            {
                const auto& face = faces[j];
                const auto i = face.vertex;
                const auto t = Get(i);
                if (overlap && (Cuts(cloth, t) || Cuts(t, cloth))) { hit.crossed |= face.region; }
                const V w = ClosestTriangleWeights(p, t.a, t.b, t.c);
                const V d = p - (t.a * w.x + t.b * w.y + t.c * w.z);
                const float d2 = glm::dot(d, d);
                if (!(d2 < hit.nearest2)) { continue; }
                hit.nearest2 = d2;
                hit.region = face.region;
                const V n = vertices[i].normal * w.x + vertices[i + 1].normal * w.y + vertices[i + 2].normal * w.z;
                // Skin has open boundaries. Ignore nearly tangential offsets
                // to boundary edges rather than interpreting them as inside.
                const float inward = -glm::dot(n, d);
                hit.depth = inward > .7f * std::sqrt(glm::dot(n, n) * d2) ? std::sqrt(d2) * 1000.f : 0.f;
            }
        }
    };

    // Classify the original draw corners, not the coarser solver lattice.
    // Mixed faces straddle the binding boundary. Partial faces are fully
    // bound, with some influence from the pin band.
    enum Mobility { Free, Pinned, Unbound, Partial, Mixed, Count };
    constexpr const char* ClassName[] = {"free", "pinned", "unbound", "partial", "mixed"};
    struct Patch
    {
        Index face;
        V bind;
        float lo, hi;
        Mobility Class() const
        {
            if (hi < 0.f) { return Unbound; }
            if (lo < 0.f) { return Mixed; }
            if (hi <= .0001f) { return Free; }
            if (lo >= .9999f) { return Pinned; }
            return Partial;
        }
    };

    struct Stats
    {
        unsigned cuts = 0, deep = 0;
        unsigned byClass[Count]{};
        float peak = 0.f;
        Patch worst{};
        std::vector<float> inside;
        void Add(const Hit& hit, unsigned bit, const Patch& patch)
        {
            if (hit.crossed & bit) { ++cuts; }
            if ((hit.region & bit) && hit.depth > 0.f)
            {
                inside.push_back(hit.depth);
                if (hit.depth > 3.f) { ++deep; ++byClass[patch.Class()]; }
                if (hit.depth > peak) { peak = hit.depth; worst = patch; }
            }
        }
        float P95()
        {
            if (inside.empty()) { return 0.f; }
            auto it = inside.begin() + (inside.size() - 1) * 95 / 100;
            std::nth_element(inside.begin(), it, inside.end());
            return *it;
        }
    };
}

void TestRunContact(Fixture& f, const fs::path& file)
{
    using namespace RunContact;
    auto& world = f.world;
    const auto clip = f.LoadClip("Characters/Cinderella/Animations/Run");
    EntityRegistry map;
    std::string error;
    Check(LoadMap(f.content / "Scenes/JumpStudy.map", map, &error, f.content), error);
    SecondaryMotionSettings fitted;
    for (const auto id : map.GetEntities())
    {
        const auto* rig = map.TryGet<SkeletalMeshComponent>(id);
        if (rig && rig->asset == f.key) { fitted = rig->secondaryMotion; }
    }
    Check(fitted.fittedTissue && fitted.thigh.enabled && fitted.thigh.weight > 0.f, "Missing fitted thigh setup");
    const auto actor = [&](bool blend, bool thigh) {
        const auto id = f.Add(clip, true);
        auto& cfg = f.Rig(id).secondaryMotion;
        cfg.garment = GarmentMode::Realtime;
        cfg.garmentDrive = blend ? GarmentDrive::Groups : GarmentDrive::Replace;
        cfg.quality = MotionQuality::Near;
        cfg.solver = fitted.solver;
        cfg.skirt.enabled = cfg.train.enabled = blend;
        cfg.skirt.mode = cfg.train.mode = MotionMode::Blend;
        cfg.hair.enabled = cfg.chest.enabled = false;
        cfg.thigh = fitted.thigh;
        // This clip keys the thigh guards. Explicitly exercise the simulated
        // surface as well as the normal authored leg.
        cfg.thigh.mode = MotionMode::Blend;
        cfg.debug = cfg.fittedTissue = cfg.thigh.enabled = thigh;
        return id;
    };
    const SceneEntity actors[] = {actor(true, false), actor(false, false), actor(false, true)};
    const char* modes[] = {"Blend", "Replace", "ReplaceThigh"};
    const char* regions[] = {"all", "thigh", "mid_to_knee"};
    const char* panels[] = {"Dress", "DressTrain"};
    const auto& mesh = f.Mesh();
    const auto section = [&](const char* name) -> const MeshSection& {
        const auto slot = mesh.info.FindSlot(name);
        Check(slot.has_value(), std::string("Missing section ") + name);
        const auto& slots = mesh.info.sectionSlots;
        return mesh.sections.at(std::find(slots.begin(), slots.end(), *slot) - slots.begin());
    };
    const auto& body = section("Skin");
    const MeshSection* cloth[] = {&section(panels[0]), &section(panels[1])};
    // Both drives share the preset, pin band and section overrides.
    std::vector<Patch> patches[2];
    for (int k = 0; k < 2; ++k)
    {
        const auto sectionIndex = static_cast<Index>(cloth[k] - mesh.sections.data());
        ClothPaintLayout layout;
        Check(GarmentBinding::BuildPaintLayout(mesh, f.Rig(actors[0]).secondaryMotion, sectionIndex, layout, error), error);
        Check(layout.pin.size() == cloth[k]->vertexCount && layout.positions.size() == layout.pin.size(),
              "Run contact paint layout does not match the draw range");
        const auto& p = layout.positions;
        for (Index i = 0; i + 2 < layout.pin.size(); i += 3)
        {
            const auto range = std::minmax_element(layout.pin.begin() + i, layout.pin.begin() + i + 3);
            patches[k].push_back({i / 3, (p[i] + p[i + 1] + p[i + 2]) / 3.f, *range.first, *range.second});
        }
    }
    const auto& skin = *mesh.skin;
    const auto joint = [&](const char* name) { return V(skin.referenceGlobals[f.Index(name)][3]); };
    const V hip[] = {joint("thigh_l"), joint("thigh_r")}, knee[] = {joint("calf_l"), joint("calf_r")};
    std::vector<Surface::Face> faces;
    for (Index i = body.firstVertex; i + 2 < body.firstVertex + body.vertexCount; i += 3)
    {
        const auto& v = skin.referenceVertices;
        const V p = (v[i].position + v[i + 1].position + v[i + 2].position) / 3.f;
        const auto side = glm::distance(p, hip[0]) < glm::distance(p, hip[1]) ? 0 : 1;
        const auto span = knee[side] - hip[side];
        const float t = glm::dot(p - hip[side], span) / glm::dot(span, span);
        unsigned mask = 1;
        if (t >= 0.f && t <= 1.f && glm::length(p - hip[side] - t * span) <= .34f * glm::length(span))
        { mask |= t >= .35f ? 6u : 2u; }
        faces.push_back({i, mask, {}});
    }
    Check(std::any_of(faces.begin(), faces.end(), [](const auto& face) { return face.region == 7; }),
          "Missing thigh surface");
    std::ofstream out(file);
    Check(bool(out), "Cannot open Run contact CSV");
    out << "frame,phase,mode,panel,region,cloth_faces,crossing_faces,inside_centroids,over_3mm,p95_inside_mm,peak_mm"
           ",deep_free,deep_pinned,deep_unbound,deep_partial,deep_mixed,peak_class,peak_local_face"
           ",peak_bind_x_m,peak_bind_y_m,peak_bind_z_m,peak_pin_min,peak_pin_max"
           ",peak_longest_edge_mm,peak_edge_stretch,peak_vertex_depth_mm\n";
    struct Summary
    {
        unsigned all = 0, cuts = 0, deep = 0, mid = 0, byClass[RunContact::Count]{};
        float peak = 0.f;
        int frame = 0;
    };
    Summary totals[3][2]{};
    for (int frame = 1; frame <= 48; ++frame)
    {
        Tick(world, 1);
        for (int m = 0; m < 3; ++m)
        {
            const auto pose = world.GetSkeletonPose(actors[m]);
            const auto status = world.GetGarmentStatus(actors[m]);
            Check(pose.vertices && status.ready && status.message == "GPU VBD active", "Run GPU: " + status.message);
            Check(status.replacedClothTracks == (m ? 57u : 0u), "Incorrect Run cloth drive");
            if (m == 2 && frame >= 9) { Check(Debug(world, actors[m]).tissueTets > 0, "No fitted thigh solve"); }
            Surface surface{*pose.vertices, faces, {}};
            for (auto& face : surface.faces) { face.center = surface.Get(face.vertex).Center(); }
            surface.nodes.reserve(faces.size());
            surface.Build(0, faces.size());
            for (int k = 0; k < 2; ++k)
            {
                const auto& part = *cloth[k];
                Stats stats[3];
                for (Index i = part.firstVertex; i + 2 < part.firstVertex + part.vertexCount; i += 3)
                {
                    const auto t = surface.Get(i);
                    Box box;
                    box.Add(t.a); box.Add(t.b); box.Add(t.c);
                    Hit hit;
                    surface.Query(0, t, box, t.Center(), hit);
                    const auto& patch = patches[k][(i - part.firstVertex) / 3];
                    for (int r = 0; r < 3; ++r) { stats[r].Add(hit, 1u << r, patch); }
                }
                for (int r = 0; r < 3; ++r)
                {
                    auto& s = stats[r];
                    out << frame << ',' << (frame < 9 ? "fade" : "live") << ',' << modes[m] << ',' << panels[k]
                        << ',' << regions[r] << ',' << part.vertexCount / 3 << ',' << s.cuts << ',' << s.inside.size()
                        << ',' << s.deep << ',' << s.P95() << ',' << s.peak;
                    for (auto count : s.byClass) { out << ',' << count; }
                    if (s.peak > 0.f)
                    {
                        const auto& p = s.worst;
                        out << ',' << ClassName[p.Class()] << ',' << p.face << ',' << p.bind.x << ',' << p.bind.y
                            << ',' << p.bind.z << ',' << p.lo << ',' << p.hi;
                        const auto first = part.firstVertex + p.face * 3;
                        const auto tri = surface.Get(first);
                        float length = 0.f, stretch = 0.f, depth = 0.f;
                        for (Index j = 0; j < 3; ++j)
                        {
                            const auto a = first + j, b = first + (j + 1) % 3;
                            const V point = surface.vertices[a].position;
                            const float edge = glm::distance(point, surface.vertices[b].position);
                            const float rest = glm::distance(skin.bindVertices[a].position, skin.bindVertices[b].position);
                            length = (std::max)(length, edge * 1000.f);
                            if (rest > 1.e-6f) { stretch = (std::max)(stretch, edge / rest); }
                            Hit corner;
                            surface.Query(0, tri, {point, point}, point, corner);
                            depth = (std::max)(depth, corner.depth);
                        }
                        out << ',' << length << ',' << stretch << ',' << depth;
                    }
                    else { out << ",,,,,,,,,,"; }
                    out << '\n';
                }
                if (frame < 9) { continue; }
                auto& sum = totals[m][k];
                sum.all += stats[0].cuts;
                sum.cuts += stats[1].cuts;
                sum.deep += stats[1].deep;
                sum.mid += stats[2].deep;
                for (int c = 0; c < RunContact::Count; ++c) { sum.byClass[c] += stats[1].byClass[c]; }
                const float depth = stats[1].peak;
                if (depth > sum.peak) { sum.peak = depth; sum.frame = frame; }
            }
        }
    }
    for (int m = 0; m < 3; ++m)
    for (int k = 0; k < 2; ++k)
    {
        const auto& s = totals[m][k];
        report << "Run 9-48 " << modes[m] << '/' << panels[k] << " crossing faces (all/thigh) " << s.all << '/'
               << s.cuts << ", >3mm (thigh/mid-knee) " << s.deep << '/' << s.mid << ", thigh peak " << s.peak
               << " mm at frame " << s.frame << ", thigh >3mm";
        for (int c = 0; c < RunContact::Count; ++c) { report << ' ' << ClassName[c] << '=' << s.byClass[c]; }
        report << '\n';
        // Do not let a single face spanning a leg hide in a low mean count.
        // Check the bound sheet separately from the other islands sharing
        // its material. Include the loop in both checks.
        constexpr unsigned measuredFrames = 48-8;
        Check(s.peak < 30.f && s.mid <= measuredFrames && s.deep - s.byClass[Unbound] <= measuredFrames,
              "Deep garment intersection on the bound panel or lower thigh");
        Check(s.deep <= 30*measuredFrames, "Sustained overlap between garment and upper thigh");
    }
}
