#include "SceneRenderDetails.h"
#include "Engine/AssetManagement/AssetManager.h"
#include "Framework/UI/AssetFileKind.h"
#include "ShaderParameterDetails.h"
#include <cmath>

namespace MIKU::Inspector
{
    template<class T> void DrawLightParameters(InspectorGroup<T>& group, const ShaderParameterLayout* layout)
    {
        group.Float("Diffuse scale", "##LightDiffuse", &T::diffuseScale, .01f, 0, 10);
        group.Float("Specular scale", "##LightSpecular", &T::specularScale, .01f, 0, 10);
        if (!layout) { return; }
        for (const auto& field : layout->parameters)
        {
            const char* label = field.GetDisplayName().c_str();
            if (!group.Shows(label)) { continue; }
            const auto found = group.primary.parameters.find(field.name);
            auto value = found == group.primary.parameters.end() ? field.defaultValue : found->second;
            auto& number = value.numbers[0];
            const auto range = field.range.value_or(std::array<float, 2>{0, 0});
            ImGui::PushID(field.name.c_str());
            Property(label);
            bool changed = false;
            if (!field.choices.empty())
            {
                std::vector<const char*> items;
                for (const auto& name : field.choices) { items.push_back(name.c_str()); }
                int selection = int(number);
                changed = ImGui::Combo("##Choice", &selection, items.data(), int(items.size()));
                number = float(selection);
            }
            else if (field.unsignedInteger && range[0] == 0 && range[1] == 1)
            {
                bool enabled = number != 0;
                changed = ImGui::Checkbox("##Flag", &enabled);
                number = enabled ? 1.f : 0.f;
            }
            else if (field.unsignedInteger)
            {
                int item = int(number);
                changed = ImGui::DragInt("##Integer", &item, 1.f, int(range[0]), field.range ? int(range[1]) : 16777216,
                                         "%d", ImGuiSliderFlags_AlwaysClamp);
                number = float(item);
            }
            else { changed = ImGui::DragFloat("##Value", &number, .01f, range[0], range[1], "%.3f", ImGuiSliderFlags_AlwaysClamp); }
            if (changed)
            {
                for (const auto entity : group.targets)
                {
                    if (auto* target = group.registry.TryGet<T>(entity))
                    { target->parameters[field.name] = value; group.edited = true; }
                }
            }
            ImGui::PopID();
        }
    }

