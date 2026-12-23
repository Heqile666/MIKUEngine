#include "mikupch.h"
#include "GarmentOffline.h"
#include "GarmentTethers.h"
#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <execution>
#include <numeric>
#include <unordered_map>

namespace MIKU
{
namespace
{
    using Id = std::uint32_t;
    using V = glm::vec3;
    using M = glm::mat3;
    using Points = std::vector<V>;
    constexpr float Pi = 3.141592653589793f;
    float Norm2(const V& v) { return glm::dot(v, v); }
    bool Finite(const V& v) { return std::isfinite(Norm2(v)); }
    V Limit(V v, float magnitude)
    {
        const float s = Norm2(v);
        return s > magnitude * magnitude ? v * (magnitude / std::sqrt(s)) : v;
    }

    float Painted(const std::vector<float>& values, Id i, float fallback)
    { return values.empty() || values[i] < 0.f ? fallback : values[i]; }

    #include "GarmentOfflineContact.inl"

    // A triangle's two columns of F are derivatives in an orthonormal yarn
    // frame built on the rest mesh, so an authored fold starts strain-free.
    struct Membrane
    {
        glm::uvec3 nodes;
        V warp, weft;
        float area;
    };

    struct Hinge
    {
        glm::uvec4 nodes;
        float rest, scale;
    };

    // Signed angle about x0 -> x1. The triangles share the same edge in
    // opposite order. Return false rather than differentiate a collapsed face.
    bool Angle(const glm::uvec4& i, const Points& x, float& angle, V* g)
    {
        const V edge = x[i.y] - x[i.x], u = x[i.z] - x[i.x], v = x[i.w] - x[i.x];
        const V n = glm::cross(edge, u), m = glm::cross(v, edge);
        const float ee = Norm2(edge), nn = Norm2(n), mm = Norm2(m);
        if (ee < 1.e-12f || (std::min)(nn, mm) < ee * 1.e-10f) { return false; }
        const float length = std::sqrt(ee);
        angle = std::atan2(glm::dot(edge, glm::cross(n, m)) / length, glm::dot(n, m));
        if (g)
        {
            g[2] = n * (-length / nn);
            g[3] = m * (-length / mm);
            g[1] = -(glm::dot(edge, u) * g[2] + glm::dot(edge, v) * g[3]) / ee;
            g[0] = -g[1] - g[2] - g[3];
        }
        return true;
    }

    // Store the square root of a rank-one PSD Hessian contribution. The
    // gradients sum to zero; omitting g0 reduces memory bandwidth in CG.
    template<int N> struct Row
    {
        glm::vec<N, Id> nodes;
        V g[N - 1];
        void Add(const Points& x, Points& y) const
        {
            const V x0 = x[nodes[0]];
            float dot = 0.f;
            for (int j = 1; j < N; ++j) { dot += glm::dot(g[j - 1], x[nodes[j]] - x0); }
            V force(0.f);
            for (int j = 1; j < N; ++j)
            {
                const V f = dot * g[j - 1];
                y[nodes[j]] += f;
                force += f;
            }
            y[nodes[0]] -= force;
        }
    };
    struct LinearContact
    {
        const Contact* pair;
        M hessian;
        float kt;
    };

    struct LinearSystem
    {
        std::vector<Row<3>> membrane;
        std::vector<Row<4>> bending;
        std::vector<LinearContact> contacts;
        std::vector<M> diagonal;
        Points force, residual, direction, z, product, dx;
        Id count = 0;

        void Resize(Id n, Id total, Id faces, Id edges)
        {
            count = n;
            membrane.reserve(faces * 3);
            bending.reserve(edges);
            diagonal.resize(total);
            force.resize(total); residual.resize(total); direction.resize(total);
            z.resize(total); product.resize(total); dx.resize(total);
            std::fill(direction.begin(), direction.end(), V(0.f));
        }

