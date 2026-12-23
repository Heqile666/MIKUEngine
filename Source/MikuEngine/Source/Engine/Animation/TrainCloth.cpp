#include "mikupch.h"
#include "TrainCloth.h"
#include "SkeletalMeshPose.h"
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <execution>
#include <iterator>
#include <stdexcept>
#include <unordered_map>

namespace MIKU
{
    namespace
    {
        using Index = std::uint32_t;
        using Vec = glm::vec3;
        using Mat = glm::mat3;
        using Json = nlohmann::json;

        void Require(bool ok, const char* message)
        {
            if (!ok) { throw std::runtime_error(message); }
        }

        Index Unsigned(const Json& v)
        {
            Require(v.is_number_unsigned() && v.get<std::uint64_t>() <= UINT32_MAX, "invalid unsigned integer");
            return v.get<Index>();
        }

        float Square(const Vec& v) { return glm::dot(v, v); }

        Vec Limited(const Vec& v, float limit)
        {
            const float s = Square(v);
            return s > limit * limit ? v * (limit / std::sqrt(s)) : v;
        }

        // Nearest point in the displacement sphere above a local support plane.
        // If the two sets do not intersect, respect the authored travel limit.
        Vec Supported(const Vec& shift, float limit, float minimumY)
        {
            Vec v = Limited(shift, limit);
            if (v.y >= minimumY) { return v; }
            const float y = (std::min)(minimumY, limit);
            const float horizontal = std::sqrt((std::max)(0.f, limit * limit - y * y));
            return Vec(0.f, y, 0.f) + Limited(Vec(v.x, 0.f, v.z), horizontal);
        }

        Vec Closest(const Vec& p, const Vec& a, const Vec& b)
        {
            const Vec ab = b - a;
            const float t = glm::dot(p - a, ab) / (std::max)(Square(ab), 1.e-12f);
            return a + glm::clamp(t, 0.f, 1.f) * ab;
        }

        // Barycentric coordinates of the closest point, including the three sectors
        // beyond the edges. Search is confined to one connected garment panel.
        Vec Barycentric(const Vec& p, const Vec& a, const Vec& b, const Vec& c)
        {
            const Vec u = b - a, v = c - a, n = glm::cross(u, v);
            const float y = glm::dot(n, glm::cross(p - a, v)) / Square(n);
            const float z = glm::dot(n, glm::cross(u, p - a)) / Square(n);
            if (y >= 0 && z >= 0 && y + z <= 1.f) { return {1.f - y - z, y, z}; }
            const std::array<Vec, 3> corners{a, b, c};
            Vec result{};
            float best = FLT_MAX;
            for (int i = 0; i < 3; ++i)
            {
                const int j = (i + 1) % 3;
                const Vec delta = corners[j] - corners[i];
                const float t = glm::clamp(glm::dot(p - corners[i], delta) / Square(delta), 0.f, 1.f);
                const float d = Square(p - corners[i] - delta * t);
                if (d >= best) { continue; }
                best = d;
                result = Vec{};
                result[i] = 1.f - t;
                result[j] = t;
            }
            return result;
        }

        // Keep captured folds, tangent handedness and authored smooth normals when a
        // proxy triangle swings. Do not rotate detail through a collapsed or flipped face.
        Mat FrameDelta(const Vec& u, const Vec& v, const Vec& nextU, const Vec& nextV)
        {
            const Vec a = glm::cross(u, v), b = glm::cross(nextU, nextV);
            if (Square(a) < 1.e-14f || Square(b) < 1.e-14f || glm::dot(a, b) <= 0.f) { return Mat(1.f); }
            const Vec n = glm::normalize(a), m = glm::normalize(b);
            const Vec t = glm::normalize(u), s = glm::normalize(nextU);
            const float alignment = (std::min)(glm::dot(n, m), glm::dot(t, s));
            if (alignment <= 0.f) { return Mat(1.f); }
            const Mat rotation = Mat(s, glm::cross(m, s), m) * glm::transpose(Mat(t, glm::cross(n, t), n));
            if (alignment >= .7f) { return rotation; }
            // Fade high-frequency detail across a deep fold. Dropping straight to
            // the identity at the threshold makes hem normals pop during landing.
            const glm::quat q = glm::slerp(glm::quat(1.f, 0.f, 0.f, 0.f), glm::quat_cast(rotation),
                                           glm::smoothstep(0.f, .7f, alignment));
            return glm::mat3_cast(glm::normalize(q));
        }

        struct Particle
        {
            Index vertex;
            float mobility;
            Index pin, panel;
            float rate = 1.f;
            Vec anchor{}, travel{}, target{}, offset{}, velocity{}, predicted{}, normal{}, contact{};
            bool hit = false;
        };

        struct ShellNode
        {
            Index above = 0;
            float mass = 0.f, arc = 0.f, length = 0.f, span = 0.f;
            Vec proposal{}, wave{};
        };

        struct Link
        {
            Index a, b;
            float compliance;
            float rest = 0.f, lambda = 0.f;
        };

        struct Triangle { Index a, b, c; };
        struct Bend
        {
            Index a, b, c;
            float weight, compliance;
            Vec lambda{};
        };
        struct Pair { Index a, b; };
        struct PointBinding { Index corner, face; Vec bary; float mask; };
        struct Corner { Index vertex, binding; };
        struct Block { Index index, first, end; };
        struct Capsule { Vec a, b; float radius; Index joint, end; };
        struct CapsuleFit
        {
            Index joint, end;
            std::vector<float> overlap;
        };
        struct Reaction
        {
            Vec sum{};
            Index count = 0;
            std::vector<Vec> corrections;
        };

        // All shell energies use metres, kilograms and seconds. Each triangle
        // has two yarn directions from the rectangular material lattice, even
        // when the authored fold in 3D is neither flat nor orthogonal.
        enum class TermKind { Warp, Weft, Shear, Hinge };
        struct ShellTerm
        {
            TermKind kind;
            std::array<Index, 4> p;
            float k, rest = 0.f, lambda = 0.f;
            int Count() const { return kind == TermKind::Hinge ? 4 : kind == TermKind::Shear ? 3 : 2; }
        };
        struct Incident { Index term; int slot; };
        struct Differential
        {
            Vec g[4]{};
            float value = 0.f;
        };

