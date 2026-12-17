#include "MeshDetails.h"
#include "ShaderParameterDetails.h"
#include "Engine/AssetManagement/MeshAsset.h"
#include <map>

namespace MIKU::Inspector
{
    using MeshGroup = InspectorGroup<MeshComponent>;

    namespace
    {
        using DataFields = std::map<std::string, const ShaderParameter*>;

        void DrawCustomData(const DataFields& fields, ShaderParameterValues& values, bool& edited, const std::string& filter = {})
        {
            for (const auto& [name, field] : fields)
            {
                if (!Matches(name.c_str(), filter) && (!field || !Matches(field->GetDisplayName().c_str(), filter))) { continue; }
                if (!field)
                {
                    Property(name.c_str());
                    ImGui::TextDisabled("Conflicting types, defaults or ranges");
                    continue;
                }
                Property(field->GetDisplayName().c_str(), name.c_str());
                ImGui::PushID(name.c_str());
                const auto found = values.find(name);
                const bool overridden = found != values.end();
                auto value = overridden && found->second.type == field->defaultValue.type ? found->second : field->defaultValue;
                bool reset = false;
                if (DrawNumericParameter(*field, value, overridden, reset) || reset)
                {
                    if (reset) { values.erase(name); }
                    else { values.insert_or_assign(name, value); }
                    edited = true;
                }
                ImGui::PopID();
            }
        }

        struct AttributeUsage { size_t matched = 0, total = 0; };
        struct MeshInputs
        {
            DataFields fields;
            std::map<std::pair<std::string, uint32>, AttributeUsage> attributes;
        };

        MeshInputs CollectMeshInputs(const MeshComponent& mesh, const MeshAssetInfo* info, const InspectorAssets& assets,
                                     MeshInputKind scope)
        {
            MeshInputs inputs;
            if (!info || !assets.layouts) { return inputs; }
            const auto collect = [&](const std::string& shader, size_t section) {
                if (shader.empty()) { return; }
                const auto* layout = assets.layouts(shader);
                if (!layout) { return; }
                for (const auto& input : layout->inputs.fields)
                {
                    const auto& field = input.field;
                    if (input.kind != MeshInputKind::VertexAttribute)
                    {
                        if (input.kind != scope) { continue; }
                        if (mesh.particleEmitter && scope == MeshInputKind::InstanceData &&
                            field.name == ParticleEmitter::StateInput && field.defaultValue.type == ShaderParameterType::Float4)
                        { continue; }
                        const auto [prior, added] = inputs.fields.emplace(field.name, &field);
                        if (!added && prior->second && (prior->second->defaultValue != field.defaultValue ||
                                prior->second->range != field.range || prior->second->color != field.color))
                        { prior->second = nullptr; }
                        continue;
                    }
                    if (scope != MeshInputKind::PrimitiveData) { continue; }
                    const auto width = ShaderParameterComponents(field.defaultValue.type);
                    auto& use = inputs.attributes[{input.attribute, width}];
                    ++use.total;
                    if (section >= info->sectionAttributes.size()) { continue; }
                    const auto& streams = info->sectionAttributes[section];
                    const auto found = streams.find(input.attribute);
                    if (found != streams.end() && found->second == width) { ++use.matched; }
                }
            };
            // Count only sections whose effective shader requests the stream.
            for (size_t section = 0; section < info->sectionSlots.size(); ++section)
            {
                if (mesh.sectionIndex != MeshComponent::AllSections && mesh.sectionIndex != section) { continue; }
                const size_t slot = info->sectionSlots[section];
                if (slot >= info->slots.size()) { continue; }
                const auto& original = info->slots[slot];
                collect(ResolveSurfaceShader(original, mesh.FindSlotOverride(original.name)), section);
            }
            return inputs;
        }

        void SelectInstance(int& index, int count)
        {
            const auto label = "Instance " + std::to_string(index + 1) + " of " + std::to_string(count);
            ImGui::SetNextItemWidth(-1.f);
            ImGui::BeginDisabled(count <= 1);
            if (ImGui::BeginCombo("##ActiveInstance", label.c_str(), ImGuiComboFlags_HeightLarge))
            {
                ImGuiListClipper clipper;
                clipper.Begin(count);
                clipper.IncludeItemByIndex(index);
                while (clipper.Step())
                {
                    for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
                    {
                        const auto item = "Instance " + std::to_string(i + 1);
                        if (ImGui::Selectable(item.c_str(), i == index)) { index = i; }
                        if (i == index) { ImGui::SetItemDefaultFocus(); }
                    }
                }
                ImGui::EndCombo();
            }
            ImGui::EndDisabled();
        }
    }

