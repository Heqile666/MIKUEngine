#include "MeshDetails.h"
#include "Editor/SectionPhysicsTarget.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/World/World.h"
#include "Engine/Animation/GarmentPlayer.h"
#include "Engine/Animation/HairPlayer.h"
#include "Engine/Animation/SecondaryMotionBinding.h"
#include "Foundation/Log/Log.h"
#include "Framework/UI/AssetDragDrop.h"
#include <algorithm>
#include <cmath>

namespace MIKU
{
    void MotionResponseHistory::Update(SceneEntity entity, const SecondaryMotionDebug* debug)
    {
        if (!debug || debug->points.empty())
        {
            subject = NullSceneEntity;
            channels = 0;
            samples.clear();
            return;
        }
        Sample sample{debug->steps};
        unsigned present = 0;
        for (const auto& point : debug->points)
        {
            // A keyed or disabled spring can disappear independently. Never infer
            // anatomical side or group from a point's position in the debug list.
            if (point.side == 0) { continue; }
            const unsigned index = (point.thigh ? 2u : 0u) + (point.side > 0 ? 1u : 0u);
            const float mm = (point.solved.y - point.anchor.y) * debug->blend * 1000.f;
            if (!std::isfinite(mm)) { continue; }
            present |= 1u << index;
            if (std::abs(mm) > std::abs(sample.verticalMm[index])) { sample.verticalMm[index] = mm; }
        }
        if (subject != entity || channels != present || (!samples.empty() && sample.step < samples.back().step))
        { samples.clear(); }
        subject = entity;
        channels = present;
        if (!channels || (!samples.empty() && sample.step == samples.back().step)) { return; }
        while (!samples.empty() && sample.step - samples.front().step > windowSteps) { samples.pop_front(); }
        samples.push_back(sample);
    }
}

namespace MIKU::Inspector
{
    namespace
    {
        bool DrawSolver(MotionSolver& solver, bool paintedBody)
        {
            constexpr const char* tips[] = {
                "Keep the spring and cloth behaviour of existing scenes.",
                "Extended position-based dynamics. Project constraints to control stretch and volume.",
                "Vertex block descent. Minimize elastic energy one vertex at a time."
            };
            static_assert(IM_ARRAYSIZE(tips) == IM_ARRAYSIZE(MotionSolverNames));
            Property("Solver", "Controls tissue and the proxy train. Realtime and Baked use their own garment solvers.");
            const auto current = static_cast<unsigned>(paintedBody && solver == MotionSolver::Legacy ? MotionSolver::VBD : solver);
            if (!ImGui::BeginCombo("##Solver", MotionSolverNames[current]))
            {
                ImGui::SetItemTooltip("%s", tips[current]);
                return false;
            }
            for (unsigned i = 0; i < IM_ARRAYSIZE(MotionSolverNames); ++i)
            {
                if (paintedBody && i == static_cast<unsigned>(MotionSolver::Legacy)) { continue; }
                if (ImGui::Selectable(MotionSolverNames[i], current == i)) { solver = static_cast<MotionSolver>(i); }
                ImGui::SetItemTooltip("%s", tips[i]);
                if (current == i) { ImGui::SetItemDefaultFocus(); }
            }
            ImGui::EndCombo();
            return static_cast<unsigned>(solver) != current;
        }

        struct Response
        {
            float frequency, damping, gain;
            glm::vec3 limits;

            bool Matches(const MotionTuning& tuning) const
            {
                return tuning.frequency == frequency && tuning.damping == damping &&
                       tuning.gain == gain && tuning.limits == limits;
            }
            void Apply(MotionTuning& tuning) const
            {
                tuning.frequency = frequency;
                tuning.damping = damping;
                tuning.gain = gain;
                tuning.limits = limits;
            }
        };

        void DrawResponse(const char* id, const char* alternative, MotionTuning* a, MotionTuning* b,
                          const MotionTuning& defaultA, const MotionTuning& defaultB,
                          const Response& alternateA, const Response& alternateB)
        {
            const Response naturalA{defaultA.frequency, defaultA.damping, defaultA.gain, defaultA.limits};
            const Response naturalB{defaultB.frequency, defaultB.damping, defaultB.gain, defaultB.limits};
            const bool natural = (!a || naturalA.Matches(*a)) && (!b || naturalB.Matches(*b));
            const bool alternate = (!a || alternateA.Matches(*a)) && (!b || alternateB.Matches(*b));
            if (!ImGui::BeginCombo(id, natural ? "Natural" : alternate ? alternative : "Custom")) { return; }
            if (ImGui::Selectable("Natural", natural) && !natural)
            {
                if (a) { naturalA.Apply(*a); }
                if (b) { naturalB.Apply(*b); }
            }
            if (ImGui::Selectable(alternative, alternate) && !alternate)
            {
                if (a) { alternateA.Apply(*a); }
                if (b) { alternateB.Apply(*b); }
            }
            ImGui::EndCombo();
        }

        void DrawResponsePlot(const MotionResponseHistory& history, const char* label, unsigned first)
        {
            if (history.samples.empty() || !(history.channels & (3u << first))) { return; }
            const auto& latest = history.samples.back();
            const float font = ImGui::GetFontSize();
            const float width = (std::max)(1.f, ImGui::GetContentRegionAvail().x);
            const ImGuiCol colors[] = {ImGuiCol_PlotLines, ImGuiCol_PlotHistogram};
            float range = 1.f;
            ImGui::TextUnformatted(label);
            for (unsigned i = 0; i < 2; ++i)
            {
                if (!(history.channels & (1u << (first + i)))) { continue; }
                if (width > ImGui::CalcTextSize("Chest    L -100.00    R -100.00").x) { ImGui::SameLine(); }
                ImGui::TextColored(ImGui::GetStyleColorVec4(colors[i]), "%c %+.2f", i ? 'R' : 'L', latest.verticalMm[first + i]);
                for (const auto& sample : history.samples)
                { range = (std::max)(range, std::abs(sample.verticalMm[first + i])); }
            }
            ImGui::Dummy({width, 3.75f * font});
            if (!ImGui::IsItemVisible()) { return; }
            ImGui::SetItemTooltip("Signed world Y displacement from the animated anchor. Up is positive.\n"
                                  "Time span 2 s of simulation. Scale +/- %.2f mm.", range);
            const ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
            const float zero = rect.GetCenter().y;
            const float scale = (rect.GetHeight() * .5f - 3.f) / range;
            auto& list = *ImGui::GetWindowDrawList();
            list.AddRectFilled(rect.Min, rect.Max, ImGui::GetColorU32(ImGuiCol_FrameBg), ImGui::GetStyle().FrameRounding);
            list.AddLine({rect.Min.x, zero}, {rect.Max.x, zero}, ImGui::GetColorU32(ImGuiCol_Border));
            for (unsigned i = 0; i < 2; ++i)
            {
                if (!(history.channels & (1u << (first + i)))) { continue; }
                ImVec2 point;
                for (const auto& sample : history.samples)
                {
                    const float age = float(latest.step - sample.step) / MotionResponseHistory::windowSteps;
                    point = {rect.Max.x - 2.f - age * (width - 4.f), zero - sample.verticalMm[first + i] * scale};
                    list.PathLineTo(point);
                }
                const auto color = ImGui::GetColorU32(colors[i]);
                list.PathStroke(color, 0, i ? 1.3f : 2.5f);
                list.AddCircleFilled(point, 2.f, color);
            }
        }

        bool ClothDrag(const char* id, float& value, float low, float high, float scale, float step, const char* format);

