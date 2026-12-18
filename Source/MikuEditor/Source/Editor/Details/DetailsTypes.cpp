#include "DetailsTypes.h"
#include "Engine/AssetManagement/AssetManager.h"

namespace MIKU
{
    const Material& InspectorAssets::ResolveMaterial(const MeshSlot& slot, const MeshSlotOverrides* overrides) const
    {
        return selection.assetManager ? selection.assetManager->ResolveMaterial(slot, overrides) : slot.material;
    }

    bool ShaderAssignment::MatchesTargets(const EntityRegistry& registry) const
    {
        if (modelBindings.empty()) { return true; } // Browser actions use the current selection immediately.
        if (modelBindings.size() != targets.size()) { return false; }
        for (std::size_t index = 0; index < targets.size(); ++index)
        {
            const MeshComponent* mesh = registry.GetMesh(targets[index]);
            const std::pair<std::string, std::uint32_t>& binding = modelBindings[index];
            if (!mesh || mesh->asset != binding.first || mesh->sectionIndex != binding.second) { return false; }
        }
        return true;
    }
}