        template<int N> void Add(std::vector<Row<N>>& rows, glm::vec<N, Id> indices,
                                 const V* gradient, float weightedStrain, float curvature)
        {
            Row<N> r;
            r.nodes = indices;
            const float scale = std::sqrt(curvature);
            for (int k = 0; k < N; ++k)
            {
                const auto i = indices[k];
                force[i] -= weightedStrain * gradient[k];
                const V v = scale * gradient[k];
                diagonal[i] += glm::outerProduct(v, v);
                if (k) { r.g[k - 1] = v; }
            }
            rows.push_back(r);
        }

        double Apply(const std::vector<float>& inertia)
        {
            for (Id i = 0; i < count; ++i) { product[i] = inertia[i] * direction[i]; }
            for (const auto& r : membrane) { r.Add(direction, product); }
            for (const auto& r : bending) { r.Add(direction, product); }
            for (const auto& c : contacts)
            {
                const auto& pair = *c.pair;
                const V d = c.hessian * pair.Difference(direction);
                for (int j = 0; j < 4; ++j)
                { if (pair.nodes[j] < count) { product[pair.nodes[j]] += pair.w[j] * d; } }
            }
            double sum = 0.;
            for (Id i = 0; i < count; ++i) { sum += glm::dot(direction[i], product[i]); }
            return sum;
        }

        // Block Jacobi PCG. Body and pin nodes have zero direction throughout,
        // which eliminates fixed degrees of freedom without rebuilding rows.
        double Solve(const std::vector<float>& inertia, GarmentStats& stats)
        {
            double rr0 = 0., rz = 0.;
            stats.residual = 0.f;
            for (Id i = 0; i < count; ++i)
            {
                dx[i] = V(0.f);
                if (inertia[i] == 0.f) { direction[i] = V(0.f); continue; }
                const auto inverse = glm::inverse(diagonal[i]);
                diagonal[i] = inverse;
                const V r = force[i];
                residual[i] = r;
                direction[i] = inverse * r;
                rr0 += Norm2(r);
                rz += glm::dot(direction[i], r);
            }
            if (rr0 < 1.e-14) { return 0.; }
            for (int iteration = 0; iteration < 24; ++iteration)
            {
                const double pAp = Apply(inertia);
                if (!(pAp > 0. && rz > 0.)) { break; }
                const float alpha = float(rz / pAp);
                double nextRz = 0., rr = 0.;
                for (Id i = 0; i < count; ++i)
                {
                    if (!inertia[i]) { continue; }
                    dx[i] += alpha * direction[i];
                    const V r = residual[i] - alpha * product[i];
                    residual[i] = r;
                    z[i] = diagonal[i] * r;
                    nextRz += glm::dot(z[i], r);
                    rr += Norm2(r);
                }
                ++stats.iterations;
                stats.residual = float(std::sqrt(rr / rr0));
                if (stats.residual < .008f || nextRz < 1.e-6 * rz) { break; }
                const float beta = float(nextRz / rz);
                for (Id i = 0; i < count; ++i)
                { if (inertia[i]) { direction[i] = z[i] + beta * direction[i]; } }
                rz = nextRz;
            }
            double descent = 0.;
            for (Id i = 0; i < count; ++i) { descent += glm::dot(force[i], dx[i]); }
            return descent;
        }
    };

    bool Valid(const GarmentMaterial& m)
    {
        return m.density > 0.f && m.warp >= 0.f && m.weft >= 0.f && m.shear >= 0.f &&
               m.bending >= 0.f && m.buckling >= 0.f && m.buckling <= 1.f &&
               m.thickness > 0.f && m.friction >= 0.f && m.frequency >= 0.f &&
               m.limit > 0.f && m.damping >= 0.f && m.gain >= 0.f &&
               m.motionAir >= 0.f && m.motionAir <= 2.f && m.foldSupport >= 0.f && m.foldSupport <= 1.f &&
               std::isfinite(m.density + m.warp + m.weft + m.shear + m.bending + m.thickness +
                             m.friction + m.frequency + m.limit + m.damping + m.gain + std::abs(m.floor));
    }
}

struct GarmentOffline::Data
{
    Id count = 0;
    bool seeded = false;
    std::vector<Membrane> membrane;
    std::vector<Hinge> hinges;
    std::vector<GarmentTether> tethers;
    std::vector<GarmentMesh::Backstop> backstops;
    std::vector<glm::uvec3> bodyTriangles;
    std::vector<float> area, mobility, follow, maxDistance, thickness, inertia, invMass;
    struct Span { Id i, j; float length; };
    std::vector<Span> spans;
    Points fitted, reference, x, old, velocity, target, travel, centre, trial, normals, prediction;
    Collision collision;
    std::vector<Contact> contacts;
    LinearSystem system;

