// Included by SkeletalMeshPose.cpp. The garment solver first positions the
// anchors (or normal skinning does, for a follower). The remaining links then
// move as separate rigid bodies sharing spherical joints.
#include "ChainDynamics.h"
#include "PhysicsPaint.h"
#include <array>
#include <cmath>
#include <cctype>
#include <numeric>

namespace MIKU::ChainDetail
{
    using Id = std::uint32_t;
    using V = glm::vec3;
    using M = glm::mat3;
    using Q = glm::quat;
    using Key = std::array<float, 3>;
    constexpr Id Missing = UINT32_MAX;
    constexpr Q Identity(1.f, 0.f, 0.f, 0.f);

    struct Link
    {
        std::vector<Id> points, corners;
        std::array<Id, 3> frame{};
        M restFrame{1.f};
        V center{};
        float mobility = 1.f, mass = 1.f, damping = .4f, angle = 1.f, radius = .004f;
        float invMass = 0.f, invInertia = 0.f, pitch = 0.f;
        V position{}, velocity{}, angular{}, target{}, goal{}, lastGoal{};
        V oldPosition{}, lambda{};
        Q spin = Identity, oldSpin = Identity;
    };
    using Strand = std::vector<Link>;

    float Sqr(V v) { return glm::dot(v, v); }
    V Limit(V v, float cap)
    {
        const float n = Sqr(v);
        return n > cap * cap ? v * (cap / std::sqrt(n)) : v;
    }
    M Frame(const Link& link, const std::vector<SceneVertex>& vertices)
    {
        const V p = vertices[link.frame[0]].position;
        const V x = vertices[link.frame[1]].position - p;
        const V z = glm::cross(x, vertices[link.frame[2]].position - p);
        if (Sqr(x) < 1.e-14f || Sqr(z) < 1.e-20f) { return link.restFrame; }
        const V u = glm::normalize(x), w = glm::normalize(z);
        return M(u, glm::cross(w, u), w);
    }
    V Center(const Link& link, const std::vector<SceneVertex>& vertices)
    {
        V p(0.f);
        for (Id i : link.points) { p += vertices[i].position; }
        return p / float(link.points.size());
    }

    struct Island
    {
        Link link;
        V center{};
        float size = 0.f;
        std::map<Id, float> bones;
        std::array<Id, 2> next{Missing, Missing};
    };
    // A weapon can have several chains superimposed in the bind pose. Use
    // shared skinning support to distinguish them without assuming joint names.
    bool Compatible(const Island& a, const Island& b)
    {
        float overlap = 0.f;
        for (const auto& [joint, weight] : a.bones)
        {
            const auto it = b.bones.find(joint);
            if (it != b.bones.end()) { overlap += (std::min)(weight, it->second); }
        }
        return overlap >= .09f;
    }

