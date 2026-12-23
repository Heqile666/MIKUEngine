#include "mikupch.h"
#include "TissueVolume.h"
#include "SkeletalMeshPose.h"
#include <algorithm>
#include <cmath>
#include <glm/gtc/constants.hpp>

namespace MIKU
{
    namespace
    {
        using V = glm::vec3;
        using M = glm::mat3;

        V UnitOr(V a, V fallback)
        {
            const float n = glm::dot(a, a);
            return n > 1.e-12f ? a / std::sqrt(n) : fallback;
        }
        M Cofactor(const M& f)
        {
            return M(glm::cross(f[1], f[2]), glm::cross(f[2], f[0]), glm::cross(f[0], f[1]));
        }
        float Norm2(const M& f)
        {
            return glm::dot(f[0], f[0]) + glm::dot(f[1], f[1]) + glm::dot(f[2], f[2]);
        }
        V Limited(V v, float cap)
        {
            return v * (cap / (std::max)(cap, glm::length(v)));
        }
        M Anatomy(M axes, bool thigh)
        {
            // The posterior thigh pad faces away from the knee, opposite
            // the forward axis of the trunk. Keep the basis right-handed.
            return thigh ? M(axes[0], -axes[1], -axes[2]) : axes;
        }
    }

    void TissueVolume::Bind(const MeshSkinning& skin, const MotionSpring& s)
    {
        *this = {};
        joints = {s.write, s.sample};
        elements.reserve(TetCount);
        const auto& ref = skin.referenceGlobals;
        const auto point = [&](Index n) { return Vec(ref[n][3]); };
        const Vec x = UnitOr(point(s.axisEnd) - point(s.axisStart), Vec(0, 1, 0));
        const Vec z = UnitOr(glm::cross(x, point(s.sideEnd) - point(s.sideStart)), Vec(0, 0, 1));
        basis = Anatomy(Mat(x, glm::cross(z, x), z), s.thigh);
        const float width = glm::distance(point(s.sideStart), point(s.sideEnd));
        const float length = glm::distance(point(s.axisEnd), point(s.axisStart));
        depth = s.thigh ? glm::clamp(.18f * length, .045f, .11f)
                        : glm::clamp(glm::distance(point(s.sample), point(s.write)), .045f, .12f);
        const Vec size(s.thigh ? 2.6f * depth : 1.65f * depth, glm::clamp(width * 1.22f, depth, 1.9f * depth), depth);
        const Vec spacing = size / Vec(2.f, 2.f, 3.f);
        const Vec corner = size * Vec(-.5f, -.5f, -.82f);
        for (Index i = 0; i < nodes.size(); ++i)
        {
            nodes[i].rest = corner + spacing * Vec(i % 3, (i / 3) % 3, i / Plane);
        }
        // Six tetrahedra share the same body diagonal in every cell. This
        // triangulates shared faces consistently and also defines the skin map.
        const Index stride[3] = {1, 3, Plane};
        for (Index layer = 0; layer < 3; ++layer)
        for (Index row = 0; row < 2; ++row)
        for (Index col = 0; col < 2; ++col)
        {
            const Index p = col + 3 * row + layer * Plane;
            std::array<Index, 3> permutation{0, 1, 2};
            do
            {
                const Index a = p + stride[permutation[0]], b = a + stride[permutation[1]], c = p + 13;
                const Mat rest(nodes[a].rest - nodes[p].rest, nodes[b].rest - nodes[p].rest, nodes[c].rest - nodes[p].rest);
                const Mat g = glm::transpose(glm::inverse(rest));
                const float volume = std::abs(glm::determinant(rest)) / 6.f;
                const Index element = static_cast<Index>(elements.size());
                elements.push_back({{p, a, b, c}, {-g[0]-g[1]-g[2], g[0], g[1], g[2]}, volume});
                for (Index j = 0; j < 4; ++j)
                {
                    auto& n = nodes[elements.back().index[j]];
                    n.mass += .25f * volume;
                    n.adjacent.push_back({element, j});
                }
            }
            while (std::next_permutation(permutation.begin(), permutation.end()));
        }
        for (Index block = 0; block < skin.blocks.size(); ++block)
        {
            const auto range = skin.blocks[block];
            const auto start = skinPoints.size();
            for (Index v = range.first; v < range.first + range.count; ++v)
            {
                const auto& weights = skin.influences[v];
                // SDEF rotates around a blended pivot. Keep the native helper
                // deformation there, since subtracting an LBS delta is invalid.
                if (weights.sphericalDeform != UINT32_MAX) { continue; }
                glm::vec2 contribution(0.f);
                for (int k = 0; k < 4; ++k)
                {
                    const Index joint = weights.joints[k];
                    if (joint == s.write) { contribution.x += weights.weights[k]; }
                    else if (joint == s.sample) { contribution.y += weights.weights[k]; }
                }
                if (contribution.x + contribution.y > 0.f)
                {
                    const Vec local = glm::transpose(basis) * (skin.referenceVertices[v].position - point(s.sample));
                    const Vec uvw = (local - corner) / spacing;
                    const Vec cell = glm::clamp(uvw, Vec(0.f), Vec(2.f, 2.f, 3.f));
                    const auto base = glm::min(glm::uvec3(cell), glm::uvec3(1, 1, 2));
                    const Vec frac = cell - Vec(base);
                    std::array<int, 3> order{0, 1, 2};
                    std::sort(order.begin(), order.end(), [&](int a, int b) { return frac[a] > frac[b]; });
                    const auto a = order[0], b = order[1], c = order[2];
                    const Index e = (base.x + 2 * base.y + 4 * base.z) * 6 + 2 * a + (b > c);
                    const glm::vec4 weights4(1.f - frac[a], frac[a] - frac[b], frac[b] - frac[c], frac[c]);
                    skinPoints.push_back({v, e, weights4, contribution, Vec(glm::equal(uvw, cell))});
                }
            }
            if (skinPoints.size() != start) { blocks.push_back(block); }
        }
        Reset();
    }

