// Included by SecondaryMotion.cpp. SI units, fixed-step solve in material space.
#include "Engine/Animation/FittedTissue.h"
#include "Engine/Animation/ContactTransform.h"
#include "Engine/Animation/TriangleProjection.h"
#include <array>
#include <numeric>
#include <set>

namespace MIKU
{
    namespace tissue
    {
        using V = glm::vec3;
        using M = glm::mat3;
        using Index = std::uint32_t;
        constexpr Index N = 5, Plane = N * N, Layers = 3;
        constexpr float Tau = 6.283185307f;
        V Unit(V v, V fallback)
        {
            const float s = glm::dot(v, v);
            return s > 1.e-12f ? v / std::sqrt(s) : fallback;
        }
        V Cap(V v, float r)
        {
            const float s = glm::dot(v, v);
            return s > r * r ? v * (r / std::sqrt(s)) : v;
        }
        M Cofactor(const M& f)
        {
            return {glm::cross(f[1], f[2]), glm::cross(f[2], f[0]), glm::cross(f[0], f[1])};
        }
        M Frame(V normal)
        {
            const auto z = Unit(normal, {0, 0, 1});
            const auto y = std::abs(z.y) < .94f ? V(0, 1, 0) : V(0, 0, 1);
            const auto x = Unit(glm::cross(y, z), {1, 0, 0});
            return {x, glm::cross(z, x), z};
        }
        struct Surface
        {
            Index vertex;
            float weight, limit;
            V material; // normalized stiffness, incompressibility, density multiplier
            V boundary; // pin, damping ratio, collision thickness
        };
        struct Embedded
        {
            Index vertex, element;
            glm::vec4 bary;
            float weight, limit;
            Index section = UINT32_MAX;
        };
        struct LayerPoint
        {
            Index vertex;
            glm::uvec3 sources;
            V weights;
        };
        struct Warp
        {
            V delta{};
            M gradient{0.f};
        };
        struct Node
        {
            V rest{}, x{}, target{}, velocity{}, previous{};
            V material{}, boundary{};
            float mass = 0.f, limit = 0.f;
            struct Ref
            {
                Index element, corner;
            };
            std::vector<Ref> adjacent;
        };
        struct Tet
        {
            std::array<Index, 4> id;
            std::array<V, 4> g;
            float volume, mu, lambda;
            glm::vec2 multiplier{};
        };
        struct Patch
        {
            // Each column follows the sampled surface, with a fixed deep face.
            // The layers share nodes so the skin, soft core and attachment
            // exchange forces instead of overlaying unrelated spring responses.
            std::vector<Node> nodes;
            Index fixed = Plane, hip = UINT32_MAX, knee = UINT32_MAX;
            static constexpr Index Sectors = 12;
            // Deep muscle, compliant subcutaneous tissue and the surface.
            // Adjacent layers exchange forces through their shared nodes.
            static constexpr std::array<float, Layers + 1> layerDepth{0.f, .44f, .79f, 1.f};
            static constexpr std::array<float, Layers> shearScale{1.55f, .56f, 1.12f};
            static constexpr std::array<float, Layers> densityScale{1.08f, .92f, 1.f};
            std::array<float, N> coreArea{}, restArea{};
            std::vector<Tet> elements;
            std::vector<Embedded> points;
            Index body = UINT32_MAX, bodyOutline = UINT32_MAX;
            std::map<Index, std::vector<LayerPoint>> layers;
            std::vector<std::pair<Index, glm::mat4>> drivers;
            MotionTuning tuning;
            bool thigh = false, authored = false;
            int side = 0;
            M basis{1}, rotation{1};
            M lastFrame{1}, frameRate{0}, frameAcceleration{0};
            V center{}, driver{}, travel{}, acceleration{};
            float depth = 0.f;
            unsigned samples = 0;

            std::set<Index> coverings;
            struct Probe
            {
                V rest;
                Index element;
                glm::vec4 bary;
                float transfer, cover;
            };
            struct Span { V a, b; };
            struct Pressure
            {
                Index id;
                V normal, travel;
                float gap, friction, weight = 1.f;
            };
            std::vector<Probe> probes;
            std::vector<Span> previousSpans;
            std::vector<Pressure> pressure;
            V boundsMin{1.e30f}, boundsMax{-1.e30f};

            // Sample the actual curved skin. Cage corners extend outside the
            // silhouette, and a fingertip can pass between two cage nodes.
            void BindProbes(const MeshSkinning& skin)
            {
                std::map<std::array<int,3>, const Embedded*> cells;
                for (const auto& e : points)
                {
                    if (e.weight < .035f) { continue; }
                    const V p = glm::transpose(basis) * (skin.referenceVertices[e.vertex].position - center);
                    const auto q = glm::ivec3(glm::floor(p / .009f));
                    auto& best = cells[{q.x, q.y, q.z}];
                    if (!best || e.weight > best->weight) { best = &e; }
                }
                for (const auto& entry : cells)
                {
                    const auto& e = *entry.second;
                    const V p = glm::transpose(basis) * (skin.referenceVertices[e.vertex].position - center);
                    probes.push_back({p, e.element, e.bary, 1.f, 0.f});
                    boundsMin = glm::min(boundsMin, p);
                    boundsMax = glm::max(boundsMax, p);
                }
                // A raised seam or a fold can be in contact before the skin.
                // Transfer its load through the same triangle used to carry
                // the cloth with the body. Never count an outline as mass.
                if (thigh || authored || layers.empty()) { return; }
                const M inverse = glm::transpose(basis);
                std::map<std::array<int,3>, const LayerPoint*> shell;
                for (const auto& [slot, links] : layers)
                {
                    if (slot==bodyOutline || !coverings.count(slot)) { continue; }
                    for (const auto& link : links)
                    {
                        const V p=inverse*(skin.referenceVertices[link.vertex].position-center);
                        const auto q=glm::ivec3(glm::floor(p/.008f));
                        auto& outer=shell[{q.x,q.y,q.z}];
                        if (!outer || p.z>(inverse*(skin.referenceVertices[outer->vertex].position-center)).z)
                        { outer=&link; }
                    }
                }
                for (const auto& [key, link] : shell)
                {
                    const V p=inverse*(skin.referenceVertices[link->vertex].position-center);
                    for (int k=0;k<3;++k)
                    {
                        if (!link->sources[k]) { continue; }
                        const auto& e=points[link->sources[k]-1];
                        const float transfer=link->weights[k]*e.weight;
                        if (transfer < .04f) { continue; }
                        const V support=inverse*(skin.referenceVertices[e.vertex].position-center);
                        if (p.z<=support.z) { continue; }
                        probes.push_back({p,e.element,e.bary,transfer,p.z-support.z});
                        boundsMin=glm::min(boundsMin,p);
                        boundsMax=glm::max(boundsMax,p);
                    }
                }
            }