    std::vector<Strand> Discover(const MeshAsset& mesh, Id surface, Id outline = Missing,
                                 bool outlineOnly = false, const PhysicsPaint* paint = nullptr)
    {
        if (!mesh.skin || surface >= mesh.sections.size()) { return {}; }
        const auto& part = mesh.sections[surface];
        const auto& vertices = mesh.skin->bindVertices;
        const auto n = part.vertexCount;
        if (!n || n % 3 || n > MaxClothPaintVertices || size_t(part.firstVertex) + n > vertices.size() ||
            vertices.size() != mesh.skin->influences.size()) { return {}; }

        // Weld position seams, then partition the triangle soup into rigid islands.
        std::vector<Id> parent(n);
        std::iota(parent.begin(), parent.end(), 0u);
        const auto root = [&](Id i) {
            while (parent[i] != i) { i = parent[i] = parent[parent[i]]; }
            return i;
        };
        const auto key = [&](Id v) {
            const auto p = vertices[v].position;
            return Key{p.x, p.y, p.z};
        };
        std::map<Key, Id> keys;
        for (Id i = 0; i < n; ++i)
        {
            auto [entry, inserted] = keys.emplace(key(i + part.firstVertex), i);
            if (!inserted) { parent[i] = root(entry->second); }
            if (i % 3) { parent[root(i)] = root(i - 1); }
        }
        std::map<Id, Island> groups;
        for (const auto& [p, i] : keys) { groups[root(i)].link.points.push_back(part.firstVertex + i); }
        for (Id i = 0; i < n; ++i) { groups[root(i)].link.corners.push_back(part.firstVertex + i); }

        std::vector<Island> islands;
        for (auto& [id, island] : groups)
        {
            auto& link = island.link;
            if (link.points.size() < 4) { continue; }
            V lo(FLT_MAX), hi(-FLT_MAX);
            for (Id v : link.points)
            {
                const auto p = vertices[v].position;
                lo = glm::min(lo, p);
                hi = glm::max(hi, p);
                const auto& skin = mesh.skin->influences[v];
                for (int j = 0; j < 4; ++j)
                {
                    if (skin.weights[j] > 0.f)
                    { island.bones[skin.joints[j]] += skin.weights[j] / float(link.points.size()); }
                }
            }
            island.size = glm::length(hi - lo);
            if (!(island.size >= .001f && island.size < .15f)) { continue; }
            island.center = .5f * (hi + lo);
            islands.push_back(std::move(island));
        }
        if (islands.size() < 4) { return {}; }

        // Mutual nearest neighbours on opposite sides separate open strands
        // from arbitrary decorative islands and from overlapping cloth layers.
        std::sort(islands.begin(), islands.end(), [](const Island& a, const Island& b) {
            return a.center.y < b.center.y;
        });
        for (Id i = 0; i < islands.size(); ++i)
        {
            auto& a = islands[i];
            std::vector<std::pair<float, Id>> neighbours;
            for (int sign : {-1, 1})
            for (Id j = i + sign; j < islands.size(); j += sign)
            {
                const auto& b = islands[j];
                const V delta = b.center - a.center;
                if (std::abs(delta.y) > 4.f * a.size) { break; }
                const float d = glm::length(delta), span = (std::max)(a.size, b.size);
                if (d > .8f * span || (std::min)(a.size, b.size) < .2f * span || !Compatible(a, b)) { continue; }
                neighbours.emplace_back(d, j);
            }
            if (neighbours.empty()) { continue; }
            std::sort(neighbours.begin(), neighbours.end());
            const auto [length, first] = neighbours.front();
            if (length < .24f * (std::max)(a.size, islands[first].size)) { continue; }
            a.next[0] = first;
            const auto axis = islands[first].center - a.center;
            for (const auto& [d, j] : neighbours)
            {
                if (d > 1.6f * length) { break; }
                if (glm::dot(axis, islands[j].center - a.center) < -.3f * length * d) { a.next[1] = j; break; }
            }
        }
        for (Id i = 0; i < islands.size(); ++i)
        for (Id& j : islands[i].next)
        {
            if (j != Missing && islands[j].next[0] != i && islands[j].next[1] != i) { j = Missing; }
        }

        std::vector<Strand> chains;
        std::vector<bool> seen(islands.size());
        for (Id i = 0; i < islands.size(); ++i)
        {
            const auto& edge = islands[i].next;
            if (seen[i] || (edge[0] == Missing) == (edge[1] == Missing)) { continue; }
            Strand strand;
            for (Id j = i; j != Missing;)
            {
                seen[j] = true;
                strand.push_back(std::move(islands[j].link));
                const auto& next = islands[j].next;
                j = Missing;
                for (Id k : next) { if (k != Missing && !seen[k]) { j = k; break; } }
            }
            if (strand.size() >= 4) { chains.push_back(std::move(strand)); }
        }

        std::map<Key, std::vector<Id>> edges;
        if (outline < mesh.sections.size())
        {
            const auto& line = mesh.sections[outline];
            if (size_t(line.firstVertex) + line.vertexCount > vertices.size()) { return {}; }
            for (Id i = line.firstVertex; i < line.firstVertex + line.vertexCount; ++i)
            { edges[key(i)].push_back(i); }
        }
        for (auto& strand : chains)
        {
            for (auto& a : strand)
            {
                const bool end = &a == &strand.front() || &a == &strand.back();
                const auto field = [&](PhysicsPaint::Channel channel, float fallback) {
                    if (!paint || (paint->*channel).empty()) { return fallback; }
                    // One per-link value keeps metal rigid. Corners duplicated
                    // along a UV seam count once, just as in the paint canvas.
                    double total = 0;
                    for (Id v : a.points) { total += paint->Value(channel, v - part.firstVertex, fallback); }
                    return float(total / a.points.size());
                };
                a.mobility = field(&PhysicsPaint::mask, 1.f) * (1.f - field(&PhysicsPaint::pin, end ? 1.f : 0.f));
                a.mass = field(&PhysicsPaint::density, 1.f);
                a.angle = field(&PhysicsPaint::angle, 1.f);
                a.radius = field(&PhysicsPaint::thickness, .004f);
                a.damping = field(&PhysicsPaint::damping, .4f);
                if (outlineOnly) { a.corners.clear(); }
                for (auto& v : a.points)
                {
                    const auto edge = edges.find(key(v));
                    if (edge == edges.end()) { if (outlineOnly) { return {}; } continue; }
                    a.corners.insert(a.corners.end(), edge->second.begin(), edge->second.end());
                    if (outlineOnly) { v = edge->second.front(); }
                }
                a.center = Center(a, vertices);
                const auto farthest = [&](auto measure) {
                    Id selected = a.points.front();
                    float best = -1.f;
                    for (Id v : a.points)
                    {
                        const float d = measure(vertices[v].position);
                        if (d > best) { best = d; selected = v; }
                    }
                    return selected;
                };
                a.frame[0] = farthest([&](V p) { return Sqr(p - a.center); });
                const V origin = vertices[a.frame[0]].position;
                a.frame[1] = farthest([&](V p) { return Sqr(p - origin); });
                const V axis = vertices[a.frame[1]].position - origin;
                a.frame[2] = farthest([&](V p) { return Sqr(glm::cross(axis, p - origin)); });
                a.restFrame = Frame(a, vertices);
            }
            for (size_t i = 0; i < strand.size(); ++i)
            {
                auto& a = strand[i];
                const float before = i ? glm::distance(a.center, strand[i-1].center) : FLT_MAX;
                const float after = i + 1 < strand.size() ? glm::distance(a.center, strand[i+1].center) : FLT_MAX;
                a.pitch = (std::max)(.0005f, (std::min)(before, after));
                a.invMass = a.mobility / a.mass;
                a.invInertia = a.invMass / (.25f * a.pitch * a.pitch);
            }
        }
        return chains;
    }