        bool DrawHairParameters(HairSettings& hair)
        {
            Property("Gravity scale", "Scale gravity on the simulated strands.");
            bool edited = ClothDrag("##HairGravity", hair.gravityScale, 0.f, 4.f, 1.f, .01f, "%.2f x");
            Property("Motion airflow", "Scale the airflow generated by motion.");
            edited |= ClothDrag("##HairMotionAir", hair.motionAir, 0.f, 4.f, 1.f, .01f, "%.2f x");
            Property("Drag", "Scale aerodynamic resistance.");
            edited |= ClothDrag("##HairDrag", hair.drag, 0.f, 4.f, 1.f, .01f, "%.2f x");
            Property("Inertia smoothing", "Smooth abrupt changes in the motion driving the hair. Zero disables smoothing.");
            edited |= ClothDrag("##HairResponseTime", hair.responseTime, 0.f, .15f, 1000.f, 1.f, "%.0f ms");
            Property("Strand coupling", "Share velocity between nearby strands. Lower values let individual locks move more freely.");
            edited |= ClothDrag("##HairCohesion", hair.cohesion, 0.f, 1.f, 1.f, .01f, "%.2f");
            if (hair.solver == HairSolver::Hybrid)
            {
                Property("Constraint scale", "Scale bending, twist, damping, angular stops, coupling and shoulder attraction. Zero keeps roots, length and collisions.");
                edited |= ClothDrag("##HairConstraintScale", hair.constraintScale, 0.f, 1.f, 100.f, 1.f, "%.0f%%");
                Property("Sheet strength", "Preserve the width of a hair card and limit shear between its guides.");
                edited |= ClothDrag("##HairSheetStrength", hair.sheetStrength, 0.f, 1.f, 1.f, .01f, "%.2f");
                Property("Shear damping", "Reduce relative motion along a strand to soften rapid rebounds.");
                edited |= ClothDrag("##HairShearDamping", hair.shearDamping, 0.f, 1.f, 1.f, .01f, "%.2f");
                Property("Flow shelter", "Reduce airflow downstream along each lock. Higher values shield the ends more.");
                edited |= ClothDrag("##HairFlowShelter", hair.flowShelter, 0.f, 1.f, 1.f, .01f, "%.2f");
                Property("Flow lift", "Deflect relative horizontal airflow upward near the root, fading toward the tip.");
                edited |= ClothDrag("##HairFlowLift", hair.flowLift, 0.f, 1.f, 1.f, .01f, "%.2f");
            }
            Property("Shape memory", hair.solver == HairSolver::Hybrid ?
                "Retain the original curvature as the lock bends. Zero favours a straight lock." :
                "Extra pull toward the original hairstyle. At zero, local bending still resists deformation.");
            edited |= ClothDrag("##HairShapeMemory", hair.shapeMemory, 0.f, 1.f, 1.f, .01f, "%.2f");
            if (hair.solver == HairSolver::Pmx)
            { Property("Twist", "Control rotation around the axis of each rigid strand segment."); }
            else if (hair.solver == HairSolver::Baked || hair.solver == HairSolver::Hybrid)
            { Property("Twist stiffness", "Resistance to twisting along the guide."); }
            else { Property("Twist inertia", "Inertia of strand rotation around its axis."); }
            edited |= ClothDrag("##HairTwist", hair.twist, 0.f, 1.f, 1.f, .01f, "%.2f");
            Property("Contact friction", "Resistance to sliding at contacts. Lower values let hair slide more easily.");
            edited |= ClothDrag("##HairFriction", hair.friction, 0.f, 1.f, 1.f, .01f, "%.2f");
            Property("Self collision", "Resolve contact between simulated strands.");
            edited |= ImGui::Checkbox("##HairSelfCollision", &hair.selfCollision);
            Property("Surface collision", "Fit the rendered hair and its linked layers against the preset mesh surfaces.");
            edited |= ImGui::Checkbox("##HairSurface", &hair.surfaceCollision);
            if (hair.surfaceCollision)
            {
                Property("Surface gap", "Clearance at the hair surface. Embedded roots retain their bind depth.");
                edited |= ClothDrag("##HairGap", hair.surfaceGap, 0.f, .02f, 1000.f, .1f, "%.1f mm");
            }
            return edited;
        }

        void DrawHairStatus(const HairStatus& status)
        {
            Property("Hair status", "Baked rods prepare the current clip in the background.");
            if (!status.message.empty()) { ImGui::TextWrapped("%s", status.message.c_str()); }
            if (status.chains) { ImGui::TextDisabled("%u chains   %u joints", status.chains, status.joints); }
            if (status.replacedTracks) { ImGui::TextDisabled("Replaced %u authored hair tracks", status.replacedTracks); }
            if (status.baking)
            {
                const float ratio = status.frames ? float(status.completed) / float(status.frames) : 0.f;
                ImGui::ProgressBar(std::clamp(ratio, 0.f, 1.f), {-1.f, 0.f});
            }
            if (status.frames && (status.baking || status.ready))
            {
                if (status.baking) { ImGui::TextDisabled("%u / %u samples", status.completed, status.frames); }
                else { ImGui::TextDisabled("%u cached samples", status.frames); }
                if (!status.cache.empty()) { ImGui::SetItemTooltip("%s", status.cache.u8string().c_str()); }
            }
        }