            void PreparePressure(const MotionRig& rig, const std::vector<glm::mat4>& globals, V origin, int steps)
            {
                pressure.clear();
                const bool seeded = samples > 1 && previousSpans.size() == rig.touches.size();
                previousSpans.resize(rig.touches.size());
                const M inverse = glm::transpose(rotation);
                for (size_t j = 0; j < rig.touches.size(); ++j)
                {
                    const auto& touch = rig.touches[j];
                    const auto& c = touch.shape;
                    const auto& ga = globals[c.a];
                    const auto& gb = globals[c.b];
                    const V a = inverse * (V(ga * glm::vec4(c.offsetA,1.f)) - origin);
                    const V b = inverse * (V(gb * glm::vec4(c.offsetB,1.f)) - origin);
                    const Span prev = seeded ? previousSpans[j] : Span{a,b};
                    previousSpans[j] = {a,b};
                    const float scale = ContactScale(ga,gb);
                    const float r = scale * (c.radius + touch.lining);
                    const float range = r + .65f * depth + .01f;
                    if (glm::any(glm::lessThan(glm::max(a,b) + range, boundsMin)) ||
                        glm::any(glm::greaterThan(glm::min(a,b) - range, boundsMax))) { continue; }
                    const V axis = b-a;
                    const float inv = 1.f / (std::max)(1.e-12f, glm::dot(axis,axis));
                    // Reduce to the deepest constraint on each node for this
                    // contact. Tessellation and UV seams cannot multiply load.
                    const size_t first = pressure.size();
                    for (const auto& p : probes)
                    {
                        const float t = glm::clamp(glm::dot(p.rest-a,axis)*inv,0.f,1.f);
                        const V d = p.rest - (a + t*axis);
                        const float d2 = glm::dot(d,d);
                        if (d2 < 1.e-12f || d2 > range*range) { continue; }
                        const float len = std::sqrt(d2);
                        // Deep contact near a capsule axis has an ill-conditioned
                        // radial normal. Use the direction into the patch there.
                        V normal = d/len;
                        if (!thigh && !authored && len < .8f*r)
                        {
                            const V inward = Unit(-a-axis*glm::clamp(-glm::dot(a,axis)*inv,0.f,1.f), normal);
                            normal = Unit(glm::mix(inward,normal,glm::smoothstep(.25f*r,.8f*r,len)),inward);
                        }
                        const auto& tet = elements[p.element];
                        // Track the same material location on the moving
                        // capsule, including motion parallel to its axis.
                        const V travel = glm::mix(a-prev.a,b-prev.b,t)/float(steps);
                        for (int k = 0; k < 4; ++k)
                        {
                            const auto id = tet.id[k];
                            if (id < fixed || p.bary[k] <= .04f) { continue; }
                            const auto& n = nodes[id];
                            const float w = (std::min)(1.f, 2.f * p.bary[k]) * p.transfer;
                            // The physical cover replaces the lining estimate.
                            const float gap = len - r - n.boundary.z +
                                (std::min)(p.cover, scale*touch.lining);
                            if (gap > n.limit) { continue; }
                            const float limit = thigh || authored ? (std::min)(.12f*depth,.6f*n.limit) :
                                (std::min)(.24f*depth,.85f*n.limit);
                            const float target = (std::max)(-limit, gap < 0.f ? gap*w : gap/w);
                            size_t slot = first;
                            while (slot < pressure.size() && pressure[slot].id != id) { ++slot; }
                            const Pressure candidate{id,normal,travel,target,touch.friction};
                            if (slot == pressure.size()) { pressure.push_back(candidate); }
                            else if (thigh || authored)
                            {
                                if (target < pressure[slot].gap) { pressure[slot] = candidate; }
                            }
                            else
                            {
                                // A discrete change of the deepest sample used to
                                // rotate the entire load abruptly. Blend its direction
                                // over the nearby samples, retaining the limiting gap.
                                auto& dst = pressure[slot];
                                const float depthGap = (std::min)(target, dst.gap);
                                const float oldWeight = dst.weight * std::exp((depthGap-dst.gap)/.002f);
                                const float newWeight = std::exp((depthGap-target)/.002f);
                                dst.weight = oldWeight + newWeight;
                                dst.normal = glm::mix(dst.normal,normal,newWeight/dst.weight);
                                dst.travel = glm::mix(dst.travel,travel,newWeight/dst.weight);
                                dst.gap = depthGap;
                            }
                        }
                    }
                    if (!thigh && !authored)
                    {
                        for (size_t k=first; k<pressure.size(); ++k)
                        { pressure[k].normal = Unit(pressure[k].normal,V(0)); }
                    }
                }
            }

            bool Build(const MeshSkinning& skin, const std::vector<Surface>& src, V normal)
            {
                if (src.empty())
                {
                    return false;
                }
                float total = 0.f;
                std::map<Index, float> weights;
                for (const auto& s : src)
                {
                    center += skin.referenceVertices[s.vertex].position * s.weight;
                    total += s.weight;
                    const auto& w = skin.influences[s.vertex];
                    for (int i = 0; i < 4; ++i)
                    {
                        if (w.weights[i] > 0.f)
                        {
                            weights[w.joints[i]] += s.weight * w.weights[i];
                        }
                    }
                }
                if (total < .00001f || weights.empty())
                {
                    return false;
                }
                center /= total;
                float sum = 0.f;
                for (auto [j, w] : weights)
                {
                    if (w > total * .0001f && std::abs(glm::determinant(M(skin.referenceGlobals[j]))) > 1.e-8f)
                    {
                        sum += w;
                    }
                }
                if (sum <= 0.f)
                {
                    return false;
                }
                for (auto [j, w] : weights)
                {
                    if (w > total * .0001f && std::abs(glm::determinant(M(skin.referenceGlobals[j]))) > 1.e-8f)
                    {
                        drivers.emplace_back(j, glm::inverse(skin.referenceGlobals[j]) * (w / sum));
                    }
                }
                basis = Frame(normal);
                rotation = basis;
                V lo(0.f), hi(0.f);
                std::vector<V> local;
                local.reserve(src.size());
                for (const auto& s : src)
                {
                    const V p = glm::transpose(basis) * (skin.referenceVertices[s.vertex].position - center);
                    local.push_back(p);
                    lo = glm::min(lo, p);
                    hi = glm::max(hi, p);
                }
                depth = std::clamp(.42f * glm::length(glm::vec2(hi - lo)), .023f, .105f);
                const glm::vec2 size = glm::max(glm::vec2(hi - lo), glm::vec2(.035f));
                const glm::vec2 start = .5f * (glm::vec2(lo + hi) - size);
                const glm::vec2 pitch = size / float(N - 1);
                // Fit a smooth outer shell from the affected render corners.
                // Clamp gradients near narrow folds to avoid sliver elements.
                nodes.resize(Plane * (Layers + 1));
                std::array<float, Plane> surface{};
                for (Index i = 0; i < Plane; ++i)
                {
                    const auto xy = start + pitch * glm::vec2(i % N, i / N);
                    float height = 0.f, mass = 0.f, radius = 0.f;
                    V mat(0), edge(0);
                    for (size_t j = 0; j < src.size(); ++j)
                    {
                        const auto d = (glm::vec2(local[j]) - xy) / pitch;
                        const float q = .22f + glm::dot(d, d);
                        const float w = src[j].weight / (q * q);
                        height += w * local[j].z;
                        mat += w * src[j].material;
                        edge += w * src[j].boundary;
                        radius += w * src[j].limit;
                        mass += w;
                    }
                    if (!(mass > 0.f))
                    {
                        return false;
                    }
                    surface[i] = std::clamp(height / mass, -.38f * depth, .5f * depth);
                    for (Index layer = 0; layer <= Layers; ++layer)
                    {
                        auto& n = nodes[layer * Plane + i];
                        const float t = float(layer) / Layers;
                        n.rest = n.x = V(xy, glm::mix(-depth, surface[i], t));
                        n.material = mat / mass;
                        n.boundary = edge / mass;
                        n.limit = radius / mass;
                    }
                }
                return Embed(src, local, N, start, pitch);
            }

