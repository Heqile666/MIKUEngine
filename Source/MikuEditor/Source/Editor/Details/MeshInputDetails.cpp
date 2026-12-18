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

        void DrawCustomData(const DataFields& fields, ShaderParameterValues& values, bool& edited,
                            const std::string& filter = {}, const SkeletalMeshComponent* rig = nullptr)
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
                if (rig && field->defaultValue.type == ShaderParameterType::Float4)
                {
                    const auto source = rig->boneRotationInputs.find(name);
                    if (source != rig->boneRotationInputs.end())
                    {
                        ImGui::TextDisabled("Bone rotation  %s", source->second.c_str());
                        ImGui::SetItemTooltip("Driven by the current pose, relative to the reference pose");
                        continue;
                    }
                    const auto position = rig->bonePositionInputs.find(name);
                    if (position != rig->bonePositionInputs.end())
                    {
                        ImGui::TextDisabled("Bone position  %s", position->second.c_str());
                        ImGui::SetItemTooltip("Driven by the current joint position in model space");
                        continue;
                    }
                }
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
                                     MeshInputKind scope, bool emitting = false)
        {
            MeshInputs inputs;
            if (!info || !assets.layouts) { return inputs; }
            const auto collect = [&](const std::string& shader, size_t section) {
                const auto* layout = assets.layouts(shader);
                if (!layout) { return; }
                for (const auto& input : layout->inputs.fields)
                {
                    const auto& field = input.field;
                    if (input.kind != MeshInputKind::VertexAttribute)
                    {
                        if (input.kind != scope) { continue; }
                        if (emitting && scope == MeshInputKind::InstanceData &&
                            field.name == ParticleEmitterComponent::StateInput && field.defaultValue.type == ShaderParameterType::Float4)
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
                const auto* overrides = mesh.FindSlotOverride(original.name);
                collect(ResolveSurfaceShader(assets.ResolveMaterial(original, overrides), overrides), section);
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
        constexpr MeshGroupHeading heading{"Primitive headings", "Primitive data", "Primitive data",
            "Shader inputs shared by all instances of this mesh.", true};
        if (!inputs.fields.empty() && group.Shows("Primitive data") &&
            BeginMeshGroup(heading, inputs.fields.size(), !group.filter.empty()))
        {
            ImGui::PushID(heading.id);
            if (BeginProperties("Primitive properties", ImGui::GetStyle().IndentSpacing))
            {
                DrawCustomData(inputs.fields, group.primary.primitiveData, group.edited, {},
                               group.registry.TryGet<SkeletalMeshComponent>(group.targets.front()));
                ImGui::EndTable();
            }
            ImGui::PopID();
            EndMeshGroup();
        }
    }

    void DrawMeshInstances(MeshGroup& group, const std::vector<PanelMeshOption>& models, const InspectorAssets& assets)
    {
        auto& mesh = group.primary;
        auto& instances = mesh.instances;
        const auto count = static_cast<int>(mesh.InstanceCount());
        ImGui::PushID("Instances");
        const auto* emitter = group.registry.TryGet<ParticleEmitterComponent>(group.targets.front());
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
        ImGui::BeginDisabled(emitter && !emitter->IsValid(mesh.InstanceCount() + 1));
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
        const auto inputs = CollectMeshInputs(mesh, FindModelInfo(models, mesh), assets, MeshInputKind::InstanceData, emitter != nullptr);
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
