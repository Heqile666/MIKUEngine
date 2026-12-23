#include "mikupch.h"
#include "GarmentMesh.h"
#include "ContactTransform.h"
#include "TriangleProjection.h"
#include "SecondaryMotionBinding.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "SkeletalMeshPose.h"
#include "Engine/Components/Components.h"
#include <array>
#include <atomic>
#include <cfloat>
#include <fstream>
#include <cmath>
#include <execution>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <stdexcept>

namespace MIKU
{
    namespace
    {
        using Index = std::uint32_t;
        using V = glm::vec3;
        using UV = glm::vec2;
        using Tri = glm::uvec3;
        constexpr Index Missing = UINT32_MAX;
        constexpr float Pitch = .0105f; // equilateral lattice, metres
        constexpr float RowPitch = Pitch * .8660254f;

        void Require(bool condition, const char* reason)
        {
            if (!condition) { throw std::runtime_error(reason); }
        }

        template<typename T> float Sqr(T a) { return glm::dot(a, a); }
        float Det(UV u, UV v) { return u.x * v.y - u.y * v.x; }
        template<typename T> T Blend(const std::vector<T>& a, const Tri& t, V w)
        { return w.x * a[t.x] + w.y * a[t.y] + w.z * a[t.z]; }

        struct Components
        {
            std::vector<Index> parent;
            explicit Components(size_t count) : parent(count) { std::iota(parent.begin(), parent.end(), 0u); }
            Index Root(Index i)
            {
                while (parent[i] != i) { parent[i] = parent[parent[i]]; i = parent[i]; }
                return i;
            }
            void Join(Index a, Index b) { parent[Root(a)] = Root(b); }
        };

        // The render mesh expands every triangle into separate corners. Join
        // exact position duplicates across shading splits, then treat each
        // disconnected piece independently, even if its UVs overlap another.
        using Key = std::array<float, 3>;
        Key Position(const SceneVertex& v) { return {v.position.x, v.position.y, v.position.z}; }
        using Faces = std::vector<Index>; // first corner of each source triangle
        std::vector<Faces> Islands(const MeshSkinning& skin, const MeshSection& s, bool charts, const Faces& faces)
        {
            Components c(s.vertexCount);
            std::map<std::array<float, 5>, Index> points;
            for (Index t : faces)
            {
                for (Index k = 0; k < 3; ++k)
                {
                    const auto& v = skin.bindVertices[t+k];
                    const std::array<float, 5> key = {v.position.x, v.position.y, v.position.z,
                        charts ? v.uv.x : 0.f, charts ? v.uv.y : 0.f};
                    const Index i = t - s.firstVertex;
                    c.Join(i, points.emplace(key, i).first->second);
                }
            }
            std::map<Index, Faces> components;
            for (Index t : faces) { components[c.Root(t - s.firstVertex)].push_back(t); }
            std::vector<Faces> result;
            for (auto& item : components) { result.emplace_back(std::move(item.second)); }
            return result;
        }

        struct SamplePoint
        {
            V position{}, weights{};
            Index triangle = Missing;
            float distance = FLT_MAX;
        };
        struct Patch
        {
            std::vector<SamplePoint> points;
            std::vector<UV> uv;
            std::vector<Tri> triangles;
        };

        // The costume was given actual thickness by the artist. Its two
        // surfaces are separate texture charts on one closed island. Trace
        // ONE continuous chart to avoid simulating the two sides as layers.
        // The lining, seam walls and outline follow the same material sheet.
        Patch Remesh(const MeshSkinning& skin, const MeshSection& s, const Faces& island, float pin)
        {
            const auto& vertices = skin.bindVertices;
            const auto charts = Islands(skin, s, true, island);
            float best = 0.f;
            const Faces* primary = nullptr;
            for (const auto& chart : charts)
            {
                float area = 0.f;
                for (Index i : chart)
                {
                    const auto a = vertices[i].position, b = vertices[i+1].position, c = vertices[i+2].position;
                    if ((a.y+b.y+c.y) < 3.f * pin) { area += glm::length(glm::cross(b-a, c-a)); }
                }
                if (area > best) { best = area; primary = &chart; }
            }
            Require(primary && best > 1.e-6f, "Garment has no free sheet area");

            // Calibrate the pattern to metres. Orient the material warp by
            // averaging the direction of gravity in the flat chart.
            float area = 0.f, uvArea = 0.f, signedArea = 0.f;
            UV down(0.f);
            for (Index i : *primary)
            {
                const auto& a = vertices[i];
                const auto& b = vertices[i+1];
                const auto& c = vertices[i+2];
                const auto p = b.position-a.position, q = c.position-a.position;
                const auto u = b.uv-a.uv, v = c.uv-a.uv;
                const float det = Det(u,v);
                if (std::abs(det) < 1.e-12f) { continue; }
                const float weight = glm::length(glm::cross(p,q));
                area += weight;
                uvArea += std::abs(det);
                signedArea += det;
                down += weight * UV(u.y*q.y-v.y*p.y, v.x*p.y-u.x*q.y) / det;
            }
            Require(uvArea > 1.e-10f && Sqr(down) > 1.e-14f, "Garment has no usable texture chart");
            down = glm::normalize(down);
            const float scale = std::sqrt(area / uvArea);
            const auto flatten = [&](Index i) {
                const UV p = (vertices[i].uv - vertices[primary->front()].uv) * scale;
                return UV(Det(p,down), glm::dot(p,down));
            };

            UV lo(FLT_MAX), hi(-FLT_MAX);
            for (Index i : *primary)
            for (Index k = 0; k < 3; ++k)
            {
                const auto p = flatten(i+k);
                lo = glm::min(lo,p);
                hi = glm::max(hi,p);
            }
            Require(glm::all(glm::lessThan(hi-lo, UV(4.f))), "Garment pattern size outside supported range");
            const int width = int((hi.x-lo.x) / Pitch) + 4, height = int((hi.y-lo.y) / RowPitch) + 4;
            const auto uv = [&](int x, int y) { return lo + UV(Pitch*(x - 1.f + .5f*(y&1)), RowPitch*(y - 1.f)); };
            std::vector<SamplePoint> grid(width * height);
            for (Index i : *primary)
            {
                const UV a = flatten(i), b = flatten(i+1), c = flatten(i+2);
                const UV u = b-a, v = c-a;
                const float det = Det(u,v);
                if (std::abs(det) < 1.e-11f) { continue; }
                const UV low = (glm::min(a,glm::min(b,c))-lo) / UV(Pitch,RowPitch);
                const UV high = (glm::max(a,glm::max(b,c))-lo) / UV(Pitch,RowPitch);
                for (int y = int(low.y); y <= int(high.y)+2; ++y)
                for (int x = int(low.x); x <= int(high.x)+2; ++x)
                {
                    auto& point = grid[y*width+x];
                    const auto p = uv(x,y)-a;
                    const float j = Det(p,v)/det, k = Det(u,p)/det;
                    const auto w = glm::max(V(1.f-j-k,j,k), V(0.f));
                    const auto weights = w / (w.x+w.y+w.z);
                    const float d = Sqr(u*weights.y + v*weights.z - p);
                    if (d > .06f*Pitch*Pitch || d >= point.distance) { continue; }
                    const V pos = vertices[i].position * weights.x + vertices[i+1].position * weights.y +
                                  vertices[i+2].position * weights.z;
                    if (pos.y <= pin + .5f * Pitch) { point = {pos,weights,i,d}; }
                }
            }

            // Keep only a connected sheet of well-conditioned elements. Tiny
            // orphan triangles can otherwise become unpinned moving islands.
            Components connected(grid.size());
            std::vector<Tri> cells;
            const auto triangle = [&](Index a, Index b, Index c) {
                if (grid[a].triangle == Missing || grid[b].triangle == Missing || grid[c].triangle == Missing) { return; }
                const auto u = grid[b].position - grid[a].position;
                const auto v = grid[c].position - grid[a].position;
                const float max2 = (std::max)({Sqr(u), Sqr(v), Sqr(u-v)});
                const float cross2 = Sqr(glm::cross(u,v));
                if (max2 > 5.f*Pitch*Pitch || cross2 < max2 * (.075f*Pitch*Pitch)) { return; }
                connected.Join(a,b); connected.Join(a,c);
                if (signedArea < 0.f) { std::swap(b,c); }
                cells.push_back({a,b,c});
            };
            for (int y = 0; y+1 < height; ++y)
            for (int x = 0; x+1 < width; ++x)
            {
                const Index i = static_cast<Index>(y*width+x);
                if (y&1) { triangle(i,i+1,i+width+1); triangle(i,i+width+1,i+width); }
                else { triangle(i,i+1,i+width); triangle(i+1,i+width+1,i+width); }
            }
            std::vector<Index> counts(grid.size(),0u);
            for (auto t : cells) { ++counts[connected.Root(t.x)]; }
            const auto main = static_cast<Index>(std::max_element(counts.begin(),counts.end()) - counts.begin());
            Require(counts[main] > 0, "Garment pattern too small for mesh pitch");
            Patch out;
            std::vector<Index> remap(grid.size(), Missing);
            for (Index i = 0; i < grid.size(); ++i)
            {
                if (connected.Root(i) != main) { continue; }
                remap[i] = static_cast<Index>(out.points.size());
                out.points.push_back(grid[i]);
                out.uv.push_back(uv(i%width,i/width));
            }
            for (auto t : cells)
            {
                if (remap[t.x] != Missing) { out.triangles.push_back({remap[t.x],remap[t.y],remap[t.z]}); }
            }
            return out;
        }

        struct Influence { Index bone; glm::vec4 local; };
        struct SkinMap
        {
            std::vector<Index> starts{0};
            std::vector<Influence> influences;
            void Add(const MeshSkinning& skin, Index triangle, V weights)
            {
                for (Index k = 0; k < 3; ++k)
                {
                    if (weights[k] <= 0.f) { continue; }
                    const auto v = triangle+k;
                    const auto& w = skin.influences[v];
                    Require(w.sphericalDeform == Missing, "Garment requires linear skinning");
                    const auto source = glm::vec4(skin.bindVertices[v].position,1.f);
                    for (Index j = 0; j < 4; ++j)
                    {
                        if (w.weights[j] <= 0.f) { continue; }
                        const Index bone = w.joints[j];
                        const auto p = skin.skeleton.bones.at(bone).inverseBind * source * (weights[k]*w.weights[j]);
                        auto i = starts.back();
                        while (i < influences.size() && influences[i].bone != bone) { ++i; }
                        if (i == influences.size()) { influences.push_back({bone,p}); }
                        else { influences[i].local += p; }
                    }
                }
                Require(influences.size() > starts.back(), "Unweighted garment sample");
                starts.push_back(static_cast<Index>(influences.size()));
            }
            void Evaluate(const std::vector<glm::mat4>& pose, std::vector<V>& out) const
            {
                out.resize(starts.size()-1);
                for (Index i = 0; i < out.size(); ++i)
                {
                    V p(0.f);
                    for (Index k = starts[i]; k < starts[i+1]; ++k)
                    { p += V(pose[influences[k].bone] * influences[k].local); }
                    out[i] = p;
                }
            }
        };