            // Fit a closed sleeve to the skin around the femur. The inner
            // surface follows the bone and all angular sectors share nodes.
            bool BuildThigh(const MeshSkinning& skin, const std::vector<Index>& sections, Index surface,
                            const MotionSpring& spring)
            {
                hip = spring.axisEnd;
                knee = spring.axisStart;
                const auto pos = [&](Index j) { return V(skin.referenceGlobals[j][3]); };
                const V axis = pos(hip) - pos(knee);
                const float length = glm::length(axis);
                if (length < .01f || surface == UINT32_MAX) { return false; }
                const V up = axis / length;
                const V across = pos(spring.sideStart) - pos(spring.sideEnd);
                const V front = Unit(glm::cross(across, up), V(0));
                if (glm::dot(front,front) < .5f) { return false; }
                basis = rotation = M(glm::cross(up,front), up, front);
                center = .5f * (pos(hip) + pos(knee));
                tuning = spring.tuning;
                thigh = true;
                side = hip == spring.sideStart ? -1 : 1;
                if (std::abs(glm::determinant(M(skin.referenceGlobals[hip]))) < 1.e-8f) { return false; }
                drivers.emplace_back(hip, glm::inverse(skin.referenceGlobals[hip]));

                // Include twist and deformation joints on this leg, but stop
                // at the knee. A nearby arm or free skirt is not leg tissue.
                std::vector<bool> belongs(skin.skeleton.bones.size());
                for (const auto j : skin.evaluationOrder)
                {
                    const auto parent = skin.skeleton.bones[j].parent;
                    belongs[j] = j == hip || (j != knee && parent >= 0 && belongs[parent]);
                }
                const float limit = (std::max)({tuning.limits.x, tuning.limits.y, tuning.limits.z});
                std::vector<Surface> src;
                std::vector<V> local;
                std::vector<Index> fit;
                for (Index v = 0; v < skin.influences.size(); ++v)
                {
                    const auto& w = skin.influences[v];
                    float member = 0.f, helper = 0.f;
                    for (int k = 0; k < 4; ++k)
                    {
                        if (w.weights[k] <= 0.f) { continue; }
                        if (belongs[w.joints[k]]) { member += w.weights[k]; }
                        if (w.joints[k] == spring.write || w.joints[k] == spring.sample)
                        { helper += w.weights[k]; }
                    }
                    if (member + helper <= .0001f) { continue; }
                    const V p = glm::transpose(basis) * (skin.referenceVertices[v].position - center);
                    const float t = .5f - p.y / length;
                    const float r = glm::length(glm::vec2(p.x,p.z)) / length;
                    const float envelope = glm::smoothstep(.07f,.30f,t) * (1.f-glm::smoothstep(.62f,.94f,t));
                    const float weight = (std::max)(helper, member * envelope * (1.f-glm::smoothstep(.28f,.36f,r)));
                    if (weight < .0001f || t >= .95f) { continue; }
                    if (sections[v] == surface && t > .10f && t < .91f && r > .04f && r < .31f)
                    { fit.push_back(static_cast<Index>(src.size())); }
                    src.push_back({v,weight,limit,{.5f,.8f,1.f},{0.f,tuning.damping,.003f}});
                    local.push_back(p);
                }
                if (fit.size() < Sectors * 2) { return false; }
                fixed = N * Sectors;
                nodes.resize(fixed * (Layers + 1));
                const glm::vec2 start(0.f,-.42f * length), pitch(Tau/Sectors,.84f*length/(N-1));
                for (Index i = 0; i < fixed; ++i)
                {
                    const float angle = pitch.x * (i % Sectors);
                    const V radial(std::sin(angle),0.f,std::cos(angle));
                    const float y = start.y + (i / Sectors) * pitch.y;
                    float sum = 0.f, radius = 0.f;
                    for (const auto j : fit)
                    {
                        const V p = local[j];
                        const float r = glm::length(glm::vec2(p.x,p.z));
                        const float dy = (p.y-y)/pitch.y;
                        const float q = .18f + dy*dy + 2.f*(1.f-glm::dot(radial,p)/r)/(pitch.x*pitch.x);
                        const float w = 1.f/(q*q);
                        sum += w;
                        radius += w*r;
                    }
                    radius /= sum;
                    const float core = .32f*radius;
                    depth += (radius-core)/float(fixed);
                    for (Index l = 0; l <= Layers; ++l)
                    {
                        auto& n = nodes[i + fixed*l];
                        n.rest = n.x = V(0,y,0) + radial * glm::mix(core, radius, layerDepth[l]);
                        n.boundary = src.front().boundary;
                        n.boundary.y *= glm::mix(.92f, .62f, layerDepth[l]);
                        n.material = src.front().material;
                        n.limit = limit;
                    }
                }
                for (Index row = 0; row < N; ++row)
                {
                    coreArea[row] = RingArea(row * Sectors);
                    restArea[row] = RingArea(Layers * fixed + row * Sectors);
                    if (!(restArea[row] > coreArea[row] && coreArea[row] > 0.f)) { return false; }
                }
                if (!Embed(src, local, Sectors, start, pitch)) { return false; }
                for (auto& p : points) { p.section = sections[p.vertex]; }
                return true;
            }

            bool Embed(const std::vector<Surface>& src, const std::vector<V>& local, Index width,
                       glm::vec2 start, glm::vec2 pitch)
            {
                const bool closed = hip != UINT32_MAX;
                const Index columns = closed ? width : width - 1;
                const float speed = 4.f * depth * tuning.frequency;
                for (Index z = 0; z < Layers; ++z)
                    for (Index y = 0; y < N - 1; ++y)
                        for (Index x = 0; x < columns; ++x)
                        {
                            const Index base = x + width * y + fixed * z;
                            const int stride[] = {x + 1 == width ? 1 - int(width) : 1, int(width), int(fixed)};
                            std::array<int, 3> perm{0, 1, 2};
                            do
                            {
                                const Index a = Index(int(base) + stride[perm[0]]), b = Index(int(a) + stride[perm[1]]),
                                            c = Index(int(b) + stride[perm[2]]);
                                const V p = nodes[base].rest;
                                const M ref(nodes[a].rest - p, nodes[b].rest - p, nodes[c].rest - p);
                                const M g = glm::transpose(glm::inverse(ref));
                                const float volume = std::abs(glm::determinant(ref)) / 6.f;
                                if (!(volume > 1.e-12f))
                                {
                                    return false;
                                }
                                const V material = .25f * (nodes[base].material + nodes[a].material +
                                                           nodes[b].material + nodes[c].material);
                                const float layer = closed ? shearScale[z] : (z == 0 ? 1.45f : z == Layers - 1 ? 1.18f : .72f);
                                const float mu = layer * speed * speed * std::exp2(4.f * (material.x - .5f));
                                // Preserve bulk stiffness even in the lower shear layer.
                                const float lambda = closed ? 18.f * speed * speed : mu * (1.f + 17.f * material.y * material.y);
                                const float density = material.z * (closed ? densityScale[z] : 1.f);
                                const auto index = static_cast<Index>(elements.size());
                                elements.push_back(
                                    {{base, a, b, c}, {-g[0] - g[1] - g[2], g[0], g[1], g[2]}, volume, mu, lambda});
                                for (Index k = 0; k < 4; ++k)
                                {
                                    auto& n = nodes[elements.back().id[k]];
                                    n.mass += .25f * volume * density;
                                    n.adjacent.push_back({index, k});
                                }
                            } while (std::next_permutation(perm.begin(), perm.end()));
                        }
                // Project each render point into its column. Use the closest
                // valid tetrahedron on that column, including the outer face.
                for (size_t i = 0; i < src.size(); ++i)
                {
                    glm::vec2 uv(local[i]);
                    if (closed)
                    {
                        uv.x = std::atan2(local[i].x, local[i].z);
                        if (uv.x < 0.f) { uv.x += Tau; }
                    }
                    const auto cell = glm::max((uv - start) / pitch, glm::vec2(0));
                    const Index x = (std::min)(Index(cell.x), columns - 1), y = (std::min)(Index(cell.y), N - 2);
                    Embedded e{src[i].vertex, 0, {}, src[i].weight * (1.f - src[i].boundary.x), src[i].limit};
                    if (e.weight <= 0.f || e.limit <= 0.f)
                    {
                        continue;
                    }
                    float best = 1.e30f;
                    for (Index z = 0; z < Layers; ++z)
                        for (Index k = 0; k < 6; ++k)
                        {
                            const auto index = 6 * ((z * (N - 1) + y) * columns + x) + k;
                            const auto& t = elements[index];
                            glm::vec4 w(1, 0, 0, 0);
                            const V v = local[i] - nodes[t.id[0]].rest;
                            for (int j = 1; j < 4; ++j)
                            {
                                w[j] = glm::dot(v, t.g[j]);
                                w[0] -= w[j];
                            }
                            w = glm::max(w, glm::vec4(0));
                            w /= glm::dot(w, glm::vec4(1));
                            V diff = local[i];
                            for (int j = 0; j < 4; ++j)
                            {
                                diff -= w[j] * nodes[t.id[j]].rest;
                            }
                            const float d = glm::dot(diff, diff);
                            if (d < best)
                            {
                                best = d;
                                e.element = index;
                                e.bary = w;
                            }
                        }
                    points.push_back(e);
                }
                return !points.empty();
            }

