#pragma once
#include "Engine/Animation/PhysicsPaint.h"
#include "Engine/Animation/GarmentMesh.h"
#include "Framework/UI/EditorImages.h"
#include "Framework/UI/EditorTheme.h"
#include <imgui.h>
#include <glm/glm.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <limits>
#include <map>
#include <type_traits>
#include <vector>

namespace MIKU
{
    // The rest mesh is immutable during a stroke. Only commit to the caller's
    // channel on mouse-up so scene history and the solver see a single edit.
    class PhysicsPaintCanvas
    {
        using Index = std::uint32_t;
        using Vec = glm::vec2;
        using Pos = glm::vec3;
        using Values = std::vector<float>;
        static constexpr Index Missing = UINT32_MAX;
        enum Tool { Brush, Smooth, Box, Connected, Gradient, Restore };
        enum Action { None, Fill, Clear, Auto };
        struct Vertex
        {
            Pos projected{};
            std::vector<Index> corners, neighbours;
            Index island = Missing;
            bool visible = false;
        };

    public:
        explicit PhysicsPaintCanvas(EditorImages& renderer) : images(renderer) {}
        ~PhysicsPaintCanvas() { Release(); }
        PhysicsPaintCanvas(const PhysicsPaintCanvas&) = delete;
        PhysicsPaintCanvas& operator=(const PhysicsPaintCanvas&) = delete;

        bool Draw(const ClothPaintLayout& layout, ClothPaint& paint)
        {
            return DrawLayer(layout, paint, ClothPaintChannels);
        }

        bool Draw(const ClothPaintLayout& layout, PhysicsPaint& paint)
        {
            return DrawLayer(layout, paint, PhysicsPaintChannels);
        }

    private:
        enum class Unit { Scalar, Millimetres, Degrees, Multiplier };
        struct Label
        {
            const char* name;
            const char* help;
            Unit unit = Unit::Scalar;
        };
        static constexpr Label clothLabels[] = {
            {"Mask", "Zero holds the cloth in place. One allows the full response."},
            {"Max distance", "Travel limit from the skinned position.", Unit::Millimetres},
            {"Pin", "Override automatic anchors. One fixes a vertex and zero frees it."},
            {"Thickness", "Collision thickness.", Unit::Millimetres}
        };
        static constexpr Label physicsLabels[] = {
            {"Mask", "Zero follows the animation. One allows the full simulation."},
            {"Attachment", "Anchor weight. One holds this region against the animated pose."},
            {"Stiffness", "Resistance to deformation. Higher values give a stiffer response."},
            {"Volume preservation", "Resistance to changes in volume."},
            {"Damping", "Higher values make oscillation settle faster."},
            {"Density", "Mass multiplier relative to the reference material.", Unit::Multiplier},
            {"Max distance", "Maximum travel relative to the animated surface.", Unit::Millimetres},
            {"Collision radius", "Contact distance for this region.", Unit::Millimetres},
            {"Inertia", "Response to acceleration of the animated pose.", Unit::Multiplier},
            {"Swing limit", "Maximum angular deflection of each rigid link.", Unit::Degrees},
            {"Motion weight", "Blend the simulation per vertex. Vertices on the same bone can have different weights.\n"
                              "0 uses the pose before simulation. Replace removes hair keys from this pose.\n"
                              "1 uses the full simulation. To keep the original animation, set Mask to 0 or Attachment to 1."}
        };
        static_assert(IM_ARRAYSIZE(physicsLabels) == IM_ARRAYSIZE(PhysicsPaintChannels));
        static_assert(IM_ARRAYSIZE(clothLabels) == IM_ARRAYSIZE(ClothPaintChannels));
        static constexpr int hairWeight = IM_ARRAYSIZE(physicsLabels) - 1;
        static_assert(PhysicsPaintChannels[hairWeight].values == &PhysicsPaint::motionWeight);

