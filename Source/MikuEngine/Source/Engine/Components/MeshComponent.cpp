#include "mikupch.h"
#include "Components.h"
#include "Engine/AssetManagement/MeshAsset.h"

namespace MIKU
{
    bool MeshComponent::SetSlotMaterial(const std::string& slot, const std::string& asset)
    {
        if (slot.empty()) { return false; }
        const auto* previous = FindSlotOverride(slot);
        MeshSlotOverrides replacement;
        replacement.materialAsset = asset;
        if (previous) { replacement.visible = previous->visible; }
        if (previous ? *previous == replacement : replacement.IsDefault()) { return false; }
        if (replacement.IsDefault()) { slotOverrides.erase(slot); }
        else { slotOverrides[slot] = std::move(replacement); }
        return true;
    }

    bool MeshComponent::UsesSlot(const MeshAssetInfo& info, size_t index) const
    {
        if (sectionIndex != MeshComponent::AllSections)
        {
            return sectionIndex < info.sectionSlots.size() && info.sectionSlots[sectionIndex] == index;
        }
        return std::find(info.sectionSlots.begin(), info.sectionSlots.end(), index) != info.sectionSlots.end();
    }

    const MeshSlotOverrides* MeshComponent::FindSectionOverride(const MeshAsset& model, size_t section) const
    {
        return FindSlotOverride(model.info.slots[model.info.sectionSlots[section]].name);
    }

    bool MeshComponent::IsVisibleSection(const MeshAsset& model, size_t section,
                                     const MeshSlotOverrides* override) const
    {
        const bool included = sectionIndex == MeshComponent::AllSections
            ? !model.sections[section].outlineOnly : sectionIndex == section;
        return included && (!override || override->visible);
    }
}