            M Gradient(const Tet& e) const
            {
                M f(0);
                for (int k = 1; k < 4; ++k)
                {
                    f += glm::outerProduct(nodes[e.id[k]].x - nodes[e.id[0]].x, e.g[k]);
                }
                return f;
            }

            // Stable Neo-Hookean energy, with alpha chosen so rest stress is
            // zero. Both solvers use the same shear and volume parameters.
            void SolveVBD(float h, bool reverse)
            {
                for (Index k = fixed; k < nodes.size(); ++k)
                {
                    auto& n = nodes[reverse ? nodes.size() + fixed - 1 - k : k];
                    const float inertia = n.mass / (h * h);
                    V residual = inertia * (n.x - n.target);
                    M H(inertia);
                    for (const auto& ref : n.adjacent)
                    {
                        const auto& e = elements[ref.element];
                        const auto g = e.g[ref.corner];
                        const auto F = Gradient(e);
                        const auto co = Cofactor(F);
                        const float j = glm::dot(F[0], co[0]);
                        const auto b = co * g;
                        residual += e.volume * (e.mu * (F * g) + (e.lambda * (j - 1.f) - e.mu) * b);
                        H += e.volume * (M(e.mu * glm::dot(g, g)) + e.lambda * glm::outerProduct(b, b));
                    }
                    n.x -= glm::inverse(H) * residual;
                }
            }
            void SolveXPBD(float h)
            {
                for (auto& e : elements)
                    for (int mode = 0; mode < 2; ++mode)
                    {
                        const M F = Gradient(e);
                        M derivative = Cofactor(F);
                        float value = glm::dot(F[0], derivative[0]) - 1.f - e.mu / e.lambda;
                        if (!mode)
                        {
                            value = std::sqrt(glm::dot(F[0], F[0]) + glm::dot(F[1], F[1]) + glm::dot(F[2], F[2]));
                            if (value < 1.e-6f)
                            {
                                continue;
                            }
                            derivative = F / value;
                        }
                        const float alpha = 1.f / ((mode ? e.lambda : e.mu) * e.volume * h * h);
                        V direction[4];
                        float sum = alpha;
                        for (int k = 0; k < 4; ++k)
                        {
                            if (e.id[k] < fixed)
                            {
                                continue;
                            }
                            direction[k] = derivative * e.g[k];
                            sum += glm::dot(direction[k], direction[k]) / nodes[e.id[k]].mass;
                        }
                        const float dl = -(value + alpha * e.multiplier[mode]) / sum;
                        e.multiplier[mode] += dl;
                        for (int k = 0; k < 4; ++k)
                        {
                            if (e.id[k] < fixed)
                            {
                                continue;
                            }
                            auto& n = nodes[e.id[k]];
                            n.x += direction[k] * (dl / n.mass);
                        }
                    }
            }
            // A hard contact can push a surface node through the next layer
            // after the elastic sweep. Limit that local compression before
            // computing velocity so a single inverted tet cannot snap the
            // entire patch to its rest pose. J is current / rest volume.
            void ProtectVolume()
            {
                for (int iteration=0; iteration<3; ++iteration)
                {
                    bool changed=false;
                    for (const auto& e : elements)
                    {
                        const M f=Gradient(e);
                        const float j=glm::determinant(f);
                        if (j>=.28f && j<=2.8f) { continue; }
                        const M derivative=Cofactor(f);
                        float w=0.f;
                        V g[4];
                        for (int k=0;k<4;++k)
                        {
                            if (e.id[k]<fixed) { continue; }
                            g[k]=derivative*e.g[k];
                            w+=glm::dot(g[k],g[k])/nodes[e.id[k]].mass;
                        }
                        if (!(w>1.e-12f)) { continue; }
                        const float correction=(glm::clamp(j,.32f,2.65f)-j)/w;
                        for (int k=0;k<4;++k)
                        {
                            if (e.id[k]<fixed) { continue; }
                            auto& n=nodes[e.id[k]];
                            n.x+=g[k]*(correction/n.mass);
                        }
                        changed=true;
                    }
                    if (!changed) { return; }
                }
                // Conflicting contacts can exhaust the projection budget.
                // Backtrack only this substep to its last admissible state.
                for (int retry=0;retry<6;++retry)
                {
                    if (std::all_of(elements.begin(),elements.end(),[&](const Tet& e) {
                        const float j=glm::determinant(Gradient(e));
                        return j>.1f && j<4.f;
                    })) { return; }
                    for (Index i=fixed;i<nodes.size();++i)
                    {
                        auto& n=nodes[i];
                        n.x=retry==5 ? n.previous : glm::mix(n.previous,n.x,.5f);
                    }
                }
            }