        // Both solvers use the same triangle-corner order, unpainted sentinel,
        // brush, depth test and history. Only channel metadata and defaults vary.
        template<class Paint, class Spec, size_t N>
        bool DrawLayer(const ClothPaintLayout& layout, Paint& paint, const Spec (&channels)[N])
        {
            const auto count = layout.positions.size();
            if (!layout.topology || !count || count > MaxClothPaintVertices || count % 3 || layout.pin.size() != count)
            {
                Stop();
                ImGui::TextWrapped("No compatible surface to paint.");
                return false;
            }
            const bool mismatched = std::any_of(std::begin(channels), std::end(channels),
                [&](const auto& spec) {
                    const auto& data = paint.*spec.values;
                    return !data.empty() && data.size() != count;
                });
            if (mismatched || (!paint.Empty() && paint.topology != layout.topology))
            {
                Stop();
                ImGui::TextWrapped("Saved weights belong to a different mesh. Reset them before painting.");
                return false;
            }
            const int frame = ImGui::GetFrameCount();
            if constexpr (std::is_same_v<Paint, PhysicsPaint>)
            {
                if (cloth || kind != paint.kind)
                {
                    Stop();
                    cloth = false;
                    kind = paint.kind;
                    isolate = kind == PhysicsKind::Chain;
                    dirty = true;
                    channel = kind == PhysicsKind::Hair ? hairWeight : 0;
                    for (size_t i = 0; i < N; ++i) { target[i] = channels[i].Default(kind); }
                    target[0] = kind == PhysicsKind::SoftBody ? 1.f : .5f;
                    target[1] = 1.f;
                    // Unpainted hair inherits full motion. Start the brush at
                    // half weight so the first stroke visibly reduces it.
                    if (kind == PhysicsKind::Hair) { target[channel] = .5f; }
                }
            }
            else if (!cloth)
            {
                Stop();
                cloth = dirty = true;
                isolate = false;
                channel = 0;
                target = {.5f, .12f, 1.f, .003f};
            }
            if (frame != lastFrame + 1 || ImGui::GetIO().AppFocusLost || ImGui::IsKeyPressed(ImGuiKey_Escape)) { Stop(); }
            lastFrame = frame;
            if (topology != layout.topology || pins != layout.pin)
            {
                Stop();
                Build(layout);
            }
            if (maxDistance != layout.maxDistance || thickness != layout.thickness)
            {
                Stop();
                maxDistance = layout.maxDistance;
                thickness = layout.thickness;
                dirty = true;
            }
            const int previous = channel;
            const Action action = Controls(channels);
            const auto& spec = channels[channel];
            if constexpr (std::is_same_v<Paint, PhysicsPaint>)
            {
                initial = spec.Default(kind);
                if (kind == PhysicsKind::Hair && spec.values == &PhysicsPaint::thickness)
                { initial = Limit(thickness); }
            }
            if (channel == 0 && includePins)
            {
                // Show the active mask on first open, including the automatically
                // pinned band. Painting still edits only the selected channel.
                factors.resize(count);
                for (Index i = 0; i < count; ++i)
                {
                    const float anchor = !paint.pin.empty() && paint.pin[i] >= 0.f ? paint.pin[i] : pins[i];
                    const bool fixed = !paint.maxDistance.empty() && paint.maxDistance[i] == 0.f;
                    const float value = fixed || pins[i] < 0.f ? 0.f : (1.f - anchor) * layout.mobility;
                    dirty |= factors[i] != value;
                    factors[i] = value;
                }
            }
            auto& values = paint.*spec.values;
            if (previous != channel || observed != values)
            {
                Stop();
                observed = values;
                dirty = true;
            }
            bool changed = false;
            if (action != None)
            {
                Stop();
                draft = values;
                if (action == Clear) { draft.clear(); }
                else
                {
                    if (draft.empty()) { draft.resize(count, ClothPaint::Unpainted); }
                    for (Index i = 0; i < count; ++i)
                    {
                        if (pins[i] < 0.f) { continue; }
                        draft[i] = action == Fill ? target[channel] : Automatic(i);
                    }
                }
                changed = Commit(values, paint.topology);
            }

            const ImVec2 origin = ImGui::GetCursorScreenPos(), room = ImGui::GetContentRegionAvail();
            const ImVec2 size((std::max)(1.f, room.x), (std::max)(ImGui::GetFontSize() * 6.f, room.y));
            ImGui::InvisibleButton("##ClothPaintCanvas", size, ImGuiButtonFlags_MouseButtonLeft |
                ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle | ImGuiButtonFlags_EnableNav);
            ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY);
            if (!ImGui::IsItemVisible()) { Stop(); return changed; }
            const bool hovered = ImGui::IsItemHovered(), held = ImGui::IsItemActive();
            const auto& io = ImGui::GetIO();
            const Vec mouse(io.MousePos.x - origin.x, io.MousePos.y - origin.y);
            if (viewport != Vec(size.x, size.y))
            {
                Stop();
                viewport = {size.x, size.y};
                dirty = true;
            }
            if (!painting) { Navigate(mouse, hovered, held); }
            if (dirty) { Render(layout, painting ? draft : values); }
            if (image.GetTexID() == ImTextureID_Invalid)
            {
                Stop();
                ImGui::GetWindowDrawList()->AddText(origin, ImGui::GetColorU32(ImGuiCol_TextDisabled),
                                                    "Weight preview unavailable");
                return changed;
            }

            const float strip = 1.95f * ImGui::GetFontSize();
            const bool overMeshView = hovered && mouse.y >= strip && mouse.y < viewport.y - strip;
            if (!painting && overMeshView && held && !io.KeyAlt && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                painting = true;
                start = last = mouse;
                activeTool = io.KeyCtrl ? Smooth : tool;
                erase = io.KeyShift;
                draft = values;
                if (draft.empty()) { draft.resize(count, ClothPaint::Unpainted); }
                coverage.assign(vertices.size(), 0.f);
                const auto hit = Pick(mouse);
                island = hit == Missing ? Missing : vertices[hit].island;
                Apply(mouse);
            }
            if (painting)
            {
                const bool released = ImGui::IsMouseReleased(ImGuiMouseButton_Left);
                if ((!held && !released) || !ImGui::IsMousePosValid()) { Stop(); }
                else
                {
                    if (mouse != last) { Apply(mouse); }
                    if (released)
                    {
                        changed |= Commit(values, paint.topology);
                        painting = false;
                    }
                }
            }
            if (dirty) { Render(layout, painting ? draft : values); }
            DrawOverlay(origin, mouse, overMeshView || painting, painting ? draft : values);
            return changed;
        }