        // Signed dihedral of the two faces (a,b,c) and (b,a,d). The
        // translational and rotational null spaces are preserved exactly by
        // distributing the opposite vertex gradients along the shared edge.
        template<bool Rest>
        Differential Evaluate(const ShellTerm& t, const std::vector<Particle>& nodes)
        {
            Differential d;
            const auto x = [&](int i) {
                const auto& n = nodes[t.p[i]];
                return Rest ? n.target : n.predicted;
            };
            const Vec e = x(1) - x(0);
            const float ee = Square(e);
            if (ee < 1.e-12f) { return d; }
            const float len = std::sqrt(ee);
            if (t.Count() == 2)
            {
                d.value = len;
                d.g[1] = e / len;
                d.g[0] = -d.g[1];
                return d;
            }
            const Vec u = x(2) - x(0);
            if (t.kind == TermKind::Shear)
            {
                const float l = glm::length(u);
                if (l < 1.e-6f) { return d; }
                const Vec a = e / len, b = u / l;
                d.value = glm::dot(a, b);
                d.g[1] = (b - a * d.value) / len;
                d.g[2] = (a - b * d.value) / l;
                d.g[0] = -d.g[1] - d.g[2];
                return d;
            }
            const Vec v = x(3) - x(0);
            const Vec n = glm::cross(e, u), m = glm::cross(v, e);
            const float nn = Square(n), mm = Square(m);
            if ((std::min)(nn, mm) < ee * 1.e-9f) { return d; }
            d.value = std::atan2(glm::dot(e, glm::cross(n, m)) / len, glm::dot(n, m));
            d.g[2] = (-len / nn) * n;
            d.g[3] = (-len / mm) * m;
            d.g[1] = -(glm::dot(e, u) * d.g[2] + glm::dot(e, v) * d.g[3]) / ee;
            d.g[0] = -d.g[1] - d.g[2] - d.g[3];
            return d;
        }

        float Strain(const ShellTerm& t, float value)
        {
            float r = value - t.rest;
            if (t.kind == TermKind::Hinge)
            {
                if (r > 3.14159265f) { r -= 6.28318531f; }
                if (r < -3.14159265f) { r += 6.28318531f; }
            }
            return r;
        }

        float Modulus(const ShellTerm& t, float r)
        {
            // Compression buckles yarns more readily than extension stretches
            // them. Beyond the fold threshold the bending moment softens.
            if (t.Count() == 2 && r < 0.f) { return t.k * .12f; }
            if (t.kind == TermKind::Hinge && std::abs(r) > .35f)
            { return t.k * (.22f + .78f * .35f / std::abs(r)); }
            return t.k;
        }

        struct Shell
        {
            std::vector<ShellNode> points;
            std::vector<ShellTerm> terms;
            std::vector<std::vector<Incident>> incident;

            struct Layer { Index point; Triangle face; float side, thickness; };
            std::vector<Layer> layers;

            // Broad phase on the current configuration, not a fixed list of
            // neighbouring particles. A vertex can slide between two triangles
            // and make contact with a different panel on the next step.
            void FindLayers(const std::vector<Particle>& nodes, const std::vector<Triangle>& faces, float thickness)
            {
                layers.clear();
                std::vector<Index> byHeight;
                byHeight.reserve(nodes.size());
                for (Index j = 0; j < nodes.size(); ++j) { byHeight.push_back(j); }
                std::sort(byHeight.begin(), byHeight.end(), [&](Index a, Index b) {
                    return nodes[a].predicted.y < nodes[b].predicted.y;
                });
                const Vec margin(.025f + thickness);
                for (const auto& f : faces)
                {
                    const auto& a = nodes[f.a];
                    const auto& b = nodes[f.b];
                    const auto& c = nodes[f.c];
                    const Vec low = glm::min(a.predicted, glm::min(b.predicted, c.predicted)) - margin;
                    const Vec high = glm::max(a.predicted, glm::max(b.predicted, c.predicted)) + margin;
                    const Vec raw = glm::cross(b.target - a.target, c.target - a.target);
                    if (Square(raw) < 1.e-14f) { continue; }
                    const Vec normal = glm::normalize(raw);
                    auto it = std::lower_bound(byHeight.begin(), byHeight.end(), low.y,
                        [&](Index k, float h) { return nodes[k].predicted.y < h; });
                    for (; it != byHeight.end(); ++it)
                    {
                        const auto& point = nodes[*it];
                        const auto p = point.predicted;
                        if (p.y > high.y) { break; }
                        if (a.panel == point.panel || p.x < low.x || p.x > high.x || p.z < low.z || p.z > high.z)
                        { continue; }
                        const float side = glm::dot(normal, point.target - a.target);
                        if (std::abs(side) < .0002f) { continue; }
                        layers.push_back({*it, f, side > 0.f ? 1.f : -1.f, (std::min)(std::abs(side), thickness)});
                    }
                }
            }

            void Separate(std::vector<Particle>& nodes) const
            {
                for (const auto& layer : layers)
                {
                    const auto& f = layer.face;
                    auto& p = nodes[layer.point];
                    auto& a = nodes[f.a];
                    auto& b = nodes[f.b];
                    auto& c = nodes[f.c];
                    const Vec u = b.predicted - a.predicted, v = c.predicted - a.predicted;
                    const Vec n = glm::cross(u, v);
                    const float n2 = Square(n);
                    if (n2 < 1.e-14f) { continue; }
                    const Vec axis = (layer.side / std::sqrt(n2)) * n;
                    const Vec r = p.predicted - a.predicted;
                    const float gap = glm::dot(r, axis);
                    if (gap >= layer.thickness || gap < -.025f) { continue; }
                    const float y = glm::dot(n, glm::cross(r, v)) / n2;
                    const float z = glm::dot(n, glm::cross(u, r)) / n2;
                    const float x = 1.f - y - z;
                    if ((std::min)({x, y, z}) < 0.f) { continue; }
                    const float den = p.mobility + a.mobility * x*x + b.mobility * y*y + c.mobility * z*z;
                    if (den < 1.e-5f) { continue; }
                    const Vec delta = axis * ((std::min)(.008f, layer.thickness - gap) / den);
                    p.predicted += p.mobility * delta;
                    a.predicted -= a.mobility * x * delta;
                    b.predicted -= b.mobility * y * delta;
                    c.predicted -= c.mobility * z * delta;
                    p.contact += axis;
                    a.contact -= x * axis;
                    b.contact -= y * axis;
                    c.contact -= z * axis;
                    p.hit = a.hit = b.hit = c.hit = true;
                }
            }