            float RingArea(Index first) const
            {
                float twiceArea = 0.f;
                for (Index s = 0; s < Sectors; ++s)
                {
                    const V& a = nodes[first + s].x;
                    const V& b = nodes[first + (s + 1) % Sectors].x;
                    twiceArea += a.z * b.x - a.x * b.z;
                }
                return .5f * twiceArea;
            }
            // An axial load shortens one part of the thigh and stretches
            // another. Preserve the tissue area times the local axial stretch,
            // excluding the kinematic core. Correct only the residual left by
            // the tet solve, preserving asymmetric motion and lateral shear.
            void ProjectThighVolume()
            {
                std::array<float, N> displacement{};
                for (Index row = 0; row < N; ++row)
                {
                    for (Index l = 1; l <= Layers; ++l)
                    {
                        const float fraction = layerDepth[l] - layerDepth[l - 1];
                        for (Index s = 0; s < Sectors; ++s)
                        {
                            auto& n = nodes[l * fixed + row * Sectors + s];
                            // Tendon attachments constrain axial slip at both ends.
                            if (!row || row == N - 1) { n.x.y = n.rest.y; }
                            displacement[row] += fraction * (n.x.y - n.rest.y) / float(Sectors);
                        }
                    }
                }
                for (Index row = 0; row < N; ++row)
                {
                    const Index a = row ? row - 1 : row, b = row < N - 1 ? row + 1 : row;
                    const float h = nodes[b * Sectors].rest.y - nodes[a * Sectors].rest.y;
                    const float stretch = std::clamp(1.f + (displacement[b] - displacement[a]) / h, .65f, 1.5f);
                    const float target = coreArea[row] + (restArea[row] - coreArea[row]) / stretch;
                    const Index first = Layers * fixed + row * Sectors;
                    const float area = RingArea(first);
                    if (area <= coreArea[row]) { continue; }
                    const float correction = .25f * (std::sqrt(target / area) - 1.f);
                    V mean(0.f);
                    for (Index s = 0; s < Sectors; ++s) { mean += nodes[first + s].x / float(Sectors); }
                    for (Index s = 0; s < Sectors; ++s)
                    {
                        V dr = correction * (nodes[first + s].x - mean);
                        dr.y = 0.f;
                        for (Index l = 1; l <= Layers; ++l)
                        { nodes[l * fixed + row * Sectors + s].x += layerDepth[l] * dr; }
                    }
                }
            }
            // Dissipate relative slip between moving layers. Each pair
            // exchanges equal and opposite impulses, preserving its momentum.
            void DampThighSlip(float h)
            {
                const float drag = 1.f - std::exp(-10.f * Tau * tuning.frequency * tuning.damping * h);
                for (Index i = fixed; i < Layers * fixed; ++i)
                {
                    auto& inner = nodes[i];
                    auto& outer = nodes[i + fixed];
                    const V dv = (outer.velocity - inner.velocity) * (drag / (inner.mass + outer.mass));
                    inner.velocity += dv * outer.mass;
                    outer.velocity -= dv * inner.mass;
                }
            }
            void Reset()
            {
                samples = 0;
                previousSpans.clear();
                travel = acceleration = V(0);
                frameRate = frameAcceleration = M(0.f);
                for (auto& n : nodes)
                {
                    n.x = n.rest;
                    n.velocity = V(0);
                }
            }
            struct Contact
            {
                Index id;
                V normal;
                float gap;
            };
            std::vector<Contact> contacts;
            V force{};
            glm::vec2 touchPeak{};
            unsigned hits = 0;
            static constexpr int substeps = 3;

            void Prepare(const std::vector<glm::mat4>& globals, const glm::mat4& world, float dt, const MotionRig& rig)
            {
                glm::mat4 pose(0.f);
                for (const auto& [j, m] : drivers)
                {
                    pose += globals[j] * m;
                }
                const V origin(pose * glm::vec4(center, 1));
                const M frame = M(pose) * basis;
                const V z = Unit(frame[2], basis[2]), y = Unit(glm::cross(z, frame[0]), basis[1]);
                rotation = M(glm::cross(y, z), y, z);
                const V anchor(world * glm::vec4(origin, 1));
                const M worldFrame = M(world) * frame;
                if (dt <= 0.f)
                {
                    Reset();
                    driver = anchor;
                    lastFrame = worldFrame;
                    return;
                }
                const V velocity = (anchor - driver) / dt;
                if (hip != UINT32_MAX)
                {
                    // The moving reference is anchor + worldFrame * rest.
                    // Its second derivative varies around the circumference
                    // and along the bone when the knee bends on impact.
                    const M rate = (worldFrame - lastFrame) / dt;
                    if (samples)
                    {
                        const M a = glm::inverse(M(world)) * ((rate - frameRate) / dt);
                        frameAcceleration += (a - frameAcceleration) * (1.f - std::exp(-dt * 55.f));
                    }
                    lastFrame = worldFrame;
                    frameRate = rate;
                }
                if (samples)
                {
                    const V a = glm::inverse(M(world)) * ((velocity - travel) / dt);
                    acceleration = glm::mix(acceleration, Cap(a, thigh ? 30.f : 24.f), 1.f - std::exp(-dt * 55.f));
                }
                ++samples;
                driver = anchor;
                travel = velocity;
                force = -tuning.gain * (glm::transpose(rotation) * acceleration);
                if (thigh && hip == UINT32_MAX)
                {
                    force.y *= .28f;
                }
                contacts.clear();
                for (const auto& c : rig.colliders)
                {
                    // This leg's own capsule occupies the resting tissue. Its
                    // rigid inner boundary already constrains penetration.
                    if (hip != UINT32_MAX && ((c.a == hip && c.b == knee) || (c.a == knee && c.b == hip)))
                    { continue; }
                    const V a(globals[c.a] * glm::vec4(c.offsetA, 1)), b(globals[c.b] * glm::vec4(c.offsetB, 1));
                    const V span = b - a;
                    const float inv = 1.f / (std::max)(1.e-12f, glm::dot(span, span));
                    float scale = 0.f;
                    for (int k = 0; k < 3; ++k)
                    {
                        scale = (std::max)({scale, glm::length(V(globals[c.a][k])), glm::length(V(globals[c.b][k]))});
                    }
                    for (Index i = fixed; i < nodes.size(); ++i)
                    {
                        const auto& n = nodes[i];
                        const V p = origin + rotation * n.rest - a;
                        const V d = p - span * glm::clamp(glm::dot(p, span) * inv, 0.f, 1.f);
                        const float len = glm::length(d), gap = len - c.radius * scale;
                        if (len > 1.e-6f && gap < n.limit + n.boundary.z)
                        {
                            // An already embedded joint is an attachment, not a new collision.
                            const float offset = gap > 0.f ? (std::max)(0.f, gap - n.boundary.z) : .001f;
                            contacts.push_back({i, glm::transpose(rotation) * (d / len), offset});
                        }
                    }
                }
                PreparePressure(rig, globals, origin, substeps);
                touchPeak = glm::vec2(0);
                hits = 0;
            }

            void SolveSubstep(float h, int sub, MotionSolver method, SecondaryMotionDebug* debug)
            {
                for (Index i = fixed; i < nodes.size(); ++i)
                {
                    auto& n = nodes[i];
                    const float decay = std::exp(-2.f * Tau * tuning.frequency * n.boundary.y * h);
                    n.previous = n.x;
                    const V load = hip == UINT32_MAX ? force :
                        -tuning.gain * (glm::transpose(rotation) * Cap(acceleration + frameAcceleration * n.rest, 30.f));
                    n.target = n.x + h * decay * n.velocity + h * h * load;
                    n.x = n.target;
                }
                if (method == MotionSolver::XPBD)
                {
                    for (auto& t : elements)
                    {
                        t.multiplier = glm::vec2(0);
                    }
                }
                for (int sweep = 0; sweep < 4; ++sweep)
                {
                    if (method == MotionSolver::XPBD)
                    {
                        SolveXPBD(h);
                    }
                    else
                    {
                        SolveVBD(h, (sweep & 1) != 0);
                    }
                    if (hip != UINT32_MAX) { ProjectThighVolume(); }
                    for (const auto& c : contacts)
                    {
                        auto& n = nodes[c.id];
                        const float push = -c.gap - glm::dot(n.x - n.rest, c.normal);
                        if (push > 0.f)
                        {
                            n.x += push * c.normal;
                            if (!sweep && !sub)
                            {
                                ++hits;
                            }
                        }
                    }
                    for (const auto& c : pressure)
                    {
                        auto& n = nodes[c.id];
                        // Evaluate the moving plane at this substep. Only
                        // compressive loads transmit Coulomb friction.
                        const V offset = n.x - n.rest + float(substeps-1-sub)*c.travel;
                        const float push = -c.gap - glm::dot(offset,c.normal);
                        if (push <= 0.f) { continue; }
                        const V relative = c.travel - (n.x-n.previous);
                        const V slide = Cap(relative - c.normal*glm::dot(relative,c.normal), c.friction*push);
                        n.x += push*c.normal + slide;
                        if (!sweep) { ++hits; }
                        if (debug) { touchPeak = glm::max(touchPeak,glm::vec2(push,glm::length(slide))); }
                    }
                    for (Index i = fixed; i < nodes.size(); ++i)
                    {
                        auto& n = nodes[i];
                        V shift = n.x - n.rest;
                        const float pin = n.boundary.x;
                        shift *= (1.f - pin) / (1.f - .92f * pin);
                        // The deep tissue cannot move through the anchor plane
                        // even when a painted patch has no preset colliders.
                        if (hip == UINT32_MAX)
                        {
                            shift.z = (std::max)(shift.z, (std::min)(0.f, -depth - n.rest.z + n.boundary.z));
                        }
                        else
                        {
                            const Index row = (i % fixed) / Sectors;
                            if (!row || row == N - 1) { shift.y = 0.f; }
                            const V span = n.rest - nodes[i % fixed].rest;
                            const V radial = Unit(span, V(0));
                            const float penetration = -glm::dot(shift,radial) - .7f * glm::length(span);
                            shift += (std::max)(0.f,penetration) * radial;
                        }
                        const float safeTravel = (hip == UINT32_MAX ? .5f : .65f) * depth;
                        n.x = n.rest + Cap(shift, (std::min)(n.limit, safeTravel));
                    }
                }
            }