    void TissueVolume::Reset()
    {
        for (auto& node : nodes)
        {
            node.x = node.target = node.previous = node.rest;
            node.velocity = Vec(0.f);
        }
        outer = inner = Vec(0.f);
        displayScale = 0.f;
        volumeError = 0.f;
        contacts = 0;
    }

    TissueVolume::Mat TissueVolume::Gradient(const Tet& e) const
    {
        Mat f(0.f);
        for (int i = 1; i < 4; ++i)
        {
            f += glm::outerProduct(nodes[e.index[i]].x - nodes[e.index[0]].x, e.grad[i]);
        }
        return f;
    }

    // Both methods minimize the same compressible, isochoric Neo-Hookean law:
    // W = mu/2 (J^(-2/3) tr(F^t F) - 3) + K/2 (J - 1)^2.
    // Split deviatoric and volumetric strain keep the rest pose stress free.
    void TissueVolume::ProjectXPBD(float h)
    {
        for (auto& e : elements)
        for (int mode = 0; mode < 2; ++mode)
        {
            const Mat f = Gradient(e);
            const Mat cof = Cofactor(f);
            const float j = glm::dot(cof[0], f[0]);
            float value = j - 1.f;
            Mat dc = cof;
            if (!mode)
            {
                if (j <= .1f) { continue; }
                const float scale = 1.f / std::cbrt(j * j), i1 = Norm2(f);
                value = std::sqrt((std::max)(0.f, scale * i1 - 3.f));
                if (value < .0005f) { continue; }
                dc = (scale / value) * (f - (i1 / (3.f * j)) * cof);
            }
            const float alpha = 1.f / ((mode ? bulk : shear) * e.volume * h * h);
            Vec direction[4];
            float sum = alpha;
            for (int i = 0; i < 4; ++i)
            {
                if (e.index[i] < Plane) { continue; }
                direction[i] = dc * e.grad[i];
                sum += glm::dot(direction[i], direction[i]) / nodes[e.index[i]].mass;
            }
            const float dl = -(value + alpha * e.lambda[mode]) / sum;
            e.lambda[mode] += dl;
            for (int i = 0; i < 4; ++i)
            {
                if (e.index[i] < Plane) { continue; }
                auto& n = nodes[e.index[i]];
                n.x += (dl / n.mass) * direction[i];
            }
        }
    }

    // Block coordinate Newton solve. J is affine in any one node with the
    // others held fixed. Its per-vertex Hessian therefore vanishes exactly.
    void TissueVolume::ProjectVBD(float h, bool reverse)
    {
        for (Index k = Plane; k < nodes.size(); ++k)
        {
            auto& n = nodes[reverse ? nodes.size() - 1 + Plane - k : k];
            const float mass = n.mass / (h * h);
            Mat H(mass);
            Vec gradient = mass * (n.x - n.target);
            for (const auto ref : n.adjacent)
            {
                const auto& e = elements[ref.element];
                const Vec g = e.grad[ref.local];
                const Mat f = Gradient(e), cof = Cofactor(f);
                const float j = (std::max)(.1f, glm::dot(f[0], cof[0])), i1 = Norm2(f);
                const Vec a = f * g, b = cof * g;
                const float mu = shear * e.volume / std::cbrt(j * j);
                const float K = bulk * e.volume;
                gradient += mu * a + (K * (j - 1.f) - mu * i1 / (3.f * j)) * b;
                H += Mat(mu * glm::dot(g, g)) + (K + mu * 5.f * i1 / (9.f * j * j)) * glm::outerProduct(b, b)
                    - (2.f * mu / (3.f * j)) * (glm::outerProduct(a, b) + glm::outerProduct(b, a));
            }
            n.x -= Limited(glm::inverse(H) * gradient, .08f * depth);
        }
    }