    private:
        EditorImages& images;
        ImTextureRef image;
        std::uint64_t topology = 0;
        std::vector<Vertex> vertices;
        std::vector<Index> vertexOf, owner;
        Values pins, depth, observed, draft, coverage, factors;
        std::vector<ImU32> pixels;
        Pos center{}, extent{};
        Vec viewport{}, pan{}, start{}, last{};
        float yaw = 0, pitch = 0, zoom = 1, scale = 1, maxDistance = 0, thickness = 0;
        float radius = 35.f, strength = 1.f, falloff = .5f;
        bool cloth = true;
        PhysicsKind kind = PhysicsKind::SoftBody;
        struct Range { float minimum, maximum; };
        Range range{0.f, 1.f};
        float initial = 1.f;
        std::array<float, IM_ARRAYSIZE(PhysicsPaintChannels)> target{.5f, .12f, 1.f, .003f};
        int width = 0, height = 0, lastFrame = -1, channel = 0;
        Tool tool = Brush, activeTool = Brush;
        Index island = Missing;
        bool painting = false, erase = false, dirty = true, wire = false, dots = false, orbit = false;
        bool includePins = true, isolate = false;
        size_t editable = 0, authored = 0;

        void Release()
        {
            if (image.GetTexID() != ImTextureID_Invalid) { images.ReleaseImage(image); image = {}; }
        }

        void Stop()
        {
            if (painting) { dirty = true; }
            painting = false;
            orbit = false;
        }

        bool Commit(Values& values, std::uint64_t& signature)
        {
            if (std::all_of(draft.begin(), draft.end(), [](float v) { return v == ClothPaint::Unpainted; }))
            { draft.clear(); }
            if (values == draft) { return false; }
            values.swap(draft);
            signature = topology;
            observed = values;
            dirty = true;
            return true;
        }

        float Limit(float value) const
        {
            return std::clamp(value, range.minimum, range.maximum);
        }

        float Automatic(Index i) const
        {
            if (!cloth) { return channel == 1 ? pins[i] : initial; }
            if (channel == 0) { return Limit(1.f - pins[i]); }
            if (channel == 1) { return Limit(maxDistance * (1.f - pins[i])); }
            return Limit(channel == 2 ? pins[i] : thickness);
        }

        float Value(const Values& values, Index i) const
        {
            if (!values.empty() && values[i] >= 0.f) { return values[i]; }
            if (!cloth) { return channel == 1 ? pins[i] : initial; }
            if (channel == 0) { return 1.f; }
            if (channel == 1) { return maxDistance; }
            return channel == 2 ? pins[i] : thickness;
        }

        float DisplayValue(const Values& values, Index i) const
        {
            const float raw = Value(values, i);
            return channel == 0 && includePins ? raw * factors[i] : raw;
        }

        static float Dot(Vec v) { return glm::dot(v, v); }
        static float Cross(Vec a, Vec b) { return a.x * b.y - a.y * b.x; }
        static ImVec2 Screen(Vec p, ImVec2 origin) { return {origin.x + p.x, origin.y + p.y}; }

        void Build(const ClothPaintLayout& layout)
        {
            topology = layout.topology;
            pins = layout.pin;
            vertices.clear();
            vertexOf.resize(pins.size());
            const float large = (std::numeric_limits<float>::max)();
            Pos low(large), high(-large);
            // Same exact position key as the cloth binder. Split normals and UV seams
            // share one editable value, but excluded triangle corners remain protected.
            std::map<std::array<float, 3>, Index> welded;
            for (Index i = 0; i < pins.size(); ++i)
            {
                const auto& p = layout.positions[i];
                const auto entry = welded.emplace(std::array<float, 3>{p.x, p.y, p.z}, static_cast<Index>(vertices.size()));
                if (entry.second) { vertices.emplace_back(); }
                vertexOf[i] = entry.first->second;
                auto& v = vertices[vertexOf[i]];
                if (pins[i] < 0.f) { continue; }
                v.corners.push_back(i);
                low = glm::min(low, p);
                high = glm::max(high, p);
            }
            for (Index i = 0; i < pins.size(); ++i)
            {
                const Index j = i % 3 == 2 ? i - 2 : i + 1;
                if (pins[i] < 0.f || pins[j] < 0.f || vertexOf[i] == vertexOf[j]) { continue; }
                vertices[vertexOf[i]].neighbours.push_back(vertexOf[j]);
                vertices[vertexOf[j]].neighbours.push_back(vertexOf[i]);
            }
            editable = 0;
            std::vector<Index> stack;
            for (Index i = 0; i < vertices.size(); ++i)
            {
                auto& v = vertices[i];
                if (v.corners.empty()) { continue; }
                ++editable;
                auto& neighbours = v.neighbours;
                std::sort(neighbours.begin(), neighbours.end());
                neighbours.erase(std::unique(neighbours.begin(), neighbours.end()), neighbours.end());
                if (v.island != Missing) { continue; }
                v.island = i;
                stack.push_back(i);
                while (!stack.empty())
                {
                    const Index id = stack.back();
                    stack.pop_back();
                    for (auto n : vertices[id].neighbours)
                    {
                        if (vertices[n].island != Missing) { continue; }
                        vertices[n].island = i;
                        stack.push_back(n);
                    }
                }
            }
            if (!editable)
            {
                for (auto p : layout.positions) { low = glm::min(low, p); high = glm::max(high, p); }
            }
            center = (low + high) * .5f;
            extent = glm::max(high - low, Pos(.0001f));
            Focus();
        }