    bool Configure(const GarmentMesh& mesh)
    {
        if (mesh.rest.empty() || mesh.triangles.empty() ||
            mesh.mobility.size() != mesh.rest.size() || mesh.rest.size() + mesh.bodyRest.size() >= UINT32_MAX ||
            (!mesh.backstops.empty() && mesh.backstops.size() != mesh.rest.size()) ||
            (!mesh.follow.empty() && mesh.follow.size() != mesh.rest.size()) ||
            (!mesh.uv.empty() && mesh.uv.size() != mesh.rest.size()) || !mesh.ValidPaint()) { return false; }
        count = Id(mesh.rest.size());
        mobility = mesh.mobility;
        for (float m : mobility) { if (!(m >= 0.f && m <= 1.f)) { return false; } }
        maxDistance = mesh.maxDistance;
        thickness = mesh.thickness;
        for (Id i = 0; i < maxDistance.size(); ++i)
        { if (maxDistance[i] == 0.f) { mobility[i] = 0.f; } }
        follow = mesh.follow;
        if (follow.empty()) { follow.assign(count, 1.f); }
        for (float f : follow) { if (!std::isfinite(f) || f < 0.f) { return false; } }
        reference = mesh.rest;
        reference.insert(reference.end(), mesh.bodyRest.begin(), mesh.bodyRest.end());
        for (const V& p : reference) { if (!Finite(p)) { return false; } }
        const Id total = Id(reference.size());
        x.resize(total); old.resize(total); trial.resize(total);
        velocity.resize(count); target.resize(count); travel.resize(count);
        centre.resize(count); normals.resize(count);
        area.resize(count); inertia.resize(count); invMass.resize(total);
        struct Edge { Id opposite; float area, alignment; };
        std::unordered_map<std::uint64_t, Edge> edges;
        const auto addEdge = [&](Id a, Id b, Id opp, float faceArea, V warp) {
            if (a > b) { std::swap(a, b); }
            const std::uint64_t key = (std::uint64_t(a) << 32) | b;
            const auto v = reference[b] - reference[a];
            const float len2 = Norm2(v);
            if (len2 <= 1.e-12f) { return; }
            const float alignment = glm::dot(v, warp) / std::sqrt(len2);
            const auto pair = edges.emplace(key, Edge{opp, faceArea, alignment * alignment});
            if (pair.second)
            {
                collision.edges.primitives.push_back({a, b});
                if (a < count) { spans.push_back({a, b, std::sqrt(len2)}); }
                return;
            }
            auto& e = pair.first->second;
            if (a >= count || e.opposite == UINT32_MAX || e.opposite == opp) { return; }
            const glm::uvec4 nodes(a, b, e.opposite, opp);
            float angle;
            if (Angle(nodes, reference, angle, nullptr))
            {
                const float yarn = .5f * (e.alignment + alignment * alignment);
                const float weight = 1.2f - .4f * yarn;
                // Integrated curvature scales with edge length over mean height.
                hinges.push_back({nodes, angle, weight * glm::clamp(len2 / (faceArea + e.area), .05f, 12.f)});
            }
            e.opposite = UINT32_MAX;
        };
        for (const auto& f : mesh.triangles)
        {
            if (f.x >= count || f.y >= count || f.z >= count) { return false; }
            const V u = reference[f.y] - reference[f.x], v = reference[f.z] - reference[f.x];
            const V n = glm::cross(u, v);
            const float twiceArea = glm::length(n);
            if (!(twiceArea > 1.e-10f)) { continue; }
            const V normal = n / twiceArea;
            V warp = V(0.f);
            if (!mesh.uv.empty())
            {
                const auto a = mesh.uv[f.y] - mesh.uv[f.x], b = mesh.uv[f.z] - mesh.uv[f.x];
                warp = v * a.x - u * b.x;
                if (!Finite(warp)) { return false; }
            }
            if (Norm2(warp) < 1.e-16f) { warp = V(0.f, 1.f, 0.f) - normal.y * normal; }
            if (Norm2(warp) < 1.e-12f) { warp = u; }
            warp = glm::normalize(warp);
            const V weft = glm::cross(normal, warp);
            const V du = glm::cross(v, normal) / twiceArea, dv = glm::cross(normal, u) / twiceArea;
            const auto gradient = [&](V axis) {
                const float a = glm::dot(du, axis), b = glm::dot(dv, axis);
                return V(-a - b, a, b);
            };
            const float faceArea = .5f * twiceArea;
            membrane.push_back({f, gradient(warp), gradient(weft), faceArea});
            collision.faces.primitives.push_back(f);
            for (int i = 0; i < 3; ++i)
            {
                area[f[i]] += faceArea / 3.f;
                addEdge(f[i], f[(i + 1) % 3], f[(i + 2) % 3], faceArea, warp);
            }
        }
        if (membrane.empty()) { return false; }
        for (Id i = 0; i < count; ++i)
        {
            if (area[i] == 0.f) { mobility[i] = 0.f; }
            area[i] = (std::max)(area[i], 1.e-6f);
        }
        for (auto f : mesh.bodyTriangles)
        {
            if (f.x >= mesh.bodyRest.size() || f.y >= mesh.bodyRest.size() || f.z >= mesh.bodyRest.size())
            { return false; }
            f += glm::uvec3(count);
            collision.faces.primitives.push_back(f);
            for (int i = 0; i < 3; ++i)
            { addEdge(f[i], f[(i + 1) % 3], f[(i + 2) % 3], 0.f, V(0.f)); }
        }
        for (const auto& patch : mesh.backstops)
        {
            if (patch.extent < 0.f || !std::isfinite(patch.extent) ||
                (patch.extent > 0.f && (patch.face >= mesh.bodyTriangles.size() || !Finite(patch.bary))))
            { return false; }
        }
        backstops = mesh.backstops;
        if (!backstops.empty()) { bodyTriangles = mesh.bodyTriangles; }
        tethers = GarmentTethers(mesh, mobility);
        collision.Build(reference);
        system.Resize(count, total, Id(membrane.size()), Id(hinges.size()));
        return true;
    }