        enum class TuningKind { Chain, Spring, Train };
        bool DrawTuning(const char* label, MotionTuning& tuning, TuningKind kind, const std::string& filter,
                        bool dense = false, HairSettings* hair = nullptr)
        {
            ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth;
            if (!filter.empty() && (Matches(label, filter) || (hair && Matches(
                "Hair physics Hair solver Legacy Realtime XPBD Baked rods PMX rigid bodies Hybrid guides "
                "Sheet strength Shear damping Flow shelter Flow lift Drive Auto Animation Blend Replace "
                "Gravity scale Motion airflow Drag Twist inertia Twist stiffness Self collision Surface collision Surface gap "
                "Strand coupling Shape memory Contact friction Inertia smoothing", filter))))
            {
                ImGui::SetNextItemStorageID(ImHashStr("Filtered", 0, ImGui::GetID(label)));
                flags |= ImGuiTreeNodeFlags_DefaultOpen;
            }
            if (!ImGui::TreeNodeEx(label, flags, "%s", hair ? "Hair physics" : label)) { return false; }
            bool edited = false;
            if (BeginProperties("Motion tuning", 2.f * ImGui::GetStyle().IndentSpacing))
            {
                constexpr auto clamp = ImGuiSliderFlags_AlwaysClamp;
                Property("Enabled");
                edited |= ImGui::Checkbox("##PartEnabled", &tuning.enabled);
                ImGui::BeginDisabled(!tuning.enabled);
                const bool train = kind == TuningKind::Train;
                if (hair)
                {
                    constexpr const char* names[] = {"Legacy", "Realtime XPBD", "Baked rods", "PMX rigid bodies", "Hybrid guides"};
                    static_assert(IM_ARRAYSIZE(names) == IM_ARRAYSIZE(HairSolverNames));
                    Property("Hair solver", "Realtime XPBD follows the current pose. PMX rigid bodies simulate jointed "
                                            "strands in real time. Hybrid guides add hair card constraints and shear damping. "
                                            "Baked rods prepare the clip in the background. "
                                            "Legacy keeps the original solver.");
                    int selected = static_cast<int>(hair->solver);
                    if (ImGui::Combo("##HairSolver", &selected, names, IM_ARRAYSIZE(names)))
                    {
                        hair->solver = static_cast<HairSolver>(selected);
                        edited = true;
                    }
                }
                Property(hair ? "Drive" : "Mode", train ? (dense ?
                    "The train follows the skinned mesh in group mode. To remove its keys, use Garment drive: Replace." :
                    "The proxy follows the skinned mesh. Auto accepts clip overrides. Blend forces the effect. Animation disables it.") :
                    "Auto preserves keyed chains. Blend follows the pose. Replace removes this group's keys.");
                int mode = static_cast<int>(tuning.mode);
                const int count = train ? static_cast<int>(MotionMode::Replace) : IM_ARRAYSIZE(MotionModeNames);
                if (ImGui::Combo("##Mode", &mode, MotionModeNames, count))
                {
                    tuning.mode = static_cast<MotionMode>(mode);
                    edited = true;
                }
                if (hair && tuning.mode == MotionMode::Auto)
                { ImGui::TextWrapped("Auto skips keyed chains. Choose Replace to simulate them."); }
                ImGui::BeginDisabled(tuning.mode == MotionMode::Animation);
                Property("Weight");
                edited |= ImGui::SliderFloat("##Weight", &tuning.weight, 0.f, 1.f, "%.2f", clamp);
                if (dense)
                {
                    ImGui::EndDisabled();
                    ImGui::EndDisabled();
                    ImGui::EndTable();
                    ImGui::TreePop();
                    return edited;
                }
                Property("Frequency");
                edited |= ImGui::DragFloat("##Frequency", &tuning.frequency, .05f, .1f, 30.f, "%.2f Hz", clamp);
                Property("Damping");
                edited |= ImGui::DragFloat("##Damping", &tuning.damping, .01f, 0.f, 2.f, "%.2f", clamp);
                Property("Inertia");
                edited |= ImGui::DragFloat("##Gain", &tuning.gain, .01f, 0.f, 3.f, "%.2f", clamp);
                if (kind == TuningKind::Chain)
                {
                    Property("Swing limit");
                    float degrees = glm::degrees(tuning.limits.x);
                    if (ImGui::DragFloat("##Cone", &degrees, .25f, .01f, glm::degrees(1.5f), "%.2f deg", clamp))
                    {
                        tuning.limits.x = (std::min)(1.5f, glm::radians(degrees));
                        edited = true;
                    }
                    Property("Radius");
                    float radius = tuning.limits.y * 1000.f;
                    if (ImGui::DragFloat("##Radius", &radius, .1f, .1f, 1500.f, "%.1f mm", clamp))
                    {
                        tuning.limits.y = radius / 1000.f;
                        edited = true;
                    }
                    if (hair && hair->solver != HairSolver::Legacy) { edited |= DrawHairParameters(*hair); }
                }
                else
                {
                    Property("Limits (mm)", kind == TuningKind::Train ?
                             "Displacement, collision thickness and inward displacement." :
                             "Maximum displacement along the long, side and forward axes.");
                    glm::vec3 limits = tuning.limits * 1000.f;
                    if (ImGui::DragFloat3("##Limits", &limits.x, .1f, .1f, 1500.f, "%.1f", clamp))
                    {
                        tuning.limits = limits / 1000.f;
                        edited = true;
                    }
                }
                ImGui::EndDisabled();
                ImGui::EndDisabled();
                ImGui::EndTable();
            }
            ImGui::TreePop();
            return edited;
        }

        // Binding a new simulation mesh is expensive. Keep the drag local until
        // release so it produces one undo entry and one solver/cache invalidation.
        bool ClothDrag(const char* id, float& value, float low, float high, float scale, float step, const char* format)
        {
            const ImGuiID key = ImGui::GetID(id);
            auto* storage = ImGui::GetStateStorage();
            float display = ImGui::GetActiveID() == key ? storage->GetFloat(key, value * scale) : value * scale;
            const bool changed = ImGui::DragFloat(id, &display, step, low * scale, high * scale, format,
                                                  ImGuiSliderFlags_AlwaysClamp);
            if (changed || ImGui::IsItemActivated()) { storage->SetFloat(key, display); }
            if (!ImGui::IsItemDeactivatedAfterEdit()) { return false; }
            const float next = std::clamp(storage->GetFloat(key, value * scale) / scale, low, high);
            if (!std::isfinite(next) || next == value) { return false; }
            value = next;
            return true;
        }

        // Thickness and friction still use the fabric's defaults and sparse
        // override map. Give each field exactly one editor and reset action.
        bool ContactProperty(const ClothProperty& field)
        {
            return field.field == &ClothProperties::thickness || field.field == &ClothProperties::friction;
        }

        void DrawMaterialFields(SecondaryMotionSettings& settings, const SectionPhysicsProfile& profile,
                                bool separateCollision, bool collision)
        {
            auto& overrides = settings.clothOverrides;
            struct Display { const char* label; float scale, step; const char* format; };
            constexpr Display display[] = {
                {"Density", 1000.f, 1.f, "%.1f g/m2"},
                {"Warp", 1.f, 5.f, "%.1f N/m"},
                {"Weft", 1.f, 5.f, "%.1f N/m"},
                {"Shear", 1.f, 1.f, "%.1f N/m"},
                {"Bending", 1.e6f, 1.f, "%.1f uN m"},
                {"Buckling", 1.f, .01f, "%.2f"},
                {"Damping", 1.f, .05f, "%.2f /s"},
                {"Thickness", 1000.f, .1f, "%.2f mm"},
                {"Friction", 1.f, .01f, "%.2f"},
                {"Follow frequency", 1.f, .05f, "%.2f Hz"},
                {"Inertia", 1.f, .01f, "%.2f"},
                {"Gravity scale", 1.f, .01f, "%.2f"},
                {"Live travel", 1000.f, 1.f, "%.1f mm"},
                {"Baked travel", 1000.f, 1.f, "%.1f mm"},
                {"Floor", 1000.f, 1.f, "%.1f mm"},
                {"Motion airflow", 1.f, .01f, "%.2f x"},
                {"Fold support", 1.f, .01f, "%.2f"}
            };
            static_assert(IM_ARRAYSIZE(display) == IM_ARRAYSIZE(ClothFields));
            for (unsigned i = 0; i < IM_ARRAYSIZE(display); ++i)
            {
                const auto& field = ClothFields[i];
                if (separateCollision && ContactProperty(field) != collision) { continue; }
                if (field.field == &ClothProperties::limit && settings.garment == GarmentMode::Baked) { continue; }
                if (field.field == &ClothProperties::bakedLimit && settings.garment != GarmentMode::Baked) { continue; }
                const auto& ui = display[i];
                const float preset = profile.defaults.*field.field;
                float value = profile.material.*field.field;
                ImGui::PushID(field.key);
                if (collision && field.field == &ClothProperties::thickness)
                { Property("Collision Thickness", "Contact gap for this panel. Painted thickness overrides this value locally."); }
                else if (collision)
                { Property("Friction", "Resistance to sliding at a contact. Zero allows free sliding."); }
                else if (field.field == &ClothProperties::motionAir)
                { Property(ui.label, "Scale the airflow inferred from sliding ground contacts in in-place locomotion. Zero disables it."); }
                else if (field.field == &ClothProperties::foldSupport)
                { Property(ui.label, "Resist collapse towards the nearest attachment when the cloth folds onto itself. Zero disables support."); }
                else { Property(ui.label); }
                const bool custom = overrides.count(field.key) != 0;
                if (custom) { ImGui::SetNextItemWidth(-ImGui::CalcTextSize("Reset").x - ImGui::GetStyle().ItemSpacing.x -
                                                      2.f * ImGui::GetStyle().FramePadding.x); }
                if (ClothDrag("##Value", value, field.low, field.high, ui.scale, ui.step, ui.format))
                {
                    if (value == preset) { overrides.erase(field.key); }
                    else { overrides[field.key] = value; }
                }
                if (custom)
                {
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Reset")) { overrides.erase(field.key); }
                    ImGui::SetItemTooltip(ui.format, preset * ui.scale);
                }
                ImGui::PopID();
            }
        }