        struct Binding { Index source, face; V weights; float mask; float travel = -1.f; };

        // Hash the ordered bind-space corners, including chart seams. An imported
        // mesh with the same number of corners may have entirely different indices.
        std::uint64_t PaintTopology(const MeshSkinning& skin, const MeshSection& section)
        {
            std::uint64_t hash = 14695981039346656037ull;
            for (Index i = section.firstVertex; i < section.firstVertex + section.vertexCount; ++i)
            {
                const auto& v = skin.bindVertices.at(i);
                const float components[] = {v.position.x, v.position.y, v.position.z, v.uv.x, v.uv.y};
                const auto* bytes = reinterpret_cast<const unsigned char*>(components);
                for (size_t k = 0; k < sizeof(components); ++k) { hash = (hash ^ bytes[k]) * 1099511628211ull; }
            }
            return hash ? hash : 1;
        }

        // Interpolate paint through the same source triangle and barycentric
        // weights as skinning. Unpainted corners keep the current preset value.
        float PaintSample(const std::vector<float>& values, Index first, V weights, float fallback)
        {
            if (values.empty()) { return ClothPaint::Unpainted; }
            float result = 0.f;
            bool touched = false;
            for (Index i = 0; i < 3; ++i)
            {
                const float value = values[first + i];
                touched |= value >= 0.f && weights[i] > 0.f;
                result += weights[i] * (value < 0.f ? fallback : value);
            }
            return touched ? result : ClothPaint::Unpainted;
        }
        struct Corner { Index vertex, binding; };
        // Material slots may be reordered on import, and a slot can be used by
        // several sections. Never guess which piece the artist meant to bind.
        struct ClothProfile
        {
            struct OrnamentRule
            {
                ClothSectionInfo pair;
                float diameter, radius, minWeight, minOverlap;
                bool bridge;
            };
            struct Group
            {
                ClothSectionInfo pair;
                std::vector<OrnamentRule> ornaments;
            };
            std::string prefix;
            float pinHeight, minPanel, fade, bodyMargin, bodyHalfWidth;
            ClothSectionInfo body;
            Group skirt{{ClothRole::Skirt, Missing, Missing, {}}, {}};
            Group train{{ClothRole::Train, Missing, Missing, {}}, {}};
            std::vector<ClothSectionInfo> sections;

            ClothProfile(const MeshAssetInfo& info, const nlohmann::json& preset)
            {
                Require(preset.contains("clothMesh"), "This preset has no dense clothMesh bindings");
                Require(!info.skeletonAsset.empty() && preset.at("skeleton") == info.skeletonAsset,
                        "Cloth preset does not match the skeleton");
                const auto& config = preset.at("clothMesh");
                const auto& collider = config.at("body");
                prefix = config.at("jointPrefix").get<std::string>();
                Require(!prefix.empty(), "Expected a nonempty cloth joint prefix");
                // The proxy and dense mesh share the same waist and train surfaces
                // unless the dense binding supplies its own.
                pinHeight = (config.contains("pinHeight") ? config : preset.at("train")).at("pinHeight").get<float>();
                minPanel = config.at("minPanelMeters").get<float>();
                fade = config.at("renderFadeMeters").get<float>();
                bodyMargin = collider.at("topMarginMeters").get<float>();
                bodyHalfWidth = collider.at("halfWidthMeters").get<float>();
                Require(std::isfinite(pinHeight) && minPanel > 0.f && fade > 0.f && bodyMargin >= 0.f &&
                        bodyHalfWidth > 0.f && std::isfinite(minPanel + fade + bodyMargin + bodyHalfWidth),
                        "Invalid clothMesh panel size, fade or collider bounds");

                std::set<Index> used;
                const auto resolve = [&](const std::string& name) {
                    Index result = Missing;
                    for (Index i = 0; i < info.sectionSlots.size(); ++i)
                    {
                        if (info.slots.at(info.sectionSlots[i]).name != name) { continue; }
                        if (result != Missing) { throw std::runtime_error("Ambiguous cloth section: " + name); }
                        result = i;
                    }
                    if (name.empty() || result == Missing) { throw std::runtime_error("Missing cloth section: " + name); }
                    if (!used.insert(result).second) { throw std::runtime_error("Reused cloth section: " + name); }
                    return result;
                };
                const auto pair = [&](const nlohmann::json& item, ClothRole role, ClothSectionTuning tuning) {
                    const Index surface = resolve(item.at("surface").get<std::string>());
                    const Index outline = item.contains("outline") ? resolve(item.at("outline").get<std::string>()) : Missing;
                    sections.push_back({role, surface, outline, tuning});
                    return sections.back();
                };
                body = pair(collider, ClothRole::Collider, {});
                const auto read = [&](const char* name, Group& group) {
                    if (!config.contains(name)) { return; }
                    const auto& item = config.at(name);
                    ClothSectionTuning t;
                    t.pin = item.value("pin", t.pin);
                    t.free = item.value("free", t.free);
                    t.follow = item.value("follow", t.follow);
                    t.mobility = item.value("mobility", t.mobility);
                    Require(ValidClothSectionTuning(t), "Invalid clothMesh section tuning");
                    const bool ownPair = item.contains("surface") || item.contains("outline");
                    group.pair = pair(ownPair ? item : preset.at(name), group.pair.role, t);
                    if (!item.contains("ornaments")) { return; }
                    const auto& ornaments = item.at("ornaments");
                    Require(ornaments.is_array(), "Expected a list of clothMesh ornaments");
                    bool embedded = false;
                    for (const auto& rule : ornaments)
                    {
                        const bool separate = rule.contains("surface") || rule.contains("outline");
                        Require(separate || !embedded, "Repeated ornament rule on a cloth section");
                        embedded |= !separate;
                        OrnamentRule r{
                            separate ? pair(rule, ClothRole::Ornament, {}) : group.pair,
                            rule.at("maxDiameterMeters").get<float>(), rule.at("radiusMeters").get<float>(),
                            rule.at("minWeight").get<float>(), rule.at("minOverlap").get<float>(),
                            rule.value("bridgeGroups", false)
                        };
                        Require(r.diameter > 0.f && r.radius > 0.f && std::isfinite(r.diameter*r.diameter + r.radius*r.radius) &&
                                r.minWeight > 0.f && r.minWeight <= 1.f && r.minOverlap > 0.f && r.minOverlap <= 1.f &&
                                (separate || r.diameter < minPanel), "Invalid clothMesh ornament rule");
                        group.ornaments.push_back(r);
                    }
                };
                read("skirt", skirt);
                read("train", train);
                Require(skirt.pair.surface != Missing || train.pair.surface != Missing, "No clothMesh panel groups");
            }
        };

        const MeshSection& Section(const MeshAsset& mesh, Index index)
        {
            const auto& section = mesh.sections.at(index);
            Require(section.vertexCount && section.vertexCount % 3 == 0 &&
                    size_t(section.firstVertex)+section.vertexCount <= mesh.skin->bindVertices.size(), "Invalid garment section");
            return section;
        }

        #include "GarmentContact.inl"
        #include "GarmentTouch.inl"

        glm::mat3 Orientation(V a, V b)
        {
            const V normal = glm::cross(a,b);
            if (Sqr(normal) <= 1.e-17f || Sqr(a) <= 1.e-12f) { return glm::mat3(1.f); }
            const V n = glm::normalize(normal), t = glm::normalize(a);
            return glm::mat3(t, glm::cross(n,t), n);
        }
    }

    bool DescribeClothSections(const MeshAssetInfo& info, const nlohmann::json& preset,
                               std::vector<ClothSectionInfo>& sections, std::string& error)
    {
        sections.clear();
        try
        {
            sections = ClothProfile(info, preset).sections;
            error.clear();
            return true;
        }
        catch (const std::exception& e) { error = e.what(); return false; }
    }

    struct GarmentBinding::Data
    {
        GarmentMesh mesh;
        ContactTree contactTree;
        ContactTree waistTree;
        struct Sample
        {
            Index vertex, binding;
            float radius, thickness;
            Index face=Missing;
            V bary{};
            float extent=0.f;
            bool waist=false;
            float freedom=1.f;
            bool unpinned=false;
        };
        struct Panel
        {
            ClothSectionInfo part;
            std::vector<Sample> samples;
            // One representative per welded corner outside the movable set.
            std::vector<Index> excluded;
            std::vector<Corner> copies;
            std::vector<glm::uvec2> edges;
            // Separate from the oriented stretch edges: a contact on a
            // shared edge is one constraint, independent of face winding.
            std::vector<glm::uvec2> contactEdges;
            // Preserve the two sides of a lined sheet at render resolution.
            // The solver lattice has only one mid-surface through its thickness.
            struct ShellLink { Index point; Tri face; V weights; float gap; };
            std::vector<ShellLink> lining;
            std::vector<Tri> faces;
            std::vector<std::pair<Index,Index>> trim;
            // The short upper pieces participate only in external contact.
            // Keep them out of the lattice and the ordinary body relaxation.
            Index bodyCount=Missing;
            std::vector<glm::uvec2> waistEdges;
            struct StrainEdge { Index a,b; float limit; };
            std::vector<StrainEdge> strainEdges;

            // Movable trim can be skinned to a belt or the pelvis instead of
            // the cloth joints. Give it render contacts without adding any
            // mass, constraints or replacement joints to the simulated sheet.
            void AddTrim(const std::map<Key,Index>& unique, std::map<Key,Index>& lookup,
                         float radius, float gap, bool rigid)
            {
                const auto first = static_cast<Index>(samples.size());
                for (const auto& [key,vertex] : unique)
                {
                    if (lookup.emplace(key,static_cast<Index>(samples.size())).second)
                    { samples.push_back({vertex,Missing,radius,gap}); }
                }
                if (rigid && samples.size()>first)
                { trim.emplace_back(first,static_cast<Index>(samples.size())); }
            }
        };
        std::vector<Panel> panels;
        SkinMap cloth, body;
        Index bones = 0, vertices = 0, skirtEnd = 0;
        std::vector<Index> replacementJoints;
        std::vector<Binding> bindings;
        std::vector<Corner> corners;
        struct Ornament
        {
            bool onSkirt;
            std::vector<std::pair<Index,float>> anchors;
            std::vector<Index> vertices;
        };
        std::vector<Ornament> ornaments;
        std::vector<Index> blocks;
        std::uint64_t signature = 14695981039346656037ull;