    void Seed(const GarmentFrame& frame)
    {
        std::copy(frame.targets.begin(), frame.targets.end(), x.begin());
        std::copy(frame.body.begin(), frame.body.end(), x.begin() + count);
        std::fill(velocity.begin(), velocity.end(), V(0.f));
        std::fill(travel.begin(), travel.end(), V(0.f));
        // Capture actual initial clearance after skinning, not the T-pose
        // distance. The shell material gradients still use the rest mesh.
        reference = x;
        target = frame.targets;
        seeded = true;
    }

    // Predict absolute material-space positions. Inertial targets include
    // semi-implicit normal drag and a weak, mobility-dependent attachment.
    void Predict(const GarmentFrame& frame)
    {
        const auto& m = frame.material;
        const float h = frame.dt, h2 = h * h, damping = std::exp(-m.damping * h);
        const V air = frame.airVelocity * m.motionAir;
        const float unfold = 1.f - std::exp(-2.f * Pi * m.frequency * h);
        const M transform(frame.previousToCurrent);
        for (Id i = 0; i < x.size(); ++i)
        { old[i] = V(frame.previousToCurrent * glm::vec4(x[i], 1.f)); }
        std::copy(frame.body.begin(), frame.body.end(), x.begin() + count);
        std::fill(normals.begin(), normals.end(), V(0.f));
        for (const auto& face : membrane)
        {
            const auto f = face.nodes;
            const V n = glm::cross(old[f.y] - old[f.x], old[f.z] - old[f.x]);
            normals[f.x] += n; normals[f.y] += n; normals[f.z] += n;
        }
        for (Id i = 0; i < count; ++i)
        {
            const V p = frame.targets[i];
            const V motion = p - V(frame.previousToCurrent * glm::vec4(target[i], 1.f));
            const V acceleration = Limit((motion / h - transform * travel[i]) / h, 65.f);
            travel[i] = motion / h;
            if (mobility[i] == 0.f)
            {
                x[i] = centre[i] = p;
                inertia[i] = invMass[i] = 0.f;
                continue;
            }
            const float mass = area[i] * m.density;
            const float omega = 2.f * Pi * m.frequency * follow[i];
            const float stiffness = 5.f * omega * omega * h2 / (std::max)(.04f, mobility[i] * mobility[i]);
            const V previousSpeed = transform * velocity[i];
            V speed = damping * previousSpeed;
            speed += (travel[i] - speed) * (1.f - std::exp(-1.9f * omega * h));
            // The skinned contact patch shields nearby cloth from external
            // flow, while drag on the cloth's own motion remains active.
            float exposure = 1.f;
            if (!backstops.empty() && backstops[i].extent > 0.f)
            {
                const auto& patch = backstops[i];
                const auto t = bodyTriangles[patch.face];
                const V skin = frame.body[t.x] * patch.bary.x + frame.body[t.y] * patch.bary.y +
                               frame.body[t.z] * patch.bary.z;
                exposure = glm::smoothstep(0.f, patch.extent, glm::distance(old[i], skin));
            }
            const V normal = normals[i] / std::sqrt((std::max)(1.e-24f, Norm2(normals[i])));
            const V flow = air * exposure - previousSpeed;
            const float vn = glm::dot(normal, flow);
            const float drag = .60f * h * std::abs(vn) / m.density;
            const V slip = flow - vn * normal;
            speed += vn * (drag / (1.f + drag)) * normal + slip * (std::min)(.3f, h * .42f * glm::length(slip));
            const V predicted = old[i] + h * speed + h2 * (frame.gravity + (1.f - m.gain) * acceleration);
            centre[i] = predicted + (p - predicted) * (stiffness / (1.f + stiffness));
            // Support a shortened chord and prevent it folding behind its pin.
            // Within the free cone neither term pulls the hem to its target.
            // Bias the prediction before the travel and contact constraints.
            const auto& tether = tethers[i];
            if (tether.pin != i && m.foldSupport > 0.f)
            {
                const V pin = frame.targets[tether.pin];
                const V chord = centre[i] - pin;
                const float length = (std::max)(glm::length(chord), 1.e-7f);
                const float preferred = m.foldSupport * tether.chord;
                const V outward = (chord / length) * (std::max)(0.f, preferred - length);
                const V axis = (p - pin) / std::sqrt((std::max)(1.e-16f, Norm2(p - pin)));
                const float axial = (std::max)(0.f, m.foldSupport * preferred -
                                               glm::dot(chord, axis) - glm::dot(outward, axis));
                centre[i] += mobility[i] * unfold * (outward + axial * axis);
            }
            x[i] = p + Limit(centre[i] - p, Painted(maxDistance, i, m.limit) * mobility[i]);
            inertia[i] = (1.f + stiffness) * mass / h2;
            invMass[i] = 1.f / mass;
        }
        target = frame.targets;
    }