            void Build(const std::vector<Particle>& nodes, const std::vector<Triangle>& faces,
                       const MeshSkinning& skin)
            {
                const auto x = [&](Index i) { return skin.bindVertices[nodes[i].vertex].position; };
                points.resize(nodes.size());
                incident.resize(nodes.size());
                const auto add = [&](const ShellTerm& t)
                {
                    const auto index = static_cast<Index>(terms.size());
                    for (int j = 0; j < t.Count(); ++j)
                    { incident[t.p[j]].push_back({index, j}); }
                    terms.push_back(t);
                };
                // Each incident triangle contributes its tributary area to
                // the yarn spring. Merge the two half springs on interior edges.
                struct EdgeInfo { Index opposite; float area; };
                std::unordered_map<std::uint64_t, EdgeInfo> edges;
                std::unordered_map<std::uint64_t, Index> yarns;
                const auto key = [](Index i, Index j) {
                    return (std::uint64_t((std::min)(i,j)) << 32) | (std::max)(i,j);
                };
                for (size_t i = 0; i < faces.size(); ++i)
                {
                    const auto f = faces[i];
                    const float area = .5f * glm::length(glm::cross(x(f.b) - x(f.a), x(f.c) - x(f.a)));
                    const Index a = i % 2 ? f.c : f.b;
                    const Index b = i % 2 ? f.a : f.c;
                    const Index c = i % 2 ? f.b : f.a;
                    // Areal density 155 g/m². Integrate warp, weft and
                    // angular shear separately over each material triangle.
                    for (const auto j : {a, b, c}) { points[j].mass += .155f * area / 3.f; }
                    const auto yarn = [&](Index end, TermKind kind, float modulus)
                    {
                        const float l2 = (std::max)(Square(x(a) - x(end)), 1.e-9f);
                        const float k = glm::clamp(modulus * area / l2, .25f, 350.f);
                        auto entry = yarns.emplace(key(a, end), static_cast<Index>(terms.size()));
                        if (entry.second) { add({kind, {a, end}, k}); }
                        else { terms[entry.first->second].k += k; }
                    };
                    yarn(b, TermKind::Warp, 205.f);
                    yarn(c, TermKind::Weft, 92.f);
                    add({TermKind::Shear, {a, b, c}, 10.f * area});
                    const auto hinge = [&](Index l, Index r, Index p)
                    {
                        const auto entry = edges.emplace(key(l, r), EdgeInfo{p, area});
                        if (entry.second) { return; }
                        const auto other = entry.first->second;
                        const float aspect = Square(x(l) - x(r)) / (area + other.area);
                        const bool crosswise = nodes[l].pin != nodes[r].pin;
                        const float rigidity = crosswise ? .000067f : .000145f;
                        add({TermKind::Hinge, {l, r, p, other.opposite}, rigidity * glm::clamp(aspect, .04f, 12.f)});
                    };
                    hinge(f.a, f.b, f.c);
                    hinge(f.b, f.c, f.a);
                    hinge(f.c, f.a, f.b);
                }
                std::vector<Index> previous(nodes.size());
                for (Index i = 0; i < nodes.size(); ++i)
                {
                    auto& v = points[i];
                    const auto pin = nodes[i].pin;
                    if (pin != i)
                    {
                        v.above = previous[pin];
                        v.span = glm::distance(x(i), x(v.above));
                        v.arc = points[v.above].arc + v.span;
                    }
                    previous[pin] = i;
                    // The finest slivers at the tip should not control dt.
                    v.mass = (std::max)(v.mass, .00009f);
                }
                for (Index i = 0; i < nodes.size(); ++i)
                { points[i].length = (std::max)(.001f, points[previous[nodes[i].pin]].arc); }
            }

            void Begin(const std::vector<Particle>& nodes)
            {
                for (auto& t : terms)
                {
                    t.rest = Evaluate<true>(t, nodes).value;
                    t.lambda = 0.f;
                }
            }

            void XPBD(std::vector<Particle>& nodes, float dt)
            {
                for (auto& t : terms)
                {
                    const Differential d = Evaluate<false>(t, nodes);
                    const float r = Strain(t, d.value);
                    const float alpha = 1.f / (Modulus(t, r) * dt * dt);
                    float den = alpha;
                    float w[4]{};
                    for (int j = 0; j < t.Count(); ++j)
                    {
                        const auto p = t.p[j];
                        w[j] = nodes[p].mobility ? 1.f / points[p].mass : 0.f;
                        den += w[j] * Square(d.g[j]);
                    }
                    const float dl = -(r + alpha * t.lambda) / den;
                    t.lambda += dl;
                    for (int j = 0; j < t.Count(); ++j)
                    { nodes[t.p[j]].predicted += (dl * w[j]) * d.g[j]; }
                }
            }

            // Vertex Block Descent on the implicit Euler energy. Re-evaluate
            // incident terms after every neighbour update. Use exact tensile
            // Hessians, dropping negative transverse eigenvalues in compression,
            // and a positive Gauss-Newton block for shear and dihedral terms.
            void VBD(std::vector<Particle>& nodes, float dt, bool reverse) const
            {
                for (size_t order = 0; order < nodes.size(); ++order)
                {
                    const size_t i = reverse ? nodes.size() - 1 - order : order;
                    auto& n = nodes[i];
                    if (!n.mobility) { continue; }
                    const auto& p = points[i];
                    const float inertia = p.mass / (dt * dt);
                    Vec gradient = inertia * (n.predicted - p.proposal);
                    Mat hessian(inertia);
                    for (const auto& e : incident[i])
                    {
                        const auto& t = terms[e.term];
                        const auto d = Evaluate<false>(t, nodes);
                        const float r = Strain(t, d.value);
                        const float k = Modulus(t, r);
                        const Vec g = d.g[e.slot];
                        gradient += (k * r) * g;
                        const Mat outer = glm::outerProduct(g, g);
                        hessian += k * outer;
                        if (t.Count() == 2 && r > 0.f && d.value > 1.e-6f)
                        { hessian += (k * r / d.value) * (Mat(1.f) - outer); }
                    }
                    n.predicted -= Limited(glm::inverse(hessian) * gradient, .025f);
                }
            }
        };

        // Bending acts on the curvature added to the authored folds, independently
        // of the tensile constraints. The two spans need not have the same length.
        void SolveBend(std::vector<Particle>& nodes, Bend& bend, float dt)
        {
            auto& a = nodes[bend.a];
            auto& b = nodes[bend.b];
            auto& c = nodes[bend.c];
            const float u = 1.f - bend.weight, v = bend.weight;
            const Vec curvature = (b.predicted - b.target) - u * (a.predicted - a.target) - v * (c.predicted - c.target);
            const float alpha = bend.compliance / (dt * dt);
            const Vec dl = (-curvature - alpha * bend.lambda) /
                (b.mobility + u * u * a.mobility + v * v * c.mobility + alpha);
            bend.lambda += dl;
            a.predicted -= u * a.mobility * dl;
            b.predicted += b.mobility * dl;
            c.predicted -= v * c.mobility * dl;
        }