        void Body(const MeshAsset& source, const ClothProfile& profile, Index skirtNodes, float frontRange,
                  float rearRange, Index target)
        {
            if (target!=Missing)
            {
                Require(target<source.sections.size(), "Collision target is outside this mesh");
                Require(!source.sections[target].outlineOnly, "Collision target must be a surface, not an outline");
                for (const auto& item : profile.sections)
                {
                    Require(target!=item.outline && (item.role==ClothRole::Collider || item.surface!=target),
                            "Collision target cannot be a garment, ornament or outline");
                }
            }
            const auto& s = Section(source, target==Missing ? profile.body.surface : target);
            const auto& skin = *source.skin;
            const auto& verts = skin.bindVertices;
            std::map<Key,Index> id;
            std::vector<Index> faceIds(s.vertexCount/3,Missing);
            for (Index i = s.firstVertex; i < s.firstVertex+s.vertexCount; i+=3)
            {
                const auto& a = verts[i];
                const auto& b = verts[i+1];
                const auto& c = verts[i+2];
                const auto center = (a.position+b.position+c.position)/3.f;
                // The preset crop is specific to its body surface. An explicit
                // target may be anywhere on the character, including a sleeve.
                const auto n = glm::cross(b.position-a.position,c.position-a.position);
                if (Sqr(n) < 1.e-18f) { continue; }
                if (target==Missing)
                {
                    if (std::abs(center.x)>profile.bodyHalfWidth) { continue; }
                    const float band=profile.minPanel+profile.bodyMargin+profile.fade;
                    if (std::abs(center.y-profile.pinHeight)<band) { waistTree.faces.push_back(i); }
                    if (center.y>profile.pinHeight+profile.bodyMargin) { continue; }
                }
                Tri t;
                for (Index k = 0; k < 3; ++k)
                {
                    const auto result = id.emplace(Position(verts[i+k]),static_cast<Index>(id.size()));
                    if (result.second) { body.Add(skin,i+k,V(1,0,0)); }
                    t[k] = result.first->second;
                }
                if (glm::dot(n,a.normal+b.normal+c.normal) < 0.f) { std::swap(t.y,t.z); }
                faceIds[(i-s.firstVertex)/3]=static_cast<Index>(mesh.bodyTriangles.size());
                mesh.bodyTriangles.push_back(t);
                contactTree.faces.push_back(i);
            }
            Require(!mesh.bodyTriangles.empty(), "No skinned body collider");
            contactTree.Build(verts,0,static_cast<Index>(contactTree.faces.size()));
            if (!waistTree.faces.empty()) { waistTree.Build(verts,0,static_cast<Index>(waistTree.faces.size())); }
            const ContactTree::Pose bind(contactTree,verts);
            mesh.backstops.resize(mesh.rest.size());
            for (size_t i=0; i<mesh.rest.size(); ++i)
            {
                if (mesh.mobility[i]<=0.f) { continue; }
                const float range=(std::max)(i<skirtNodes ? frontRange : rearRange,profile.fade);
                ContactTree::Pose::Hit hit{range*range};
                bind.Query(0,mesh.rest[i],hit);
                if (hit.face==Missing || glm::dot(hit.normal,hit.offset)<0.f) { continue; }
                const Index face=faceIds[(hit.face-s.firstVertex)/3];
                if (mesh.bodyTriangles[face].y!=id.at(Position(verts[hit.face+1]))) { std::swap(hit.bary.y,hit.bary.z); }
                mesh.backstops[i]={face,hit.bary,range*(2.f-std::sqrt(hit.d2)/range)};
            }
        }

        void PaintPatch(const MeshSection& section, const Patch& patch, Index base, size_t firstBinding,
                        const ClothPaint& paint, const GarmentMaterial& material)
        {
            // Lining, seam walls and narrow details aren't always part of the primary
            // simulation chart. Scatter their values back onto that same sheet where
            // the direct barycentric sample has no authored value.
            const auto project = [&](const std::vector<float>& values, float fallback, auto apply) {
                if (values.empty()) { return; }
                std::vector<UV> projected(patch.points.size(), UV(0.f));
                for (size_t i = firstBinding; i < bindings.size(); ++i)
                {
                    const auto& b = bindings[i];
                    const float value = values[b.source - section.firstVertex];
                    if (value < 0.f) { continue; }
                    const auto t = mesh.triangles[b.face];
                    for (int k = 0; k < 3; ++k)
                    { projected[t[k] - base] += UV(value, 1.f) * b.weights[k]; }
                }
                for (Index j = 0; j < patch.points.size(); ++j)
                {
                    const auto& point = patch.points[j];
                    const auto node = base + j;
                    const float inherited = fallback >= 0.f ? fallback : 1.f - mesh.mobility[node];
                    float value = PaintSample(values, point.triangle - section.firstVertex, point.weights, inherited);
                    if (value < 0.f && projected[j].y > 1.e-5f) { value = projected[j].x / projected[j].y; }
                    if (value >= 0.f) { apply(node, value); }
                }
            };
            project(paint.pin, -1.f, [&](Index i, float v) { mesh.mobility[i] = glm::clamp(1.f-v,0.f,1.f); });
            project(paint.mask, 1.f, [&](Index i, float v) { mesh.mobility[i] *= glm::clamp(v,0.f,1.f); });
            project(paint.maxDistance, material.limit, [&](Index i, float v) {
                mesh.maxDistance[i] = glm::clamp(v,0.f,.48f);
                if (v == 0.f) { mesh.mobility[i] = 0.f; }
            });
            project(paint.thickness, material.thickness, [&](Index i, float v) {
                mesh.thickness[i] = glm::clamp(v,.0001f,.05f);
            });
            // Enforce hard pins and travel bounds at render resolution too. A
            // single painted corner can be smaller than one lattice triangle.
            for (size_t i = firstBinding; i < bindings.size(); ++i)
            {
                auto& b = bindings[i];
                const auto local = b.source - section.firstVertex;
                // The solver has already scaled travel by mobility. Cap the
                // interpolated result instead of attenuating it a second time.
                float scale = 1.f;
                if (!paint.mask.empty() && paint.mask[local] >= 0.f) { scale *= paint.mask[local]; }
                if (!paint.pin.empty() && paint.pin[local] >= 0.f) { scale *= 1.f - paint.pin[local]; }
                if (!paint.maxDistance.empty()) { b.travel = paint.maxDistance[local]; }
                if (scale < 1.f) { b.travel = scale * (b.travel >= 0.f ? b.travel : material.limit); }
                if (b.travel == 0.f) { b.mask = 0.f; }
            }
        }