    template<class T> void DrawLight(InspectorGroup<T>& group, LightDirectionDrag& drag, const ShaderParameterLayout* layout)
    {
        if (!BeginProperties("Light properties")) { return; }
        if constexpr (!std::is_same_v<T, PointLightComponent>)
        {
            if (group.Shows("Aim direction (world)"))
            {
                Property("Aim direction (world)");
                const ImGuiID widget = ImGui::GetID("##Direction");
                glm::vec3 direction = widget == drag.widget && ImGui::GetActiveID() == drag.activeField
                    ? drag.value : glm::normalize(group.registry.GetWorldRotation(group.targets.back()) * group.primary.LocalRay());
                if (ImGui::DragFloat3("##Direction", &direction.x, .01f))
                {
                    const float length = glm::length(direction);
                    if (length > 1e-6f && std::isfinite(length))
                    {
                        // Parents must turn first when both a parent and a child have been selected.
                        std::vector<std::pair<unsigned, SceneEntity>> lights;
                        for (const SceneEntity entity : group.targets)
                        {
                            if (!group.registry.TryGet<T>(entity)) { continue; }
                            unsigned depth = 0;
                            for (SceneEntity p = group.registry.GetParent(entity); p != NullSceneEntity; p = group.registry.GetParent(p)) { ++depth; }
                            lights.emplace_back(depth, entity);
                        }
                        std::sort(lights.begin(), lights.end());
                        for (const std::pair<unsigned, SceneEntity>& light : lights)
                        {
                            const T& component = *group.registry.TryGet<T>(light.second);
                            group.edited |= group.registry.AimWorldDirection(light.second, component.LocalRay(), direction);
                        }
                    }
                }
                if (ImGui::IsItemActive()) { drag = {widget, ImGui::GetActiveID(), direction}; }
                else if (drag.widget == widget) { drag = {}; }
                ImGui::SetItemTooltip("Direction the rays travel in world space. Editing it rotates the light.");
            }
        }
        if (group.Shows("Color"))
        {
            Property("Color");
            glm::vec3 color = group.primary.color;
            if (ImGui::ColorEdit3("##Color", &color.x, ColorFieldLayout(3))) { group.Set(&T::color, color); }
        }
        group.Float("Intensity", "##Intensity", &T::intensity, .02f, 0.f, (std::numeric_limits<float>::max)());
        if constexpr (!std::is_same_v<T, DirectionalLightComponent>)
        {
            group.Float("Range", "##Range", &T::range, .1f, .001f, (std::numeric_limits<float>::max)());
            group.Float("Source radius", "##LightRadius", &T::sourceRadius, .01f, 0, (std::numeric_limits<float>::max)());
            group.Float("Soft source radius", "##SoftSourceRadius", &T::softSourceRadius, .01f, 0, (std::numeric_limits<float>::max)());
            if (group.Shows("Source axis (local)"))
            {
                Property("Source axis (local)", "Axis of the line emitter and spotlight projection. Zero uses the default orientation.");
                glm::vec3 tangent = group.primary.sourceTangent;
                if (ImGui::DragFloat3("##SourceTangent", &tangent.x, .01f)) { group.Set(&T::sourceTangent, tangent); }
            }
            group.Float("Source length", "##LightLength", &T::sourceLength, .01f, 0, (std::numeric_limits<float>::max)());
            if (group.Shows("Inverse squared falloff"))
            {
                Property("Inverse squared falloff");
                bool inverseSquared = group.primary.inverseSquaredFalloff;
                if (ImGui::Checkbox("##InverseSquared", &inverseSquared)) { group.Set(&T::inverseSquaredFalloff, inverseSquared); }
            }
            if (!group.primary.inverseSquaredFalloff)
            { group.Float("Falloff exponent", "##LightFalloff", &T::falloffExponent, .02f, 0, 32); }
        }
        if (group.Shows("Cast shadows"))
        {
            Property("Cast shadows");
            bool castsShadow = group.primary.castsShadow;
            if (ImGui::Checkbox("##LightShadows", &castsShadow)) { group.Set(&T::castsShadow, castsShadow); }
        }
        if (group.primary.castsShadow)
        {
            const auto& shadow = group.primary.shadow;
            if (group.Shows("Shadow strength"))
            {
                Property("Shadow strength");
                float strength = shadow.strength;
                if (ImGui::SliderFloat("##ShadowStrength", &strength, 0.f, 1.f, "%.2f", ImGuiSliderFlags_AlwaysClamp))
                { group.SetNested(&T::shadow, &LightShadowSettings::strength, strength); }
            }
            if (group.Shows("Shadow resolution"))
            {
                Property("Shadow resolution");
                if (shadow.projection)
                { ImGui::Text("%u x %u (authored)", shadow.projection->atlasExtent.x, shadow.projection->atlasExtent.y); }
                else
                {
                    int size = static_cast<int>(shadow.resolution);
                    constexpr int limit = std::is_same_v<T, PointLightComponent> ? 4096 : 8192;
                    const int minimum = (std::max)(256, int(shadow.borderTexels * 2 + 1));
                    if (ImGui::DragInt("##ShadowResolution", &size, 16.f, minimum, limit, "%d", ImGuiSliderFlags_AlwaysClamp))
                    { group.SetNested(&T::shadow, &LightShadowSettings::resolution, static_cast<std::uint32_t>(size)); }
                }
            }
            if constexpr (std::is_same_v<T, SpotLightComponent>)
            {
                if (group.Shows("Shadow border"))
                {
                    Property("Shadow border", "Texels reserved on each side of the projected light cone.");
                    int border = static_cast<int>(shadow.borderTexels);
                    if (ImGui::DragInt("##ShadowBorder", &border, 1.f, 0, int((shadow.resolution - 1) / 2),
                                       "%d", ImGuiSliderFlags_AlwaysClamp))
                    { group.SetNested(&T::shadow, &LightShadowSettings::borderTexels, static_cast<std::uint32_t>(border)); }
                }
            }
            bool inheritedBias = true;
        if constexpr (std::is_same_v<T, DirectionalLightComponent>)
        {
            inheritedBias = !group.primary.shadowBias;
            if (group.Shows("Shadow filter radius"))
            {
                Property("Shadow filter radius", "Radius in shadow-map texels for the primary directional light.");
                float radius = shadow.filterRadius;
                if (ImGui::SliderFloat("##ShadowFilterRadius", &radius, 0.f, 16.f, "%.2f", ImGuiSliderFlags_AlwaysClamp))
                { group.SetNested(&T::shadow, &LightShadowSettings::filterRadius, radius); }
            }
            if (group.Shows("Shadow priority"))
            {
                Property("Shadow priority", "Highest priority selects the directional shadow for single-shadow shaders.");
                int priority = shadow.priority;
                if (ImGui::DragInt("##ShadowPriority", &priority, 1, -32768, 32767, "%d", ImGuiSliderFlags_AlwaysClamp))
                { group.SetNested(&T::shadow, &LightShadowSettings::priority, priority); }
            }
        }
        if (inheritedBias && group.Shows("Receiver bias"))
            {
                Property("Receiver bias");
                float bias = shadow.receiverBias;
                if (ImGui::DragFloat("##ReceiverBias", &bias, .00001f, 0.f, .1f, "%.5f", ImGuiSliderFlags_AlwaysClamp))
                { group.SetNested(&T::shadow, &LightShadowSettings::receiverBias, bias); }
            }
        }
        if constexpr (std::is_same_v<T, DirectionalLightComponent>)
        {
            if (group.Shows("Override shadow bias"))
            {
                Property("Override shadow bias");
                bool enabled = group.primary.shadowBias.has_value();
                if (ImGui::Checkbox("##ShadowBiasOverride", &enabled))
                { group.Set(&T::shadowBias, enabled ? std::optional<LightShadowBias>{LightShadowBias{}} : std::nullopt); }
            }
            if (group.primary.shadowBias)
            {
                LightShadowBias bias = *group.primary.shadowBias;
                bool changed = false;
                for (const std::pair<const char*, float*> field : {std::pair<const char*, float*>{"Shadow slope bias", &bias.slope},
                     {"Shadow normal bias", &bias.normal}, {"Shadow depth bias", &bias.depth}})
                {
                    if (!group.Shows(field.first)) { continue; }
                    Property(field.first);
                    ImGui::PushID(field.first);
                    changed |= ImGui::DragFloat("##Value", field.second, .0001f, 0, 1, "%.5f", ImGuiSliderFlags_AlwaysClamp);
                    ImGui::PopID();
                }
                if (changed) { group.Set(&T::shadowBias, std::optional<LightShadowBias>{bias}); }
            }
        }
        if constexpr (std::is_same_v<T, SpotLightComponent>)
        {
            group.Float("Outer cone angle", "##Angle", &T::angleDegrees, .2f, (std::max)(1.f, group.primary.innerAngleDegrees), 89.f);
            group.Float("Inner cone angle", "##InnerAngle", &T::innerAngleDegrees, .2f, 0, group.primary.angleDegrees);
        }
        DrawLightParameters(group, layout);
        ImGui::EndTable();
    }