        void DrawFabricProperties(SecondaryMotionSettings& settings, const SectionPhysicsProfile& profile,
                                  const std::string& filter, bool separateCollision)
        {
            const auto shown = [separateCollision](const ClothProperty& field) {
                return !separateCollision || !ContactProperty(field);
            };
            bool custom = false;
            for (const auto& field : ClothFields) { custom |= shown(field) && settings.clothOverrides.count(field.key); }
            Property("Fabric properties", "Drag to edit this section or Ctrl-click to type. "
                                          "Changes apply on release. Overrides stay in effect when switching fabrics.");
            if (!filter.empty() && (Matches("Fabric properties Density Warp Weft Shear Bending Buckling "
                                            "Follow Gravity Travel Floor Damping Inertia Motion airflow Fold support", filter) ||
                                    (!separateCollision && Matches("Thickness Friction", filter))))
            {
                ImGui::SetNextItemStorageID(ImGui::GetID("##FilteredFabric"));
                ImGui::SetNextItemOpen(true, ImGuiCond_Once);
            }
            if (!ImGui::TreeNodeEx("##FabricProperties", ImGuiTreeNodeFlags_NoTreePushOnOpen |
                ImGuiTreeNodeFlags_SpanAvailWidth, custom ? "Custom material" : "Material defaults")) { return; }
            DrawMaterialFields(settings, profile, separateCollision, false);
            if (custom)
            {
                Property("Defaults");
                if (ImGui::SmallButton("Reset fabric properties"))
                {
                    for (const auto& field : ClothFields) { if (shown(field)) { settings.clothOverrides.erase(field.key); } }
                }
            }
        }

        void DrawCollisionTarget(ClothCollisionSettings& collision, const MeshAssetInfo& info,
                                 const SectionPhysicsProfile& profile, const MeshAsset* model)
        {
            constexpr uint32 preset = MeshComponent::AllSections;
            uint32 body = preset;
            for (const auto& part : profile.sections)
            { if (part.role == ClothRole::Collider) { body = part.surface; break; } }
            const auto label = [&](uint32 index) {
                std::string text = "#" + std::to_string(index) + "  ";
                if (index >= info.sectionSlots.size()) { return text + "(missing)"; }
                const auto slot = info.sectionSlots[index];
                if (slot < info.slots.size() && !info.slots[slot].name.empty()) { return text + info.slots[slot].name; }
                return text + SectionName(info, index);
            };
            const std::string automatic = body == preset ? "Preset" : "Preset   " + label(body);
            const auto preview = collision.target == preset ? automatic : label(collision.target);
            Property("Collision Target", "Preset uses the configured body region. A chosen mesh section uses its whole "
                                         "surface. Choose a skinned surface with outward normals.");
            if (!ImGui::BeginCombo("##CollisionTarget", preview.c_str()))
            {
                ImGui::SetItemTooltip("%s", preview.c_str());
                return;
            }
            const auto choice = [&](uint32 index, const std::string& name) {
                const bool active = collision.target == index;
                if (ImGui::Selectable(name.c_str(), active)) { collision.target = index; }
                if (active) { ImGui::SetItemDefaultFocus(); }
            };
            choice(preset, automatic);
            for (uint32 i = 0; i < info.sectionSlots.size(); ++i)
            {
                const auto* part = FindClothSection(&profile, info, i);
                if (part && (part->role != ClothRole::Collider || part->outline == i)) { continue; }
                if (model && (i >= model->sections.size() || model->sections[i].outlineOnly ||
                              !model->sections[i].vertexCount || PaintSurfaces(model, i, part).outline == i)) { continue; }
                choice(i, label(i));
            }
            ImGui::EndCombo();
        }

        void DrawCollisionSettings(SecondaryMotionSettings& settings, const SectionPhysicsProfile& profile,
                                   const MeshAssetInfo& info, const SkeletalMeshComponent& mesh,
                                   const InspectorAssets& assets, uint32 section, const std::string& filter)
        {
            auto& contact = settings.collision;
            Property("Collision Settings", "Edit contacts for this cloth section. Numeric edits apply on release. "
                                           "Changed solver inputs require a new bake in Baked mode.");
            if (!filter.empty() && Matches("Collision Settings Collision Target Collision Thickness Friction "
                                           "Continuous Collision Self Collision Collision Iterations "
                                           "Penetration Recovery Recovery Distance Collision Debug Reset collision", filter))
            {
                ImGui::SetNextItemStorageID(ImGui::GetID("##FilteredCollision"));
                ImGui::SetNextItemOpen(true, ImGuiCond_Once);
            }
            const bool custom = !(contact == ClothCollisionSettings{}) ||
                                settings.clothOverrides.count("thickness") || settings.clothOverrides.count("friction");
            if (!ImGui::TreeNodeEx("##CollisionSettings", ImGuiTreeNodeFlags_NoTreePushOnOpen |
                ImGuiTreeNodeFlags_SpanAvailWidth, "%s%s", custom ? "Custom contacts" : "Default contacts",
                settings.collisionDebug ? "   /   Debug on" : "")) { return; }

            const auto& meshes = assets.world->GetAssetManager().GetMeshes();
            const auto it = meshes.find(mesh.asset);
            DrawCollisionTarget(contact, info, profile, it == meshes.end() ? nullptr : &it->second);
            DrawMaterialFields(settings, profile, true, true);
            Property("Continuous Collision", "Test the path of moving surfaces between steps to catch fast crossings.");
            ImGui::Checkbox("##ContinuousCollision", &contact.continuous);
            Property("Self Collision", "Resolve contacts between cloth surfaces in this simulation.");
            ImGui::Checkbox("##SelfCollision", &contact.selfCollision);
            Property("Collision Iterations", "More passes help difficult contacts at a higher cost.");
            float steps = static_cast<float>(contact.iterations);
            if (ClothDrag("##CollisionIterations", steps, 1.f, 32.f, 1.f, 1.f, "%.0f"))
            { contact.iterations = static_cast<uint32>(std::lround(steps)); }
            Property("Penetration Recovery", "Strength of the separation correction. Zero turns recovery off.");
            ClothDrag("##PenetrationRecovery", contact.recovery, 0.f, 1.f, 1.f, .01f, "%.2f");
            Property("Recovery Distance", "Allow extra travel on the render surface to resolve penetration. "
                                          "Auto uses the local bind geometry. Painted limits and custom travel still win.");
            const bool baked = settings.garment == GarmentMode::Baked;
            const bool capped = settings.clothOverrides.count(baked ? "bakedLimit" : "limit") != 0;
            ImGui::BeginDisabled(capped);
            bool automatic = contact.distance < 0.f;
            if (ImGui::Checkbox("Auto##Recovery", &automatic)) { contact.distance = automatic ? -1.f : 0.f; }
            if (!automatic)
            {
                if (ImGui::GetContentRegionAvail().x > ImGui::GetFontSize() * 12.f) { ImGui::SameLine(); }
                ImGui::SetNextItemWidth(-1.f);
                ClothDrag("##RecoveryDistance", contact.distance, 0.f, .48f, 1000.f, .5f, "%.1f mm");
            }
            ImGui::EndDisabled();
            if (capped)
            { ImGui::TextWrapped("Reset %s travel in Fabric properties to allow extra recovery.", baked ? "Baked" : "Live"); }
            Property("Collision Debug", "Show the selected actor's cloth samples in the scene viewport. "
                                        "Hover a marker for its depth and section. Includes points behind the surface.");
            if (ImGui::Checkbox("##CollisionDebug", &settings.collisionDebug) && settings.collisionDebug && assets.selectMeshSection)
            { assets.selectMeshSection(section); }
            if (custom || settings.collisionDebug)
            {
                Property("Defaults");
                if (ImGui::SmallButton("Reset collision"))
                {
                    contact = {};
                    settings.collisionDebug = false;
                    for (const auto& field : ClothFields)
                    { if (ContactProperty(field)) { settings.clothOverrides.erase(field.key); } }
                }
            }
        }