    // Backward-Euler incremental potential. Assemble only PSD terms J^T K J
    // for the linear solve, but check every trial against the nonlinear energy.
    // Friction is lagged for one Newton iteration, with a Coulomb force bound.
    template<bool Build>
    double Energy(const Points& p, const GarmentMaterial& m)
    {
        if constexpr (Build)
        {
            system.membrane.clear();
            system.bending.clear();
            system.contacts.clear();
        }
        double energy = 0.;
        for (Id i = 0; i < count; ++i)
        {
            const V delta = p[i] - centre[i];
            energy += .5 * inertia[i] * Norm2(delta);
            if constexpr (Build)
            {
                system.diagonal[i] = M(inertia[i]);
                system.force[i] = -inertia[i] * delta;
            }
        }
        for (const auto& t : membrane)
        {
            const auto f = t.nodes;
            const V e = p[f.y] - p[f.x], q = p[f.z] - p[f.x];
            const V a = t.warp.y * e + t.warp.z * q;
            const V b = t.weft.y * e + t.weft.z * q;
            const auto stretch = [&](const V& yarn, const V& derivative, float elasticity) {
                const float length = std::sqrt((std::max)(1.e-18f, Norm2(yarn)));
                const float strain = length - 1.f;
                const float k = t.area * elasticity * (strain < 0.f ? m.buckling : 1.f);
                energy += .5 * k * strain * strain;
                if constexpr (Build)
                {
                    const V direction = yarn / length;
                    const V g[3] = {derivative.x * direction, derivative.y * direction, derivative.z * direction};
                    system.Add(system.membrane, f, g, k * strain, k);
                }
            };
            stretch(a, t.warp, m.warp);
            stretch(b, t.weft, m.weft);
            const float skew = glm::dot(a, b), k = t.area * m.shear;
            energy += .5 * k * skew * skew;
            if constexpr (Build)
            {
                V g[3];
                for (int j = 0; j < 3; ++j) { g[j] = t.warp[j] * b + t.weft[j] * a; }
                system.Add(system.membrane, f, g, k * skew, k);
            }
        }
        for (const auto& hinge : hinges)
        {
            V g[4];
            float angle;
            if (!Angle(hinge.nodes, p, angle, Build ? g : nullptr)) { continue; }
            float d = angle - hinge.rest;
            if (d > Pi) { d -= 2.f * Pi; }
            else if (d < -Pi) { d += 2.f * Pi; }
            const float k = hinge.scale * m.bending;
            constexpr float threshold = .35f;
            // Piecewise quadratic potential with a continuous moment through
            // the buckling threshold and a softer post-buckling tangent.
            const float excess = d - glm::clamp(d, -threshold, threshold);
            energy += .5 * k * (d * d - (1.f - m.buckling) * excess * excess);
            if constexpr (Build)
            {
                const float moment = k * (d - (1.f - m.buckling) * excess);
                system.Add(system.bending, hinge.nodes, g, moment, k * (excess ? m.buckling : 1.f));
            }
        }
        const float kn = 480.f;
        for (Id i = 0; i < contacts.size(); ++i)
        {
            const auto& c = contacts[i];
            const V delta = c.Difference(p);
            const float penetration = (std::max)(c.gap - glm::dot(delta, c.n), 0.f);
            const V slip = delta - c.Difference(old);
            const V tangent = slip - glm::dot(slip, c.n) * c.n;
            float friction;
            if constexpr (Build)
            {
                friction = kn * (std::min)(.35f, m.friction * penetration / (std::max)(.0002f, glm::length(tangent)));
                const float normal = penetration > 0.f ? kn : 0.f;
                const M H = M(friction) + (normal - friction) * glm::outerProduct(c.n, c.n);
                system.contacts.push_back({&c, H, friction});
                const V reaction = kn * penetration * c.n - friction * tangent;
                for (int j = 0; j < 4; ++j)
                {
                    const Id v = c.nodes[j];
                    if (v >= count) { continue; }
                    system.force[v] += c.w[j] * reaction;
                    system.diagonal[v] += c.w[j] * c.w[j] * H;
                }
            }
            else { friction = system.contacts[i].kt; }
            energy += .5 * (kn * penetration * penetration + friction * Norm2(tangent));
        }
        return energy;
    }