    void DrawMeshInputs(MeshGroup& group, const MeshAssetInfo* info, const InspectorAssets& assets)
    {
        if (group.targets.size() != 1 || (!group.Shows("Vertex attributes") && !group.Shows("Primitive data"))) { return; }
        const auto inputs = CollectMeshInputs(group.primary, info, assets, MeshInputKind::PrimitiveData);
        if (group.Shows("Vertex attributes"))
        {
            const bool search = !group.filter.empty() && Matches("Vertex attributes", group.filter);
            for (const auto& [key, use] : inputs.attributes)
            {
                if (use.matched == use.total && !search) { continue; }
                if (use.matched < use.total)
                {
                    ImGui::TextWrapped("%s is missing or incompatible on %zu of %zu sections. Using the shader default.",
                                       key.first.c_str(), use.total - use.matched, use.total);
                }
                else { ImGui::TextDisabled("%s   %zu/%zu sections", key.first.c_str(), use.matched, use.total); }
            }
        }
        if (!inputs.fields.empty() && group.Shows("Primitive data") &&
            ImGui::TreeNodeEx("Primitive data", ImGuiTreeNodeFlags_DefaultOpen))
        {
            if (BeginProperties("Primitive properties"))
            {
                DrawCustomData(inputs.fields, group.primary.primitiveData, group.edited);
                ImGui::EndTable();
            }
            ImGui::TreePop();
        }
    }

    static void DrawParticleEmitter(MeshGroup& group)
    {
        auto& mesh = group.primary;
        auto& emitter = mesh.particleEmitter;
        bool enabled = emitter.has_value();
        ImGui::BeginDisabled(mesh.InstanceCount() > ParticleEmitter::MaxParticles);
        if (ImGui::Checkbox("Particle emitter", &enabled))
        {
            if (enabled) { emitter.emplace(); }
            else { emitter.reset(); }
            group.edited = true;
        }
        ImGui::SetItemTooltip("Use each instance as a source. Turning this off removes the emitter settings.");
        ImGui::EndDisabled();
        if (!emitter) { return; }
        auto& p = *emitter;
        ImGui::TextDisabled("Sources %zu   Particles %zu", mesh.InstanceCount(), mesh.InstanceCount() * p.particlesPerSource);
        if (!ImGui::TreeNodeEx("Emission and motion", ImGuiTreeNodeFlags_DefaultOpen)) { return; }
        if (BeginProperties("Emitter properties"))
        {
            constexpr auto clamp = ImGuiSliderFlags_AlwaysClamp;
            const auto scalar = [&](const char* label, float& value, float low, float high, float step = .01f) {
                Property(label);
                ImGui::PushID(label);
                // Equal drag limits mean unbounded input to ImGui. A full-length fade can leave no time for the other fade.
                ImGui::BeginDisabled(high <= low);
                group.edited |= ImGui::DragFloat("##Value", &value, step, low, high, "%.3f", clamp);
                ImGui::EndDisabled();
                ImGui::PopID();
            };
            const auto vector = [&](const char* label, glm::vec3& value, float low) {
                Property(label);
                ImGui::PushID(label);
                group.edited |= ImGui::DragFloat3("##Value", &value.x, .005f, low, 1.e6f, "%.3f", clamp);
                ImGui::PopID();
            };
            Property("Per source");
            const uint32 minimum = 1, maximum = static_cast<uint32>(ParticleEmitter::MaxParticles / mesh.InstanceCount());
            ImGui::BeginDisabled(maximum <= minimum);
            group.edited |= ImGui::DragScalar("##Copies", ImGuiDataType_U32, &p.particlesPerSource, 1.f, &minimum, &maximum, "%u", clamp);
            ImGui::EndDisabled();
            Property("Random seed");
            group.edited |= ImGui::InputScalar("##Seed", ImGuiDataType_U32, &p.seed);
            Property("Face camera", "Align the XY plane per view. Only local roll is used. Shadow casting is disabled.");
            group.edited |= ImGui::Checkbox("##FaceCamera", &p.faceCamera);
            Property("Preserve particle order", "Draw instances in source order as one translucent layer. Use a separate sort priority for each layer.");
            group.edited |= ImGui::Checkbox("##PreserveParticleOrder", &p.preserveParticleOrder);
            scalar("Lifetime (s)", p.lifetime, .001f, 86400.f);
            scalar("Playback rate", p.playbackRate, 0.f, 1000.f);
            ImGui::SetItemTooltip("Set to zero to hold the effect at Start time.");
            scalar("Start time (s)", p.startTime, 0.f, 1.e8f);
            vector("Spawn extent (m)", p.spawnExtent, 0.f);
            vector("Velocity (m/s)", p.velocity, -1.e6f);
            vector("Spread (m/s)", p.velocitySpread, 0.f);
            vector("Acceleration (m/s²)", p.acceleration, -1.e6f);
            scalar("Start scale", p.startScale, 0.f, 1.e6f);
            scalar("End scale", p.endScale, 0.f, 1.e6f);
            scalar("Spin (°/s)", p.spinDegreesPerSecond, -1.e6f, 1.e6f, .2f);
            scalar("Fade in (fraction)", p.fadeIn, 0.f, 1.f - p.fadeOut);
            scalar("Fade out (fraction)", p.fadeOut, 0.f, 1.f - p.fadeIn);
            ImGui::EndTable();
        }
        ImGui::TreePop();
    }