    static void DrawPostProcessMaterials(InspectorGroup<PostProcessVolumeComponent>& group,
                                         const InspectorAssets& assets, ShaderAssignment& assignment,
                                         ShaderParameterEdit& pending, PostProcessMaterialDraft& draft)
    {
        if (!group.Shows("Post process materials") && !group.Shows("Stage") &&
            !group.Shows("Blend weight") && !group.Shows("Enabled")) { return; }
        const auto& entries = group.primary.settings.postProcessMaterials;
        std::vector<SceneEntity> targets;
        std::vector<std::vector<PostProcessMaterialEntry>*> lists;
        bool sameSize = true;
        for (const auto entity : group.targets)
        {
            auto* volume = group.registry.TryGet<PostProcessVolumeComponent>(entity);
            if (!volume) { continue; }
            targets.push_back(entity);
            lists.push_back(&volume->settings.postProcessMaterials);
            sameSize &= lists.back()->size() == entries.size();
        }

        const auto reference = [&](std::optional<size_t> index, const std::string& key, bool mixed) {
            ShaderAssignment request;
            request.material = true;
            request.domain = ShaderTarget::PostProcess;
            request.postProcessIndex = index;
            if (DrawAssetReference(assets, key, "Post process material", mixed, false, request))
            {
                request.targets = targets;
                assignment = std::move(request);
            }
        };
        const auto title = sameSize ? "Post Process Materials (" + std::to_string(entries.size()) + ")" :
            std::string("Post Process Materials (multiple sizes)");
        bool openEditor = false;
        DrawPropertyGroup("##PostProcessMaterials", title.c_str(),
            "Materials run in list order within each stage. Select a material to add it to every selected volume.", [&](float indent) {
            if (!sameSize) { ImGui::TextWrapped("Select volumes with equal list sizes to edit individual entries."); }
            if (!BeginProperties("Post process materials", indent)) { return; }
            for (size_t i = 0; sameSize && i < entries.size(); ++i)
            {
                ImGui::PushID(static_cast<int>(i));
                const auto& entry = entries[i];
                const auto mixed = [&](auto field) {
                    return std::any_of(lists.begin(), lists.end(), [&](const auto* list) {
                        return (*list)[i].*field != entry.*field;
                    });
                };
                const auto set = [&](auto field, auto value) {
                    for (auto* list : lists) { (*list)[i].*field = value; }
                    group.edited = true;
                };
                const bool mixedMaterial = mixed(&PostProcessMaterialEntry::material);
                const auto label = "Material " + std::to_string(i);
                Property(label.c_str());
                reference(i, entry.material, mixedMaterial);
                const auto* material = !mixedMaterial && assets.selection.assetManager ?
                    assets.selection.assetManager->FindMaterial(entry.material) : nullptr;
                Property("Stage", "Defined in the material asset.");
                ImGui::TextUnformatted(mixedMaterial ? "Multiple values" : material ?
                    GetPostProcessStageLabel(material->stage) : "Unavailable");

                if (material)
                {
                    if (ImGui::CalcTextSize("Edit copy...").x + ImGui::GetStyle().ItemSpacing.x * 2.f <
                        ImGui::GetContentRegionAvail().x - ImGui::GetItemRectSize().x) { ImGui::SameLine(); }
                    if (ImGui::SmallButton("Edit copy..."))
                    {
                        draft = {*material, targets, i, {}};
                        openEditor = true;
                    }
                }
                Property("Enabled");
                bool enabled = entry.enabled;
                ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, mixed(&PostProcessMaterialEntry::enabled));
                if (ImGui::Checkbox("##Enabled", &enabled)) { set(&PostProcessMaterialEntry::enabled, enabled); }
                ImGui::PopItemFlag();
                Property("Blend weight", "Multiplied by the volume blend weight and distance falloff.");
                float weight = entry.blendWeight;
                const bool mixedWeight = mixed(&PostProcessMaterialEntry::blendWeight);
                if (ImGui::SliderFloat("##Weight", &weight, 0.f, 1.f, mixedWeight ? "Multiple values" : "%.3f",
                                       ImGuiSliderFlags_AlwaysClamp)) { set(&PostProcessMaterialEntry::blendWeight, weight); }

                Property("Order");
                ImGui::BeginDisabled(i == 0);
                const bool up = ImGui::SmallButton("Move up");
                ImGui::EndDisabled();
                ImGui::SameLine();
                ImGui::BeginDisabled(i + 1 == entries.size());
                const bool down = ImGui::SmallButton("Move down");
                ImGui::EndDisabled();
                ImGui::SameLine();
                const bool remove = ImGui::SmallButton("Remove");
                ImGui::PopID();
                if (remove || up || down)
                {
                    for (auto* list : lists)
                    {
                        if (remove) { list->erase(list->begin() + i); }
                        else { std::swap((*list)[i], (*list)[up ? i - 1 : i + 1]); }
                    }
                    group.edited = true;
                    break;
                }
            }
            ImGui::PushID("AddPostProcessMaterial");
            Property("Add material", "Choose or drop a post process .mat asset.");
            reference(std::nullopt, {}, false);
            ImGui::PopID();
            ImGui::EndTable();
        });
        if (openEditor) { ImGui::OpenPopup("Edit Post Process Material"); }
        DrawPostProcessMaterialEditor(assets, draft, assignment, pending);
    }

    void DrawPostProcessVolume(InspectorGroup<PostProcessVolumeComponent>& group, const InspectorAssets& assets,
                               ShaderAssignment& assignment, ShaderParameterEdit& pending,
                               PostProcessMaterialDraft& draft)
    {
        using Volume = PostProcessVolumeComponent;
        using Settings = PostProcessSettings;
        if (!BeginProperties("Volume properties")) { return; }
        const auto& volume = group.primary;
        const auto& settings = volume.settings;
        const auto toggle = [&](const char* label, const char* id, bool Volume::*field) {
            if (!group.Shows(label)) { return; }
            Property(label);
            bool value = volume.*field;
            if (ImGui::Checkbox(id, &value)) { group.Set(field, value); }
        };
        const auto overrideField = [&](const char* label, auto field) {
            const auto bit = Settings::FieldBit(field);
            bool enabled = (settings.OverrideMask() & bit) != 0;
            ImGui::PushID(label);
            if (ImGui::Checkbox("##Override", &enabled))
            {
                for (SceneEntity entity : group.targets)
                {
                    auto* item = group.registry.TryGet<Volume>(entity);
                    if (!item) { continue; }
                    auto& values = item->settings;
                    if (enabled) { values.explicitOverrides |= bit; }
                    else
                    {
                        values.explicitOverrides &= ~bit;
                        values.*field = Settings{}.*field;
                    }
                    group.edited = true;
                }
            }
            if (ImGui::IsItemHovered()) { ImGui::SetTooltip("Override in this volume. Clear to inherit."); }
            ImGui::PopID();
            ImGui::SameLine();
        };
        const auto setField = [&](auto field, const auto& value) {
            for (SceneEntity entity : group.targets)
            {
                if (auto* item = group.registry.TryGet<Volume>(entity))
                {
                    item->settings.explicitOverrides |= Settings::FieldBit(field);
                    item->settings.*field = value;
                    group.edited = true;
                }
            }
        };
        const auto scalar = [&](const char* label, auto field, float low, float high, float step = .01f) {
            if (!group.Shows(label)) { return; }
            Property(label);
            overrideField(label, field);
            ImGui::PushID(label);
            float value = settings.*field;
            if (ImGui::DragFloat("##Value", &value, step, low, high, step < .001f ? "%.6f" : "%.3f", ImGuiSliderFlags_AlwaysClamp))
            { setField(field, value); }
            ImGui::PopID();
        };
        toggle("Enabled", "##VolumeEnabled", &Volume::enabled);
        toggle("Infinite extent (Unbound)", "##Unbound", &Volume::unbound);
        if (!volume.unbound)
        {
            if (group.Shows("Box extent"))
            {
                Property("Box extent", "Local half size. The entity transform places and scales the box.");
                glm::vec3 size = volume.halfExtent;
                if (ImGui::DragFloat3("##HalfExtent", &size.x, .05f, .001f, 1e6f, "%.3f", ImGuiSliderFlags_AlwaysClamp))
                { group.Set(&Volume::halfExtent, size); }
            }
            group.Float("Blend radius", "##BlendRadius", &Volume::blendRadius, .05f, 0.f, 1e6f);
        }
        group.Float("Priority", "##Priority", &Volume::priority, .1f, -1e6f, 1e6f);
        group.Float("Blend weight", "##BlendWeight", &Volume::blendWeight, .01f, 0.f, 1.f);
        if (group.Shows("Tone mapping"))
        {
            Property("Tone mapping");
            overrideField("Tone mapping", &Settings::toneMapping);
            bool enabled = settings.toneMapping;
            if (ImGui::Checkbox("##ToneMapping", &enabled)) { setField(&Settings::toneMapping, enabled); }
        }
        scalar("Exposure", &Settings::exposure, .01f, 32.f);
        scalar("Bloom", &Settings::bloomIntensity, 0.f, 8.f);
        scalar("Bloom threshold", &Settings::bloomThreshold, 0.f, 64.f);
        scalar("Bloom knee", &Settings::bloomKnee, 0.f, 1.f);
        scalar("Bloom scatter", &Settings::bloomScatter, 0.f, 1.f);
        if (group.Shows("Bloom mip count"))
        {
            Property("Bloom mip count");
            overrideField("Bloom mip count", &Settings::bloomMipCount);
            int count = static_cast<int>(settings.bloomMipCount);
            if (ImGui::DragInt("##BloomMips", &count, .05f, 1, 12, "%d", ImGuiSliderFlags_AlwaysClamp))
            { setField(&Settings::bloomMipCount, static_cast<std::uint32_t>(count)); }
        }
        if (group.Shows("Depth of field"))
        {
            Property("Depth of field");
            overrideField("Depth of field", &Settings::farDepthOfField);
            bool enabled = settings.farDepthOfField.has_value();
            if (ImGui::Checkbox("##DepthOfField", &enabled))
            {
                std::optional<FarDepthOfFieldSettings> focus;
                if (enabled) { focus.emplace(); }
                setField(&Settings::farDepthOfField, focus);
            }
        }
        if (settings.farDepthOfField)
        {
            auto focus = *settings.farDepthOfField;
            auto adjust = [&](const char* label, float& value, float low, float high) {
                if (!group.Shows(label)) { return false; }
                Property(label);
                ImGui::PushID(label);
                const bool changed = ImGui::DragFloat("##Value", &value, .01f, low, high, "%.3f", ImGuiSliderFlags_AlwaysClamp);
                ImGui::PopID();
                return changed;
            };
            bool changed = adjust("Focus start", focus.startDistance, 0.f, focus.endDistance - .001f);
            changed |= adjust("Focus end", focus.endDistance, focus.startDistance + .001f, 1e6f);
            changed |= adjust("Blur radius", focus.maxBlurRadius, 0.f, 128.f);
            if (changed) { setField(&Settings::farDepthOfField, std::make_optional(focus)); }
        }
        scalar("Outline width", &Settings::outlineWidth, 0.f, 8.f);
        if (group.Shows("Outline color"))
        {
            Property("Outline color");
            overrideField("Outline color", &Settings::outlineColor);
            glm::vec3 color = settings.outlineColor;
            if (ImGui::ColorEdit3("##OutlineColor", &color.x, ColorFieldLayout(3)))
            { setField(&Settings::outlineColor, color); }
        }
        scalar("Normal threshold", &Settings::outlineNormalThreshold, .01f, 2.f);
        scalar("Depth threshold", &Settings::outlineDepthThreshold, .000001f, 1.f, .0001f);
        if (!settings.temporalAA && group.Shows("FXAA"))
        {
            Property("FXAA");
            overrideField("FXAA", &Settings::antiAliasing);
            bool enabled = settings.antiAliasing;
            if (ImGui::Checkbox("##FXAA", &enabled)) { setField(&Settings::antiAliasing, enabled); }
        }
        ImGui::EndTable();
        DrawPostProcessMaterials(group, assets, assignment, pending, draft);
    }

    template void DrawLight(InspectorGroup<DirectionalLightComponent>&, LightDirectionDrag&, const ShaderParameterLayout*);
    template void DrawLight(InspectorGroup<PointLightComponent>&, LightDirectionDrag&, const ShaderParameterLayout*);
    template void DrawLight(InspectorGroup<SpotLightComponent>&, LightDirectionDrag&, const ShaderParameterLayout*);

    void DrawEnvironment(InspectorGroup<WorldEnvironmentComponent>& group, const InspectorAssets& assets,
                         LightingModelAssignment& assignment, ShaderParameterEdit& pending)
    {
        using Component = WorldEnvironmentComponent;
        using Settings = WorldEnvironmentSettings;
        const auto& settings = group.primary.settings;
        if (group.registry.TryGet<Component>(group.registry.GetActiveEnvironment()) != &group.primary)
        { ImGui::TextWrapped("Inactive. The first visible environment in level order supplies scene lighting."); }
        if (!BeginProperties("Environment properties")) { return; }
        if (group.Shows("Scene color"))
        {
            Property("Scene color", "Auto enables HDR when required by lighting or post processing.");
            int format = static_cast<int>(settings.sceneColor);
            const char* formats[] = {"Auto", "HDR (R11G11B10F)", "HDR (RGBA16F)"};
            if (ImGui::Combo("##SceneColor", &format, formats, IM_ARRAYSIZE(formats)))
            { group.SetNested(&Component::settings, &Settings::sceneColor, static_cast<SceneColorFormat>(format)); }
        }
        if (group.Shows("Separate translucency"))
        {
            Property("Separate translucency", "Accumulate after-DOF color and transmittance in a separate half-float layer.");
            bool enabled = settings.separateTranslucency;
            if (ImGui::Checkbox("##SeparateTranslucency", &enabled))
            { group.SetNested(&Component::settings, &Settings::separateTranslucency, enabled); }
        }
        if (group.Shows("Additive distortion"))
        {
            Property("Additive distortion", "Sum signed UV offsets and point-sample the scene. Materials supply visibility.");
            bool enabled = settings.additiveDistortion;
            if (ImGui::Checkbox("##AdditiveDistortion", &enabled))
            { group.SetNested(&Component::settings, &Settings::additiveDistortion, enabled); }
        }
        if (group.Shows("Clear color"))
        {
            Property("Clear color", "Background when no geometry covers a pixel.");
            auto color = settings.clearColor;
            if (ImGui::ColorEdit3("##ClearColor", &color.x, ColorFieldLayout(3) | ImGuiColorEditFlags_HDR))
            { group.SetNested(&Component::settings, &Settings::clearColor, glm::clamp(color, 0.f, 64.f)); }
        }
        std::vector<SceneEntity> targets;
        bool mixed = false;
        for (const auto entity : group.targets)
        {
            const auto* environment = group.registry.TryGet<Component>(entity);
            if (!environment) { continue; }
            targets.push_back(entity);
            mixed |= environment->settings.lightingModel != settings.lightingModel;
        }
        if (group.Shows("Lighting model"))
        {
            Property("Lighting model", "Choose the engine lighting passes. Changing model resets their settings.");
            const char* labels[] = {"Default", "Contact shadows", "Studio", "Silhouette"};
            int selected = mixed ? -1 : static_cast<int>(settings.lightingModel);
            if (ImGui::BeginCombo("##LightingModel", mixed ? "Multiple values" : labels[selected]))
            {
                for (int i = 0; i < IM_ARRAYSIZE(labels); ++i)
                {
                    if (ImGui::Selectable(labels[i], selected == i)) { assignment = {targets, static_cast<LightingModel>(i)}; }
                }
                ImGui::EndCombo();
            }
        }
        if (!mixed && (group.Shows("Shadow mask") || group.Shows("Textures")))
        {
            DrawEnvironmentParameters(assets, ShaderTarget::ShadingMask, settings.GetShadowShader(),
                                      settings.shadowParameters, group.registry, targets, pending);
        }
        if (!mixed && (group.Shows("Scene lighting") || group.Shows("Textures")))
        {
            DrawEnvironmentParameters(assets, ShaderTarget::SceneLighting, settings.GetLightingShader(),
                                      settings.lightingParameters, group.registry, targets, pending);
        }
        if (!mixed && !settings.GetLightingShader().empty() && group.Shows("Lighting resolution"))
        {
            Property("Lighting resolution", "Relative width and height of the scene lighting pass.");
            const char* options[] = {"Full", "1/2", "1/3", "1/4", "1/5", "1/6", "1/7", "1/8"};
            int index = int(settings.lightingDownsample) - 1;
            if (ImGui::Combo("##LightingResolution", &index, options, IM_ARRAYSIZE(options)))
            { group.SetNested(&Component::settings, &Settings::lightingDownsample, static_cast<uint32_t>(index + 1)); }
        }
        ImGui::EndTable();
    }

    bool DrawWorldSettings(EntityRegistry& registry)
    {
        ImGui::SeparatorText("World Settings");
        if (!BeginProperties("World properties")) { return false; }
        bool edited = false;
        const SceneEntity active = registry.GetActiveCamera();
        const NameComponent* name = registry.TryGet<NameComponent>(active);
        Property("Default camera", "Used when opening the map. The editor viewport can select a different camera.");
        if (ImGui::BeginCombo("##DefaultCamera", name ? name->name.c_str() : "None"))
        {
            if (ImGui::Selectable("None", !name) && name) { edited |= registry.SetActiveCamera(NullSceneEntity); }
            for (const SceneEntity entity : registry.GetEntities())
            {
                if (registry.GetLevelId(entity) != PersistentLevelId || !registry.TryGet<CameraComponent>(entity)) { continue; }
                ImGui::PushID(static_cast<int>(entity));
                if (ImGui::Selectable(registry.TryGet<NameComponent>(entity)->name.c_str(), active == entity) && active != entity)
                { edited |= registry.SetActiveCamera(entity); }
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
        ImGui::EndTable();
        return edited;
    }
}