    void EnforceLimits(const GarmentMaterial& m)
    {
        for (Id i = 0; i < count; ++i)
        {
            const float radius = Painted(maxDistance, i, m.limit) * mobility[i];
            V delta = Limit(x[i] - target[i], radius);
            const float floor = (std::min)(m.floor + Painted(thickness, i, m.thickness) - target[i].y, radius);
            if (delta.y < floor)
            {
                delta = Limit(V(delta.x, 0.f, delta.z), std::sqrt((std::max)(0.f, radius * radius - floor * floor)));
                delta.y = floor;
            }
            x[i] = target[i] + delta;
        }
    }

    // The finite penalty cannot by itself prevent a crossing. Re-sweep after
    // the nonlinear solve, then correct remaining normal motion by inverse mass.
    // A kinematic pin or a hard travel bound wins an infeasible contact.
    void Correct(const GarmentMaterial& m, unsigned iterations)
    {
        // A knee pressing into several overlapping layers propagates a correction
        // across many small edges. Alternate contact and stretch projections.
        // As in the live solver, each collision iteration spans two sweeps.
        for (unsigned sweep = 0; sweep < 2 * iterations; ++sweep)
        {
            float largest = 0.f;
            for (const auto& c : contacts)
            {
                const V delta = c.Difference(x);
                const float gap = c.gap - glm::dot(c.n, delta);
                if (gap <= 1.e-6f) { continue; }
                float mass = 0.f;
                for (int i = 0; i < 4; ++i) { mass += c.w[i] * c.w[i] * invMass[c.nodes[i]]; }
                if (mass <= 0.f) { continue; }
                const V motion = delta - c.Difference(old);
                const V slip = motion - glm::dot(motion, c.n) * c.n;
                const V push = (gap * c.n - Limit(slip, m.friction * gap)) / mass;
                for (int i = 0; i < 4; ++i)
                {
                    const Id j = c.nodes[i];
                    if (j < count)
                    { x[j] += Limit((c.w[i] * invMass[j]) * push, (std::max)(gap * 1.5f, .0001f)); }
                }
                largest = (std::max)(largest, gap);
            }
            // Limit strain introduced by the inverse-mass projection. Include
            // the animated endpoint distance so pinned spans stay feasible.
            for (const auto& edge : spans)
            {
                const auto i = edge.i, j = edge.j;
                const V direction = x[j] - x[i];
                const float length = glm::length(direction);
                const float high = (std::max)(edge.length * 1.08f, glm::distance(target[j], target[i]));
                if (length <= high || !(mobility[i] + mobility[j])) { continue; }
                const V shift = direction * ((length - high) / (length * (mobility[i] + mobility[j])));
                x[i] += mobility[i] * shift;
                x[j] -= mobility[j] * shift;
                largest = (std::max)(largest, length - high);
            }
            EnforceLimits(m);
            if (largest < 1.e-5f) { break; }
        }
    }