    void TissueVolume::Step(MotionSolver method, const MotionSpring& spring, const Mat& axes,
                            const std::vector<glm::mat4>& globals, const std::vector<MotionCollider>& colliders,
                            Vec acceleration, Vec reaction, float dt, SecondaryMotionDebug* debug)
    {
        const auto& tune = spring.tuning;
        basis = Anatomy(axes, spring.thigh);
        if (!(dt > 0.f)) { Reset(); return; }

        const Mat inverse = glm::transpose(basis);
        const Vec origin(globals[spring.sample][3]);
        const Vec centre = origin - basis[2] * (.32f * depth);
        barriers.clear();
        for (const auto& shape : colliders)
        {
            const Vec a(globals[shape.a] * glm::vec4(shape.offsetA, 1.f));
            const Vec b(globals[shape.b] * glm::vec4(shape.offsetB, 1.f));
            float scale = 0.f;
            for (int k = 0; k < 3; ++k)
            { scale = (std::max)({scale, glm::length(Vec(globals[shape.a][k])), glm::length(Vec(globals[shape.b][k]))}); }
            const float radius = shape.radius * scale;
            const Vec span = b - a;
            const float invD = 1.f / (std::max)(glm::dot(span, span), 1.e-12f);
            const auto radial = [&](Vec p) { return p - a - span * glm::clamp(glm::dot(p - a, span) * invD, 0.f, 1.f); };
            if (glm::length(radial(centre)) > radius + 2.5f * depth) { continue; }
            for (Index i = Plane; i < nodes.size(); ++i)
            {
                const Vec n = radial(origin + basis * nodes[i].rest);
                const float d = glm::length(n);
                if (d < 1.e-6f || d > radius + depth) { continue; }
                // Keep pre-existing fit, even on a joint embedded in a collider.
                barriers.push_back({i, inverse * (n / d), (std::max)(.001f, d - radius)});
            }
        }
        const float omega = glm::two_pi<float>() * tune.frequency;
        // Shear wave transit through the depth sets the fundamental period.
        const float speed = 4.f * depth * tune.frequency;
        shear = speed * speed;
        bulk = 8.f * shear;
        const Vec drive = -tune.gain * (inverse * acceleration);
        // The cloth reports a positional correction. A light fabric patch
        // transfers only its effective mass fraction to the supporting tissue.
        constexpr float contactMassRatio = .025f;
        const Vec pressure = Limited(inverse * reaction * (contactMassRatio / (dt * dt)), 3.f);
        constexpr int steps = 3;
        const float h = dt / float(steps);
        // Subtract part of the O(h) damping of the implicit update near the
        // first mode. Never inject energy for a very low user damping value.
        const float damping = (std::max)(0.f, tune.damping - .3f * omega * h);
        const float decay = std::exp(-2.f * omega * damping * h);
        contacts = 0;
        for (int step = 0; step < steps; ++step)
        {
            for (Index i = Plane; i < nodes.size(); ++i)
            {
                auto& n = nodes[i];
                n.previous = n.x;
                const float surface = float(i / Plane) / 3.f;
                const Vec force = drive + surface * pressure - (.075f * omega * omega) * (n.x - n.rest);
                n.target = n.x + h * decay * n.velocity + h * h * force;
                n.x = n.target;
            }
            for (auto& e : elements) { e.lambda[0] = e.lambda[1] = 0.f; }
            for (int sweep = 0; sweep < 3; ++sweep)
            {
                if (method == MotionSolver::XPBD) { ProjectXPBD(h); }
                else { ProjectVBD(h, (sweep & 1) != 0); }
                for (const auto& barrier : barriers)
                {
                    auto& n = nodes[barrier.node];
                    const float push = -barrier.gap - glm::dot(n.x - n.rest, barrier.normal);
                    if (push > 0.f)
                    {
                        n.x += push * barrier.normal;
                        if (sweep == 0 && step == steps - 1) { ++contacts; }
                    }
                }
            }
            for (Index i = Plane; i < nodes.size(); ++i)
            {
                auto& n = nodes[i];
                const Vec shift = n.x - n.rest;
                if (!std::isfinite(glm::dot(shift, shift))) { Reset(); return; }
                n.x = n.rest + Limited(shift, .47f * depth);
                n.velocity = Limited((n.x - n.previous) / h, 2.8f);
            }
        }
        // Test determinants even when the overlay is off. A singular cage
        // must never reach the normal transform or contaminate future frames.
        float error = 0.f, volume = 0.f;
        for (const auto& e : elements)
        {
            const float j = glm::determinant(Gradient(e));
            if (!(j > .08f && j < 4.f)) { Reset(); return; }
            error += e.volume * std::abs(j - 1.f);
            volume += e.volume;
        }
        volumeError = error / volume;
        outer = inner = Vec(0.f);
        for (Index i = 0; i < Plane; ++i)
        {
            const auto& tip = nodes[3 * Plane + i];
            const auto& root = nodes[Plane + i];
            outer += (tip.x - tip.rest) / float(Plane);
            inner += (root.x - root.rest) / float(Plane);
        }
        outer = basis * outer;
        inner = basis * inner;
        if (debug)
        {
            debug->tissueTets += Elements();
            debug->tissueVolumeError = (std::max)(debug->tissueVolumeError, volumeError);
            debug->tissueContacts += contacts;
        }
    }