        void Panels(const MeshAsset& source, const ClothProfile& profile, const ClothSectionInfo& pair,
                    const ClothSectionTuning& tuning, const ClothPaint* paint = nullptr,
                    const GarmentMaterial& material = {}, bool automaticSeam = false)
        {
            const auto& skin = *source.skin;
            const auto& s = Section(source, pair.surface);
            if (paint)
            {
                Require(ValidClothPaint(*paint) && paint->VertexCount() == s.vertexCount &&
                        paint->topology == PaintTopology(skin, s),
                        "Cloth paint does not match this mesh. Clear stale paint in the section viewer.");
            }
            const auto* line = pair.outline == Missing ? nullptr : &Section(source, pair.outline);
            const float pin = profile.pinHeight;
            const auto bindingBase = bindings.size();
            const auto& v = skin.bindVertices;
            Panel panel{pair};
            Faces waist;
            std::map<Key,Index> samples;
            std::map<Key,Index> bound;
            Faces faces;
            for (Index i = 0; i < s.vertexCount; i+=3) { faces.push_back(s.firstVertex+i); }
            for (const auto& island : Islands(skin,s,false,faces))
            {
                std::map<Key,Index> unique;
                float top = -FLT_MAX, bottom = FLT_MAX;
                bool skirt = false;
                for (Index i : island)
                for (Index k = i; k < i+3; ++k)
                {
                    const auto p = v[k].position;
                    top = (std::max)(top,p.y);
                    bottom = (std::min)(bottom,p.y);
                    const auto& w = skin.influences[k];
                    for (Index j = 0; j < 4 && !skirt; ++j)
                    {
                        skirt = w.weights[j] > 0.f && skin.skeleton.bones.at(w.joints[j]).name.rfind(profile.prefix,0) == 0;
                    }
                    if (p.y < pin) { unique.emplace(Position(v[k]),k); }
                }
                const float start = (std::min)(top,pin);
                // An independent fold may straddle the pin line, sit entirely
                // above it, or follow only the pelvis. Use its geometry, not
                // the names or sidedness of the joints in its skin weights.
                if (automaticSeam && !paint && tuning.mobility>0.f && top>=pin &&
                    bottom>pin-profile.minPanel && top<=pin+profile.bodyMargin+profile.minPanel+profile.fade &&
                    std::all_of(island.begin(),island.end(),[&](Index i) {
                        for (Index j=i;j<i+3;++j)
                        { if (std::abs(v[j].position.x)>profile.bodyHalfWidth) { return false; } }
                        return true;
                    }))
                { waist.insert(waist.end(),island.begin(),island.end()); }
                if (!skirt)
                {
                    // Only close-fitting islands in the waist band belong to
                    // this seam. A material may also contain gloves and shoes.
                    if (!automaticSeam || paint || tuning.mobility<=0.f ||
                        bottom<pin-profile.bodyMargin || top>pin+profile.bodyMargin+profile.fade)
                    { continue; }
                    V lo(FLT_MAX), hi(-FLT_MAX);
                    for (Index i : island)
                    for (Index k=i;k<i+3;++k)
                    {
                        unique.emplace(Position(v[k]),k);
                        lo=glm::min(lo,v[k].position);
                        hi=glm::max(hi,v[k].position);
                    }
                    if (lo.x < -profile.bodyHalfWidth || hi.x > profile.bodyHalfWidth) { continue; }
                    const float radius=(std::min)(material.limit,profile.bodyMargin)*tuning.mobility;
                    panel.AddTrim(unique,samples,radius,material.thickness,Sqr(hi-lo)<Sqr(profile.minPanel));
                    continue;
                }
                const bool shortPiece = start-bottom < profile.minPanel;
                if (!paint && bottom < pin && tuning.mobility > 0.f && top >= pin)
                {
                    // Small overlaps at the seam and sections too short for
                    // remeshing can still be driven by the garment skeleton.
                    // Only its influences participate. Leave body-only draws,
                    // the fixed rows of the lattice and authored pins intact.
                    for (Index face : island)
                    for (Index k=face;k<face+3;++k)
                    {
                        const float h=v[k].position.y-pin;
                        if ((!shortPiece && h<0.f) || h>=profile.bodyMargin) { continue; }
                        const auto& weights=skin.influences[k];
                        float influence=0.f;
                        for (Index j=0; j<4; ++j)
                        {
                            if (weights.weights[j]>0.f &&
                                skin.skeleton.bones[weights.joints[j]].name.rfind(profile.prefix,0)==0)
                            { influence+=weights.weights[j]; }
                        }
                        if (!(influence>0.f)) { continue; }
                        const float coverage=h<=0.f ? 1.f : 1.f-glm::smoothstep(0.f,profile.bodyMargin,h);
                        if (samples.emplace(Position(v[k]),static_cast<Index>(panel.samples.size())).second)
                        { panel.samples.push_back({k,Missing,material.limit*tuning.mobility*coverage*std::sqrt(influence),material.thickness}); }
                    }
                }
                if (shortPiece)
                {
                    // A short, separate trim island follows garment joints but
                    // has no simulation lattice. Keep it rigid in contact.
                    if (!paint && top < pin && tuning.mobility > 0.f)
                    {
                        for (Index i : island)
                        for (Index k=i; k<i+3; ++k) { unique.emplace(Position(v[k]),k); }
                        panel.AddTrim(unique,samples,material.limit*tuning.mobility,material.thickness,true);
                    }
                    continue;
                }
                const auto patch = Remesh(skin,s,island,start);
                const auto firstBinding = bindings.size();
                const Index base = static_cast<Index>(mesh.rest.size());
                const Index first = static_cast<Index>(mesh.triangles.size());
                const Index panel = mesh.panel.empty() ? 0u : mesh.panel.back()+1;
                float highest = -FLT_MAX;
                for (const auto& p : patch.points) { highest = (std::max)(highest,p.position.y); }
                for (const auto& p : patch.points)
                {
                    cloth.Add(skin,p.triangle,p.weights);
                    mesh.rest.push_back(p.position);
                    mesh.mobility.push_back(glm::smoothstep(tuning.pin,tuning.free,highest-p.position.y));
                    mesh.panel.push_back(panel);
                }
                if (!mesh.maxDistance.empty() || (paint && !paint->maxDistance.empty()))
                { mesh.maxDistance.resize(mesh.rest.size(), ClothPaint::Unpainted); }
                if (!mesh.thickness.empty() || (paint && !paint->thickness.empty()))
                { mesh.thickness.resize(mesh.rest.size(), ClothPaint::Unpainted); }
                mesh.uv.insert(mesh.uv.end(),patch.uv.begin(),patch.uv.end());
                for (Tri t : patch.triangles) { mesh.triangles.push_back(t+Tri(base)); }

                for (const auto& [key, corner] : unique)
                {
                    const auto p = v[corner].position;
                    Binding attachment{corner,Missing,{},glm::smoothstep(0.f,profile.fade,start-p.y)};
                    float best = FLT_MAX;
                    for (Index i = first; i < mesh.triangles.size(); ++i)
                    {
                        const auto& t = mesh.triangles[i];
                        const V a = mesh.rest[t.x], b = mesh.rest[t.y], c = mesh.rest[t.z];
                        if (Sqr(p-a) > 2.f*best + 12.f*Pitch*Pitch) { continue; }
                        const auto w = ClosestTriangleWeights(p,a,b,c);
                        const float d = Sqr(p-Blend(mesh.rest,t,w));
                        if (d >= best) { continue; }
                        best = d;
                        attachment.face = i;
                        attachment.weights = w;
                    }
                    Require(attachment.face != Missing, "No matching panel triangle");
                    bound.emplace(key,static_cast<Index>(bindings.size()));
                    bindings.push_back(attachment);
                }
                if (paint) { PaintPatch(s, patch, base, firstBinding, *paint, material); }
            }
            Require(!bound.empty(), "No compatible skirt panels in selected material");
            for (const auto& [key,id] : bound)
            {
                const auto& b = bindings[id];
                const auto t = mesh.triangles[b.face];
                const float mobility = Blend(mesh.mobility,t,b.weights)*tuning.mobility;
                if (!(mobility>0 && b.mask>0))
                {
                    // The automatic seam lies across the last lattice row.
                    // Keep the lattice anchored but fit the thin render strip
                    // to the moving skin, just like trim above the cut. Never
                    // extend into a painted or user-pinned section.
                    if (!automaticSeam || paint || tuning.mobility<=0.f ||
                        v[b.source].position.y<pin-tuning.pin-RowPitch) { continue; }
                    const auto& w=skin.influences[b.source];
                    float influence=0.f;
                    for (Index j=0; j<4; ++j)
                    {
                        if (w.weights[j]>0.f && skin.skeleton.bones[w.joints[j]].name.rfind(profile.prefix,0)==0)
                        { influence+=w.weights[j]; }
                    }
                    if (influence>0.f && samples.emplace(key,static_cast<Index>(panel.samples.size())).second)
                    {
                        const float range=(std::min)(material.limit,profile.bodyMargin);
                        panel.samples.push_back({b.source,Missing,range*tuning.mobility*std::sqrt(influence),material.thickness});
                    }
                    continue;
                }
                const auto local = b.source-s.firstVertex;
                float gap = material.thickness;
                if (paint && !paint->thickness.empty() && paint->thickness[local]>=0)
                { gap = paint->thickness[local]; }
                samples.emplace(key,static_cast<Index>(panel.samples.size()));
                const float limit = b.travel>=0 ? b.travel : material.limit*tuning.mobility;
                panel.samples.push_back({b.source,id,limit,gap});
                panel.samples.back().unpinned=mobility>=.999f;
            }
            for (Index i=s.firstVertex; i<s.firstVertex+s.vertexCount; i+=3)
            {
                Tri ids;
                for (Index j=0; j<3; ++j)
                {
                    const auto it=samples.find(Position(v[i+j]));
                    ids[j]=it==samples.end() ? Missing : it->second;
                }
                if (ids.x==Missing || ids.y==Missing || ids.z==Missing) { continue; }
                for (Index j=0; j<3; ++j) { panel.edges.emplace_back(ids[j],ids[(j+1)%3]); }
                panel.faces.push_back(ids);
            }
            std::set<std::pair<Index,Index>> uniqueEdges;
            for (const auto e : panel.edges)
            {
                const auto a=(std::min)(e.x,e.y), b=(std::max)(e.x,e.y);
                if (a!=b && uniqueEdges.emplace(a,b).second) { panel.contactEdges.emplace_back(a,b); }
            }
            panel.bodyCount=static_cast<Index>(panel.samples.size());
            // Match opposing faces in the same connected pattern. Tangential
            // neighbours, separate flaps, shared hems and open slits stay free.
            const auto islandOf=[&](Index i) {
                const auto b=panel.samples[i].binding;
                return b==Missing ? Missing : mesh.panel[mesh.triangles[bindings[b].face].x];
            };
            std::map<Index,std::vector<Tri>> backFaces;
            for (const Tri t : panel.faces)
            {
                const Index id=islandOf(t.x);
                if (id!=Missing && id==islandOf(t.y) && id==islandOf(t.z)) { backFaces[id].push_back(t); }
            }
            const auto rest=[&](Index i) { return v[panel.samples[i].vertex].position; };
            for (Index i=0; i<panel.bodyCount; ++i)
            {
                const auto group=backFaces.find(islandOf(i));
                if (group==backFaces.end()) { continue; }
                const V p=rest(i), direction=v[panel.samples[i].vertex].normal;
                float best=Sqr((std::min)(.012f,2.5f*panel.samples[i].thickness));
                Panel::ShellLink link{};
                for (Tri t : group->second)
                {
                    if (t.x==i || t.y==i || t.z==i) { continue; }
                    const V a=rest(t.x), b=rest(t.y), c=rest(t.z);
                    if (Sqr(p-glm::clamp(p,glm::min(a,glm::min(b,c)),glm::max(a,glm::max(b,c))))>=best) { continue; }
                    V n=glm::cross(b-a,c-a);
                    if (Sqr(n)<1.e-18f) { continue; }
                    n=glm::normalize(n);
                    if (glm::dot(n,direction)>-.42f) { continue; }
                    const V w=ClosestTriangleWeights(p,a,b,c);
                    const V d=p-(a*w.x+b*w.y+c*w.z);
                    const float depth=glm::dot(d,n);
                    if (Sqr(d)>=best || depth>-.00015f || depth*depth<.52f*Sqr(d)) { continue; }
                    best=Sqr(d);
                    link={i,t,w,(std::min)(-depth,panel.samples[i].thickness)};
                }
                if (link.gap>0.f) { panel.lining.push_back(link); }
            }
            for (auto face : waist)
            {
                Tri t;
                for (Index j=0;j<3;++j)
                {
                    const Index k=face+j;
                    const auto [it,added]=samples.emplace(Position(v[k]),static_cast<Index>(panel.samples.size()));
                    if (added)
                    {
                        const float radius=(std::min)(material.limit,profile.fade)*tuning.mobility;
                        panel.samples.push_back({k,Missing,radius,material.thickness});
                    }
                    t[j]=it->second;
                    panel.samples[t[j]].waist=true;
                }
                for (Index j=0;j<3;++j) { panel.waistEdges.emplace_back(t[j],t[(j+1)%3]); }
            }
            // The external-contact pass can move pieces outside the lattice.
            // Retain a single length constraint per welded edge for that pass.
            for (const auto e : panel.waistEdges)
            {
                if (e.x!=e.y) { uniqueEdges.emplace((std::min)(e.x,e.y),(std::max)(e.x,e.y)); }
            }
            panel.strainEdges.reserve(uniqueEdges.size());
            for (const auto& [a,b] : uniqueEdges)
            {
                const V span=v[panel.samples[b].vertex].position-v[panel.samples[a].vertex].position;
                panel.strainEdges.push_back({a,b,1.075f*glm::length(span)});
            }
            std::vector<bool> outlined(bindings.size()-bindingBase);
            std::set<Key> excluded;
            for (const MeshSection* part : {&s,line})
            {
                if (!part) { continue; }
                for (Index i = part->firstVertex; i < part->firstVertex+part->vertexCount; ++i)
                {
                    const auto contact = samples.find(Position(v[i]));
                    if (contact!=samples.end()) { panel.copies.push_back({i,contact->second}); }
                    else if (part==&s && excluded.insert(Position(v[i])).second) { panel.excluded.push_back(i); }
                    const auto it = bound.find(Position(v[i]));
                    if (it == bound.end()) { continue; }
                    if (part == line) { outlined[it->second-bindingBase] = true; }
                    corners.push_back({i,it->second});
                    blocks.push_back(i / MeshSkinning::VerticesPerBlock);
                }
            }
            Require(!line || std::find(outlined.begin(),outlined.end(),false) == outlined.end(),
                    "Garment outline does not match the surface");
            panels.push_back(std::move(panel));
        }