        void DrawPreset(SecondaryMotionSettings& settings, const SkeletalMeshComponent& mesh, const InspectorAssets& assets)
        {
            const auto assign = [&](const std::string& key) {
                if (settings.asset == key) { return; }
                settings.asset = key;
                settings.clothSections.clear();
                settings.clothPaint.clear();
                settings.clothOverrides.clear();
                settings.collision = {};
                settings.collisionDebug = false;
                settings.enabled = !key.empty() || settings.chainDynamics || settings.HasSoftPaint();
            };
            Property("Preset", "Choose or drop a .secondarymotion file. Selecting a preset enables the simulation.");
            const auto label = settings.asset.empty() ? "None" : std::filesystem::u8path(settings.asset).stem().u8string();
            if (ImGui::BeginCombo("##MotionPreset", label.c_str()))
            {
                if (ImGui::Selectable("None", settings.asset.empty())) { assign({}); }
                if (assets.selection.listMotionPresets)
                {
                    for (const auto& path : assets.selection.listMotionPresets())
                    {
                        const auto key = path.generic_u8string();
                        if (ImGui::Selectable(key.c_str(), settings.asset == key)) { assign(key); }
                    }
                }
                ImGui::EndCombo();
            }
            const auto dropped = AcceptAssetDrop(MotionPresetPayloadType);
            if (!dropped.empty()) { assign(dropped); }
            if (settings.asset.empty() && assets.selection.listMotionPresets)
            {
                auto expected = std::filesystem::u8path(mesh.asset);
                expected.replace_extension(AssetFileExtensions::SecondaryMotion);
                const auto& choices = assets.selection.listMotionPresets();
                if (std::find(choices.begin(), choices.end(), expected) != choices.end())
                {
                    Property("Quick setup");
                    if (ImGui::Button("Use matching preset", {-1.f, 0.f})) { assign(expected.generic_u8string()); }
                }
            }
        }

        void DrawGarmentSettings(SecondaryMotionSettings& settings)
        {
            Property("Garment", "Proxy keeps the original skirt bones and low resolution train.\n"
                                 "Realtime uses GPU VBD at Near quality. Baked uses a per-clip offline cache at any quality.\n"
                                 "Dense cloth requires compatible garment panels and body geometry.");
            const auto choose = [](const char* id, auto& setting, const auto& names)
            {
                const auto previous = setting;
                if (ImGui::BeginCombo(id, names[static_cast<unsigned>(setting)]))
                {
                    for (unsigned i = 0; i < IM_ARRAYSIZE(names); ++i)
                    {
                        const bool selected = i == static_cast<unsigned>(setting);
                        if (ImGui::Selectable(names[i], selected)) { setting = static_cast<decltype(previous)>(i); }
                        if (selected) { ImGui::SetItemDefaultFocus(); }
                    }
                    ImGui::EndCombo();
                }
                return previous != setting;
            };
            if (choose("##Garment", settings.garment, GarmentModeNames))
            {
                if (settings.garment == GarmentMode::Realtime) { settings.quality = MotionQuality::Near; }
            }
            if (settings.garment != GarmentMode::Proxy)
            {
                Property("Garment drive", "Groups keeps the individual Skirt and Dress train settings (Blend layers physics on the clip).\n"
                                          "Replace removes authored cloth tracks while retaining body and waist motion.\n"
                                          "Requires a compatible preset. In Baked mode, bake a cache for the selected drive.");
                choose("##GarmentDrive", settings.garmentDrive, GarmentDriveNames);
                Property("Fabric", "Material for the selected section. Changing it requires a new bake.");
                choose("##Fabric", settings.fabric, GarmentFabricNames);
            }
        }

        void DrawGarmentStatus(World& world, SceneEntity entity, uint32 section, const SecondaryMotionSettings& settings)
        {
            const auto info = world.GetGarmentStatus(entity, section);
            Property("Cloth status", "Live timing includes skin sampling, dispatch and readback for one simulation step.");
            ImGui::TextWrapped("%s", info.message.c_str());
            if (info.vertices)
            {
                ImGui::TextDisabled("%u vertices   %u faces   %u body faces", info.vertices, info.triangles, info.bodyTriangles);
                if (info.replacedClothTracks)
                { ImGui::TextDisabled("Replaced %u authored cloth tracks", info.replacedClothTracks); }
                if (info.ready && settings.garment == GarmentMode::Realtime)
                {
                    ImGui::TextDisabled("%.2f ms / step   %.1f mm peak", info.stepMs, info.peakMm);
                    ImGui::TextDisabled("Body contacts %u   Self contacts %u", info.stats.bodyContacts, info.stats.selfContacts);
                }
            }
            if (!info.cache.empty())
            {
                Property("Clip cache", "Bakes the entire local-space animation in the background. The previous cache stays active until success.\n"
                                       "Changing solver inputs or leaving the scene stops the job.");
                if (info.baking)
                {
                    ImGui::ProgressBar(float(info.completed) / float(info.frames), {-1.f,0.f});
                    if (ImGui::Button("Cancel bake")) { world.CancelGarmentBake(entity, section); }
                }
                else if (ImGui::Button(info.ready ? "Rebake clip" : "Bake clip"))
                {
                    std::string failure;
                    if (!world.BakeGarment(entity, failure, section)) { MIKU_CORE_WARN("Cloth: {}", failure); }
                }
                ImGui::SetItemTooltip("%s", info.cache.u8string().c_str());
                if (info.ready) { ImGui::SameLine(); ImGui::TextDisabled("%u samples", info.frames); }
            }
        }

        void DrawPanelProperties(SecondaryMotionSettings& settings, const ClothSectionInfo& panel)
        {
            auto& sections = settings.clothSections;
            const auto found = sections.find(panel.surface);
            auto tuning = found == sections.end() ? panel.defaults : found->second;
            Property("Pin width", "Fixed band measured down from each panel's top edge.");
            bool changed = ClothDrag("##PinWidth", tuning.pin, 0.f, (std::max)(0.f, tuning.free - .0001f),
                                     1000.f, .5f, "%.1f mm");
            Property("Free at", "Distance from the top where the panel reaches its full mobility.");
            changed |= ClothDrag("##FreeAt", tuning.free, (std::min)(2.f, tuning.pin + .0001f), 2.f, 1000.f, 1.f, "%.1f mm");
            Property("Mobility", "Scale how far this section can travel from the skinned target.");
            changed |= ClothDrag("##Mobility", tuning.mobility, 0.f, 1.f, 1.f, .01f, "%.2f");
            Property("Follow", "Scale the return frequency. In Replace, fully free points have no tracking spring.");
            changed |= ClothDrag("##Follow", tuning.follow, 0.f, 4.f, 1.f, .01f, "%.2f x");
            if (changed && ValidClothSectionTuning(tuning))
            {
                if (tuning == panel.defaults) { sections.erase(panel.surface); }
                else { sections[panel.surface] = tuning; }
            }
            if (sections.count(panel.surface))
            {
                Property("Panel defaults");
                if (ImGui::SmallButton("Reset panel")) { sections.erase(panel.surface); }
            }
        }