        void KeepFaceOrientation(std::vector<Particle>& nodes, const Triangle& f)
        {
            auto& a = nodes[f.a];
            auto& b = nodes[f.b];
            auto& c = nodes[f.c];
            const Vec normal = glm::cross(b.target - a.target, c.target - a.target);
            const Vec u = b.predicted - a.predicted, v = c.predicted - a.predicted;
            const float deficit = .18f * Square(normal) - glm::dot(normal, glm::cross(u, v));
            if (!(deficit > 0.f)) { return; }
            const Vec gb = glm::cross(v, normal), gc = glm::cross(normal, u), ga = -gb - gc;
            const float den = a.mobility * Square(ga) + b.mobility * Square(gb) + c.mobility * Square(gc);
            if (!(den > 1.e-16f)) { return; }
            const float dl = deficit / den;
            a.predicted += dl * a.mobility * ga;
            b.predicted += dl * b.mobility * gb;
            c.predicted += dl * c.mobility * gc;
        }

        void SeparateLayers(Particle& a, Particle& b)
        {
            const Vec span = b.target - a.target;
            const float length = glm::length(span);
            if (!(length > 1.e-5f && length < .08f)) { return; }
            const Vec axis = span / length;
            const Vec delta = b.predicted - a.predicted;
            const float along = glm::dot(delta, axis);
            const float gap = (std::min)(.005f, length);
            if (along >= gap || Square(delta - along * axis) > .025f * .025f) { return; }
            const Vec shift = axis * ((gap - along) / (a.mobility + b.mobility));
            a.predicted -= a.mobility * shift;
            b.predicted += b.mobility * shift;
            a.contact -= axis;
            b.contact += axis;
            a.hit = b.hit = true;
        }
    }

    struct TrainCloth::Data
    {
        const MeshSkinning* skin = nullptr;
        MotionTuning tuning;
        MotionSolver solver = MotionSolver::Legacy;
        Shell shell;
        std::vector<Reaction> reactions;
        float floorHeight = -FLT_MAX;
        Index mask = 0;
        std::vector<Particle> nodes;
        std::vector<Triangle> triangles;
        std::vector<Link> links;
        std::vector<Bend> bends;
        std::vector<Pair> neighbours;
        std::vector<bool> influences;
        std::vector<PointBinding> bindings;
        std::vector<Corner> corners;
        std::vector<Block> blocks;
        std::vector<Capsule> capsules;
        std::vector<CapsuleFit> fits;
        Mat previousWorld{1.f};
        bool seeded = false;
    };

    TrainCloth::TrainCloth() = default;
    TrainCloth::~TrainCloth() = default;
    TrainCloth::TrainCloth(TrainCloth&&) noexcept = default;
    TrainCloth& TrainCloth::operator=(TrainCloth&&) noexcept = default;

    std::uint32_t TrainCloth::NodeCount() const { return data ? static_cast<Index>(data->nodes.size()) : 0; }
    bool TrainCloth::InfluencedBy(std::uint32_t joint) const
    {
        return data && joint < data->influences.size() && data->influences[joint];
    }

    glm::vec3 TrainCloth::ContactReaction(std::uint32_t joint) const
    {
        if (!data || !data->seeded || joint >= data->reactions.size()) { return Vec{}; }
        const auto& r = data->reactions[joint];
        return r.count ? r.sum / float(r.count) : Vec{};
    }