            void FinishSubstep(float h)
            {
                if (!thigh && !authored) { ProtectVolume(); }
                for (Index i = fixed; i < nodes.size(); ++i)
                {
                    auto& n = nodes[i];
                    n.velocity = Cap((n.x - n.previous) / h, 3.f);
                }
                if (hip != UINT32_MAX) { DampThighSlip(h); }
            }

            void Report(const glm::mat4& world, SecondaryMotionDebug* debug)
            {
                float error = 0.f, volume = 0.f;
                for (const auto& t : elements)
                {
                    const float j = glm::determinant(Gradient(t));
                    if (!(j > .06f && j < 5.f))
                    {
                        Reset();
                        return;
                    }
                    error += std::abs(j - 1.f) * t.volume;
                    volume += t.volume;
                }
                if (debug)
                {
                    const auto& tip = nodes[Layers * fixed + fixed / 2];
                    debug->tissueTets += static_cast<unsigned>(elements.size());
                    debug->tissueVolumeError = (std::max)(debug->tissueVolumeError, error / volume);
                    debug->tissueContacts += hits;
                    const auto peak = M(world) * rotation * Cap(tip.x - tip.rest, tip.limit) * tuning.weight;
                    debug->points.push_back({driver, driver + peak, tip.limit, hits > 0, thigh, side});
                    debug->points.back().touch = touchPeak;
                    if (hip != UINT32_MAX)
                    {
                        auto& sample = debug->points.back().axialLayers;
                        const Index ring = (N / 2) * Sectors;
                        for (Index i = ring; i < ring + Sectors; ++i)
                        {
                            const Node& deep = nodes[fixed + i];
                            const Node& outer = nodes[Layers * fixed + i];
                            sample += glm::vec2(deep.x.y - deep.rest.y, outer.x.y - outer.rest.y);
                        }
                        sample *= tuning.weight / float(Sectors);
                    }
                }
            }
            // Bind once in the reference pose. Transfer *changes* at the nearest
            // point on the body, preserving the skinned fabric's original offset.
            // Neither ornament density nor duplicate outlines add simulated mass.
            void BindLayers(const MeshAsset& mesh, const SectionPhysicsProfile& profile, Index source)
            {
                body = source;
                const auto& base = mesh.sections[body];
                const auto& vertices = mesh.skin->referenceVertices;
                const float range = std::clamp(.6f * depth, .012f, .035f);
                V lo(1.e30f), hi(-1.e30f);
                // Zero denotes an unpainted/pinned corner, with zero displacement.
                std::vector<Index> ids(base.vertexCount);
                for (Index i = 0; i < points.size(); ++i)
                {
                    const auto& p = points[i];
                    if (p.section != body) { continue; }
                    ids[p.vertex - base.firstVertex] = i + 1;
                    lo = glm::min(lo, vertices[p.vertex].position);
                    hi = glm::max(hi, vertices[p.vertex].position);
                }
                struct Face { Index first; V lo, hi; };
                std::vector<Face> faces;
                for (Index i = 0; i + 2 < base.vertexCount; i += 3)
                {
                    const auto v = base.firstVertex + i;
                    const V a = vertices[v].position, b = vertices[v+1].position, c = vertices[v+2].position;
                    const V mn = glm::min(a,glm::min(b,c)), mx = glm::max(a,glm::max(b,c));
                    if (glm::any(glm::lessThan(mx, lo - range)) || glm::any(glm::greaterThan(mn, hi + range))) { continue; }
                    const V n = glm::cross(b-a,c-a);
                    if (glm::dot(n,n) > 1.e-20f) { faces.push_back({v,mn,mx}); }
                }
                for (const auto& part : profile.sections)
                {
                    if (part.role == ClothRole::Collider) { bodyOutline = part.outline; }
                    else { coverings.insert(part.surface); }
                    for (const auto index : {part.surface, part.outline})
                    {
                        if (index >= mesh.sections.size() || index == body || layers.count(index)) { continue; }
                        // Painted outlines are already embedded by the brush's weld map.
                        if (part.role == ClothRole::Collider && authored) { continue; }
                        const auto& target = mesh.sections[index];
                        auto& links = layers[index];
                        for (Index v = target.firstVertex; v < target.firstVertex + target.vertexCount; ++v)
                        {
                            const V p = vertices[v].position;
                            if (glm::any(glm::lessThan(p, lo - range)) || glm::any(glm::greaterThan(p, hi + range))) { continue; }
                            float best = range * range;
                            Index hit = UINT32_MAX;
                            V weights(0);
                            for (const auto& face : faces)
                            {
                                const V bounds = p - glm::clamp(p, face.lo, face.hi);
                                if (glm::dot(bounds,bounds) >= best) { continue; }
                                const auto t = face.first;
                                const V a = vertices[t].position, b = vertices[t+1].position, c = vertices[t+2].position;
                                const auto w = ClosestTriangleWeights(p,a,b,c);
                                const V diff = p - (a*w.x + b*w.y + c*w.z);
                                const float distance = glm::dot(diff,diff);
                                if (distance < best)
                                {
                                    best = distance;
                                    hit = t - base.firstVertex;
                                    weights = w;
                                }
                            }
                            if (hit == UINT32_MAX) { continue; }
                            const glm::uvec3 triangle(ids[hit], ids[hit+1], ids[hit+2]);
                            if (triangle == glm::uvec3(0)) { continue; }
                            const float contact = 1.f - glm::smoothstep(.7f * range, range, std::sqrt(best));
                            links.push_back({v, triangle, weights * contact});
                        }
                    }
                }
            }
            V Shift(const Embedded& p) const
            {
                const auto& t = elements[p.element];
                V shift(0);
                for (int k = 0; k < 4; ++k)
                {
                    const auto& n = nodes[t.id[k]];
                    shift += p.bary[k] * (n.x - n.rest);
                }
                return shift;
            }

            float Influence(const Embedded& p, V shift) const
            {
                float ratio = glm::length(shift) / p.limit;
                if (!authored)
                {
                    const V axes(tuning.limits.y, tuning.limits.x, tuning.limits.z);
                    ratio = (std::max)(ratio, glm::length(shift / axes));
                }
                return tuning.weight * p.weight / (std::max)(ratio, 1.f);
            }