        void DrawDebug(const SkeletalMeshComponent& mesh, const SecondaryMotionSettings& settings, uint32 section,
                       const SecondaryMotionDebug* info, const MotionResponseHistory* response)
        {
            Property("Diagnostics");
            if (!info) { ImGui::TextDisabled("No simulated pose available"); return; }
            const auto* solver = MotionSolverNames[static_cast<unsigned>(settings.solver)];
            const auto* quality = MotionQualityNames[static_cast<unsigned>(info->quality)];
            const float errorPercent = 100.f * info->tissueVolumeError;
            ImGui::TextWrapped("%s / %s  |  %u/%u chains, %u springs  |  %.3f ms", solver, quality,
                               info->simulatedChains, info->activeChains, info->activeSprings, info->solveMs);
            if (settings.solver != MotionSolver::Legacy)
            {
                if (info->tissueTets)
                {
                    ImGui::TextWrapped("Tissue %u tetrahedra  |  Volume error %.3f%%  |  %u contacts",
                                       info->tissueTets, errorPercent, info->tissueContacts);
                }
                else { ImGui::TextDisabled("No active tissue elements"); }
            }
            if (info->skirtColumns || info->trainNodes)
            {
                ImGui::TextWrapped("Skirt %u columns, %u iterations  |  Train %u nodes, blend %.2f",
                    info->skirtColumns, info->skirtIterations, info->trainNodes, info->blend * info->nearBlend);
            }
            if (ImGui::SmallButton("Log sample"))
            {
                MIKU_CORE_INFO("Section #{} motion {} [{}] step {}  {} / {}  {:.3f} ms  "
                               "{} tetrahedra, {:.3f}% volume error, {} contacts  "
                               "{}/{} chains, {} springs, {} skirt columns, {} train nodes",
                               section, mesh.asset, mesh.animationClip, info->steps, solver, quality,
                               info->solveMs, info->tissueTets, errorPercent, info->tissueContacts,
                               info->simulatedChains, info->activeChains, info->activeSprings,
                               info->skirtColumns, info->trainNodes);
            }
            ImGui::SetItemTooltip("Write the current solver statistics to the Output Log.");
            if (response && !response->samples.empty())
            {
                ImGui::TextDisabled("Vertical offset (mm)   /   2 s");
                DrawResponsePlot(*response, "Chest", 0);
                DrawResponsePlot(*response, "Thigh", 2);
            }
            if (!info->groups.empty() && ImGui::TreeNode("Motion tracks"))
            {
                for (const auto& name : info->groups) { ImGui::TextWrapped("%s", name.c_str()); }
                ImGui::TreePop();
            }
        }

        SectionPair AssignedPair(const World& world, const MeshAssetInfo& info, const SkeletalMeshComponent& mesh,
                                 uint32 section, const std::string& preset)
        {
            // Resolve the new preset's pair before creating an override. The disabled
            // loader only reads metadata, so assigning from the outline needs no trial solver.
            const auto& meshes = world.GetAssetManager().GetMeshes();
            const auto model = meshes.find(mesh.asset);
            if (model == meshes.end()) { return ResolvePair(mesh, section, {section, MeshComponent::AllSections}); }
            SecondaryMotionSettings probe;
            probe.asset = preset;
            SecondaryMotionDebug ignored;
            SecondaryMotionBinding binding;
            binding.Load(model->second, probe, {}, nullptr, ignored);
            return ResolvePair(mesh, section, PaintSurfaces(&model->second, section, FindClothSection(&binding.profile, info, section)));
        }

        SectionPair SectionSurfaces(const InspectorAssets& assets, const SkeletalMeshComponent& mesh,
                                    uint32 section, const ClothSectionInfo* panel)
        {
            if (!assets.world) { return PaintSurfaces(nullptr, section, panel); }
            const auto& meshes = assets.world->GetAssetManager().GetMeshes();
            const auto model = meshes.find(mesh.asset);
            return PaintSurfaces(model == meshes.end() ? nullptr : &model->second, section, panel);
        }

        void DrawSectionWeight(SkeletalMeshComponent& mesh, uint32 section, const SectionPair& pair, bool& edited)
        {
            const auto it = mesh.sectionMotionWeights.find(section);
            float weight = it == mesh.sectionMotionWeights.end() ? 1.f : it->second;
            Property("Physics weight", "Blend the final section between the authored and simulated pose without rebaking.");
            ImGui::BeginDisabled(mesh.animationOnlySections.count(section) != 0);
            if (ImGui::SliderFloat("##SectionPhysicsWeight", &weight, 0.f, 1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp))
            {
                pair.Each([&](uint32 index) {
                    if (weight == 1.f) { mesh.sectionMotionWeights.erase(index); }
                    else { mesh.sectionMotionWeights[index] = weight; }
                });
                edited = true;
            }
            ImGui::EndDisabled();
        }

        bool DrawLink(SkeletalMeshComponent& mesh, uint32 section, SectionPair candidate, SectionPair pair)
        {
            bool linked = pair.outline != MeshComponent::AllSections;
            if (!linked)
            {
                if (candidate.outline == MeshComponent::AllSections) { return false; }
                pair = candidate;
                // Don't offer a new link if the other end belongs to a different existing pair.
                const auto other = section == pair.surface ? pair.outline : pair.surface;
                const auto entry = mesh.sectionPhysics.find(other);
                if (mesh.PhysicsSurface(other) != other ||
                    (entry != mesh.sectionPhysics.end() && entry->second.outline != MeshComponent::AllSections))
                { return false; }
            }
            Property("Link outline", "Unlink to edit each section independently. Linking shares motion source, weight and tuning.");
            const bool changed = ImGui::Checkbox("##LinkOutline", &linked);
            ImGui::SameLine();
            ImGui::TextWrapped("#%u surface / #%u outline", pair.surface, pair.outline);
            if (changed && !linked)
            {
                const auto settings = mesh.PhysicsSettings(section);
                pair.Each([&](uint32 index) { mesh.sectionPhysics[index] = {settings, MeshComponent::AllSections}; });
                return true;
            }

            const auto weight = [&](uint32 index) {
                const auto it = mesh.sectionMotionWeights.find(index);
                return it == mesh.sectionMotionWeights.end() ? 1.f : it->second;
            };
            bool apply = changed;
            if (changed && (!(mesh.PhysicsSettings(pair.surface) == mesh.PhysicsSettings(pair.outline)) ||
                mesh.animationOnlySections.count(pair.surface) != mesh.animationOnlySections.count(pair.outline) ||
                weight(pair.surface) != weight(pair.outline)))
            {
                ImGui::OpenPopup("Link settings");
                apply = false;
            }
            if (ImGui::BeginPopup("Link settings"))
            {
                ImGui::Text("Use section #%u's settings, weight and motion source for both sections?", section);
                if (ImGui::Button("Use this section")) { apply = true; ImGui::CloseCurrentPopup(); }
                ImGui::SameLine();
                if (ImGui::Button("Cancel")) { ImGui::CloseCurrentPopup(); }
                ImGui::EndPopup();
            }
            if (!apply) { return false; }
            const auto selected = mesh.PhysicsSettings(section);
            const bool animation = mesh.animationOnlySections.count(section) != 0;
            const auto value = weight(section);
            mesh.sectionPhysics.erase(pair.outline);
            mesh.sectionPhysics[pair.surface] = {selected, pair.outline};
            pair.Each([&](uint32 index) {
                if (animation) { mesh.animationOnlySections.insert(index); }
                else { mesh.animationOnlySections.erase(index); }
                if (value == 1.f) { mesh.sectionMotionWeights.erase(index); }
                else { mesh.sectionMotionWeights[index] = value; }
            });
            return true;
        }