        // Each rigid island follows adjacent panels with shared skin weights.
        // Some ornaments, e.g. waist chains, span two independent groups.
        void Ornaments(const MeshAsset& source, const ClothProfile& profile,
                       const ClothProfile::OrnamentRule& rule, bool onSkirt,
                       const GarmentMaterial& material, float contactRadius)
        {
            const auto& s = Section(source, rule.pair.surface);
            const auto* line = rule.pair.outline == Missing ? nullptr : &Section(source, rule.pair.outline);
            const auto end = onSkirt && !rule.bridge ? skirtEnd : bindings.size();
            const auto& skin = *source.skin;
            const auto& v = skin.bindVertices;
            Faces faces;
            for (Index i = 0; i < s.vertexCount; i+=3) { faces.push_back(s.firstVertex+i); }
            std::map<Key,Index> owners;
            std::map<Key,Index> contacts;
            Panel trim{rule.pair};
            trim.part.role=onSkirt ? ClothRole::Skirt : ClothRole::Train;
            for (const auto& island : Islands(skin,s,false,faces))
            {
                std::map<Key,Index> unique;
                V lo(FLT_MAX), hi(-FLT_MAX);
                for (Index i : island)
                for (Index k = i; k < i+3; ++k)
                {
                    unique.emplace(Position(v[k]),k);
                    lo = glm::min(lo,v[k].position);
                    hi = glm::max(hi,v[k].position);
                }
                const auto center = .5f*(lo+hi);
                // Separate ornament draws have no cloth lattice of their own.
                // Also include the first row just above the waist and nearby
                // pendants on independent joints. Keep every island rigid.
                if (rule.pair.role==ClothRole::Ornament && contactRadius>0.f &&
                    std::abs(center.x)<=profile.bodyHalfWidth &&
                    center.y<=profile.pinHeight+profile.bodyMargin &&
                    center.y>=profile.pinHeight-rule.diameter-rule.radius &&
                    Sqr(hi-lo)<=Sqr(rule.diameter+rule.radius))
                { trim.AddTrim(unique,contacts,contactRadius,material.thickness,true); }
                if (center.y >= profile.pinHeight || Sqr(hi-lo) > rule.diameter * rule.diameter) { continue; }
                std::map<Index,float> weights;
                for (const auto& item : unique)
                {
                    const auto& w = skin.influences[item.second];
                    for (Index j = 0; j < 4; ++j)
                    {
                        if (w.weights[j] > 0.f && skin.skeleton.bones.at(w.joints[j]).name.rfind(profile.prefix,0) == 0)
                        { weights[w.joints[j]] += w.weights[j]; }
                    }
                }
                float total = 0.f;
                for (const auto& w : weights) { total += w.second; }
                if (total < rule.minWeight * unique.size()) { continue; }

                Ornament part{onSkirt,{},{}};
                float sum = 0.f;
                for (Index i = onSkirt || rule.bridge ? 0 : skirtEnd; i < end; ++i)
                {
                    const auto& b = bindings[i];
                    const auto r = Sqr(v[b.source].position-center);
                    const float radius = rule.radius;
                    if (r >= radius*radius) { continue; }
                    const auto& w = skin.influences[b.source];
                    float overlap = 0.f;
                    for (Index j = 0; j < 4; ++j)
                    {
                        const auto it = weights.find(w.joints[j]);
                        if (it != weights.end()) { overlap += w.weights[j] * it->second; }
                    }
                    if (overlap < rule.minOverlap * total) { continue; }
                    const float q = 1.f-r/(radius*radius);
                    const float strength = overlap*q*q;
                    part.anchors.emplace_back(i,strength);
                    sum += strength;
                }
                if (part.anchors.empty()) { continue; }
                for (auto& a : part.anchors) { a.second /= sum; }
                for (const auto& item : unique) { owners.emplace(item.first,static_cast<Index>(ornaments.size())); }
                ornaments.push_back(std::move(part));
            }
            for (const auto* section : {&s,line})
            {
                if (!section) { continue; }
                for (Index i = section->firstVertex; i < section->firstVertex+section->vertexCount; ++i)
                {
                    const auto key=Position(v[i]);
                    const auto contact=contacts.find(key);
                    if (contact!=contacts.end()) { trim.copies.push_back({i,contact->second}); }
                    const auto found = owners.find(key);
                    if (found == owners.end()) { continue; }
                    ornaments[found->second].vertices.push_back(i);
                    blocks.push_back(i / MeshSkinning::VerticesPerBlock);
                }
            }
            if (!trim.samples.empty()) { panels.push_back(std::move(trim)); }
        }

        // Vary the attachment along each hanging piece independently. The
        // reference length is in metres so shorter trims stay closer to the
        // body than a floor-length train made from the same fabric.
        void ConfigureFollow(const nlohmann::json& profile, size_t skirtNodes)
        {
            Require(profile.is_object(), "Expected garment follow settings");
            mesh.follow.assign(mesh.rest.size(), 1.f);
            const auto apply = [&](const char* name, size_t begin, size_t end)
            {
                if (!profile.contains(name)) { return; }
                const auto& section = profile.at(name);
                const float length = section.at("falloffMeters").get<float>();
                const float scale = section.at("hemFollow").get<float>();
                const float minLength = section.value("minPanelMeters", 0.f);
                Require(length > 0.f && std::isfinite(length) && scale > 0.f && scale <= 1.f,
                        "Invalid falloff distance or hem attachment");
                Require(minLength >= 0.f && std::isfinite(minLength), "Invalid garment panel length");
                while (begin < end)
                {
                    size_t next = begin;
                    float highest = -FLT_MAX, lowest = FLT_MAX;
                    while (next < end && mesh.panel[next] == mesh.panel[begin])
                    {
                        highest = (std::max)(highest, mesh.rest[next].y);
                        lowest = (std::min)(lowest, mesh.rest[next].y);
                        ++next;
                    }
                    // Short flaps next to the knee need their original support
                    // to slide off the leg when it straightens.
                    if (highest - lowest < minLength) { begin = next; continue; }
                    for (; begin < next; ++begin)
                    {
                        const float depth = highest - mesh.rest[begin].y;
                        const float t = mesh.mobility[begin] * glm::smoothstep(0.f, length, depth);
                        mesh.follow[begin] = glm::mix(1.f, scale, t);
                    }
                }
            };
            apply("skirt", 0, skirtNodes);
            apply("train", skirtNodes, mesh.rest.size());
        }

        void ConfigureReplace(const MeshAsset& source, const nlohmann::json& config, const ClothProfile& profile)
        {
            const auto& skin = *source.skin;
            const auto& skeleton = skin.skeleton.bones;
            const auto joint = [&](const nlohmann::json& field) {
                const auto name = field.get<std::string>();
                const auto it = std::find_if(skeleton.begin(), skeleton.end(), [&](const MeshBone& b) { return b.name == name; });
                if (it == skeleton.end()) { throw std::runtime_error("Unknown clothReplace joint " + name); }
                return static_cast<Index>(it - skeleton.begin());
            };
            const auto anchor = joint(config.at("anchor"));
            const auto& roots = config.at("roots");
            Require(roots.is_array() && !roots.empty(), "Expected clothReplace roots");
            std::vector<bool> selected(skeleton.size());
            for (const auto& entry : roots)
            {
                const auto root = joint(entry);
                Require(skeleton[root].parent == static_cast<int>(anchor) && !selected[root],
                        "clothReplace roots must be distinct children of the waist anchor");
                selected[root] = true;
            }
            // Include the complete garment-only subtrees, without masking the
            // common waist parent. Propagate in FK order, then store a stable mask.
            for (const auto i : skin.evaluationOrder)
            {
                const int parent = skeleton[i].parent;
                if (parent >= 0 && selected[parent]) { selected[i] = true; }
            }
            for (Index i = 0; i < skeleton.size(); ++i)
            { if (selected[i]) { replacementJoints.push_back(i); } }

            bool front = false, train = false;
            for (size_t s = 0; s < source.sections.size(); ++s)
            {
                const auto& section = source.sections[s];
                const auto pair = std::find_if(profile.sections.begin(), profile.sections.end(),
                    [s](const ClothSectionInfo& item) { return item.surface == s || item.outline == s; });
                const bool garment = pair != profile.sections.end() && pair->role != ClothRole::Collider;
                for (Index i = section.firstVertex; i < section.firstVertex + section.vertexCount; ++i)
                {
                    const auto& w = skin.influences.at(i);
                    for (Index k = 0; k < 4; ++k)
                    {
                        if (!(w.weights[k] > 0.f)) { continue; }
                        const auto j = w.joints[k];
                        if (selected.at(j))
                        {
                            Require(garment, "clothReplace joint also drives a non-garment section");
                            front |= pair->role == ClothRole::Skirt;
                            train |= pair->role == ClothRole::Train;
                        }
                        // The waist also has independently animated ties and
                        // feathers. They aren't part of the skirt mask.
                        else if (garment && skeleton[j].name.rfind(profile.prefix, 0) == 0)
                        { throw std::runtime_error("Missing clothReplace coverage for " + skeleton[j].name); }
                    }
                }
            }
            Require(front && train, "clothReplace must cover both the skirt and the train");

            // Only the attachment band gets support from the body-driven
            // reference shape. The fully mobile cloth has no tracking spring.
            mesh.follow.resize(mesh.rest.size());
            for (size_t i = 0; i < mesh.follow.size(); ++i)
            { mesh.follow[i] = 1.f - glm::smoothstep(0.f, 1.f, mesh.mobility[i]); }
        }

        // Both profiles use the unscaled pin band. Reducing travel must not
        // add a tracking spring back to fully released Replace points.
        void ScaleSection(size_t begin, size_t end, const ClothSectionTuning& tuning)
        {
            if (begin == end || (tuning.follow == 1.f && tuning.mobility == 1.f)) { return; }
            if (tuning.follow != 1.f && mesh.follow.empty()) { mesh.follow.assign(mesh.rest.size(), 1.f); }
            for (size_t i = begin; i < end; ++i)
            {
                if (!mesh.follow.empty()) { mesh.follow[i] *= tuning.follow; }
                mesh.mobility[i] *= tuning.mobility;
            }
        }

        template<typename T> void Hash(const std::vector<T>& values)
        {
            const auto* bytes = reinterpret_cast<const unsigned char*>(values.data());
            for (size_t i = 0; i < values.size()*sizeof(T); ++i)
            { signature = (signature ^ bytes[i]) * 1099511628211ull; }
        }
    };

    std::uint64_t PhysicsTopology(const MeshAsset& mesh, std::uint32_t surface)
    {
        if (!mesh.skin || surface >= mesh.sections.size()) { return 0; }
        const auto& s = mesh.sections[surface];
        if (!s.vertexCount || s.vertexCount % 3 || s.vertexCount > MaxClothPaintVertices ||
            std::size_t(s.firstVertex) + s.vertexCount > mesh.skin->bindVertices.size()) { return 0; }
        return PaintTopology(*mesh.skin, s);
    }