    void TissueVolume::SetDisplayLimit(float weight, Vec limited)
    {
        const float length = glm::length(outer);
        displayScale = length < 1.e-6f ? weight : (std::min)(weight, glm::length(limited) / length);
    }

    void TissueVolume::Apply(SkeletalMeshPose& pose, const std::vector<glm::mat4>& clean,
                             std::vector<Index>& dirty, float weight) const
    {
        if (skinPoints.empty() || !(weight > 0.f) || !(displayScale > 0.f) ||
            clean.size() != pose.modelTransforms.size()) { return; }
        const auto& skin = *pose.asset->skin;
        weight *= displayScale;
        // Render the smooth cage displacement and retain a fraction of the
        // helper's angular motion. Subtract its skinned contribution first.
        std::array<Mat, TetCount> gradient;
        for (Index i = 0; i < elements.size(); ++i)
        {
            gradient[i] = basis * (Gradient(elements[i]) - Mat(1.f));
        }
        glm::mat4 delta[2];
        Mat rotation[2];
        for (Index k = 0; k < 2; ++k)
        {
            const auto j = joints[k];
            const Mat m(clean[j]);
            if (!(std::abs(glm::determinant(m)) > 1.e-12f)) { return; }
            const auto diff = pose.modelTransforms[j] - clean[j];
            delta[k] = diff * skin.skeleton.bones[j].inverseBind;
            rotation[k] = Mat(diff) * glm::inverse(m);
        }
        // Match MeshSkinning's morph-before-skin order for each affected block.
        Vec morphOffsets[MeshSkinning::VerticesPerBlock];
        Index currentBlock = UINT32_MAX;
        bool morphed = false;
        for (const auto& p : skinPoints)
        {
            const auto& e = elements[p.tet];
            Vec local{};
            for (Index k = 0; k < 4; ++k)
            {
                const auto& n = nodes[e.index[k]];
                local += p.bary[k] * (n.x - n.rest);
            }
            const Index block = p.vertex / MeshSkinning::VerticesPerBlock;
            if (block != currentBlock && !pose.morphWeights.empty())
            {
                currentBlock = block;
                morphed = skin.MorphOffsets(block, pose.morphWeights, morphOffsets);
            }
            auto bind = skin.bindVertices[p.vertex].position;
            if (morphed) { bind += morphOffsets[p.vertex - skin.blocks[block].first]; }
            const glm::vec4 v(bind, 1.f);
            const float a = .72f * p.weights.x, b = .72f * p.weights.y;
            const float amount = weight * (a + b);
            auto& vertex = pose.vertices[p.vertex];
            vertex.position += amount * (basis * local) - a * Vec(delta[0] * v) - b * Vec(delta[1] * v);
            // Differentiate the same correction once per vertex. Outside the
            // cage the clamped coordinate is constant along its outward axis.
            Mat d = gradient[p.tet];
            for (Index k = 0; k < 3; ++k) { d[k] *= p.derivative[k]; }
            const Mat F = Mat(1.f) + amount * d * glm::transpose(basis) - a * rotation[0] - b * rotation[1];
            vertex.normal = UnitOr(Cofactor(F) * vertex.normal, vertex.normal);
            const Vec t(vertex.tangent);
            Vec next = F * t;
            next -= vertex.normal * glm::dot(next, vertex.normal);
            vertex.tangent = glm::vec4(UnitOr(next, t), vertex.tangent.w);
        }
        dirty.insert(dirty.end(), blocks.begin(), blocks.end());
    }
}