    void TrainCloth::Bind(const MeshAsset& mesh, const Json& preset, const MotionTuning& tuning, MotionSolver solver)
    {
        data.reset();
        if (!tuning.enabled || !tuning.weight || tuning.mode == MotionMode::Animation) { return; }
        Require(mesh.skin && ValidMotionTuning(tuning), "invalid mesh or tuning");
        const auto& skin = *mesh.skin;
        auto tmp = std::make_unique<Data>();
        tmp->skin = &skin;
        tmp->mask = Unsigned(preset.at("mask"));
        tmp->tuning = tuning;
        Require(solver == MotionSolver::Legacy || solver == MotionSolver::XPBD || solver == MotionSolver::VBD,
                "unknown cloth solver");
        tmp->solver = solver;
        tmp->reactions.resize(skin.skeleton.bones.size());
        if (preset.contains("floorHeight"))
        {
            const float height = preset.at("floorHeight").get<float>();
            Require(std::isfinite(height), "invalid local cloth floor");
            tmp->floorHeight = height + .5f * tuning.limits.y;
        }
        tmp->influences.resize(skin.skeleton.bones.size());
        const auto section = [&](const char* key)
        {
            const auto slot = mesh.info.FindSlot(preset.at(key).get<std::string>());
            Require(slot && mesh.info.sectionSlots.size() == mesh.sections.size() &&
                    skin.sourceCorners.size() == mesh.sections.size(), "missing cloth slot");
            const auto pos = std::find(mesh.info.sectionSlots.begin(), mesh.info.sectionSlots.end(), *slot);
            Require(pos != mesh.info.sectionSlots.end() &&
                    std::find(pos + 1, mesh.info.sectionSlots.end(), *slot) == mesh.info.sectionSlots.end(),
                    "missing or ambiguous cloth section");
            const size_t i = pos - mesh.info.sectionSlots.begin();
            Require(skin.sourceCorners[i] && skin.sourceCorners[i]->indices.size() == mesh.sections[i].vertexCount,
                    "missing mikuSourceCorners metadata");
            return i;
        };
        const auto surface = section("surface"), outline = section("outline");
        const auto& base = *skin.sourceCorners[surface];
        const auto& line = *skin.sourceCorners[outline];
        Require(surface != outline && base.node == line.node && base.position == line.position, "unrelated outline stream");
        std::unordered_map<Index, Index> first, bound;
        Index signature = 2166136261u;
        const auto hash = [&](Index v) { signature = (signature ^ v) * 16777619u; };
        for (const auto s : {surface, outline})
        {
            const auto& indices = skin.sourceCorners[s]->indices;
            for (Index i = 0; i < indices.size(); ++i)
            {
                const auto vertex = mesh.sections[s].firstVertex + i;
                Require(vertex < skin.bindVertices.size(), "invalid expanded corner");
                const Vec p = skin.bindVertices[vertex].position;
                hash(indices[i]);
                for (int k = 0; k < 3; ++k)
                {
                    Require(std::abs(p[k]) < 1.e5f, "invalid bind position");
                    hash(static_cast<Index>(static_cast<int>(double(p[k]) * 10000.)));
                }
                if (s == surface) { first.emplace(indices[i], vertex); }
                else { Require(first.count(indices[i]) != 0, "outline has no matching surface corner"); }
            }
        }
        Require(signature == Unsigned(preset.at("signature")), "stale cloth proxy, rerun BuildTrainCloth.py");
        const auto& panels = preset.at("panels");
        const float pin = preset.at("pinHeight").get<float>();
        Require(panels.is_array() && !panels.empty() && std::isfinite(pin), "invalid panels");
        const auto position = [&](Index i) { return skin.bindVertices[tmp->nodes[i].vertex].position; };
        Index panelId = 0;
        for (const auto& panel : panels)
        {
            ++panelId;
            const auto& rows = panel.at("rows");
            const auto middle = panel.find("midpoints");
            const Index columns = middle == panel.end() ? 3u : 5u;
            Require(rows.is_array() && rows.size() >= 2 && rows.size() <= 64 &&
                    tmp->nodes.size() + columns * rows.size() <= 2048, "invalid proxy size");
            Require(columns == 3 || (middle->is_array() && middle->size() == rows.size()), "invalid midpoints");
            const auto top = static_cast<Index>(tmp->nodes.size());
            const auto start = static_cast<Index>(tmp->triangles.size());
            const auto edge = [&](Index a, Index b, float compliance)
            { tmp->links.push_back({a, b, compliance}); };
            const auto bend = [&](Index c, Index stride, float compliance)
            {
                const Index b = c - stride, a = b - stride;
                const float left = glm::distance(position(a), position(b));
                const float right = glm::distance(position(b), position(c));
                Require((std::min)(left, right) > 1.e-5f, "collapsed cloth edge");
                tmp->bends.push_back({a, b, c, left / (left + right), compliance});
            };
            const auto triangle = [&](Index a, Index b, Index c)
            {
                Require(Square(glm::cross(position(b) - position(a), position(c) - position(a))) > 1.e-14f,
                        "degenerate proxy triangle");
                tmp->triangles.push_back({a, b, c});
            };
            for (Index r = 0; r < rows.size(); ++r)
            {
                Require(rows[r].is_array() && rows[r].size() == 3, "invalid proxy row");
                Require(columns == 3 || ((*middle)[r].is_array() && (*middle)[r].size() == 2), "invalid midpoints");
                for (Index c = 0; c < columns; ++c)
                {
                    const auto current = static_cast<Index>(tmp->nodes.size());
                    const auto& corner = columns == 3 ? rows[r][c] :
                        ((c & 1) ? (*middle)[r][c / 2] : rows[r][c / 2]);
                    const auto v = first.at(Unsigned(corner));
                    Require(skin.influences[v].sphericalDeform == UINT32_MAX, "proxy requires linear skinning");
                    for (Index i = 0; i < c; ++i)
                    { Require(tmp->nodes[current - i - 1].vertex != v, "repeated control point"); }
                    const float depth = float(r) / float(rows.size() - 1);
                    tmp->nodes.push_back({v, glm::smoothstep(0.f, .78f, depth), top + c, panelId});
                    if (c) { edge(current - 1, current, .000002f); }
                    if (r) { edge(current - columns, current, .000001f); }
                    if (r >= 2) { bend(current, columns, .0018f); }
                    if (r && c >= 2) { bend(current, 1, .0008f); }
                    if (r && c)
                    {
                        const auto above = current - columns;
                        triangle(above - 1, above, current);
                        triangle(above - 1, current, current - 1);
                        edge(above - 1, current, .000055f);
                        edge(above, current - 1, .000055f);
                    }
                }
            }

            // A longer strip swings more slowly. Use the mean material length
            // across the panel, so adjacent columns do not pull out of phase.
            float length = 0.f;
            for (Index i = top + columns; i < tmp->nodes.size(); ++i)
            { length += glm::distance(position(i), position(i - columns)); }
            length /= float(columns);
            const float rate = glm::clamp(std::sqrt(.8f / (std::max)(.1f, length)), .86f, 1.4f);
            for (Index i = top; i < tmp->nodes.size(); ++i) { tmp->nodes[i].rate = rate; }

            const auto& ranges = panel.at("ranges");
            Require(ranges.is_array() && !ranges.empty(), "missing panel ranges");
            for (const auto& range : ranges)
            {
                Require(range.is_array() && range.size() == 2, "invalid source range");
                const Index low = Unsigned(range[0]), high = Unsigned(range[1]);
                Require(low <= high && high < UINT32_MAX && high - low < first.size(), "invalid panel size");
                for (Index v = low; v <= high; ++v)
                {
                    const Index vertex = first.at(v);
                    const Vec p = skin.bindVertices[vertex].position;
                    if (p.y >= pin) { continue; }
                    const auto& influence = skin.influences[vertex];
                    for (int k = 0; k < 4; ++k)
                    {
                        if (influence.weights[k] > 0.f) { tmp->influences.at(influence.joints[k]) = true; }
                    }
                    float best = FLT_MAX;
                    PointBinding attachment{vertex, 0, {}, glm::smoothstep(0.f, .14f, pin - p.y)};
                    for (Index i = start; i < tmp->triangles.size(); ++i)
                    {
                        const auto face = tmp->triangles[i];
                        const Vec a = position(face.a), b = position(face.b), c = position(face.c);
                        const Vec uvw = Barycentric(p, a, b, c);
                        const float dist = Square(p - (a * uvw.x + b * uvw.y + c * uvw.z));
                        if (dist >= best) { continue; }
                        best = dist;
                        attachment.face = i;
                        attachment.bary = uvw;
                    }
                    Require(best < .15f * .15f && bound.emplace(v, static_cast<Index>(tmp->bindings.size())).second,
                            "overlapping or distant proxy binding");
                    tmp->bindings.push_back(attachment);
                }
            }
        }
        Require(!bound.empty(), "no moving surface points");
        if (solver != MotionSolver::Legacy)
        {
            tmp->shell.Build(tmp->nodes, tmp->triangles, skin);
            for (Index i = 0; i < tmp->nodes.size(); ++i)
            {
                const auto& p = tmp->shell.points[i];
                tmp->nodes[i].mobility = glm::smoothstep(0.f, .48f, p.arc / p.length);
            }
        }
        // Track close layers across panel boundaries. Do not weld the edges:
        // a one-sided normal constraint still lets two panels slide apart.
        for (Index b = 0; b < tmp->nodes.size(); ++b)
        {
            for (Index a = 0; a < b; ++a)
            {
                const auto& l = tmp->nodes[a];
                const auto& r = tmp->nodes[b];
                if (l.panel == r.panel || !(l.mobility + r.mobility)) { continue; }
                if (Square(position(a) - position(b)) < .055f * .055f) { tmp->neighbours.push_back({a, b}); }
            }
        }
        std::array<size_t, 2> sections{surface, outline};
        if (mesh.sections[surface].firstVertex > mesh.sections[outline].firstVertex)
        { std::swap(sections[0], sections[1]); }
        for (const auto s : sections)
        {
            const auto& indices = skin.sourceCorners[s]->indices;
            for (Index i = 0; i < indices.size(); ++i)
            {
                const auto found = bound.find(indices[i]);
                if (found == bound.end()) { continue; }
                const Index vertex = mesh.sections[s].firstVertex + i;
                const Index block = vertex / MeshSkinning::VerticesPerBlock;
                if (tmp->blocks.empty() || tmp->blocks.back().index != block)
                {
                    const auto firstCorner = static_cast<Index>(tmp->corners.size());
                    tmp->blocks.push_back({block, firstCorner, firstCorner});
                }
                ++tmp->blocks.back().end;
                tmp->corners.push_back({vertex, found->second});
            }
        }
        data = std::move(tmp);
    }