    bool BuildPhysicsPaintLayout(const MeshAsset& mesh, std::uint32_t surface, ClothPaintLayout& layout, std::string& error)
    {
        layout = {};
        layout.topology = PhysicsTopology(mesh, surface);
        if (!layout.topology) { error = "Choose a valid skinned triangle section."; return false; }
        const auto& s = mesh.sections[surface];
        layout.positions.reserve(s.vertexCount);
        for (Index i = 0; i < s.vertexCount; ++i)
        { layout.positions.push_back(mesh.skin->bindVertices[s.firstVertex+i].position); }
        layout.pin.assign(s.vertexCount, 0.f);
        layout.mobility = 1.f;
        layout.maxDistance = .035f;
        layout.thickness = .004f;
        error.clear();
        return true;
    }

    bool GarmentBinding::BuildPaintLayout(const MeshAsset& mesh, const SecondaryMotionSettings& settings,
                                          Index surface, ClothPaintLayout& layout, std::string& error)
    {
        layout = {};
        try
        {
            Require(mesh.skin && IsValidAssetKey(settings.asset), "Choose a matching cloth preset first.");
            std::ifstream file(ResolveAssetFile(mesh.contentRoot, std::filesystem::u8path(settings.asset)), std::ios::binary);
            Require(bool(file), "Cannot open the cloth preset.");
            const auto preset = nlohmann::json::parse(file);
            Require(preset.at("version") == 1 && preset.at("skeleton") == mesh.info.skeletonAsset,
                    "Choose a preset for this skeleton.");
            const ClothProfile profile(mesh.info, preset);
            const auto& part = surface == profile.skirt.pair.surface ? profile.skirt.pair : profile.train.pair;
            Require(surface != Missing && surface == part.surface, "Choose a skirt or train surface to paint.");
            const auto& s = Section(mesh, surface);
            Require(s.vertexCount <= MaxClothPaintVertices, "Too many corners to paint this section.");
            SectionPhysicsProfile properties;
            properties.Load(mesh.info, preset, settings);
            if (!properties.error.empty()) { throw std::runtime_error(properties.error); }
            const auto it = settings.clothSections.find(surface);
            const auto tuning = it == settings.clothSections.end() ? part.defaults : it->second;
            Require(ValidClothSectionTuning(tuning), "Invalid section pin band.");
            // Reuse the runtime's eligibility, chart selection, UV remesh and
            // correspondence. This also works while paused, disabled or unbaked.
            Data generated;
            generated.Panels(mesh, profile, part, tuning);
            layout.topology = PaintTopology(*mesh.skin, s);
            layout.maxDistance = settings.garment == GarmentMode::Baked ?
                                 properties.material.bakedLimit : properties.material.limit;
            layout.thickness = properties.material.thickness;
            layout.mobility = tuning.mobility;
            layout.positions.reserve(s.vertexCount);
            for (Index i = 0; i < s.vertexCount; ++i)
            { layout.positions.push_back(mesh.skin->bindVertices[s.firstVertex+i].position); }
            layout.pin.assign(s.vertexCount, ClothPaint::Unpainted);
            for (const auto& c : generated.corners)
            {
                if (c.vertex < s.firstVertex || c.vertex >= s.firstVertex + s.vertexCount) { continue; }
                const auto& b = generated.bindings[c.binding];
                const auto& triangle = generated.mesh.triangles[b.face];
                const float mobility = Blend(generated.mesh.mobility, triangle, b.weights);
                layout.pin[c.vertex - s.firstVertex] = glm::clamp(1.f - mobility, 0.f, 1.f);
            }
            error.clear();
            return true;
        }
        catch (const std::exception& e) { error = e.what(); layout = {}; return false; }
    }

    bool GarmentBinding::Bind(const MeshAsset& mesh, const nlohmann::json& preset, bool skirt, bool train,
                              std::string& error, bool replaceAll, const SecondaryMotionSettings* settings)
    {
        data.reset();
        try
        {
            Require(mesh.skin && (skirt || train), "Garment needs a skinned mesh and a selected garment group");
            Require(!replaceAll || (skirt && train && preset.contains("clothReplace")),
                    "Full garment Replace requires a preset with clothReplace data for both groups");
            const auto& skin = *mesh.skin;
            Require(!skin.bindVertices.empty() && skin.bindVertices.size() == skin.influences.size() &&
                    skin.referenceGlobals.size() == skin.skeleton.bones.size() &&
                    skin.blocks.size() == (skin.bindVertices.size()+MeshSkinning::VerticesPerBlock-1) /
                                          MeshSkinning::VerticesPerBlock, "Invalid garment skeleton");
            Require(mesh.sections.size() == mesh.info.sectionSlots.size(), "Invalid cloth section table");
            const ClothProfile profile(mesh.info, preset);
            const auto& front = profile.skirt.pair;
            const auto& rear = profile.train.pair;
            Require(!skirt || front.surface != Missing, "No skirt in clothMesh");
            Require(!train || rear.surface != Missing, "No train in clothMesh");
            auto skirtTuning = front.defaults, trainTuning = rear.defaults;
            if (settings)
            {
                Require(settings->collision.Valid(), "Invalid garment collision settings");
                for (const auto& [section, tuning] : settings->clothSections)
                {
                    Require(ValidClothSectionTuning(tuning), "Invalid cloth section override");
                    Require(section != Missing && (section == front.surface || section == rear.surface),
                            "Cloth section override must target a bound skirt or train surface");
                    (section == front.surface ? skirtTuning : trainTuning) = tuning;
                }
            }
            auto result = std::make_shared<Data>();
            result->bones = static_cast<Index>(skin.skeleton.bones.size());
            result->vertices = static_cast<Index>(skin.bindVertices.size());
            GarmentMaterial material;
            if (settings)
            {
                SectionPhysicsProfile properties;
                properties.Load(mesh.info, preset, *settings);
                if (!properties.error.empty()) { throw std::runtime_error(properties.error); }
                material = properties.material;
                if (settings->garment == GarmentMode::Baked) { material.limit = properties.material.bakedLimit; }
                for (const auto& [index, paint] : settings->clothPaint)
                {
                    Require(index != Missing && (index == front.surface || index == rear.surface),
                            "Paint must target a bound garment surface.");
                }
            }
            const auto panels = [&](const ClothSectionInfo& part, const ClothSectionTuning& tuning) {
                const ClothPaint* paint = nullptr;
                if (settings)
                {
                    const auto it = settings->clothPaint.find(part.surface);
                    if (it != settings->clothPaint.end()) { paint = &it->second; }
                }
                result->Panels(mesh, profile, part, tuning, paint, material, settings && !settings->clothSections.count(part.surface));
                if (paint)
                {
                    // Include even sub-lattice edits in the bake identity. Channel
                    // lengths distinguish an absent channel from a painted zero.
                    result->Hash(std::vector<std::uint64_t>{part.surface, paint->topology, paint->mask.size(),
                        paint->maxDistance.size(), paint->pin.size(), paint->thickness.size()});
                    for (const auto& channel : ClothPaintChannels) { result->Hash(paint->*channel.values); }
                }
            };
            if (skirt) { panels(front, skirtTuning); }
            result->skirtEnd = static_cast<Index>(result->bindings.size());
            const size_t skirtNodes = result->mesh.rest.size();
            if (train) { panels(rear, trainTuning); }
            const auto ornaments = [&](const ClothProfile::Group& group, const ClothSectionTuning& tune, bool onSkirt) {
                const bool automatic=settings && !settings->clothPaint.count(group.pair.surface) &&
                                     !settings->clothSections.count(group.pair.surface);
                const float radius=automatic ? (std::min)(material.limit,profile.bodyMargin)*tune.mobility : 0.f;
                for (const auto& rule : group.ornaments)
                { result->Ornaments(mesh,profile,rule,onSkirt,material,radius); }
            };
            if (skirt) { ornaments(profile.skirt,skirtTuning,true); }
            if (train) { ornaments(profile.train,trainTuning,false); }
            result->Body(mesh, profile,static_cast<Index>(skirtNodes),skirtTuning.free,trainTuning.free,
                         settings ? settings->collision.target : Missing);
            const ContactTree::Pose bind(result->contactTree,skin.bindVertices);
            const ContactTree::Pose waist(result->waistTree,skin.bindVertices);
            for (auto& panel : result->panels)
            {
                const auto& tune = panel.part.role==ClothRole::Skirt ? skirtTuning : trainTuning;
                const float range = (std::max)(tune.free,profile.fade);
                for (auto& sample : panel.samples)
                {
                    if (sample.waist)
                    {
                        // Preserve stitched roots. Only the portion lifting
                        // away from the skin should yield under a fingertip.
                        ContactTree::Pose::Hit support{range*range};
                        (waist.boxes.empty() ? bind : waist).Query(0,skin.bindVertices[sample.vertex].position,support);
                        const float gap=glm::dot(support.offset,support.normal);
                        sample.freedom=support.face==Missing ? 1.f :
                            glm::smoothstep(sample.thickness,sample.thickness+2.f*Pitch,gap);
                    }
                    ContactTree::Pose::Hit hit{range*range};
                    bind.Query(0,skin.bindVertices[sample.vertex].position,hit);
                    if (hit.face==Missing || glm::dot(hit.normal,hit.offset)<-sample.thickness) { continue; }
                    sample.face = hit.face;
                    sample.bary = hit.bary;
                    sample.extent = range*(2.f-std::sqrt(hit.d2)/range);
                }
            }
            result->body.Evaluate(skin.referenceGlobals,result->mesh.bodyRest);
            result->cloth.Evaluate(skin.referenceGlobals,result->mesh.rest);
            if (replaceAll) { result->ConfigureReplace(mesh, preset.at("clothReplace"), profile); }
            else if (preset.contains("clothFollow")) { result->ConfigureFollow(preset.at("clothFollow"), skirtNodes); }
            result->ScaleSection(0, skirtNodes, skirtTuning);
            result->ScaleSection(skirtNodes, result->mesh.rest.size(), trainTuning);
            auto& blocks = result->blocks;
            std::sort(blocks.begin(),blocks.end());
            blocks.erase(std::unique(blocks.begin(),blocks.end()),blocks.end());
            result->Hash(result->mesh.rest);
            result->Hash(result->mesh.uv);
            result->Hash(result->mesh.triangles);
            result->Hash(result->mesh.mobility);
            result->Hash(result->mesh.follow);
            result->Hash(result->mesh.panel);
            result->Hash(result->mesh.bodyRest);
            result->Hash(result->mesh.bodyTriangles);
            result->Hash(result->mesh.backstops);
            result->Hash(result->cloth.starts);
            result->Hash(result->cloth.influences);
            result->Hash(result->body.starts);
            result->Hash(result->body.influences);
            data = std::move(result);
            error.clear();
            return true;
        }
        catch (const std::exception& e) { error = e.what(); return false; }
    }

    const GarmentMesh& GarmentBinding::Mesh() const
    {
        static const GarmentMesh empty;
        return data ? data->mesh : empty;
    }