        bool DrawInheritance(bool custom)
        {
            Property("Section physics", "Editing creates settings for this section. Reset keeps the motion source and physics weight.");
            const auto width = ImGui::GetContentRegionAvail().x;
            ImGui::TextDisabled("%s", custom ? "Custom" : "Inherited");
            if (width > ImGui::CalcTextSize("Inherited  Reset to inherited").x + 2.f * ImGui::GetStyle().FramePadding.x)
            { ImGui::SameLine(); }
            ImGui::BeginDisabled(!custom);
            const bool reset = ImGui::SmallButton("Reset to inherited");
            ImGui::EndDisabled();
            return reset;
        }

        void DrawPanelRole(const SectionPhysicsProfile& profile, const ClothSectionInfo& panel,
                           SecondaryMotionSettings& settings)
        {
            Property("Cloth role");
            if (panel.role == ClothRole::Collider) { ImGui::TextWrapped("Skinned body collider"); return; }
            if (panel.role == ClothRole::Ornament) { ImGui::TextWrapped("Rigid attachment to nearby cloth panels"); return; }
            const bool skirt = panel.role == ClothRole::Skirt;
            const bool bound = skirt ? profile.skirtBound : profile.trainBound;
            const bool dense = settings.garment != GarmentMode::Proxy;
            ImGui::TextWrapped("%s  /  %s", skirt ? "Skirt" : "Train", !dense ? "Proxy" : bound ? "Bound" : "Inactive");
            if (!bound && dense && settings.garmentDrive == GarmentDrive::Groups && profile.error.empty())
            {
                if (ImGui::SmallButton("Enable blend"))
                {
                    auto& part = skirt ? settings.skirt : settings.train;
                    part.enabled = true;
                    part.mode = MotionMode::Blend;
                    if (part.weight == 0.f) { part.weight = 1.f; }
                }
                ImGui::SetItemTooltip("Enable this group and layer cloth on the clip, including keyed tracks.");
            }
            if (dense && profile.error.empty()) { DrawPanelProperties(settings, panel); }
        }