    void TrainCloth::Step(const std::vector<glm::mat4>& globals, const glm::mat4& entityToWorld, float dt,
                          const std::vector<MotionCollider>& colliders, SecondaryMotionDebug* debug)
    {
        if (!data) { return; }
        auto& d = *data;
        const auto& skin = *d.skin;
        const bool shell = d.solver != MotionSolver::Legacy;
        for (auto& r : d.reactions)
        {
            if (!r.count) { continue; }
            std::fill(r.corrections.begin(), r.corrections.end(), Vec{});
            r.sum = Vec{};
            r.count = 0;
        }
        const Mat world(entityToWorld);
        if (!(dt >= 0.f && dt <= .1f) || globals.size() != skin.skeleton.bones.size() ||
            !(std::abs(glm::determinant(world)) > 1.e-10f))
        { d.seeded = false; return; }
        const Mat inverse = glm::inverse(world);
        const auto& tune = d.tuning;
        const bool seed = !d.seeded || dt == 0.f;
        const Mat transport = inverse * d.previousWorld;
        d.previousWorld = world;
        for (auto& node : d.nodes)
        {
            const auto& weights = skin.influences[node.vertex];
            const glm::vec4 p(skin.bindVertices[node.vertex].position, 1.f);
            Vec target{};
            for (int k = 0; k < 4; ++k)
            {
                if (weights.weights[k] == 0.f) { continue; }
                const auto j = weights.joints[k];
                target += Vec(globals[j] * (skin.skeleton.bones[j].inverseBind * p)) * weights.weights[k];
            }
            const Vec anchor = Vec(entityToWorld * glm::vec4(target, 1.f));
            if (!std::isfinite(Square(anchor))) { d.seeded = false; return; }
            node.target = target;
            node.normal = node.contact = Vec{};
            node.hit = false;
            if (seed || !node.mobility)
            {
                node.velocity = node.travel = Vec{};
                // A seek can directly enter a crouch. Seed resting contact
                // without converting the initial penetration to a launch speed.
                node.offset = Supported(Vec{}, tune.limits.x * node.mobility, d.floorHeight - target.y);
                node.predicted = target + node.offset;
                node.anchor = anchor;
            }
        }
        d.capsules.clear();
        for (const auto& collider : colliders)
        {
            if (!(collider.mask & d.mask) || collider.a >= globals.size() || collider.b >= globals.size()) { continue; }
            const auto& a = globals[collider.a];
            const auto& b = globals[collider.b];
            float scale = 0.f;
            for (int k = 0; k < 3; ++k)
            { scale = (std::max)({scale, glm::length(Vec(a[k])), glm::length(Vec(b[k]))}); }
            d.capsules.push_back({Vec(a * glm::vec4(collider.offsetA, 1.f)),
                                  Vec(b * glm::vec4(collider.offsetB, 1.f)), collider.radius * scale + tune.limits.y,
                                  collider.a, collider.b});
        }
        d.seeded = true;
        if (seed)
        {
            for (auto& p : d.shell.points) { p.wave = Vec{}; }
            // The authored skirt may already sit inside a conservative body
            // proxy. Preserve exactly that much overlap at reset. A moving
            // thigh can still displace the cloth beyond its initial fit.
            d.fits.clear();
            if (shell)
            {
                for (const auto& capsule : d.capsules)
                {
                    d.fits.push_back({capsule.joint, capsule.end, {}});
                    auto& fit = d.fits.back().overlap;
                    fit.reserve(d.nodes.size());
                    for (const auto& node : d.nodes)
                    {
                        const Vec nearPoint = Closest(node.target, capsule.a, capsule.b);
                        fit.push_back((std::max)(0.f, capsule.radius - glm::distance(nearPoint, node.target)));
                    }
                }
            }
            return;
        }

        // Area-weighted normals provide the direction for pressure from relative
        // airflow. Anchor acceleration and air resistance are evaluated separately.
        for (const auto f : d.triangles)
        {
            auto& a = d.nodes[f.a];
            auto& b = d.nodes[f.b];
            auto& c = d.nodes[f.c];
            const Vec area = shell ?
                glm::cross((b.target + b.offset) - (a.target + a.offset), (c.target + c.offset) - (a.target + a.offset)) :
                glm::cross(b.target - a.target, c.target - a.target);
            a.normal += area;
            b.normal += area;
            c.normal += area;
        }
        const Vec gravity = inverse * Vec(0.f, -9.81f, 0.f);
        const Vec down = glm::normalize(gravity);
        Vec waist{};
        float pins = 0.f;
        for (const auto& node : d.nodes)
        {
            if (node.mobility) { continue; }
            waist += node.target;
            pins += 1.f;
        }
        waist /= pins;
        for (Index i = 0; i < d.nodes.size(); ++i)
        {
            auto& node = d.nodes[i];
            if (!node.mobility) { continue; }
            node.offset = transport * node.offset;
            node.velocity = transport * node.velocity;
            const Vec anchor = Vec(entityToWorld * glm::vec4(node.target, 1.f));
            const Vec travel = anchor - node.anchor;
            const Vec acceleration = Limited(inverse * (travel - node.travel) / (dt * dt), 36.f);
            node.anchor = anchor;
            node.travel = travel;
            const Vec air = inverse * travel / dt + node.velocity;
            const Vec n = node.normal / std::sqrt((std::max)(Square(node.normal), 1.e-14f));
            const float speed = glm::dot(air, n);
            const Vec slip = air - speed * n;
            const Vec drag = Limited(1.9f * speed * std::abs(speed) * n +
                                     (.12f + .18f * glm::length(slip)) * slip, 18.f);
            // The skinned train already hangs under gravity. Only integrate the
            // change in pendulum force so an idle character stays at equilibrium.
            const Vec drop = node.target - d.nodes[node.pin].target;
            const auto tangent = [&](Vec axis) {
                return gravity - axis * (glm::dot(axis, gravity) / (std::max)(Square(axis), .0001f));
            };
            const Vec restoring = tangent(drop + node.offset) - tangent(drop);
            // Compression of a hanging panel is relieved by buckling outward.
            // Divert part of the incoming load around the waist instead of
            // letting all the folds telescope vertically. Use the material
            // span to orient the bend even on nearly vertical folds.
            Vec load = -tune.gain * (acceleration + drag);
            float arc = 0.f;
            if (shell)
            {
                auto& p = d.shell.points[i];
                arc = p.arc / p.length;
                // Transmit the change in load from the attachment through
                // successive spans. The implicit upwind update is stable for
                // short segments. Keep a direct inertial term for local motion.
                const Vec upstream = p.above == node.pin ? acceleration : d.shell.points[p.above].wave;
                const float advance = 5.1f * dt / (p.span + 5.1f * dt);
                p.wave = glm::mix(transport * p.wave, upstream, advance);
                load = -tune.gain * (glm::mix(acceleration, p.wave, .76f) + drag);
            }
            const Vec fromWaist = node.target - waist;
            const Vec radial = fromWaist - down * glm::dot(down, fromWaist);
            if (Square(radial) > 1.e-6f && Square(drop) > 1.e-6f)
            {
                const Vec span = glm::normalize(drop);
                const Vec out = glm::normalize(radial);
                const Vec bend = out - span * glm::dot(out, span);
                const float compression = (std::max)(0.f, -glm::dot(load, span));
                const float upright = glm::smoothstep(.15f, .85f, glm::dot(span, down));
                if (shell)
                {
                    // A compressed strip first bows between supports. Ends
                    // follow as tension relaxes and the free edge catches up.
                    const float buckle = 4.f * arc * (1.f - arc);
                    load += upright * compression * (.79f * span + (.46f + .67f * buckle) * bend);
                }
                else { load += .68f * upright * compression * (span + bend); }
                // Slacken the hem onto the support as the waist descends.
                // Pressure is a bounded force, never a positional kick.
                const float pressure = glm::clamp(d.floorHeight - node.target.y, 0.f, tune.limits.x);
                load += out * ((std::min)(12.f, 160.f * pressure));
            }
            const float rate = shell ? 1.26f - .58f * arc : 1.12f - .32f * node.mobility;
            const float w = 6.2831853f * tune.frequency * node.rate * rate;
            const Vec force = node.mobility * (restoring + load);
            // Progressive resistance near the length limit avoids abrupt stops.
            const float travelLimit = tune.limits.x * node.mobility;
            const float tension = glm::smoothstep(.65f, 1.f, glm::length(node.offset) / travelLimit);
            const float stiffness = w * w * (1.f + 1.6f * tension);
            const Vec velocity = (node.velocity + dt * (force - stiffness * node.offset)) /
                (1.f + dt * (w * (2.f * tune.damping + tension) + dt * stiffness));
            node.predicted = node.target + node.offset + dt * velocity;
            if (shell) { d.shell.points[i].proposal = node.predicted; }
        }

        if (shell)
        {
            d.shell.Begin(d.nodes);
            d.shell.FindLayers(d.nodes, d.triangles, (std::min)(.006f, tune.limits.y));
        }
        else
        {
            for (auto& link : d.links)
            {
                link.rest = glm::distance(d.nodes[link.a].target, d.nodes[link.b].target);
                link.lambda = 0.f;
            }
            for (auto& bend : d.bends) { bend.lambda = Vec{}; }
        }
        const auto legacyPass = [&]()
        {
            // Cloth resists stretch but can buckle under compression. Using the
            // same stiffness for both makes a hanging strip move like a board.
            for (auto& link : d.links)
            {
                auto& a = d.nodes[link.a];
                auto& b = d.nodes[link.b];
                const Vec v = b.predicted - a.predicted;
                const float dist = glm::length(v);
                if (!(dist > 1.e-7f)) { continue; }
                const float compliance = dist < link.rest ? (std::max)(link.compliance, .00019f) : link.compliance;
                const float alpha = compliance / (dt * dt);
                const float dl = (link.rest - dist - alpha * link.lambda) / (a.mobility + b.mobility + alpha);
                link.lambda += dl;
                const Vec correction = (dl / dist) * v;
                a.predicted -= a.mobility * correction;
                b.predicted += b.mobility * correction;
            }
            for (auto& bend : d.bends) { SolveBend(d.nodes, bend, dt); }
        };
        const int iterations = shell ? 4 : 3;
        for (int pass = 0; pass < iterations; ++pass)
        {
            if (d.solver == MotionSolver::XPBD) { d.shell.XPBD(d.nodes, dt); }
            else if (d.solver == MotionSolver::VBD) { d.shell.VBD(d.nodes, dt, pass % 2 != 0); }
            else { legacyPass(); }
            for (const auto f : d.triangles) { KeepFaceOrientation(d.nodes, f); }
            if (shell) { d.shell.Separate(d.nodes); }
            else { for (const auto pair : d.neighbours) { SeparateLayers(d.nodes[pair.a], d.nodes[pair.b]); } }
            for (Index i = 0; i < d.nodes.size(); ++i)
            {
                auto& node = d.nodes[i];
                if (!node.mobility) { continue; }
                for (size_t slot = 0; slot < d.capsules.size(); ++slot)
                {
                    const auto& capsule = d.capsules[slot];
                    const Vec radial = node.target - Closest(node.target, capsule.a, capsule.b);
                    const float distance = glm::length(radial);
                    if (distance > capsule.radius + tune.limits.x * node.mobility) { continue; }
                    if (distance <= 1.e-6f && !shell) { continue; }
                    Vec normal = distance > 1.e-6f ? radial / distance : Vec(0.f, 1.f, 0.f);
                    const float required = (std::min)(distance, (std::max)(capsule.radius, distance - tune.limits.z));
                    float depth = required - distance - glm::dot(node.predicted - node.target, normal);
                    if (shell)
                    {
                        float radius = capsule.radius;
                        if (slot < d.fits.size() && d.fits[slot].joint == capsule.joint &&
                            d.fits[slot].end == capsule.end)
                        { radius = (std::max)(0.f, radius - d.fits[slot].overlap[i]); }
                        // Project onto the current closest feature. Only use
                        // the previous side if the particle crossed the axis.
                        const Vec delta = node.predicted - Closest(node.predicted, capsule.a, capsule.b);
                        const float dist = glm::length(delta);
                        const Vec old = node.target + node.offset;
                        const Vec prior = old - Closest(old, capsule.a, capsule.b);
                        if (glm::dot(delta, prior) < 0.f && Square(prior) > radius * radius)
                        {
                            normal = glm::normalize(prior);
                            depth = radius - glm::dot(delta, normal);
                        }
                        else
                        {
                            if (dist > 1.e-6f) { normal = delta / dist; }
                            depth = radius - dist;
                        }
                        if (depth < 1.e-7f) { continue; }
                    }
                    if (depth > 0.f)
                    {
                        const float limit = tune.limits.x * node.mobility;
                        const float floorGap = d.floorHeight - node.target.y;
                        const Vec before = Supported(node.predicted - node.target, limit, floorGap);
                        node.predicted += depth * normal;
                        const Vec after = Supported(node.predicted - node.target, limit, floorGap);
                        auto& reaction = d.reactions[capsule.joint];
                        // A repeated projection during solver iterations is
                        // one contact, not an additional impact on the body.
                        if (reaction.corrections.empty()) { reaction.corrections.resize(d.nodes.size(), Vec{}); }
                        auto& correction = reaction.corrections[i];
                        const Vec current = before - after;
                        if (Square(current) > Square(correction))
                        {
                            if (Square(correction) == 0.f) { ++reaction.count; }
                            reaction.sum += current - correction;
                            correction = current;
                        }
                        node.contact += normal;
                        node.hit = true;
                    }
                }
                const Vec shift = Supported(node.predicted - node.target, tune.limits.x * node.mobility,
                                             d.floorHeight - node.target.y);
                node.predicted = node.target + shift;
                if (node.predicted.y <= d.floorHeight + 1.e-6f) { node.hit = true; }
            }
        }
        for (auto& node : d.nodes)
        {
            const Vec delta = node.predicted - node.target;
            if (!std::isfinite(Square(delta))) { d.seeded = false; return; }
            Vec velocity = (delta - node.offset) / dt;
            // Project out incoming speed and apply sliding friction once per
            // step. Preserve momentum along a thigh or adjacent panel.
            if (Square(node.contact) > 1.e-10f)
            {
                const Vec normal = glm::normalize(node.contact);
                const float speed = glm::dot(velocity, normal);
                velocity = (velocity - speed * normal) * std::exp(-3.f * dt) + (std::max)(speed, 0.f) * normal;
            }
            if (node.predicted.y <= d.floorHeight + 1.e-6f)
            {
                velocity.y = 0.f;
                velocity *= std::exp(-2.f * dt);
            }
            node.velocity = Limited(velocity, 4.5f);
            node.offset = delta;
        }
        if (debug)
        {
            for (const auto& link : d.links)
            {
                const auto& a = d.nodes[link.a];
                const auto& b = d.nodes[link.b];
                debug->segments.push_back({a.anchor + world * (a.offset * tune.weight),
                                           b.anchor + world * (b.offset * tune.weight), 0.f, a.hit || b.hit});
            }
        }
    }