    const std::vector<std::uint32_t>& GarmentBinding::ReplacementJoints() const
    {
        static const std::vector<Index> empty;
        return data ? data->replacementJoints : empty;
    }

    std::uint64_t GarmentBinding::Signature() const { return data ? data->signature : 0; }

    void GarmentBinding::Sample(const std::vector<glm::mat4>& globals, GarmentFrame& frame) const
    {
        if (!data || globals.size() != data->bones) { frame.targets.clear(); frame.body.clear(); return; }
        data->cloth.Evaluate(globals, frame.targets);
        data->body.Evaluate(globals, frame.body);
    }

    namespace
    {
        V SkinPosition(const MeshSkinning& skin, const std::vector<glm::mat4>& globals, Index vertex)
        {
            const auto& w=skin.influences[vertex];
            const auto p=glm::vec4(skin.bindVertices[vertex].position,1.f);
            V position(0.f);
            for (Index j=0; j<4; ++j)
            {
                if (w.weights[j]<=0.f) { continue; }
                const auto bone=w.joints[j];
                position+=w.weights[j]*V(globals[bone]*(skin.skeleton.bones[bone].inverseBind*p));
            }
            return position;
        }
    }

    // Read-only diagnosis of the final displayed geometry, including disabled
    // regions and faces spanning a collider with all three vertices outside.
    void GarmentBinding::InspectContacts(SkeletalMeshPose& pose, const SkeletalMeshComponent& component, Index owner) const
    {
        if (!data || !pose.asset || !pose.asset->skin || data->vertices != pose.vertices.size()) { return; }
        const auto& skin=*pose.asset->skin;
        const ContactTree::Pose collider(data->contactTree,pose.vertices);
        for (const auto& panel : data->panels)
        {
            const auto surface=panel.part.surface;
            if ((component.sectionPhysics.count(surface) ? surface : MeshComponent::AllSections)!=owner) { continue; }
            const auto& part=pose.asset->sections[surface];
            const auto it=pose.sectionTransforms.find(surface);
            const auto& globals=it==pose.sectionTransforms.end() ? pose.modelTransforms : it->second;
            const auto inspect=[&](V point, float gap, bool limited) {
                ContactTree::Pose::Hit hit{FLT_MAX};
                collider.Query(0,point,hit);
                if (hit.face==Missing || Sqr(hit.normal)<1.e-12f) { return; }
                const float depth=-glm::dot(hit.offset,glm::normalize(hit.normal));
                if (depth < -gap || std::abs(depth)<.5f*std::sqrt(hit.d2)) { return; }
                pose.clothContacts.push_back({point,depth,limited,surface});
            };
            for (const auto& s : panel.samples)
            {
                const auto p=pose.vertices[s.vertex].position;
                const auto d=p-SkinPosition(skin,globals,s.vertex);
                inspect(p,s.thickness,Sqr(d)>=Sqr(s.radius*.999f));
            }
            for (const auto i : panel.excluded) { inspect(pose.vertices[i].position,0.f,true); }
            for (Index i=part.firstVertex; i<part.firstVertex+part.vertexCount; i+=3)
            {
                const auto& v=pose.vertices;
                inspect((v[i].position+v[i+1].position+v[i+2].position)/3.f,0.f,false);
            }
        }
    }

    void GarmentBinding::ResolveContacts(SkeletalMeshPose& pose, const SkeletalMeshComponent& component,
                                         Index owner, float fade, std::vector<Index>& dirty,
                                         const std::vector<MotionTouch>& touches) const
    {
        if (!data || !(fade>0.f) || !pose.asset || !pose.asset->skin || data->vertices != pose.vertices.size()) { return; }
        const auto& settings = component.PhysicsSettings(owner);
        const auto& collision = settings.collision;
        if (!(collision.recovery>0.f)) { return; }
        const auto& skin = *pose.asset->skin;
        const ContactTree::Pose collider(data->contactTree,pose.vertices);
        std::optional<ContactTree::Pose> waist;
        for (const auto& panel : data->panels)
        {
            const Index surface = panel.part.surface;
            const Index key = component.sectionPhysics.count(surface) ? surface : MeshComponent::AllSections;
            if (key!=owner || panel.samples.empty()) { continue; }
            const bool skirt = panel.part.role == ClothRole::Skirt;
            const float scale = fade * collision.recovery * (settings.garmentDrive == GarmentDrive::Replace ? 1.f :
                                         (skirt ? settings.skirt.weight : settings.train.weight));
            if (!(scale>0.f)) { continue; }
            const auto transform = pose.sectionTransforms.find(surface);
            const auto& globals = transform==pose.sectionTransforms.end() ? pose.modelTransforms : transform->second;
            const auto count = (std::min)(size_t(panel.bodyCount),panel.samples.size());
            std::vector<ContactTree::Pose::Probe> probes(count), centers(panel.faces.size());
            std::vector<ContactTree::Pose::Probe> midpoints(panel.contactEdges.size());
            std::vector<V> push(count), delta(count), sum(count);
            std::vector<float> degree(count);
            // BVH queries are independent for each welded vertex. Keep the
            // edge and face projections ordered to preserve determinism.
            std::vector<Index> batches((count+63)/64);
            std::iota(batches.begin(),batches.end(),0u);
            const auto eachPoint=[&](const auto& fn) {
                std::for_each(std::execution::par,batches.begin(),batches.end(),[&](Index batch) {
                    const Index end=(std::min)(Index(count),64*(batch+1));
                    for (Index i=64*batch;i<end;++i) { fn(i); }
                });
            };
            eachPoint([&](Index i) {
                const auto& s = panel.samples[i];
                const auto p = pose.vertices[s.vertex].position;
                const V guide = collider.Backstop(p,s.face,s.bary,s.thickness,s.extent);
                push[i] = delta[i] = guide + collider.Push(p+guide,s.thickness,s.radius+s.thickness,probes[i]);
            });
            // Retain the incoming side during stretch relaxation. A point
            // sliding around a curved limb must also be able to leave the
            // original contact patch, even in a single solve.
            const auto support=probes;
            // Smooth the corrective displacement, not the cloth position.
            // Retain the normal component required by each contacting sample.
            for (int pass=0; pass<3 && !panel.edges.empty(); ++pass)
            {
                std::fill(sum.begin(),sum.end(),V(0));
                std::fill(degree.begin(),degree.end(),0.f);
                for (auto edge : panel.edges)
                {
                    sum[edge.x] += delta[edge.y]; sum[edge.y] += delta[edge.x];
                    ++degree[edge.x]; ++degree[edge.y];
                }
                for (size_t i=0; i<count; ++i)
                {
                    if (degree[i]==0.f) { continue; }
                    V d = glm::mix(delta[i],sum[i]/degree[i],.65f);
                    const float d2 = Sqr(push[i]);
                    if (d2>1.e-14f) { d += push[i] * (std::max)(0.f,1.f-glm::dot(d,push[i])/d2); }
                    delta[i] = d;
                }
            }
            // Retain each point's original travel ball, including any tighter
            // limit painted at render resolution.
            std::vector<V> prior(count,V(0.f));
            for (size_t i=0; i<count; ++i)
            {
                const auto& s=panel.samples[i];
                if (s.binding==Missing) { continue; }
                prior[i]=pose.vertices[s.vertex].position-SkinPosition(skin,globals,s.vertex);
            }
            // The material travel radius controls the simulation. When a
            // moving collider fills that ball, leave room for depenetration
            // on the rendered surface only. Painted bounds remain absolute.
            const bool defaultTravel=!settings.clothOverrides.count(
                settings.garment==GarmentMode::Baked ? "bakedLimit" : "limit");
            const auto project=[&](Index i,V correction) {
                const auto& s=panel.samples[i];
                const bool automatic=defaultTravel && s.binding!=Missing && data->bindings[s.binding].travel<0.f;
                const float margin=automatic ? (collision.distance<0.f ? (std::min)(s.extent,s.radius) :
                                                 collision.distance) : 0.f;
                const float radius=(std::max)(glm::length(prior[i]),s.radius+margin);
                V total=prior[i]+delta[i]+correction;
                if (Sqr(total)>radius*radius)
                { total*=radius/glm::length(total); }
                delta[i]=total-prior[i];
            };
            const auto current=[&](Index i) { return pose.vertices[panel.samples[i].vertex].position+delta[i]; };
            const auto rest=[&](Index i) { return skin.bindVertices[panel.samples[i].vertex].position; };
            // A nearest-surface query gives an empty ball about its sample.
            // Reuse that bound for nearby edge and face samples. The smaller
            // local tangent-plane cache is not a distance bound.
            const auto clear=[&](Index i,V point,float gap) {
                const auto& p=probes[i];
                return p.radius2>Sqr(Pitch*.35f) && gap<=panel.samples[i].thickness &&
                       Sqr(point-p.at)<p.radius2;
            };
            // Pair each projection with a stretch sweep. Probe coarse faces
            // whose interior can cross the surface even with all corners clear.
            const bool rigidOnly=panel.edges.empty() && std::accumulate(panel.trim.begin(),panel.trim.end(),size_t(0),
                [](size_t n, const auto& range) { return n+(range.second-range.first); })==count;
            for (Index pass=0; pass<collision.iterations && !rigidOnly; ++pass)
            {
                bool changed=false;
                for (auto e : panel.edges)
                {
                    // Interpolating from a coarser sheet can stretch an edge
                    // even when neither end needed a contact correction.
                    const V span=current(e.y)-current(e.x);
                    const float maximum=1.075f*glm::distance(rest(e.y),rest(e.x));
                    if (Sqr(span)<=maximum*maximum || Sqr(span)<1.e-12f) { continue; }
                    const V relax=.5f*(1.f-maximum/glm::length(span))*span;
                    delta[e.x]+=relax; delta[e.y]-=relax;
                    changed=true;
                }
                // The render mesh can span several lattice cells. Both ends
                // may clear a curved limb while the chord cuts through it.
                // A midpoint correction has equal barycentric weights, so a
                // full correction on both ends gives exactly one at the probe.
                for (size_t j=0; j<panel.contactEdges.size(); ++j)
                {
                    const auto e=panel.contactEdges[j];
                    const V a=current(e.x), b=current(e.y);
                    const float length2=Sqr(b-a);
                    if (length2<4.f*Pitch*Pitch) { continue; }
                    const V middle=(a+b)*.5f;
                    const float gap=.5f*(panel.samples[e.x].thickness+panel.samples[e.y].thickness);
                    if (clear(e.x,middle,gap) || clear(e.y,middle,gap)) { continue; }
                    V step=collider.Push(middle,gap,std::sqrt(length2)*.5f+gap,midpoints[j]);
                    if (Sqr(step)<1.e-12f) { continue; }
                    if (Sqr(step)>Pitch*Pitch) { step*=Pitch/glm::length(step); }
                    project(e.x,step);
                    project(e.y,step);
                    changed=true;
                }
                for (size_t f=0; f<panel.faces.size(); ++f)
                {
                    const auto t=panel.faces[f];
                    const V a=current(t.x), b=current(t.y), c=current(t.z);
                    const float edge2=(std::max)({Sqr(a-b),Sqr(b-c),Sqr(c-a)});
                    if (edge2<4.f*Pitch*Pitch) { continue; }
                    const float gap=(panel.samples[t.x].thickness+panel.samples[t.y].thickness+panel.samples[t.z].thickness)/3.f;
                    const V center=(a+b+c)/3.f;
                    if (clear(t.x,center,gap) || clear(t.y,center,gap) || clear(t.z,center,gap)) { continue; }
                    V correction=collider.Push(center,gap,std::sqrt(edge2),centers[f]);
                    if (Sqr(correction)<1.e-12f) { continue; }
                    if (Sqr(correction)>Pitch*Pitch) { correction*=Pitch/glm::length(correction); }
                    for (Index j=0; j<3; ++j) { project(t[j],correction); }
                    changed=true;
                }
                std::atomic<bool> projected{false};
                eachPoint([&](Index i) {
                    if (Sqr(delta[i])<1.e-14f) { return; }
                    const auto& s=panel.samples[i];
                    project(i,V(0));
                    const auto& wall=support[i];
                    if (wall.depth>=-2.f*Pitch && Sqr(wall.n)>.5f)
                    {
                        const V offset=current(i)-wall.at;
                        const float normal=glm::dot(offset,wall.n);
                        const float depth=wall.depth-normal;
                        if (depth>0.f)
                        {
                            // As in Backstop, taper only tangentially. A fast
                            // normal crossing still needs the entire support.
                            const float slide=glm::length(offset-normal*wall.n);
                            const float weight=1.f-glm::smoothstep(2.f*Pitch,4.f*Pitch,slide);
                            if (weight>0.f)
                            {
                                project(i,wall.n*(weight*depth));
                                projected.store(true,std::memory_order_relaxed);
                            }
                        }
                    }
                    const V step=collider.Push(current(i),s.thickness,s.radius+s.thickness,probes[i]);
                    if (Sqr(step)<1.e-12f) { return; }
                    project(i,step);
                    projected.store(true,std::memory_order_relaxed);
                });
                if (!changed && !projected.load(std::memory_order_relaxed)) { break; }
            }
            if (collision.selfCollision && !panel.lining.empty())
            {
                // Restore lining thickness after the detailed skin contacts.
                // Both sides move, with each impulse distributed to the
                // opposing triangle by its material weights.
                for (Index pass=0; pass<(std::min)(collision.iterations,4u); ++pass)
                {
                    for (const auto& link : panel.lining)
                    {
                        const auto t=link.face;
                        const V a=current(t.x),b=current(t.y),c=current(t.z);
                        V n=glm::cross(b-a,c-a);
                        if (Sqr(n)<1.e-18f) { continue; }
                        n=-glm::normalize(n);
                        const V w=link.weights;
                        const V d=current(link.point)-(a*w.x+b*w.y+c*w.z);
                        const float h=glm::dot(d,n);
                        if (h>=link.gap || Sqr(d)>Sqr(2.f*Pitch)) { continue; }
                        const V move=n*((std::min)(.003f,.8f*(link.gap-h))/(1.f+Sqr(w)));
                        project(link.point,move);
                        for (int k=0;k<3;++k) { project(t[k],-w[k]*move); }
                    }
                }
                eachPoint([&](Index i) {
                    if (Sqr(delta[i])<1.e-14f) { return; }
                    const auto& s=panel.samples[i];
                    if (clear(i,current(i),s.thickness)) { return; }
                    project(i,collider.Push(current(i),s.thickness,s.radius+s.thickness,probes[i]));
                });
            }
            // A rigid attachment has only one shared translation. Start with
            // the support planes of its original vertices. A large correction
            // around a bent thigh can bring a previously clear tip into the
            // skin, so refresh only the contacts on displaced pieces.
            for (const auto& [first,end] : panel.trim)
            {
                V move(0.f);
                const float radius=panel.samples[first].radius;
                for (Index i=first; i<end; ++i)
                {
                    const float d2=Sqr(push[i]);
                    if (d2>1.e-14f) { move+=push[i]*(std::max)(0.f,1.f-glm::dot(move,push[i])/d2); }
                }
                if (Sqr(move)>radius*radius) { move*=radius/glm::length(move); }
                if (Sqr(move)>1.e-12f)
                {
                    for (Index pass=1; pass<(std::min)(collision.iterations,3u); ++pass)
                    {
                        const V previous=move;
                        for (Index i=first; i<end; ++i)
                        {
                            const auto& s=panel.samples[i];
                            const V p=pose.vertices[s.vertex].position+move;
                            const V step=collider.Push(p,s.thickness,radius+s.thickness,probes[i]);
                            // A nearest-point switch across a thin limb must
                            // not undo the original, outward-facing support.
                            if (glm::dot(step,previous)>=0.f) { move+=step; }
                        }
                        if (Sqr(move)>radius*radius) { move*=radius/glm::length(move); }
                        if (Sqr(move-previous)<1.e-10f) { break; }
                    }
                }
                std::fill(delta.begin()+first,delta.begin()+end,move);
            }
            delta.resize(panel.samples.size(),V(0.f));
            if (!touches.empty())
            {
                prior.resize(panel.samples.size(),V(0.f));
                if (!waist && !data->waistTree.faces.empty() && !panel.waistEdges.empty())
                { waist.emplace(data->waistTree,pose.vertices); }
                std::vector<ClothTouchCapsule> shapes;
                ResolveGarmentTouches(panel,touches,globals,collider,waist ? *waist : collider,
                                      current,project,delta,shapes);
                const auto animated=[&](Index i) {
                    const auto& s=panel.samples[i];
                    return s.binding==Missing ? SkinPosition(skin,globals,s.vertex)
                                              : pose.vertices[s.vertex].position-prior[i];
                };
                ResolveContactStrain(panel,current,animated,project,shapes,collider,waist ? *waist : collider);
            }
            for (auto& move : delta) { move*=scale; }
            const auto& part = pose.asset->sections[surface];
            for (const auto& copy : panel.copies)
            {
                if (Sqr(delta[copy.binding])<1.e-16f) { continue; }
                const bool line = copy.vertex<part.firstVertex || copy.vertex>=part.firstVertex+part.vertexCount;
                if (line && component.PhysicsSurface(panel.part.outline)!=surface &&
                    (owner!=MeshComponent::AllSections || component.sectionPhysics.count(panel.part.outline))) { continue; }
                pose.vertices[copy.vertex].position += delta[copy.binding];
                const Index block=copy.vertex/MeshSkinning::VerticesPerBlock;
                if (dirty.empty() || dirty.back()!=block) { dirty.push_back(block); }
            }
        }
    }