    Q Rotate(Q q, V radians)
    {
        return glm::normalize(Q(1.f, .5f * radians) * q);
    }

    // XPBD ball joint with full 3x3 effective inverse mass. Each link owns
    // its own world-space spin and inertia. Anchor offsets follow the current
    // skinned/cloth path so an extending weapon never pulls on the character.
    void Joint(Link& a, Link& b, float alpha)
    {
        if (a.invMass + b.invMass == 0.f) { return; }
        const V half = .5f * (b.goal - a.goal);
        const V r = a.spin * half, s = b.spin * (-half);
        const M mass = M(a.invMass + b.invMass + alpha + a.invInertia * Sqr(r) + b.invInertia * Sqr(s))
                     - a.invInertia * glm::outerProduct(r, r) - b.invInertia * glm::outerProduct(s, s);
        const V dl = glm::inverse(mass) * ((b.position - a.position) + (s - r) - alpha * a.lambda);
        a.lambda += dl;
        a.position += a.invMass * dl;
        b.position -= b.invMass * dl;
        a.spin = Rotate(a.spin, a.invInertia * glm::cross(r, dl));
        b.spin = Rotate(b.spin, -b.invInertia * glm::cross(s, dl));
    }

    // Non-neighbouring links on the same strand collide. Adjacent links
    // intentionally overlap at their joint. Limit to the available pitch.
    void SelfContact(Strand& chain, float scale)
    {
        for (size_t i = 0; i < chain.size(); ++i)
        for (size_t j = i + 2; j < chain.size(); ++j)
        {
            auto& a = chain[i];
            auto& b = chain[j];
            const V delta = b.position - a.position;
            const float gap = (std::min)(a.radius + b.radius, .84f * scale * (a.pitch + b.pitch));
            const float length2 = Sqr(delta), w = a.invMass + b.invMass;
            if (length2 >= gap * gap || length2 < 1.e-14f || !w) { continue; }
            const V correction = delta * ((gap / std::sqrt(length2) - 1.f) / w);
            a.position -= correction * a.invMass;
            b.position += correction * b.invMass;
        }
    }