    void DrawMeshInstances(MeshGroup& group, const std::vector<PanelMeshOption>& models, const InspectorAssets& assets)
    {
        auto& mesh = group.primary;
        auto& instances = mesh.instances;
        const auto count = static_cast<int>(mesh.InstanceCount());
        ImGui::PushID("Instances");
        DrawParticleEmitter(group);
        const ImGuiID key = ImGui::GetID("Selection");
        ImGuiStorage* storage = ImGui::GetStateStorage();
        int index = std::clamp(storage->GetInt(key), 0, count - 1);
        SelectInstance(index, count);

        const auto nextButton = [](const char* text) {
            const auto& style = ImGui::GetStyle();
            const float width = ImGui::CalcTextSize(text).x + style.FramePadding.x * 2.f;
            if (ImGui::GetItemRectMax().x + style.ItemSpacing.x + width <=
                ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x) { ImGui::SameLine(); }
        };
        ImGui::BeginDisabled(mesh.particleEmitter && !mesh.particleEmitter->IsValid(mesh.InstanceCount() + 1));
        const bool add = ImGui::SmallButton("Add instance");
        ImGui::SetItemTooltip("Add a copy at the mesh origin. All copies share the same shaders and pose.");
        nextButton("Duplicate");
        const bool duplicate = ImGui::SmallButton("Duplicate");
        ImGui::SetItemTooltip("Copy the selected transform and per-instance values.");
        ImGui::EndDisabled();
        const char* removeLabel = count > 1 ? "Remove" : "Reset instance";
        nextButton(removeLabel);
        ImGui::BeginDisabled(instances.empty());
        const bool remove = ImGui::SmallButton(removeLabel);
        ImGui::EndDisabled();

        if (add || duplicate)
        {
            if (instances.empty()) { instances.emplace_back(); }
            const MeshInstance next = duplicate ? instances[index] : MeshInstance{};
            instances.push_back(next);
            index = static_cast<int>(instances.size() - 1);
        }
        else if (remove)
        {
            instances.erase(instances.begin() + index);
            index = (std::min)(index, static_cast<int>(mesh.InstanceCount()) - 1);
        }
        group.edited |= add || duplicate || remove;
        storage->SetInt(key, index);

        // A single mesh stays implicit until a transform or a shader value is edited.
        MeshInstance implicit;
        auto& selected = instances.empty() ? implicit : instances[index];
        const auto overlaps = std::count_if(instances.begin(), instances.end(), [&](const MeshInstance& item) {
            return item.transform == selected.transform;
        });
        if (overlaps > 1)
        {
            ImGui::TextWrapped("%d instances share this transform. Change Location to separate them.", int(overlaps));
        }
        ImGui::PushID(index);
        const std::string filter = group.matchesSection ? "" : group.filter;
        bool changed = false;
        if (Matches("Local transform", filter) || Matches("Location", filter) || Matches("Position", filter) ||
            Matches("Rotation", filter) || Matches("Scale", filter))
        {
            ImGui::SeparatorText("Local transform");
            changed = DrawTransformFields(selected.transform, Matches("Local transform", filter) ? "" : filter);
        }
        const auto inputs = CollectMeshInputs(mesh, FindModelInfo(models, mesh), assets, MeshInputKind::InstanceData);
        if (!inputs.fields.empty())
        {
            ImGui::SeparatorText("Instance data");
            if (BeginProperties("Instance properties"))
            {
                DrawCustomData(inputs.fields, selected.customData, changed, Matches("Instance data", filter) ? "" : filter);
                ImGui::EndTable();
            }
        }
        if (changed && instances.empty()) { instances.push_back(std::move(implicit)); }
        group.edited |= changed;
        ImGui::PopID();
        ImGui::PopID();
    }
}