            void Apply(SkeletalMeshPose& pose, float fade, std::vector<Index>& dirty,
                       const SkeletalMeshComponent& component, Index section) const
            {
                const auto owner = [&](Index index) {
                    const Index key = component.PhysicsSurface(index);
                    return component.sectionPhysics.count(key) ? key : UINT32_MAX;
                };
                // A fabric-only edit should not fork the response of the
                // underlying body. An explicit tissue override stays independent.
                const auto layerOwner = [&](Index target) {
                    const Index local = owner(target);
                    if (target == bodyOutline) { return local; }
                    if (local == UINT32_MAX) { return owner(body); }
                    const auto& cfg = component.sectionPhysics.at(local).settings;
                    const auto& base = component.secondaryMotion;
                    if (!cfg.enabled || !base.enabled || cfg.HasSoftPaint() || cfg.asset != base.asset ||
                        cfg.solver != base.solver || cfg.fittedTissue != base.fittedTissue || !(cfg.chest == base.chest))
                    { return local; }
                    return owner(body);
                };
                const auto deform = [&](Index vertex, const Warp& warp) {
                    auto& v = pose.vertices[vertex];
                    v.position += warp.delta;
                    const M F = M(1.f) + warp.gradient;
                    v.normal = Unit(Cofactor(F) * v.normal, v.normal);
                    V tangent = F * V(v.tangent);
                    tangent -= v.normal * glm::dot(v.normal, tangent);
                    v.tangent = glm::vec4(Unit(tangent, V(v.tangent)), v.tangent.w);
                    const Index block = vertex / MeshSkinning::VerticesPerBlock;
                    if (dirty.empty() || dirty.back() != block) { dirty.push_back(block); }
                };
                std::vector<Warp> warps;
                for (const auto& [target, links] : layers)
                {
                    if (!links.empty() && layerOwner(target) == section)
                    { warps.resize(points.size() + 1); break; }
                }
                std::vector<M> derivatives;
                derivatives.reserve(elements.size());
                for (const auto& t : elements)
                {
                    derivatives.push_back(rotation * (Gradient(t) - M(1.f)) * glm::transpose(rotation));
                }
                for (size_t i = 0; i < points.size(); ++i)
                {
                    const auto& p = points[i];
                    const bool direct = owner(p.section) == section;
                    if (!direct && warps.empty()) { continue; }
                    const V shift = Shift(p);
                    const float weight = fade * Influence(p, shift);
                    const Warp warp{weight * (rotation * shift), weight * derivatives[p.element]};
                    if (direct) { deform(p.vertex, warp); }
                    if (!warps.empty()) { warps[i + 1] = warp; }
                }
                for (const auto& [target, links] : layers)
                {
                    if (layerOwner(target) != section) { continue; }
                    for (const auto& link : links)
                    {
                        Warp combined{};
                        for (int k = 0; k < 3; ++k)
                        {
                            const auto& w = warps[link.sources[k]];
                            combined.delta += link.weights[k] * w.delta;
                            combined.gradient += link.weights[k] * w.gradient;
                        }
                        deform(link.vertex, combined);
                    }
                }
            }
        };
    } // namespace tissue

#include "Engine/Animation/TissuePair.inl"
#include "Engine/Animation/FittedPanel.inl"
#include "Engine/Animation/FittedJewelry.inl"
#include "Engine/Animation/FittedContact.inl"

    struct FittedTissue::State
    {
        std::vector<tissue::Patch> patches;
        std::vector<tissue::SurfacePair> pairs;
        tissue::FittedContact surface;
        tissue::FittedPanel panel;
        tissue::FittedJewelry jewelry;
        MotionSolver method;
    };