    // Cloth may pull neighbouring attachments farther apart than a metal
    // link can span. Walk from each pin to the next, preserving rest pitch
    // and keeping the remaining anchor reachable at every step. An impossible
    // pair of pins shares its excess length over the whole taut interval.
    void Tether(Strand& chain, float scale, V Link::* field)
    {
        size_t start = 0;
        while (start + 1 < chain.size())
        {
            size_t end = start;
            float total = 0.f;
            do
            {
                ++end;
                total += glm::distance(chain[end].center, chain[end-1].center) * scale;
            } while (end + 1 < chain.size() && chain[end].invMass);
            const bool reverse = chain[start].invMass && !chain[end].invMass;
            const bool both = !chain[start].invMass && !chain[end].invMass;
            const V finish = chain[end].*field;
            const float span = glm::distance(finish, chain[start].*field);
            const float stretch = both ? (std::max)(1.f, span / (std::max)(total, 1.e-6f)) : 1.f;
            float remaining = total * stretch;
            for (size_t k = 1; k <= end - start; ++k)
            {
                const size_t i = reverse ? end - k : start + k;
                const size_t j = reverse ? i + 1 : i - 1;
                if (!chain[i].invMass) { continue; }
                const V p = chain[j].*field;
                const float pitch = glm::distance(chain[j].center, chain[i].center) * scale * stretch;
                remaining -= pitch;
                auto& x = chain[i].*field;
                V step = Limit(x - p, pitch);
                if (both && glm::distance(p + step, finish) > remaining)
                {
                    const float d = glm::distance(finish, p);
                    if (d < 1.e-6f) { step = Limit(step, remaining); }
                    else
                    {
                        const V axis = (finish - p) / d;
                        const float along = glm::clamp((d*d + pitch*pitch - remaining*remaining) / (2.f*d), -pitch, pitch);
                        const V side = step - axis * glm::dot(step, axis);
                        step = along * axis + Limit(side, std::sqrt((std::max)(0.f, pitch*pitch - along*along)));
                    }
                }
                x = p + step;
            }
            start = end;
        }
    }

    void Simulate(Strand& chain, float dt, float scale)
    {
        const int steps = std::clamp(int(std::ceil(dt * 240.f - .001f)), 1, 24);
        const float h = dt / steps, alpha = 8.e-8f / (h * h);
        for (int step = 1; step <= steps; ++step)
        {
            for (auto& a : chain)
            {
                a.oldPosition = a.position;
                a.oldSpin = a.spin;
                a.lambda = V(0.f);
                a.goal = glm::mix(a.lastGoal, a.target, float(step) / steps);
                if (!a.invMass) { a.position = a.goal; a.spin = Identity; continue; }
                const V drive = (a.target - a.lastGoal) / dt;
                const float omega = glm::clamp(15.f + 4.f / std::sqrt(a.mass) + 55.f * (1.f - a.mobility), 15.f, 90.f);
                const float decay = std::exp(-2.f * a.damping * omega * h);
                const V force = V(0.f, -3.1f, 0.f) * a.mobility + omega * omega * (a.goal - drive * h - a.position);
                a.position += h * (drive + (a.velocity - drive + h * force) * decay);
                a.spin = Rotate(a.spin, h * decay * (a.angular - 2.f * h * omega * omega * V(a.spin.x,a.spin.y,a.spin.z)));
            }
            for (int pass = 0; pass < 6; ++pass)
            {
                for (size_t k = 1; k < chain.size(); ++k)
                {
                    const size_t i = (pass & 1) ? chain.size() - k : k;
                    Joint(chain[i - 1], chain[i], alpha);
                }
                if (pass == 1 || pass == 4) { SelfContact(chain, scale); }
                for (auto& a : chain)
                {
                    if (!a.invMass) { continue; }
                    if (a.spin.w < 0.f) { a.spin = -a.spin; }
                    const float theta = .5f * a.angle * a.mobility;
                    if (a.spin.w < std::cos(theta))
                    {
                        const V axis(a.spin.x, a.spin.y, a.spin.z);
                        a.spin = Q(std::cos(theta), Limit(axis, std::sin(theta)));
                    }
                    // Bounded travel prevents an invalid animation discontinuity
                    // from sending a detached island out of its local envelope.
                    a.position = a.goal + Limit(a.position - a.goal, 3.5f * a.pitch * scale * a.mobility);
                }
            }
            Tether(chain, scale, &Link::position);
            for (auto& a : chain)
            {
                const Q q = a.spin * glm::conjugate(a.oldSpin);
                a.angular = Limit(V(q.x, q.y, q.z) * ((q.w < 0.f ? -2.f : 2.f) / h), 50.f);
                a.velocity = Limit((a.position - a.oldPosition) / h, 25.f);
            }
        }
    }

