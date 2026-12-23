#include "mikupch.h"
#include "SkirtMotion.h"
#include "MeshSkinning.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <unordered_map>

namespace MIKU
{
    namespace
    {
        using Index = std::uint32_t;
        using Vector = glm::vec3;
        using Matrix = glm::mat3;
        using Kind = SkirtRig::Kind;

        void Require(bool valid, const std::string& message)
        {
            if (!valid) { throw std::runtime_error(message); }
        }

        Vector Unit(Vector v, Vector fallback)
        {
            const float n = glm::dot(v, v);
            return n > 1.e-14f && std::isfinite(n) ? v / std::sqrt(n) : fallback;
        }

        Vector Cap(Vector axis, Vector direction, float cosine)
        {
            const float dot = glm::dot(axis, direction);
            if (dot >= cosine) { return direction; }
            const Vector tangent = direction - dot * axis;
            if (glm::dot(tangent, tangent) < 1.e-12f) { return axis; }
            return axis * cosine + glm::normalize(tangent) * std::sqrt((std::max)(0.f, 1.f - cosine * cosine));
        }

        Vector Nearest(Vector point, Vector a, Vector b)
        {
            const Vector line = b - a;
            const float n = glm::dot(line, line);
            return n < 1.e-12f ? a : a + line * glm::clamp(glm::dot(line, point - a) / n, 0.f, 1.f);
        }

        float Scale(const glm::mat4& m)
        {
            return (std::max)({glm::length(Vector(m[0])), glm::length(Vector(m[1])), glm::length(Vector(m[2]))});
        }

        // Compliance in metres per newton. A diagonal resists shear but can still fold.
        float Compliance(Kind kind)
        {
            switch (kind)
            {
            case Kind::Stretch: return 1.e-7f;
            case Kind::Horizontal: return 2.e-6f;
            case Kind::Shear: return 2.e-5f;
            case Kind::Bend: return 1.5e-4f;
            }
            return 0.f;
        }
    }