    void FittedTissue::Bind(const MeshAsset& mesh, const SecondaryMotionSettings& settings, std::uint32_t outline,
                            MotionRig& rig, SecondaryMotionDebug& debug, const SectionPhysicsProfile* profile,
                            std::uint32_t section)
    {
        using namespace tissue;
        state.reset();
        if (!settings.enabled || !mesh.skin || (!settings.fittedTissue && !settings.HasSoftPaint()) ||
            (rig.springs.empty() && !settings.HasSoftPaint()))
        {
            return;
        }
        const auto& skin = *mesh.skin;
        Index body = UINT32_MAX;
        if (profile)
        {
            for (const auto& part : profile->sections)
            {
                if (part.role == ClothRole::Collider && part.surface < mesh.sections.size())
                { body = part.surface; break; }
            }
        }
        std::vector<Index> sections(skin.referenceVertices.size(), UINT32_MAX);
        for (Index i = 0; i < mesh.sections.size(); ++i)
        {
            const auto& part = mesh.sections[i];
            if (part.firstVertex > sections.size() || part.vertexCount > sections.size() - part.firstVertex)
            { return; }
            std::fill_n(sections.begin() + part.firstVertex, part.vertexCount, i);
        }
        auto result = std::make_shared<State>();
        const auto springs = rig.springs;
        result->method = settings.solver == MotionSolver::XPBD ? MotionSolver::XPBD : MotionSolver::VBD;
        const auto add = [&](const auto& corners, V normal, MotionTuning tuning, bool thigh, int side, bool painted) {
            auto& patch = result->patches.emplace_back();
            patch.tuning = tuning;
            patch.thigh = thigh;
            patch.side = side;
            patch.authored = painted;
            if (!patch.Build(skin, corners, normal))
            {
                result->patches.pop_back();
                return false;
            }
            for (auto& p : patch.points) { p.section = sections[p.vertex]; }
            if (!painted && !thigh && body != UINT32_MAX && patch.points.front().section == body)
            { patch.BindLayers(mesh, *profile, body); }
            return true;
        };
        bool manualMask = false;
        if (settings.HasSoftPaint())
        {
            for (const auto& [index, paint] : settings.physicsPaint)
            {
                if (paint.kind != PhysicsKind::SoftBody || paint.mask.empty())
                {
                    continue;
                }
                if (!ValidPhysicsPaint(paint) || paint.topology != PhysicsTopology(mesh, index) ||
                    index >= mesh.sections.size() || paint.VertexCount() != mesh.sections[index].vertexCount)
                {
                    debug.groups.emplace_back("Stale soft body topology. Repaint the section.");
                    continue;
                }
                manualMask = true;
                // Weld chart seams by position and separate disconnected painted
                // regions. No skeleton names, tissue helpers or preset required.
                const auto& part = mesh.sections[index];
                using Key = std::array<float, 3>;
                const auto key = [&](Index v) {
                    const V p = skin.bindVertices[v].position;
                    return Key{p.x, p.y, p.z};
                };
                std::map<Key, Index> weld;
                std::vector<Index> parent(part.vertexCount, UINT32_MAX);
                const auto root = [&](Index i) {
                    while (parent[i] != i)
                    {
                        parent[i] = parent[parent[i]];
                        i = parent[i];
                    }
                    return i;
                };
                for (Index i = 0; i < part.vertexCount; ++i)
                {
                    if (paint.Value(&PhysicsPaint::mask, i, 0.f) <= 0.f)
                    {
                        continue;
                    }
                    parent[i] = weld.emplace(key(part.firstVertex + i), i).first->second;
                    for (Index j = i - i % 3; j < i; ++j)
                    {
                        if (parent[j] != UINT32_MAX)
                        {
                            const auto a = root(i), b = root(j);
                            parent[(std::max)(a, b)] = (std::min)(a, b);
                        }
                    }
                }
                std::map<Index, std::vector<Surface>> groups;
                const auto append = [&](Index i, Index vertex) {
                    const auto sample = [&](PhysicsPaint::Channel c, float v) { return paint.Value(c, i, v); };
                    groups[root(i)].push_back(
                        {vertex,
                         sample(&PhysicsPaint::mask, 0.f),
                         sample(&PhysicsPaint::maxDistance, .035f),
                         {sample(&PhysicsPaint::stiffness, .5f), sample(&PhysicsPaint::volume, .8f),
                          sample(&PhysicsPaint::density, 1.f)},
                         {sample(&PhysicsPaint::pin, 0.f), sample(&PhysicsPaint::damping, .4f),
                          sample(&PhysicsPaint::thickness, .004f)}});
                };
                for (Index i = 0; i < part.vertexCount; ++i)
                {
                    if (parent[i] != UINT32_MAX)
                    {
                        append(i, part.firstVertex + i);
                    }
                }
                // The paired draw can have reversed winding. Copy the finished
                // embedding by weld position, never fit twice to the same flesh.
                std::multimap<Index, Index> mirrors;
                const Index paired = index == outline ? section : outline;
                if (paired < mesh.sections.size() && paired != index)
                {
                    const auto& line = mesh.sections[paired];
                    for (Index i = line.firstVertex; i < line.firstVertex + line.vertexCount; ++i)
                    {
                        const auto it = weld.find(key(i));
                        if (it != weld.end())
                        {
                            mirrors.emplace(part.firstVertex + it->second, i);
                        }
                    }
                }
                // Bound work for fragmented brush strokes, retaining all points
                // by sharing a material grid across excess islands.
                while (groups.size() > 32)
                {
                    auto& dst = groups.begin()->second;
                    const auto it = std::prev(groups.end());
                    dst.insert(dst.end(), it->second.begin(), it->second.end());
                    groups.erase(it);
                }
                for (const auto& entry : groups)
                {
                    V normal(0);
                    for (const auto& point : entry.second)
                    {
                        normal += skin.referenceVertices[point.vertex].normal * point.weight;
                    }
                    MotionTuning tuning;
                    tuning.gain = .85f;
                    tuning.frequency = 4.2f;
                    if (!add(entry.second, normal, tuning, false, 0, true)) { continue; }
                    auto& patch = result->patches.back();
                    const auto count = patch.points.size();
                    for (size_t j = 0; j < count; ++j)
                    {
                        auto copy = patch.points[j];
                        const auto range = mirrors.equal_range(copy.vertex);
                        for (auto it = range.first; it != range.second; ++it)
                        {
                            copy.vertex = it->second;
                            copy.section = paired;
                            patch.points.push_back(copy);
                        }
                    }
                    if (body != UINT32_MAX && (index == body || (paired == body && !mirrors.empty())))
                    { patch.BindLayers(mesh, *profile, body); }
                }
            }
        }
        // An explicit zero mask holds the entire surface. Clearing just the
        // mask restores the preset while keeping the other painted channels.
        if (manualMask) { rig.springs.clear(); }
        else if (settings.fittedTissue && settings.solver != MotionSolver::Legacy)
        {
            std::vector<MotionSpring> fallback;
            for (const auto& spring : rig.springs)
            {
                if (spring.thigh && body != UINT32_MAX)
                {
                    auto& sleeve = result->patches.emplace_back();
                    if (sleeve.BuildThigh(skin, sections, body, spring)) { continue; }
                    result->patches.pop_back();
                }
                const auto& tuning = spring.tuning;
                std::vector<Surface> src;
                V normal(0);
                for (Index v = 0; v < skin.influences.size(); ++v)
                {
                    if (!spring.thigh && body != UINT32_MAX && sections[v] != body) { continue; }
                    const auto& w = skin.influences[v];
                    float weight = 0;
                    for (int k = 0; k < 4; ++k)
                    {
                        if (w.joints[k] == spring.write || w.joints[k] == spring.sample)
                        {
                            weight += w.weights[k];
                        }
                    }
                    if (weight < .0001f)
                    {
                        continue;
                    }
                    const V limits = tuning.limits;
                    src.push_back({v,
                                   weight,
                                   (std::max)({limits.x, limits.y, limits.z}),
                                   {.5f, .8f, 1.f},
                                   {0.f, tuning.damping, .003f}});
                    normal += skin.referenceVertices[v].normal * weight;
                }
                const auto pos = [&](Index j) { return V(skin.referenceGlobals[j][3]); };
                if (!spring.thigh)
                {
                    // A helper can point steeply down the surface. Use the trunk
                    // frame for compression so landing loads excite shear.
                    const V up = pos(spring.axisEnd) - pos(spring.axisStart);
                    const V across = pos(spring.sideEnd) - pos(spring.sideStart);
                    V forward = Unit(glm::cross(up, across), normal);
                    if (glm::dot(forward, normal) < 0.f) { forward = -forward; }
                    normal = forward;
                }
                const int side = (spring.thigh ? spring.axisEnd : spring.write) == spring.sideStart ? -1 : 1;
                if (!add(src, normal, tuning, spring.thigh, side, false))
                {
                    fallback.push_back(spring);
                }
            }
            rig.springs = std::move(fallback);
        }
        debug.activeSprings = static_cast<unsigned>(rig.springs.size() + result->patches.size());
        if (!rig.touches.empty())
        {
            for (auto& patch : result->patches) { patch.BindProbes(skin); }
            if (profile && !manualMask && !settings.HasSoftPaint() && body!=UINT32_MAX)
            { result->surface.Bind(mesh,*profile,springs,result->patches,rig); }
        }
        if (!result->patches.empty())
        {
            result->pairs = SurfacePair::Bind(skin, result->patches);
            if (profile && !manualMask && !settings.HasSoftPaint() && section == UINT32_MAX)
            {
                result->panel.Bind(mesh, *profile, result->patches);
                if (settings.garment==GarmentMode::Realtime)
                { result->jewelry.Bind(mesh,*profile,result->patches); }
            }
            state = std::move(result);
        }
    }

    void FittedTissue::Step(const std::vector<glm::mat4>& globals, const glm::mat4& world, float dt,
                            const MotionRig& rig, SecondaryMotionDebug* debug)
    {
        if (!state)
        {
            return;
        }
        state->surface.Update(globals,rig);
        auto& patches = state->patches;
        for (auto& p : patches) { p.Prepare(globals, world, dt, rig); }
        if (debug) { debug->tissuePairContacts = 0; }
        if (!(dt > 0.f)) { state->panel.Reset(); return; }
        for (auto& c : state->pairs) { c.Prepare(patches, globals); }
        const float h = dt / tissue::Patch::substeps;
        for (int sub = 0; sub < tissue::Patch::substeps; ++sub)
        {
            for (auto& p : patches) { p.SolveSubstep(h, sub, state->method, debug); }
            for (auto& c : state->pairs)
            {
                const auto hits = c.Project(patches);
                if (debug) { debug->tissuePairContacts += hits; }
            }
            for (auto& p : patches) { p.FinishSubstep(h); }
        }
        for (auto& p : patches) { p.Report(world, debug); }
        state->panel.Step(patches, dt);
    }

    void FittedTissue::Apply(SkeletalMeshPose& pose, float fade, std::vector<std::uint32_t>& dirty,
                             const SkeletalMeshComponent& component, std::uint32_t section) const
    {
        if (!state || fade <= 0.f)
        {
            return;
        }
        for (const auto& p : state->patches)
        {
            p.Apply(pose, fade, dirty, component, section);
        }
        state->panel.Apply(pose,fade,dirty,component,section);
        state->surface.Apply(pose,fade,dirty,component,section);
    }

    void FittedTissue::ResolveLinks(SkeletalMeshPose& pose, float fade, std::vector<tissue::Index>& dirty,
                                    const SkeletalMeshComponent& component, tissue::Index section) const
    {
        if (state && fade>0.f) { state->jewelry.Apply(pose,fade,dirty,component,section); }
    }
} // namespace MIKU