    void Detect(const GarmentFrame& frame, GarmentStats& stats)
    {
        const auto& settings = frame.collision;
        collision.Detect(old, x, reference, count, thickness, frame.material.thickness, settings, contacts);
        // The animated fit can include tightly layered trim or partially embedded
        // collision surfaces. Permit the fitted gap if this contact plane could
        // not separate the seeded layers. Keep CCD for well-separated pairs.
        contacts.erase(std::remove_if(contacts.begin(), contacts.end(), [&](Contact& c) {
            const float gap = glm::dot(c.n, c.Difference(fitted));
            if (gap < c.gap && glm::dot(c.n, c.Difference(reference)) <= c.thickness) { c.gap = gap; }
            // Scale the target gap from the same unconstrained prediction in
            // both detection passes. Scaling the correction on every sweep
            // would turn partial recovery into full recovery at high budgets.
            if (settings.recovery > 0.f && settings.recovery < 1.f)
            {
                const float predicted = glm::dot(c.n, c.Difference(prediction));
                if (predicted < c.gap) { c.gap = glm::mix(predicted, c.gap, settings.recovery); }
            }
            return glm::dot(c.n, c.Difference(x)) >= c.gap;
        }), contacts.end());
        unsigned body = 0;
        for (const auto& c : contacts) { body += c.body; }
        stats.bodyContacts = (std::max)(body, stats.bodyContacts);
        stats.selfContacts = (std::max)(unsigned(contacts.size()) - body, stats.selfContacts);
        // Keep diagnostics at zero recovery but omit both the normal and
        // friction terms from the energy and the final correction.
        if (settings.recovery == 0.f) { contacts.clear(); }
    }

