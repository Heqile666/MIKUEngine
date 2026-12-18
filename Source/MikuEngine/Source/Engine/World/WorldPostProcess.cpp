#include "mikupch.h"
#include "World.h"
#include <algorithm>
#include <cmath>

namespace MIKU
{
    void World::UpdatePostProcessVolumes()
    {
        postProcessVolumes.clear();
        for (const auto entity : registry.GetEntities())
        {
            const auto& node = sceneNodes.at(entity);
            const auto* volume = node.volume.get();
            if (!node.visible || !volume || !volume->enabled || volume->blendWeight <= 0.f) { continue; }
            VolumeBounds bounds{entity};
            if (!volume->unbound)
            {
                if (!(std::abs(glm::determinant(node.world)) > 1.e-12f)) { continue; }
                bounds.worldToLocal = glm::inverse(node.world);
                for (int axis = 0; axis < 3; ++axis) { bounds.scale[axis] = glm::length(glm::vec3(node.world[axis])); }
            }
            postProcessVolumes.push_back(bounds);
        }
        // Equal priorities preserve entity order. Keep the settings in the synchronized game-side nodes.
        std::stable_sort(postProcessVolumes.begin(), postProcessVolumes.end(), [&](const auto& a, const auto& b) {
            return sceneNodes.at(a.entity).volume->priority < sceneNodes.at(b.entity).volume->priority;
        });
    }

    float World::VolumeBounds::WeightAt(const PostProcessVolumeComponent& volume, const glm::vec3& camera) const
    {
        if (volume.unbound) { return volume.blendWeight; }
        const glm::vec3 local = worldToLocal * glm::vec4(camera, 1.f);
        const glm::vec3 outside = glm::max(glm::abs(local) - volume.halfExtent, glm::vec3(0.f));
        const float distance = glm::length(outside * scale);
        if (distance == 0.f) { return volume.blendWeight; }
        return distance < volume.blendRadius ? volume.blendWeight * (1.f - distance / volume.blendRadius) : 0.f;
    }

    static void BlendFocus(std::optional<FarDepthOfFieldSettings>& result,
                           const std::optional<FarDepthOfFieldSettings>& settings, float weight)
    {
        if (weight >= 1.f || (!result && !settings)) { result = settings; return; }
        auto focus = result ? *result : *settings;
        const auto& target = settings ? *settings : focus;
        focus.startDistance = glm::mix(focus.startDistance, target.startDistance, weight);
        focus.endDistance = glm::mix(focus.endDistance, target.endDistance, weight);
        focus.maxBlurRadius = glm::mix(result ? focus.maxBlurRadius : 0.f, settings ? target.maxBlurRadius : 0.f, weight);
        focus.temporalWeight = glm::mix(focus.temporalWeight, target.temporalWeight, weight);
        if (weight >= .5f) { focus.stabilizePackedHistory = target.stabilizePackedHistory; }
        result = focus;
    }

    PostProcessSettings World::ResolvePostProcess(const glm::vec3& camera) const
    {
        PostProcessSettings result;
        for (const auto& bounds : postProcessVolumes)
        {
            const auto& volume = *sceneNodes.at(bounds.entity).volume;
            const float weight = bounds.WeightAt(volume, camera);
            if (weight <= 0.f) { continue; }
            const auto& settings = volume.settings;
            for (const auto& entry : settings.postProcessMaterials)
            {
                if (!entry.enabled || entry.blendWeight <= 0.f) { continue; }
                result.postProcessMaterials.push_back({entry.material, weight * entry.blendWeight});
            }
            const auto mask = settings.OverrideMask();
            PostProcessSettings::VisitFields([&](const char*, auto field, auto bit) {
                if (!(mask & bit)) { return; }
                auto& value = result.*field;
                const auto& target = settings.*field;
                using T = std::decay_t<decltype(value)>;
                if constexpr (std::is_same_v<T, float> || std::is_same_v<T, glm::vec3>)
                { value = weight >= 1.f ? target : glm::mix(value, target, weight); }
                else if constexpr (std::is_same_v<T, std::optional<FarDepthOfFieldSettings>>)
                { BlendFocus(value, target, weight); }
                else if (weight >= .5f) { value = target; }
            });
        }
        return result;
    }
}