        void DrawSimulation(SecondaryMotionSettings& settings, const SkeletalMeshComponent& mesh, const MeshAssetInfo& info,
                            const InspectorAssets& assets, SceneEntity entity, uint32 section, const std::string& filter,
                            const SectionPhysicsProfile* profile, const ClothSectionInfo* panel,
                            const MotionResponseHistory* response)
        {
            const bool follower = assets.world && assets.world->GetPoseSource(entity) != entity;
            if (!follower) { DrawPreset(settings, mesh, assets); }
            if (settings.asset != mesh.PhysicsSettings(section).asset) { return; }
            Property("Simulation");
            ImGui::BeginDisabled(settings.asset.empty() && !settings.chainDynamics && !settings.HasSoftPaint());
            ImGui::Checkbox("##MotionEnabled", &settings.enabled);
            ImGui::EndDisabled();

            const auto layer = settings.physicsPaint.find(SectionSurfaces(assets, mesh, section, panel).surface);
            const bool paintedBody = layer != settings.physicsPaint.end() && layer->second.kind == PhysicsKind::SoftBody;
            const bool chain = ChainSlot(info, section) || (panel && panel->role == ClothRole::Skirt) ||
                               (layer != settings.physicsPaint.end() && layer->second.kind == PhysicsKind::Chain);
            if (chain)
            {
                Property("Chain dynamics", "Simulate connected rigid links on this section. Paint weights to adjust individual links.");
                if (ImGui::Checkbox("##ChainDynamics", &settings.chainDynamics))
                {
                    if (settings.chainDynamics) { settings.enabled = true; }
                    else if (settings.asset.empty() && !settings.HasSoftPaint()) { settings.enabled = false; }
                }
            }
            if (follower)
            {
                Property("Binding");
                ImGui::TextWrapped("%s", chain ? "Links follow the parent pose. Their simulation and painted weights belong to this mesh." :
                                                 "This section follows the parent pose.");
                return;
            }
            const unsigned groups = profile && section < profile->groups.size() ? profile->groups[section] : 0;
            const bool unbound = !groups && (!panel || panel->role == ClothRole::Collider) && !chain && !paintedBody;
            const bool hair = unbound || (groups & SectionPhysicsProfile::Hair);
            const bool masked = paintedBody && !layer->second.mask.empty();
            const bool chest = !masked && (unbound || (groups & SectionPhysicsProfile::Chest));
            const bool thigh = !masked && (unbound || (groups & SectionPhysicsProfile::Thigh));
            const bool garment = panel && panel->role != ClothRole::Collider;
            if (paintedBody)
            {
                Property("Binding");
                if (layer->second.mask.empty()) { ImGui::TextWrapped("Paint a mask to define the soft body."); }
                else { ImGui::TextWrapped("Soft body from the painted mask."); }
            }
            else if (unbound)
            {
                Property("Binding");
                if (settings.asset.empty()) { ImGui::TextWrapped("Choose a preset to apply these settings."); }
                else if (!settings.enabled) { ImGui::TextWrapped("Simulation is off. Settings are saved for this section."); }
                else if (profile && !profile->error.empty()) { ImGui::TextWrapped("%s", profile->error.c_str()); }
                else { ImGui::TextWrapped("No active binding. Settings apply when a preset targets this section."); }
            }

            if (!hair || chest || thigh || garment || paintedBody) { DrawSolver(settings.solver, masked); }
            if ((groups & (SectionPhysicsProfile::Chest | SectionPhysicsProfile::Thigh)) && !masked)
            {
                Property("Fitted tissue", "Fit a volume to enabled chest and thigh regions. Close-fitting garments and "
                         "trim follow the body surface. Edit Chest on the body to tune the shared response. "
                         "Changing Chest on a garment overrides it for that section.");
                if (ImGui::Checkbox("##FittedTissue", &settings.fittedTissue) && settings.fittedTissue)
                {
                    if (settings.solver == MotionSolver::Legacy) { settings.solver = MotionSolver::XPBD; }
                    settings.enabled = true;
                }
                ImGui::SameLine();
                ImGui::TextWrapped("%s", settings.fittedTissue && settings.solver == MotionSolver::Legacy ?
                                          "Choose XPBD or VBD for volume simulation." : "Uses enabled tissue groups");
            }
            if (garment || unbound) { DrawGarmentSettings(settings); }
            const bool dense = settings.garment != GarmentMode::Proxy;
            if ((garment || unbound) && dense && profile && profile->error.empty() && !profile->sections.empty())
            {
                const bool cloth = panel && (panel->role == ClothRole::Skirt || panel->role == ClothRole::Train);
                DrawFabricProperties(settings, *profile, filter, cloth);
                if (cloth) { DrawCollisionSettings(settings, *profile, info, mesh, assets, section, filter); }
            }
            if (garment && dense && settings.enabled && settings == mesh.PhysicsSettings(section))
            { DrawGarmentStatus(*assets.world, entity, section, settings); }
            Property("Quality", "Auto follows camera distance. Near enables live dense cloth. Far returns to animation.");
            int level = static_cast<int>(settings.quality);
            if (ImGui::Combo("##Quality", &level, MotionQualityNames, IM_ARRAYSIZE(MotionQualityNames)))
            { settings.quality = static_cast<MotionQuality>(level); }
            Property("Debug overlay", "Select this section in Details. Orange marks a hit or a limit.");
            if (ImGui::Checkbox("##MotionDebug", &settings.debug) && settings.debug && assets.selectMeshSection)
            { assets.selectMeshSection(section); }

            const bool grouped = !dense || settings.garmentDrive == GarmentDrive::Groups;
            const bool skirt = (unbound && grouped) || (!dense && (groups & SectionPhysicsProfile::Skirt)) ||
                               (grouped && panel && panel->role == ClothRole::Skirt);
            const bool train = grouped && (unbound || (panel && panel->role == ClothRole::Train));
            const SecondaryMotionSettings defaults;
            if (chest || thigh)
            {
                Property("Body response", "Tune the linked body groups while keeping their modes, weights and enabled state.");
                DrawResponse("##BodyResponse", "Soft", chest ? &settings.chest : nullptr, thigh ? &settings.thigh : nullptr,
                    defaults.chest, defaults.thigh,
                    {4.2f, .16f, .82f, {.024f, .010f, .014f}}, {5.2f, .36f, .95f, {.004f, .018f, .018f}});
            }
            if (!dense && (skirt || train))
            {
                Property("Cloth response", "Tune proxy cloth while keeping the mode, weight and enabled state.");
                DrawResponse("##ClothResponse", "Light", skirt ? &settings.skirt : nullptr, train ? &settings.train : nullptr,
                    defaults.skirt, defaults.train,
                    {2.45f, .45f, .77f, {.95f, .002f, .001f}}, {2.1f, .36f, 1.25f, {.13f, .008f, .025f}});
            }
            if (hair || chest || thigh || skirt || train)
            {
                Property("Motion groups");
                if (hair) { DrawTuning("Hair", settings.hair, TuningKind::Chain, filter, false, &settings.hairPhysics); }
                if (chest) { DrawTuning("Chest", settings.chest, TuningKind::Spring, filter); }
                if (thigh) { DrawTuning("Thigh", settings.thigh, TuningKind::Spring, filter); }
                if (skirt) { DrawTuning("Skirt", settings.skirt, TuningKind::Chain, filter, dense); }
                if (train) { DrawTuning("Dress train", settings.train, TuningKind::Train, filter, dense); }
            }
            if (hair && settings.enabled && settings.hair.enabled && settings.hair.mode != MotionMode::Animation &&
                settings.hairPhysics.solver != HairSolver::Legacy && assets.world && settings == mesh.PhysicsSettings(section))
            { DrawHairStatus(assets.world->GetHairStatus(entity, section)); }
            if (panel) { DrawPanelRole(*profile, *panel, settings); }

            Property("Reset");
            if (ImGui::SmallButton("Reset tuning"))
            {
                if (hair) { settings.hair = defaults.hair; settings.hairPhysics = defaults.hairPhysics; }
                if (chest) { settings.chest = defaults.chest; }
                if (thigh) { settings.thigh = defaults.thigh; }
                if (skirt || (panel && panel->role == ClothRole::Skirt)) { settings.skirt = defaults.skirt; }
                if (train || (panel && panel->role == ClothRole::Train)) { settings.train = defaults.train; }
                if (garment || unbound)
                {
                    if (panel) { settings.clothSections.erase(panel->surface); }
                    settings.clothOverrides.clear();
                    settings.collision = defaults.collision;
                    settings.collisionDebug = defaults.collisionDebug;
                    settings.garmentDrive = defaults.garmentDrive;
                }
                settings.quality = defaults.quality;
            }
            if (assets.world && !follower)
            {
                if (ImGui::GetContentRegionAvail().x > ImGui::GetFontSize() * 14.f) { ImGui::SameLine(); }
                if (ImGui::SmallButton("Reset motion"))
                {
                    assets.world->ResetSecondaryMotion(entity, section);
                    return;
                }
                ImGui::SetItemTooltip("Clear simulation history. Inherited sections share one simulation.");
                if (settings.enabled && settings.debug && settings == mesh.PhysicsSettings(section))
                { DrawDebug(mesh, settings, section, assets.world->GetSecondaryMotionDebug(entity, section), response); }
            }
        }
    }

    void SetSectionAnimationOnly(InspectorGroup<SkeletalMeshComponent>& group, const MeshAssetInfo& info,
                                 const InspectorAssets& assets, uint32 section, bool animationOnly)
    {
        const auto* profile = assets.world ? assets.world->GetSectionPhysicsProfile(group.targets.back(), section) : nullptr;
        auto& mesh = group.primary;
        const auto surfaces = SectionSurfaces(assets, mesh, section, FindClothSection(profile, info, section));
        ResolvePair(mesh, section, surfaces).Each([&](uint32 index) {
            if (animationOnly) { mesh.animationOnlySections.insert(index); }
            else { mesh.animationOnlySections.erase(index); }
        });
    }

    void DrawSectionPhysics(InspectorGroup<SkeletalMeshComponent>& group, const MeshAssetInfo& info,
                            const InspectorAssets& assets, uint32 section, const SectionMotionHistory& history)
    {
        auto& mesh = group.primary;
        const auto entity = group.targets.back();
        const auto* profile = assets.world ? assets.world->GetSectionPhysicsProfile(entity, section) : nullptr;
        const auto* panel = FindClothSection(profile, info, section);
        const auto surfaces = SectionSurfaces(assets, mesh, section, panel);
        auto pair = ResolvePair(mesh, section, surfaces);
        const auto previous = mesh.PhysicsSurface(section);
        const bool custom = mesh.sectionPhysics.count(previous) != 0;
        DrawSectionWeight(mesh, section, pair, group.edited);
        if (DrawInheritance(custom))
        {
            mesh.sectionPhysics.erase(previous);
            group.edited = true;
            return;
        }
        if (DrawLink(mesh, section, surfaces, pair))
        {
            group.edited = true;
            return;
        }
        if (mesh.animationOnlySections.count(section))
        {
            Property("Motion");
            ImGui::TextWrapped("Animation only. Switch to Physics to use this section's settings.");
        }
        // Editing a draft leaves the inherited settings and every other surface untouched.
        // A read-only visit never creates an override or a scene history entry.
        auto settings = mesh.PhysicsSettings(section);
        const auto trace = history.find(custom ? previous : MeshComponent::AllSections);
        DrawSimulation(settings, mesh, info, assets, entity, section, group.filter, profile, panel,
                       trace == history.end() ? nullptr : &trace->second);
        const auto& original = mesh.PhysicsSettings(section);
        if (settings == original) { return; }
        if (assets.world && settings.asset != original.asset && !settings.asset.empty() &&
            pair.outline == MeshComponent::AllSections)
        { pair = AssignedPair(*assets.world, info, mesh, section, settings.asset); }
        if (custom && previous != pair.surface) { mesh.sectionPhysics.erase(previous); }
        mesh.sectionPhysics[pair.surface] = {std::move(settings), pair.outline};
        group.edited = true;
    }
}