    void TrainCloth::Apply(SkeletalMeshPose& pose, std::vector<Index>& changedBlocks, float fade) const
    {
        if (!data || !data->seeded || !(fade > 0.f)) { return; }
        const auto& d = *data;
        if (!pose.asset || pose.asset->skin.get() != d.skin || pose.vertices.size() != d.skin->bindVertices.size() ||
            pose.blockBounds.size() != d.skin->blocks.size()) { return; }
        if (std::none_of(d.nodes.begin(), d.nodes.end(), [](const Particle& p) { return Square(p.offset) > 1.e-12f; }) &&
            (d.floorHeight == -FLT_MAX || std::none_of(d.bindings.begin(), d.bindings.end(), [&](const PointBinding& b) {
                return pose.vertices[b.corner].position.y < d.floorHeight;
            }))) { return; }
        const float gain = d.tuning.weight * (std::min)(1.f, fade);
        std::vector<Mat> rotations;
        rotations.reserve(d.triangles.size());
        const auto clean = [&](Index i) { return pose.vertices[d.nodes[i].vertex].position; };
        const auto offset = [&](Index i) { return d.nodes[i].offset * gain; };
        for (const auto f : d.triangles)
        {
            const Vec u = clean(f.b) - clean(f.a), v = clean(f.c) - clean(f.a);
            rotations.push_back(FrameDelta(u, v, u + offset(f.b) - offset(f.a), v + offset(f.c) - offset(f.a)));
        }

        // Sample all residuals from clean skin first. Surface and outline corners consume
        // the very same source displacement, regardless of winding, UV or material.
        std::vector<Vec> deltas;
        deltas.reserve(d.bindings.size());
        for (const auto& binding : d.bindings)
        {
            const auto f = d.triangles[binding.face];
            const auto w = binding.bary;
            const Vec anchor = clean(f.a) * w.x + clean(f.b) * w.y + clean(f.c) * w.z;
            const Vec detail = pose.vertices[binding.corner].position - anchor;
            const Vec shift = offset(f.a) * w.x + offset(f.b) * w.y + offset(f.c) * w.z;
            const Vec delta = shift + (rotations[binding.face] * detail - detail);
            // Embroidered points can extend below the proxy. Resolve the
            // source point once, sharing the same shift with its outline.
            const float gap = d.floorHeight - pose.vertices[binding.corner].position.y;
            deltas.push_back(Supported(delta, d.tuning.limits.x * gain, gap > 0.f ? gap * gain : gap) * binding.mask);
        }
        const auto axis = [](const Vec& v, const Mat& rotation, float weight)
        {
            const Vec moved = glm::mix(v, rotation * v, weight);
            return Square(moved) > 1.e-12f ? glm::normalize(moved) : v;
        };
        // Mirror the skinning task partition. All high-resolution samples have been
        // gathered above, so no task reads or updates vertices owned by another block.
        const auto apply = [&](const Block& work)
        {
            for (Index i = work.first; i < work.end; ++i)
            {
                const auto& corner = d.corners[i];
                auto& vertex = pose.vertices[corner.vertex];
                const auto& binding = d.bindings[corner.binding];
                const auto& rotation = rotations[binding.face];
                vertex.position += deltas[corner.binding];
                vertex.normal = axis(vertex.normal, rotation, binding.mask);
                vertex.tangent = glm::vec4(axis(Vec(vertex.tangent), rotation, binding.mask), vertex.tangent.w);
            }
            const auto block = d.skin->blocks[work.index];
            MeshSkinning::Bounds box{};
            box.minimum = box.maximum = pose.vertices[block.first].position;
            for (Index v = block.first + 1; v < block.first + block.count; ++v)
            {
                box.minimum = glm::min(box.minimum, pose.vertices[v].position);
                box.maximum = glm::max(box.maximum, pose.vertices[v].position);
            }
            pose.blockBounds[work.index] = box;
        };
        if (d.blocks.size() >= 32) { std::for_each(std::execution::par, d.blocks.begin(), d.blocks.end(), apply); }
        else { std::for_each(d.blocks.begin(), d.blocks.end(), apply); }
        for (const auto& block : d.blocks) { pose.clothBlocks.push_back(block.index); }
        std::vector<Index> merged;
        merged.reserve(changedBlocks.size() + pose.clothBlocks.size());
        std::set_union(changedBlocks.begin(), changedBlocks.end(), pose.clothBlocks.begin(), pose.clothBlocks.end(),
                       std::back_inserter(merged));
        changedBlocks.swap(merged);
    }
}