    void SkirtRig::Load(const nlohmann::json& item, const MeshSkinning& skin)
    {
        const auto& rows = item.at("rows");
        const auto& links = item.at("links");
        const auto& masses = item.at("mass");
        const auto& angles = item.at("swing");
        const auto& filter = item.at("mask");
        const auto& bones = skin.skeleton.bones;
        Require(filter.is_number_unsigned() && filter.get<std::uint64_t>() <= UINT32_MAX, "invalid skirt mask");
        Require(rows.is_array() && rows.size() >= 2 && rows.front().is_array() && rows.front().size() >= 3 &&
                rows.front().size() <= bones.size() / 2 && rows.size() <= bones.size() + 1, "invalid skirt grid");
        Require(links.is_array() && links.size() == rows.size() - 1 &&
                masses.is_array() && masses.size() == links.size() &&
                angles.is_array() && angles.size() == links.size(), "mismatched skirt parameters");

        SkirtRig next;
        next.tuning = tuning;
        next.mask = filter.get<Index>();
        const auto width = next.columns = static_cast<unsigned>(rows.front().size());
        std::unordered_map<std::string, Index> indices;
        for (Index i = 0; i < bones.size(); ++i) { indices.emplace(bones[i].name, i); }
        std::vector<bool> used(bones.size());
        std::vector<Index> previous(width, Missing), current(width);
        next.inverseMass.push_back(0.f);
        for (Index r = 0; r < rows.size(); ++r)
        {
            Require(rows[r].is_array() && rows[r].size() == width, "inconsistent skirt width");
            std::fill(current.begin(), current.end(), Missing);
            const auto start = next.nodes.size();
            for (Index c = 0; c < width; ++c)
            {
                const auto& joint = rows[r][c];
                if (r >= 2 && joint.is_null()) { continue; }
                const Index parent = previous[c];
                Require(!r || (parent != Missing && next.nodes[parent].joint != Missing),
                        "skirt column resumes after its hem");
                Node node{Missing, parent, r};
                if (joint.is_object())
                {
                    // A weighted final bone may extend well past its pivot. Give
                    // it a free end rather than leaving that last section rigid.
                    const auto& tip = joint.at("tip");
                    Require(r >= 2 && tip.is_array() && tip.size() == 3, "invalid skirt tip");
                    node.tip = Vector(tip[0].get<float>(), tip[1].get<float>(), tip[2].get<float>());
                    const float length = glm::length(node.tip);
                    Require(length > 1.e-6f && length <= 2.f, "invalid skirt tip length");
                }
                else
                {
                    const auto name = joint.get<std::string>();
                    const auto it = indices.find(name);
                    Require(it != indices.end(), "unknown skirt joint " + name);
                    const auto i = node.joint = it->second;
                    Require(!used[i], "repeated skirt joint " + name);
                    used[i] = true;
                    if (r)
                    {
                        Require(bones[i].parent == static_cast<int>(next.nodes[parent].joint) &&
                                glm::length(Vector(bones[i].localBind[3])) > 1.e-6f, "broken skirt column at " + name);
                    }
                    next.joints.push_back(i);
                }
                current[c] = static_cast<Index>(next.nodes.size());
                if (r) { next.nodes[parent].child = current[c]; }
                next.nodes.push_back(node);
            }
            Require(next.nodes.size() != start, "empty skirt row");
            previous.swap(current);
            if (!r) { continue; }

            const float mass = masses[r - 1].get<float>(), angle = angles[r - 1].get<float>();
            Require(mass >= .001f && mass <= 1000.f && angle > 0.f && angle <= glm::half_pi<float>() + 1.e-6f,
                    "invalid skirt mass or swing");
            next.inverseMass.push_back(1.f / mass);
            next.swing.push_back(angle);

            // Connect only the seams present in the PMX. Even diagonals must not bridge a slit.
            const auto& seams = links[r - 1];
            Require(seams.is_array() && seams.size() <= width, "invalid skirt seam list");
            std::vector<bool> connected(width);
            for (const auto& value : seams)
            {
                Require(value.is_number_unsigned() && value.get<std::uint64_t>() < width, "invalid skirt seam");
                const auto c = value.get<Index>();
                Require(!connected[c], "duplicate skirt seam");
                connected[c] = true;
            }
            for (Index c = 0; c < width; ++c)
            {
                const Index a = previous[c], b = previous[(c + 1) % width];
                Require(!connected[c] || (a != Missing && b != Missing), "skirt seam crosses a missing column");
                if (a == Missing) { continue; }
                const Index parent = next.nodes[a].parent;
                next.edges.push_back({parent, a, Kind::Stretch});
                if (r > 1) { next.edges.push_back({next.nodes[parent].parent, a, Kind::Bend}); }
                if (!connected[c]) { continue; }
                next.edges.push_back({a, b, Kind::Horizontal});
                next.edges.push_back({a, next.nodes[b].parent, Kind::Shear});
                next.edges.push_back({parent, b, Kind::Shear});
            }
        }
        for (Index c = 0; c < width; ++c)
        {
            const auto parent = bones[next.joints[c]].parent;
            Require(parent < 0 || !used[parent], "skirt anchor depends on the skirt");
            float length = 0.f;
            Index end = c;
            while (next.nodes[end].child != Missing)
            {
                end = next.nodes[end].child;
                auto& node = next.nodes[end];
                length += glm::length(node.joint == Missing ? node.tip : Vector(bones[node.joint].localBind[3]));
                node.depth = length;
            }
            const bool freeHem = next.nodes[end].joint == Missing;
            for (Index i = end; i != c; i = next.nodes[i].parent)
            { next.nodes[i].depth = freeHem ? next.nodes[i].depth / length : 0.f; }
        }
        *this = std::move(next);
    }