    struct Group
    {
        Id surface = Missing, outline = Missing;
        bool outlineOnly = false, ready = false;
        PhysicsPaint paint;
        std::vector<Strand> strands;
        std::vector<Id> blocks;
    };

    std::string Slot(const MeshAsset& mesh, Id section)
    {
        const auto& info = mesh.info;
        if (section >= info.sectionSlots.size() || info.sectionSlots[section] >= info.slots.size()) { return {}; }
        auto name = info.slots[info.sectionSlots[section]].name;
        for (char& ch : name) { ch = char(std::tolower(static_cast<unsigned char>(ch))); }
        return name;
    }
}

namespace MIKU
{
    struct ChainDynamics::State
    {
        std::map<std::uint32_t, ChainDetail::Group> groups;
    };
    ChainDynamics::ChainDynamics() = default;
    ChainDynamics::~ChainDynamics() = default;
    ChainDynamics::ChainDynamics(ChainDynamics&&) noexcept = default;
    ChainDynamics& ChainDynamics::operator=(ChainDynamics&&) noexcept = default;

    bool ChainDynamics::Layout(const MeshAsset& mesh, std::uint32_t surface, std::vector<float>& pins,
                               std::vector<Path>* paths)
    {
        pins.clear();
        if (paths) { paths->clear(); }
        const auto strands = ChainDetail::Discover(mesh, surface);
        if (strands.empty()) { return false; }
        const auto& part = mesh.sections[surface];
        pins.assign(part.vertexCount, -1.f);
        for (const auto& chain : strands)
        {
            if (paths) { paths->emplace_back(); }
            for (const auto& link : chain)
            {
                if (paths) { paths->back().push_back(link.points); }
                for (auto i : link.corners) { pins[i - part.firstVertex] = 1.f - link.mobility; }
            }
        }
        return true;
    }

    bool ChainDynamics::Enabled(const SkeletalMeshComponent& owner)
    {
        const auto live = [](const auto& s) { return s.enabled && s.chainDynamics; };
        return live(owner.secondaryMotion) || std::any_of(owner.sectionPhysics.begin(), owner.sectionPhysics.end(),
            [&](const auto& item) { return live(item.second.settings); });
    }

    bool ChainDynamics::Configure(const MeshAsset& mesh, const SkeletalMeshComponent& owner,
                                  const SectionPhysicsProfile* profile)
    {
        using namespace ChainDetail;
        const auto& defaults = owner.secondaryMotion;
        if (!Enabled(owner))
        {
            const bool changed = Active();
            state.reset();
            return changed;
        }
        bool changed = false;
        std::set<Id> retained;
        for (Id i = 0; i < mesh.sections.size(); ++i)
        {
            const auto name = Slot(mesh, i);
            if (mesh.sections[i].outlineOnly || (name.size() >= 7 && name.compare(name.size()-7, 7, "outline") == 0))
            { continue; }
            bool inferred = name.find("chain") != std::string::npos;
            Id line = Missing;
            if (profile)
            {
                for (const auto& piece : profile->sections)
                {
                    if (piece.surface != i) { continue; }
                    inferred |= piece.role == ClothRole::Skirt || piece.role == ClothRole::Train;
                    line = piece.outline;
                }
            }
            const auto local = owner.sectionPhysics.find(i);
            if (!inferred && local == owner.sectionPhysics.end() && owner.sectionPhysics.empty() &&
                !defaults.physicsPaint.count(i)) { continue; }
            if (line == Missing && !name.empty())
            {
                for (Id j = 0; j < mesh.sections.size(); ++j)
                {
                    if (Slot(mesh, j) == name + "outline" && mesh.sections[i].vertexCount == mesh.sections[j].vertexCount)
                    { line = j; break; }
                }
            }
            if (local != owner.sectionPhysics.end() && local->second.outline < mesh.sections.size())
            { line = local->second.outline; }
            const bool linked = line != Missing && owner.sectionPhysics.count(line) == 0 &&
                                (local == owner.sectionPhysics.end() || local->second.outline == line);
            const auto add = [&](Id id, bool outlineOnly) {
                const auto& settings = owner.PhysicsSettings(id);
                if (!settings.enabled || !settings.chainDynamics) { return; }
                const auto it = settings.physicsPaint.find(i);
                const bool painted = it != settings.physicsPaint.end() && it->second.kind == PhysicsKind::Chain;
                const bool explicitSection = owner.sectionPhysics.count(id) && !defaults.chainDynamics;
                if (!painted && !(inferred || explicitSection)) { return; }
                const PhysicsPaint empty;
                const auto& paint = painted ? it->second : empty;
                const Id outline = outlineOnly || linked ? line : Missing;
                if (!state) { state = std::make_unique<State>(); }
                retained.insert(id);
                auto& group = state->groups[id];
                if (group.surface == i && group.outline == outline && group.outlineOnly == outlineOnly && group.paint == paint)
                { return; }
                changed = true;
                group = {};
                group.surface = i;
                group.outline = outline;
                group.outlineOnly = outlineOnly;
                group.paint = paint;
                if (painted && (!ValidPhysicsPaint(paint) || PhysicsTopology(mesh, i) != paint.topology ||
                                paint.VertexCount() != mesh.sections[i].vertexCount)) { return; }
                group.strands = Discover(mesh, i, outline, outlineOnly, painted ? &paint : nullptr);
                std::set<Id> used;
                for (const auto& chain : group.strands)
                for (const auto& link : chain)
                for (Id corner : link.corners) { used.insert(corner / MeshSkinning::VerticesPerBlock); }
                group.blocks.assign(used.begin(), used.end());
            };
            add(i, false);
            if (line != Missing && !linked) { add(line, true); }
        }
        if (state)
        {
            auto& groups = state->groups;
            for (auto it = groups.begin(); it != groups.end();)
            {
                if (retained.count(it->first)) { ++it; }
                else { changed = true; it = groups.erase(it); }
            }
            if (groups.empty()) { state.reset(); }
        }
        return changed;
    }