    bool Advance(const GarmentFrame& frame, GarmentStats& stats)
    {
        Predict(frame);
        const auto& m = frame.material;
        fitted = frame.targets;
        fitted.insert(fitted.end(), frame.body.begin(), frame.body.end());
        EnforceLimits(m);
        if (frame.collision.recovery > 0.f && frame.collision.recovery < 1.f) { prediction = x; }
        Detect(frame, stats);
        trial = x;
        for (int pass = 0; pass < 4; ++pass)
        {
            const double e = Energy<true>(x, m);
            const double descent = system.Solve(inertia, stats);
            if (!std::isfinite(e + descent + stats.residual)) { return false; }
            if (descent < 1.e-10) { break; }
            bool accepted = false;
            for (float alpha = 1.f; alpha >= 1.f / 32.f; alpha *= .5f)
            {
                for (Id i = 0; i < count; ++i) { trial[i] = x[i] + alpha * system.dx[i]; }
                const double next = Energy<false>(trial, m);
                if (next <= e - .0001 * double(alpha) * descent)
                {
                    x.swap(trial);
                    accepted = true;
                    break;
                }
            }
            if (!accepted) { break; }
        }
        EnforceLimits(m);
        Detect(frame, stats);
        Correct(m, frame.collision.iterations);
        for (Id i = 0; i < count; ++i)
        {
            if (!Finite(x[i])) { return false; }
            // Bound energy introduced by resolving fast impacts while allowing
            // arbitrary common translation of the character and its garment.
            velocity[i] = travel[i] + Limit((x[i] - old[i]) / frame.dt - travel[i], 2.5f);
        }
        return true;
    }
};

GarmentOffline::GarmentOffline() = default;
GarmentOffline::~GarmentOffline() = default;
GarmentOffline::GarmentOffline(GarmentOffline&&) noexcept = default;
GarmentOffline& GarmentOffline::operator=(GarmentOffline&&) noexcept = default;

bool GarmentOffline::Bind(const GarmentMesh& mesh, std::string& error)
{
    error.clear();
    data = std::make_unique<Data>();
    if (data->Configure(mesh)) { return true; }
    data.reset();
    error = "Offline garment requires a finite indexed surface and valid mobility, follow, maxDistance, thickness and backstop arrays";
    return false;
}

bool GarmentOffline::Step(const GarmentFrame& frame, std::vector<V>& solved,
                          GarmentStats& stats, std::string& error)
{
    error.clear();
    stats = {};
    if (!data || frame.targets.size() != data->count || frame.body.size() != data->x.size() - data->count ||
        !(frame.dt >= 0.f && frame.dt <= .1f) || !Finite(frame.gravity) || !Valid(frame.material) ||
        !frame.collision.Valid() || !Finite(frame.airVelocity) ||
        !std::all_of(frame.targets.begin(), frame.targets.end(), Finite) ||
        !std::all_of(frame.body.begin(), frame.body.end(), Finite) ||
        !std::isfinite(glm::determinant(frame.previousToCurrent)))
    {
        error = "Invalid offline garment frame, material, collision settings, or geometry";
        return false;
    }
    if (!data->seeded || frame.dt == 0.f) { data->Seed(frame); }
    else if (!data->Advance(frame, stats))
    {
        data->seeded = false;
        error = "Offline garment produced a non-finite solution";
        return false;
    }
    solved.assign(data->x.begin(), data->x.begin() + data->count);
    return true;
}
}