    void SkirtMotionSolver::Step(const SkirtRig& rig, const std::vector<MotionCollider>& colliders,
        const MeshSkinning& skin, const std::vector<glm::mat4>& globals, const glm::mat4& entityToWorld,
        float dt, unsigned iterations, std::vector<BonePose>& offsets, SecondaryMotionDebug* debug)
    {
        const auto width = rig.columns;
        const auto count = rig.nodes.size();
        const Matrix world(entityToWorld);
        if (!iterations || !width || !count || globals.size() != skin.skeleton.bones.size() ||
            offsets.size() != globals.size() || !(dt >= 0.f && dt <= .1f) ||
            !(std::abs(glm::determinant(world)) > 1.e-12f))
        { particles.clear(); return; }

        // Use world-space anchor acceleration for root motion. Distances, collision and
        // inverse kinematics operate in model space so scaling the entity preserves the fit.
        const bool seed = dt == 0.f || particles.size() != count;
        particles.resize(count);
        const auto& tuning = rig.tuning;
        const Matrix inverse = glm::inverse(world);
        const auto toWorld = [&](Vector v) { return world * v + Vector(entityToWorld[3]); };
        const float baseRate = glm::two_pi<float>() * tuning.frequency * dt;
        Vector centre(0.f);
        for (Index c = 0; c < width; ++c) { centre += Vector(globals[rig.joints[c]][3]); }
        centre /= float(width);
        for (Index i = 0; i < count; ++i)
        {
            auto& p = particles[i];
            const auto& node = rig.nodes[i];
            if (seed) { p = {}; }
            p.hit = false;
            p.base = p.position = node.joint == SkirtRig::Missing ?
                Vector(globals[rig.nodes[node.parent].joint] * glm::vec4(node.tip, 1.f)) :
                Vector(globals[node.joint][3]);
            const Vector anchor = toWorld(p.base);
            const Vector travel = anchor - p.anchor;
            if (!seed && i >= width)
            {
                // The captured shape is the equilibrium. A second static gravity load
                // would permanently lower an already draped garment.
                Vector impulse = inverse * (travel - p.travel);
                const float cap = 24.f * dt * dt;
                impulse *= cap / std::sqrt(cap * cap + glm::dot(impulse, impulse));
                // A fixed-length edge cannot shorten. Redirect compression into
                // an outward fold, leaving the free end to follow via tension.
                if (node.depth > 0.f || (node.row == 1 && node.child == SkirtRig::Missing))
                {
                    const Vector axis = Unit(p.base - particles[node.parent].base, Vector(0.f, -1.f, 0.f));
                    const Vector radial = p.base - centre;
                    const Vector outward = Unit(radial - axis * glm::dot(radial, axis), Vector(0.f));
                    const float compression = (std::max)(0.f, glm::dot(impulse, axis));
                    const float fold = node.depth > 0.f ? 3.f * node.depth * (1.f - node.depth) : .6f;
                    impulse -= compression * (axis + fold * outward);
                }
                // Distal cloth is less tightly coupled to the animated waist.
                // The varying response time permits bending under a uniform jump.
                const float h = baseRate * (1.f - .43f * node.depth);
                const float decay = std::exp(-2.f * tuning.damping * h);
                p.position += (inverse * (p.offset + p.velocity * decay) - tuning.gain * impulse) / (1.f + h * h);
            }
            p.anchor = anchor;
            p.travel = seed ? Vector(0.f) : travel;
        }
        if (seed) { return; }

        capsules.clear();
        for (std::size_t k = 0; k < colliders.size(); ++k)
        {
            const auto& collider = colliders[k];
            if (!(collider.mask & rig.mask)) { continue; }
            const auto& a = globals[collider.a];
            const auto& b = globals[collider.b];
            capsules.push_back({Vector(a * glm::vec4(collider.offsetA, 1.f)), Vector(b * glm::vec4(collider.offsetB, 1.f)),
                                collider.radius * (std::max)(Scale(a), Scale(b)) + tuning.limits.y, k});
        }
        const auto markHit = [&](Particle& p, const Capsule& capsule)
        {
            p.hit = true;
            // SecondaryMotionSolver appends all colliders immediately before the skirt step.
            if (debug && debug->segments.size() >= colliders.size())
            { debug->segments[debug->segments.size() - colliders.size() + capsule.index].hit = true; }
        };

        // XPBD multipliers are local to one integration step. Recompute target distances
        // from the clean base pose for animated cloth and manual bone edits.
        constraints.resize(rig.edges.size());
        for (std::size_t e = 0; e < rig.edges.size(); ++e)
        {
            const auto& edge = rig.edges[e];
            constraints[e] = {glm::distance(particles[edge.a].base, particles[edge.b].base), 0.f};
        }
        for (unsigned pass = 0; pass < iterations; ++pass)
        {
            for (std::size_t j = 0; j < rig.edges.size(); ++j)
            {
                const std::size_t e = (pass & 1) ? rig.edges.size() - j - 1 : j;
                const auto& edge = rig.edges[e];
                auto& state = constraints[e];
                auto& a = particles[edge.a].position;
                auto& b = particles[edge.b].position;
                const float wa = rig.inverseMass[rig.nodes[edge.a].row], wb = rig.inverseMass[rig.nodes[edge.b].row];
                if (edge.kind == Kind::Bend && rig.nodes[edge.b].depth > 0.f)
                {
                    // Penalize changes of curvature, not the chord length. An
                    // inextensible chord across two links makes a straight rod.
                    const auto middle = rig.nodes[edge.b].parent;
                    auto& m = particles[middle];
                    const float wm = rig.inverseMass[rig.nodes[middle].row];
                    const float left = glm::distance(particles[edge.a].base, m.base);
                    const float right = glm::distance(particles[edge.b].base, m.base);
                    const float v = left / (std::max)(left + right, 1.e-7f), u = 1.f - v;
                    const Vector error = (m.position - m.base) - u * (a - particles[edge.a].base)
                                         - v * (b - particles[edge.b].base);
                    const float alpha = .0016f / (dt * dt);
                    const Vector change = (-error - alpha * state.bendLambda) /
                                          (wm + wa * u * u + wb * v * v + alpha);
                    state.bendLambda += change;
                    m.position += wm * change;
                    a -= wa * u * change;
                    b -= wb * v * change;
                    continue;
                }
                const Vector d = a - b;
                const float length = glm::length(d);
                if (!(length > 1.e-7f)) { continue; }
                const float alpha = Compliance(edge.kind) / (dt * dt);
                const float change = (state.length - length - alpha * state.lambda) / (wa + wb + alpha);
                state.lambda += change;
                const Vector correction = d * (change / length);
                a += wa * correction;
                b -= wb * correction;
            }
            for (Index i = width; i < count; ++i)
            {
                auto& p = particles[i];
                for (const auto& capsule : capsules)
                {
                    const Vector center = Nearest(p.position, capsule.a, capsule.b);
                    const Vector d = p.position - center;
                    if (glm::dot(d, d) >= capsule.radius * capsule.radius) { continue; }
                    p.position = center + Unit(d, Unit(p.base - center, Vector(0, 0, 1))) * capsule.radius;
                    markHit(p, capsule);
                }
            }
        }

        // Project each column back to exact bone lengths, retaining the animated twist.
        // A separate weighted frame drives the rendered pose without damping the solver twice.
        for (Index c = 0; c < width; ++c)
        {
            Matrix rotation(1.f), displayed(1.f);
            for (Index i = rig.nodes[c].child; i != SkirtRig::Missing; i = rig.nodes[i].child)
            {
                const auto& node = rig.nodes[i];
                const auto joint = rig.nodes[node.parent].joint;
                auto& p = particles[i];
                auto& parent = particles[node.parent];
                const Vector root = parent.position;
                const Vector from = p.base - parent.base;
                const Matrix global(globals[joint]);
                const auto& bone = skin.skeleton.bones[joint];
                const Matrix bind = bone.parent < 0 ? Matrix(bone.localBind) :
                    Matrix(globals[bone.parent]) * Matrix(bone.localBind);
                if (!(std::abs(glm::determinant(bind)) > 1.e-12f && std::abs(glm::determinant(global)) > 1.e-12f))
                { particles.clear(); return; }
                const Matrix scaled = glm::inverse(bind) * global;
                Matrix axes = global;
                for (int k = 0; k < 3; ++k) { axes[k] /= glm::length(scaled[k]); }
                const Matrix frame = rotation * axes;
                const auto toLocal = glm::inverse(frame);
                const Vector rest = toLocal * (rotation * from);
                const float length = glm::length(rest);
                if (!(length > 1.e-7f)) { particles.clear(); return; }
                const Vector axis = rest / length;
                const float swing = (std::min)(tuning.limits.x, rig.swing[node.row - 1]);
                Vector direction = Cap(axis, Unit(toLocal * (p.position - root), axis), std::cos(swing));
                // Contacts can exceed the softer PMX swing but never the user's hard angle.
                for (int pass = 0; pass < 4; ++pass)
                {
                    bool contact = false;
                    for (const auto& capsule : capsules)
                    {
                        const Vector tip = root + frame * (direction * length);
                        const Vector center = Nearest(tip, capsule.a, capsule.b);
                        const Vector d = tip - center;
                        if (glm::dot(d, d) >= capsule.radius * capsule.radius - 1.e-8f) { continue; }
                        const Vector outward = Unit(d, axis);
                        const Vector target = center + outward * (capsule.radius + .00001f);
                        direction = Cap(axis, Unit(toLocal * (target - root), axis), std::cos(tuning.limits.x));
                        contact = true;
                        markHit(p, capsule);
                    }
                    if (!contact) { break; }
                }
                const glm::quat swingRotation(axis, direction);
                rotation = frame * glm::mat3_cast(swingRotation) * toLocal * rotation;
                p.position = root + rotation * from;
                const Vector solved = world * (p.position - p.base);
                const Vector step = solved - p.offset;
                const float maximum = (.6f + 1.2f * node.depth) * dt;
                p.velocity = p.hit ? Vector(0.f) : step * (maximum / (std::max)(maximum, glm::length(inverse * step)));
                p.offset = solved;
                const auto applied = glm::normalize(glm::slerp(glm::quat(1.f, 0.f, 0.f, 0.f), swingRotation, tuning.weight));
                offsets[joint].rotation = applied;
                if (debug)
                {
                    displayed = displayed * axes * glm::mat3_cast(applied) * glm::inverse(axes);
                    p.anchor = parent.anchor + world * (displayed * from);
                }
            }
        }
        if (debug)
        {
            for (const auto& edge : rig.edges)
            {
                if (edge.kind != Kind::Stretch && edge.kind != Kind::Horizontal) { continue; }
                const auto& a = particles[edge.a];
                const auto& b = particles[edge.b];
                debug->segments.push_back({a.anchor, b.anchor, 0.f, a.hit || b.hit});
            }
            // Sampling history always tracks the unmodified animation.
            for (auto& p : particles) { p.anchor = toWorld(p.base); }
        }
    }
}