    void ChainDynamics::Apply(SkeletalMeshPose& pose, const glm::mat4& model, float dt, std::vector<std::uint32_t>& dirty)
    {
        using namespace ChainDetail;
        if (!state || !pose.asset || !pose.asset->skin) { return; }
        const M basis(model);
        const float scale = glm::length(basis[1]);
        if (!(std::abs(glm::determinant(basis)) > 1.e-10f) || !(scale > .0001f))
        {
            for (auto& [id, group] : state->groups) { group.ready = false; }
            return;
        }
        const M inverse = glm::inverse(basis);
        const V origin(model[3]);
        const auto& bind = pose.asset->skin->bindVertices;
        for (auto& [id, group] : state->groups)
        {
            bool edited = false;
            for (auto& strand : group.strands)
            {
                bool reset = !group.ready || dt < 0.f || dt > .1f;
                for (auto& a : strand)
                {
                    a.target = basis * Center(a, pose.vertices) + origin;
                    reset |= Sqr(a.target - a.lastGoal) > .16f * scale * scale;
                    a.invInertia = a.invMass / (.25f * scale * scale * a.pitch * a.pitch);
                }
                Tether(strand, scale, &Link::target);
                if (!reset && dt > 1.e-6f) { Simulate(strand, dt, scale); }
                for (auto& a : strand)
                {
                    if (reset || !std::isfinite(Sqr(a.position) + glm::dot(a.spin, a.spin)))
                    {
                        a.position = a.target;
                        a.velocity = a.angular = V(0.f);
                        a.spin = Identity;
                    }
                    else if (dt == 0.f) { a.position += a.target - a.lastGoal; }
                    a.lastGoal = a.target;
                    if (!a.invMass || reset) { continue; }
                    const M frame = Frame(a, pose.vertices) * glm::transpose(a.restFrame);
                    const M rotation = inverse * glm::mat3_cast(a.spin) * basis * frame;
                    const V p = inverse * (a.position - origin);
                    for (Id v : a.corners)
                    {
                        auto& out = pose.vertices[v];
                        out.position = p + rotation * (bind[v].position - a.center);
                        out.normal = rotation * bind[v].normal;
                        out.tangent = glm::vec4(rotation * V(bind[v].tangent), out.tangent.w);
                    }
                    edited = true;
                }
            }
            group.ready = true;
            if (edited) { dirty.insert(dirty.end(), group.blocks.begin(), group.blocks.end()); }
        }
    }
}