    void GarmentBinding::Apply(SkeletalMeshPose& pose, const std::vector<glm::vec3>& offsets,
                               std::vector<Index>& changed, float fade, float skirtWeight, float trainWeight) const
    {
        if (!data || !(fade > 0.f) || !pose.asset || !pose.asset->skin || pose.vertices.size() != data->vertices ||
            pose.modelTransforms.size() != data->bones || offsets.size() != data->mesh.rest.size() ||
            pose.blockBounds.size() != pose.asset->skin->blocks.size()) { return; }
        if (std::none_of(offsets.begin(),offsets.end(),[](V v) { return Sqr(v) > 1.e-14f; })) { return; }
        const auto& d = *data;
        std::vector<V> clean, shifts;
        d.cloth.Evaluate(pose.modelTransforms,clean);
        shifts.reserve(d.bindings.size());
        std::vector<glm::mat3> turns;
        turns.reserve(d.bindings.size());
        const auto weight = [&](Index i) {
            return glm::clamp(i < d.skirtEnd ? skirtWeight : trainWeight,0.f,1.f) * (std::min)(fade,1.f);
        };
        for (Index i = 0; i < d.bindings.size(); ++i)
        {
            const auto& b = d.bindings[i];
            const auto amount = weight(i)*b.mask;
            if (!(amount > 0.f))
            {
                shifts.emplace_back(0.f);
                turns.emplace_back(1.f);
                continue;
            }
            const auto t = d.mesh.triangles[b.face];
            const auto u = clean[t.y]-clean[t.x], v = clean[t.z]-clean[t.x];
            const auto rotation = Orientation(u+amount*(offsets[t.y]-offsets[t.x]),v+amount*(offsets[t.z]-offsets[t.x])) *
                                  glm::transpose(Orientation(u,v));
            const auto detail = pose.vertices[b.source].position-Blend(clean,t,b.weights);
            const auto delta = amount*Blend(offsets,t,b.weights);
            auto shift = delta + (rotation*detail-detail);
            if (b.travel >= 0.f && Sqr(shift) > b.travel*b.travel)
            { shift *= b.travel / glm::length(shift); }
            shifts.push_back(shift);
            turns.push_back(rotation);
        }
        // Blend anchor frames once per whole ornament. Re-orthogonalize
        // before transforming the metal so the links cannot shear or stretch.
        for (const auto& part : d.ornaments)
        {
            const float ownerWeight = part.onSkirt ? skirtWeight : trainWeight;
            if (ownerWeight <= 0.f) { continue; }
            V origin(0.f), delta(0.f);
            glm::mat3 axes(0.f);
            for (const auto& [i,w] : part.anchors)
            {
                // A bridge follows the other panel only up to its owner's weight.
                const float sourceWeight = i < d.skirtEnd ? skirtWeight : trainWeight;
                const float blend = sourceWeight > ownerWeight ? ownerWeight / sourceWeight : 1.f;
                origin += w*pose.vertices[d.bindings[i].source].position;
                delta += (w*blend)*shifts[i];
                axes += w*(glm::mat3(1.f)*(1.f-blend) + blend*turns[i]);
            }
            const auto turn = Orientation(axes[0],axes[1]);
            for (const auto i : part.vertices)
            {
                auto& out = pose.vertices[i];
                const auto local = out.position-origin;
                out.position += delta + (turn*local-local);
                out.normal = turn*out.normal;
                out.tangent = glm::vec4(turn*V(out.tangent),out.tangent.w);
            }
        }
        // Every original shading split and reversed outline corner receives
        // exactly the same displacement. Preserve original normal seams.
        for (const auto& c : d.corners)
        {
            auto& out = pose.vertices[c.vertex];
            out.position += shifts[c.binding];
            out.normal = turns[c.binding]*out.normal;
            out.tangent = glm::vec4(turns[c.binding]*V(out.tangent),out.tangent.w);
        }
        auto dirty = d.blocks;
        pose.CommitVertexOverrides(changed,dirty);
    }
}