        void Focus()
        {
            yaw = extent.x < .2f * extent.z ? .95f : 0.f;
            pitch = extent.y < .2f * extent.z ? .95f : 0.f;
            pan = {};
            zoom = 1.f;
            dirty = true;
        }

        void Navigate(Vec mouse, bool hovered, bool held)
        {
            const auto& io = ImGui::GetIO();
            if (hovered && io.MouseWheel != 0.f)
            {
                const float previous = zoom;
                zoom = std::clamp(zoom * std::pow(1.16f, io.MouseWheel), .25f, 20.f);
                const Vec offset = mouse - .5f * viewport;
                pan = offset - (offset - pan) * (zoom / previous);
                dirty = true;
            }
            if (!held) { orbit = false; return; }
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) || (io.KeyAlt && ImGui::IsMouseClicked(ImGuiMouseButton_Left)))
            { orbit = true; return; }
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Middle)) { return; }
            if (io.MouseDelta.x == 0 && io.MouseDelta.y == 0) { return; }
            if (orbit)
            {
                yaw += io.MouseDelta.x * .01f;
                pitch = std::clamp(pitch + io.MouseDelta.y * .01f, -1.57f, 1.57f);
                dirty = true;
            }
            else if (ImGui::IsMouseDown(ImGuiMouseButton_Middle))
            {
                pan += Vec(io.MouseDelta.x, io.MouseDelta.y);
                dirty = true;
            }
        }

        Index Pick(Vec mouse) const
        {
            const Vec p = mouse * scale;
            if (p.x < 0.f || p.y < 0.f || p.x >= width || p.y >= height) { return Missing; }
            const auto face = owner[int(p.y) * width + int(p.x)];
            if (face == Missing) { return Missing; }
            Index nearest = Missing;
            float best = (std::numeric_limits<float>::max)();
            for (Index i = face; i < face + 3; ++i)
            {
                if (pins[i] < 0.f) { continue; }
                const float d = Dot(Vec(vertices[vertexOf[i]].projected) - p);
                if (d < best) { best = d; nearest = vertexOf[i]; }
            }
            return nearest;
        }

        // A stroke samples its swept segment, avoiding gaps at low frame rates.
        // Use maximum coverage over the path so holding still cannot accumulate paint.
        void Apply(Vec mouse)
        {
            const Vec base = activeTool == Box || activeTool == Gradient ? start : last;
            const Vec segment = mouse - base;
            const float length2 = Dot(segment);
            const auto& spec = range;
            last = mouse;
            if (activeTool == Box || activeTool == Gradient)
            {
                if (observed.empty()) { std::fill(draft.begin(), draft.end(), ClothPaint::Unpainted); }
                else { draft = observed; }
                dirty = true;
                if (length2 < 1.f) { return; }
            }
            for (Index index = 0; index < vertices.size(); ++index)
            {
                const auto& v = vertices[index];
                if (v.corners.empty()) { continue; }
                const Vec p = Vec(v.projected) / scale;
                const float t = length2 > 0.f ? std::clamp(glm::dot(p - base, segment) / length2, 0.f, 1.f) : 0.f;
                float amount = strength;
                float value = erase ? spec.minimum : target[channel];
                if (activeTool == Connected)
                {
                    if (island != v.island) { continue; }
                }
                else if (!v.visible) { continue; }
                else if (activeTool == Box)
                {
                    if (glm::any(glm::lessThan(p, glm::min(base, mouse))) ||
                        glm::any(glm::greaterThan(p, glm::max(base, mouse)))) { continue; }
                }
                else if (activeTool == Gradient)
                {
                    if (island != Missing && v.island != island) { continue; }
                    value = glm::mix(spec.minimum, target[channel], erase ? 1.f - t : t);
                }
                else
                {
                    const float d = glm::length(p - (base + segment * t)) / radius;
                    if (d > 1.f) { continue; }
                    if (activeTool == Restore) { amount = 1.f; }
                    else if (falloff > 0.f) { amount *= 1.f - glm::smoothstep(1.f - falloff, 1.f, d); }
                    if (amount <= coverage[index]) { continue; }
                    coverage[index] = amount;
                    if (activeTool == Smooth && !erase)
                    {
                        if (v.neighbours.empty()) { continue; }
                        value = 0.f;
                        for (const auto n : v.neighbours) { value += Value(observed, vertices[n].corners.front()); }
                        value /= float(v.neighbours.size());
                    }
                }
                const float next = activeTool == Restore ? ClothPaint::Unpainted :
                    Limit(glm::mix(Value(observed, v.corners.front()), value, amount));
                for (const auto i : v.corners)
                {
                    if (draft[i] != next) { draft[i] = next; dirty = true; }
                }
            }
        }

        // The legend and raster use identical piecewise-linear, increasing weights.
        static constexpr Pos palette[] = {
            {37, 77, 225}, {55, 215, 135}, {245, 229, 62}, {255, 139, 35}, {239, 49, 48}
        };
        static constexpr int segments = IM_ARRAYSIZE(palette) - 1;
        static Pos Heat(float t)
        {
            const float position = std::clamp(t, 0.f, 1.f) * segments;
            const int i = (std::min)(int(position), segments - 1);
            return glm::mix(palette[i], palette[i + 1], position - float(i));
        }
        static ImU32 Color(Pos c)
        { return IM_COL32(int(c.x), int(c.y), int(c.z), 255); }

        void Triangle(Index face, const Values& values)
        {
            if (isolate && pins[face] < 0.f && pins[face + 1] < 0.f && pins[face + 2] < 0.f) { return; }
            const auto& a = vertices[vertexOf[face]].projected;
            const auto& b = vertices[vertexOf[face + 1]].projected;
            const auto& c = vertices[vertexOf[face + 2]].projected;
            const Vec u(b - a), v(c - a);
            const float area = Cross(u, v);
            if (std::abs(area) < 1.e-6f) { return; }
            const Vec low = glm::clamp(Vec(glm::min(a, glm::min(b, c))), Vec(0), Vec(width, height));
            const Vec high = glm::clamp(Vec(glm::max(a, glm::max(b, c))), Vec(0), Vec(width, height));
            const int right = int(std::ceil(high.x)), bottom = int(std::ceil(high.y));
            const Pos normal = glm::normalize(glm::cross(b - a, c - a));
            const float light = .72f + .28f * std::abs(glm::dot(normal, Pos(-.25f, -.35f, .9f)));
            const float inverse = 1.f / area;
            const Vec du(v.y * inverse, -v.x * inverse), dv(-u.y * inverse, u.x * inverse);
            const float edge = .55f * scale;
            const Pos line = edge * Pos(glm::length(du + dv), glm::length(du), glm::length(dv));
            const auto& spec = range;
            Pos weighted{}, enabled{};
            for (Index i = 0; i < 3; ++i)
            {
                if (pins[face + i] < 0.f) { continue; }
                weighted[i] = (DisplayValue(values, face + i) - spec.minimum) / (spec.maximum - spec.minimum);
                enabled[i] = 1.f;
            }
            for (int y = int(low.y); y < bottom; ++y)
            for (int x = int(low.x); x < right; ++x)
            {
                const Vec delta = Vec(float(x) + .5f, float(y) + .5f) - Vec(a);
                const float s = glm::dot(delta, du), t = glm::dot(delta, dv);
                if (s < 0 || t < 0 || s + t > 1.f) { continue; }
                const Pos weights(1.f - s - t, s, t);
                const float z = glm::dot(weights, Pos(a.z, b.z, c.z));
                const int id = y * width + x;
                if (z <= depth[id]) { continue; }
                depth[id] = z;
                owner[id] = face;
                const float blend = glm::dot(weights, enabled);
                Pos color(98, 107, 122);
                if (blend > 0.f) { color = glm::mix(color, Heat(glm::dot(weights, weighted) / blend), blend); }
                const bool grid = wire && glm::any(glm::lessThan(weights, line));
                pixels[id] = Color(color * (grid ? .42f : light));
            }
        }

        void Render(const ClothPaintLayout& layout, const Values& values)
        {
            const auto dpi = GetWindowFramebufferScale();
            // Bound both the texture upload and software depth buffer on large displays.
            scale = (std::min)(dpi.x, 1600.f / (std::max)(viewport.x, viewport.y));
            width = (std::max)(1, int(std::round(viewport.x * scale)));
            height = (std::max)(1, int(std::round(viewport.y * scale)));
            const auto count = size_t(width) * height;
            owner.assign(count, Missing);
            depth.assign(count, -(std::numeric_limits<float>::max)());
            pixels.assign(count, 0);
            const float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch);
            const Pos x(cy, 0, -sy), y(sy * sp, -cp, cy * sp), z(sy * cp, sp, cy * cp);
            const float spanX = glm::dot(glm::abs(x), extent);
            const float spanY = glm::dot(glm::abs(y), extent);
            const float usable = (std::max)(1.f, viewport.y - 4.f * ImGui::GetFontSize());
            const float fit = zoom * scale * (std::min)(.87f * viewport.x / spanX, .91f * usable / spanY);
            const Vec offset = (.5f * viewport + pan) * scale;
            for (Index i = 0; i < vertexOf.size(); ++i)
            {
                const Pos p = layout.positions[i] - center;
                const Vec xy = offset + fit * Vec(glm::dot(x, p), glm::dot(y, p));
                vertices[vertexOf[i]].projected = Pos(xy, fit * glm::dot(z, p));
            }
            for (Index i = 0; i < vertexOf.size(); i += 3) { Triangle(i, values); }

            // At a silhouette the projected vertex can miss its own pixel centre.
            // Accept adjacent samples only when the visible triangle actually uses it.
            authored = 0;
            for (Index i = 0; i < vertices.size(); ++i)
            {
                auto& v = vertices[i];
                v.visible = false;
                if (v.corners.empty()) { continue; }
                if (!values.empty() && values[v.corners.front()] >= 0.f) { ++authored; }
                const auto p = v.projected;
                if (p.x < 0.f || p.y < 0.f || p.x >= width || p.y >= height) { continue; }
                const int px = int(p.x), py = int(p.y);
                for (int j = (std::max)(py - 1, 0); j <= (std::min)(py + 1, height - 1) && !v.visible; ++j)
                for (int k = (std::max)(px - 1, 0); k <= (std::min)(px + 1, width - 1); ++k)
                {
                    const Index face = owner[j * width + k];
                    if (face != Missing && (vertexOf[face] == i || vertexOf[face + 1] == i || vertexOf[face + 2] == i))
                    { v.visible = true; break; }
                }
                if (!dots || !v.visible) { continue; }
                const float r = 1.45f * scale;
                const int d = int(std::ceil(r));
                for (int j = (std::max)(py - d, 0); j <= (std::min)(py + d, height - 1); ++j)
                for (int k = (std::max)(px - d, 0); k <= (std::min)(px + d, width - 1); ++k)
                {
                    const float dist = Dot(Vec(k + .5f, j + .5f) - Vec(p));
                    if (dist <= r * r)
                    { pixels[j * width + k] = dist < .5f * r * r ? IM_COL32_WHITE : IM_COL32(19, 26, 35, 255); }
                }
            }
            const auto next = images.CreateImage(reinterpret_cast<const unsigned char*>(pixels.data()), width, height);
            Release();
            image = next;
            dirty = image.GetTexID() == ImTextureID_Invalid;
        }

        Unit CurrentUnit() const
        { return cloth ? clothLabels[channel].unit : physicsLabels[channel].unit; }

        float Scale() const
        {
            if (CurrentUnit() == Unit::Millimetres) { return 1000.f; }
            if (CurrentUnit() == Unit::Degrees) { return 180.f / 3.14159265f; }
            return 1.f;
        }

        const char* Format(bool slider) const
        {
            switch (CurrentUnit())
            {
            case Unit::Millimetres: return slider ? "%.2f mm" : "%.1f mm";
            case Unit::Degrees: return "%.1f deg";
            case Unit::Multiplier: return "%.2f x";
            default: return slider ? "Value %.2f" : "%.2f";
            }
        }

        template<class Spec, size_t N>
        Action Controls(const Spec (&channels)[N])
        {
            const float font = ImGui::GetFontSize(), gap = ImGui::GetStyle().ItemSpacing.x;
            const float available = ImGui::GetContentRegionAvail().x;
            const bool narrow = available < font * 19.f;
            const float col = (std::max)(1.f, (available - 2.f * gap) / 3.f);
            const float pairWidth = narrow ? (std::max)(1.f, (available - gap) * .5f) : col;
            const auto* labels = cloth ? clothLabels : physicsLabels;
            const int count = cloth ? IM_ARRAYSIZE(clothLabels) : IM_ARRAYSIZE(physicsLabels);
            ImGui::SetNextItemWidth(pairWidth);
            if (ImGui::BeginCombo("##PaintChannel", labels[channel].name))
            {
                for (int row = 0; row < count; ++row)
                {
                    const int i = !cloth && kind == PhysicsKind::Hair ? (row == 0 ? hairWeight : row - 1) : row;
                    if (!cloth && !PhysicsPaintChannels[i].Applies(kind)) { continue; }
                    if (ImGui::Selectable(labels[i].name, i == channel)) { channel = i; }
                    ImGui::SetItemTooltip("%s", labels[i].help);
                    if (channel == i) { ImGui::SetItemDefaultFocus(); }
                }
                ImGui::EndCombo();
            }
            ImGui::SetItemTooltip("%s", labels[channel].help);
            constexpr const char* tools[] = {"Brush", "Smooth", "Box", "Connected", "Gradient", "Restore"};
            constexpr const char* tips[] = {
                "Drag over visible vertices. Shift erases to the minimum. Ctrl smooths.",
                "Average neighbouring vertex values within the brush.",
                "Drag a rectangle over visible vertices. Shift erases.",
                "Click a panel to paint its entire connected surface, including its reverse side.",
                "Drag from minimum to target across the visible part of one panel. Shift reverses the ramp.",
                "Brush away overrides to inherit the original values again."
            };
            ImGui::SameLine();
            ImGui::SetNextItemWidth(pairWidth);
            if (ImGui::BeginCombo("##PaintTool", tools[tool]))
            {
                for (int i = 0; i < IM_ARRAYSIZE(tools); ++i)
                {
                    if (ImGui::Selectable(tools[i], i == tool)) { tool = static_cast<Tool>(i); }
                    ImGui::SetItemTooltip("%s", tips[i]);
                    if (i == tool) { ImGui::SetItemDefaultFocus(); }
                }
                ImGui::EndCombo();
            }
            ImGui::SetItemTooltip("%s", tips[tool]);
            range = {channels[channel].minimum, channels[channel].maximum};
            constexpr auto flags = ImGuiSliderFlags_AlwaysClamp;
            const float factor = Scale();
            float value = target[channel] * factor;
            if (!narrow) { ImGui::SameLine(); }
            ImGui::SetNextItemWidth(-1.f);
            if (ImGui::SliderFloat("##PaintValue", &value, range.minimum * factor, range.maximum * factor, Format(true), flags))
            { target[channel] = Limit(value / factor); }
            ImGui::SetItemTooltip("Target value. Ctrl-click to type a number.");

            ImGui::BeginDisabled(tool != Brush && tool != Smooth && tool != Restore);
            ImGui::SetNextItemWidth(col);
            ImGui::SliderFloat("##PaintSize", &radius, 2.f, 160.f, narrow ? "%.0f px" : "Size %.0f px", flags);
            ImGui::SetItemTooltip("Brush radius in screen pixels.");
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::BeginDisabled(tool == Restore);
            ImGui::SetNextItemWidth(col);
            ImGui::SliderFloat("##PaintStrength", &strength, .01f, 1.f, narrow ? "Mix %.2f" : "Strength %.2f", flags);
            ImGui::SetItemTooltip("How strongly each stroke moves vertices toward the target.");
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::BeginDisabled(tool != Brush && tool != Smooth);
            ImGui::SetNextItemWidth(-1.f);
            ImGui::SliderFloat("##PaintFalloff", &falloff, 0.f, 1.f, narrow ? "Fade %.2f" : "Falloff %.2f", flags);
            ImGui::SetItemTooltip("Fraction of the radius with a soft edge.");
            ImGui::EndDisabled();

            Action action = None;
            if (ImGui::Button("Fill")) { action = Fill; }
            ImGui::SetItemTooltip("Set all editable vertices to the target value for this channel.");
            ImGui::SameLine();
            if (ImGui::Button("Clear")) { action = Clear; }
            ImGui::SetItemTooltip("Remove this channel's overrides and inherit its defaults.");
            ImGui::SameLine();
            if (cloth || kind == PhysicsKind::Chain)
            {
                if (ImGui::Button("Auto")) { action = Auto; }
                ImGui::SetItemTooltip("%s", cloth ? "Generate from the preset's anchor weights and material." :
                                                    "Generate a channel from the chain's anchors and material.");
                ImGui::SameLine();
            }
            if (ImGui::Button("Focus")) { Focus(); }
            ImGui::SetItemTooltip("Fit the editable surface in the rest view.");
            const float controls = 2.f * (ImGui::GetFrameHeight() + ImGui::GetStyle().ItemInnerSpacing.x + gap) +
                                   ImGui::CalcTextSize("WireVertices").x;
            if (ImGui::GetItemRectMax().x + controls < ImGui::GetCursorScreenPos().x + available) { ImGui::SameLine(); }
            dirty |= ImGui::Checkbox("Wire", &wire);
            ImGui::SameLine();
            dirty |= ImGui::Checkbox("Vertices", &dots);
            const auto toggle = [&](const char* label, bool& enabled, const char* hint) {
                if (ImGui::GetItemRectMax().x + ImGui::GetFrameHeight() + ImGui::CalcTextSize(label).x +
                    2.f * gap < ImGui::GetCursorScreenPos().x + available) { ImGui::SameLine(); }
                dirty |= ImGui::Checkbox(label, &enabled);
                ImGui::SetItemTooltip("%s", hint);
            };
            if (channel == 0)
            {
                toggle("Include pins", includePins, "Include anchors and zero travel in the mask preview. Turn off to see raw values.");
            }
            if (editable != vertices.size())
            { toggle("Isolate", isolate, "Hide unbound geometry so the brush can reach the selected layer."); }
            return action;
        }

        void DrawOverlay(ImVec2 origin, Vec mouse, bool hovered, const Values& values) const
        {
            auto& list = *ImGui::GetWindowDrawList();
            const auto end = Screen(viewport, origin);
            list.PushClipRect(origin, end, true);
            const float font = ImGui::GetFontSize();
            const auto top = IM_COL32(26, 32, 42, 255), bottom = IM_COL32(40, 48, 61, 255);
            list.AddRectFilledMultiColor(origin, end, top, top, bottom, bottom);
            if (image.GetTexID() != ImTextureID_Invalid) { list.AddImage(image, origin, end); }

            const auto selected = hovered ? Pick(mouse) : Missing;
            const auto& spec = range;
            const auto format = [this](float value) {
                std::array<char, 24> label{};
                std::snprintf(label.data(), label.size(), Format(false), value * Scale());
                return label;
            };
            const float padding = font * .55f;
            const auto ink = IM_COL32(228, 235, 244, 255);
            const auto lo = format(spec.minimum), hi = format(spec.maximum);
            const auto x = origin.x + 2 * padding + ImGui::CalcTextSize(lo.data()).x;
            const auto y = origin.y + font * .95f;
            const float ramp = (std::min)(font * 9.f, viewport.x * .27f);
            const float right = x + ramp + 2 * padding + ImGui::CalcTextSize(hi.data()).x;
            list.AddRectFilled(origin, {end.x, y + font}, IM_COL32(15, 19, 25, 208));
            list.AddText({origin.x + padding, y - .5f * font}, ink, lo.data());
            for (int i = 0; i < segments; ++i)
            {
                const auto a = Color(palette[i]), b = Color(palette[i + 1]);
                list.AddRectFilledMultiColor({x + ramp * i / segments, y - .25f * font},
                    {x + ramp * (i + 1) / segments, y + .25f * font}, a, b, b, a);
            }
            list.AddText({x + ramp + padding, y - .5f * font}, ink, hi.data());
            char info[96]{};
            if (selected != Missing)
            {
                const Index i = vertices[selected].corners.front();
                const float value = DisplayValue(values, i);
                const auto marker = x + ramp * std::clamp((value - spec.minimum) / (spec.maximum - spec.minimum), 0.f, 1.f);
                list.AddLine({marker, y - .4f * font}, {marker, y + .4f * font}, IM_COL32_WHITE, 2.f);
                if (channel == 0 && includePins)
                { std::snprintf(info, sizeof(info), "Mask %.2f   Mobility %.2f", Value(values, i), value); }
                else
                {
                    std::snprintf(info, sizeof(info), "%s  %s", format(value).data(),
                                  values.empty() || values[i] < 0.f ? "Inherited" : "Painted");
                }
            }
            else { std::snprintf(info, sizeof(info), "%zu / %zu painted", authored, editable); }
            const float infoX = end.x - padding - ImGui::CalcTextSize(info).x;
            if (infoX >= right) { list.AddText({infoX, y - .5f * font}, ink, info); }
            const char* legend = channel == 0 ? "Fixed to free" : channel == (cloth ? 2 : 1) ? "Free to fixed" :
                                 !cloth && channel == hairWeight ? "Base pose to simulation" : "";
            if (*legend && infoX - right > ImGui::CalcTextSize(legend).x + 2.f * padding)
            { list.AddText({right + padding, y - .5f * font}, ink, legend); }
            const char* excluded = cloth ? "Gray = outside cloth" : "Gray = unbound";
            if (!isolate && editable != vertices.size() &&
                infoX - right > ImGui::CalcTextSize(legend).x + ImGui::CalcTextSize(excluded).x + 5.f * padding)
            { list.AddText({right + ImGui::CalcTextSize(legend).x + 3.f * padding, y - .5f * font}, IM_COL32(179,188,203,255), excluded); }

            const char* hint = "Shift erase    Ctrl smooth    RMB orbit    MMB pan    Wheel zoom";
            if (!editable) { hint = "No editable vertices"; }
            else if (painting) { hint = "Release to apply    Esc to cancel"; }
            else if (tool == Connected) { hint = "Click to paint a connected surface"; }
            else if (tool == Gradient) { hint = "Drag from minimum to target    Shift reverses"; }
            else if (tool == Box) { hint = "Drag a box over visible vertices"; }
            else if (tool == Restore) { hint = "Drag to restore inherited values"; }
            else if (viewport.x < ImGui::CalcTextSize(hint).x + 2 * padding) { hint = "Shift erase    Ctrl smooth    RMB orbit"; }
            list.AddRectFilled({origin.x, end.y - 1.9f * font}, end, IM_COL32(15, 19, 25, 208));
            list.AddText({origin.x + padding, end.y - 1.45f * font}, ink, hint);

            const auto mode = painting ? activeTool : tool;
            const auto cursor = Screen(mouse, origin);
            const auto outline = IM_COL32(9, 14, 20, 195);
            const auto tint = (painting ? erase : ImGui::GetIO().KeyShift) ? IM_COL32(255, 161, 82, 255) : IM_COL32_WHITE;
            if (painting && mode == Box)
            {
                const auto a = Screen(glm::min(start, mouse), origin), b = Screen(glm::max(start, mouse), origin);
                list.AddRectFilled(a, b, IM_COL32(100, 173, 252, 38));
                list.AddRect(a, b, tint);
            }
            else if (painting && mode == Gradient)
            {
                list.AddLine(Screen(start, origin), cursor, outline, 4.f);
                list.AddLine(Screen(start, origin), cursor, tint, 1.5f);
                list.AddCircleFilled(Screen(start, origin), 3.5f, Color(palette[0]));
                list.AddCircleFilled(cursor, 3.5f, tint);
            }
            else if (hovered && !orbit && (mode == Brush || mode == Smooth || mode == Restore))
            {
                list.AddCircle(cursor, radius + 1.f, outline, 64, 2.f);
                list.AddCircle(cursor, radius, tint, 64, 1.5f);
                if (mode != Restore && falloff > 0.f && radius * (1.f - falloff) > 2.f)
                { list.AddCircle(cursor, radius * (1.f - falloff), IM_COL32(255, 255, 255, 150), 48); }
            }
            list.PopClipRect();
        }
    };
}
