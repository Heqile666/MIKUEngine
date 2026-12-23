#pragma once
#include "Engine/Animation/SecondaryMotionBinding.h"
#include "Engine/AssetManagement/MeshAsset.h"
#include "Engine/Components/Components.h"
#include <algorithm>
#include <cctype>
#include <string_view>

namespace MIKU::Inspector
{
    inline const ClothSectionInfo* FindClothSection(const SectionPhysicsProfile* profile, const MeshAssetInfo& info,
                                             uint32 section)
    {
        if (!profile) { return nullptr; }
        for (const auto& item : profile->sections)
        {
            if ((item.surface == section || item.outline == section) && item.surface < info.sectionSlots.size() &&
                (item.outline == MeshComponent::AllSections || item.outline < info.sectionSlots.size()))
            { return &item; }
        }
        return nullptr;
    }

    struct SectionPair
    {
        uint32 surface, outline;

        template<typename Edit> void Each(Edit edit) const
        {
            edit(surface);
            if (outline != MeshComponent::AllSections) { edit(outline); }
        }
    };

    inline bool ChainSlot(const MeshAssetInfo& info, uint32 section)
    {
        if (section >= info.sectionSlots.size() || info.sectionSlots[section] >= info.slots.size()) { return false; }
        const auto& slot = info.slots[info.sectionSlots[section]].name;
        constexpr std::string_view pattern = "chain";
        return std::search(slot.begin(), slot.end(), pattern.begin(), pattern.end(),
            [](unsigned char a, char b) { return std::tolower(a) == b; }) != slot.end();
    }

    // The preset owns garment pairs. For other sections, match only a unique
    // surface / Outline slot with the same corner count on the loaded mesh.
    inline SectionPair PaintSurfaces(const MeshAsset* asset, uint32 section, const ClothSectionInfo* panel)
    {
        if (panel) { return {panel->surface, panel->outline}; }
        const SectionPair single{section, MeshComponent::AllSections};
        if (!asset || section >= asset->sections.size()) { return single; }
        const auto& info = asset->info;
        if (section >= info.sectionSlots.size() || info.sectionSlots[section] >= info.slots.size()) { return single; }
        const auto& name = info.slots[info.sectionSlots[section]].name;
        const bool outline = name.size() > 7 && name.compare(name.size() - 7, 7, "Outline") == 0;
        const auto other = info.FindSlot(outline ? name.substr(0, name.size() - 7) : name + "Outline");
        if (!other) { return single; }
        uint32 match = MeshComponent::AllSections;
        for (uint32 i = 0; i < info.sectionSlots.size() && i < asset->sections.size(); ++i)
        {
            if (i == section || asset->sections[i].vertexCount != asset->sections[section].vertexCount) { continue; }
            if (info.sectionSlots[i] == info.sectionSlots[section]) { return single; }
            if (info.sectionSlots[i] == *other)
            {
                if (match != MeshComponent::AllSections) { return single; }
                match = i;
            }
        }
        if (match == MeshComponent::AllSections) { return single; }
        return outline ? SectionPair{match, section} : SectionPair{section, match};
    }

    inline SectionPair ResolvePair(const SkeletalMeshComponent& mesh, uint32 section, SectionPair candidate)
    {
        // An explicit standalone entry records a deliberate unlink, even when
        // its current preset would otherwise pair the surface and outline.
        const auto surface = mesh.PhysicsSurface(section);
        const auto it = mesh.sectionPhysics.find(surface);
        if (it != mesh.sectionPhysics.end())
        { return {surface, it->second.outline}; }
        if (candidate.outline != MeshComponent::AllSections)
        {
            const auto other = candidate.surface == section ? candidate.outline : candidate.surface;
            // A new preset must never absorb an independently configured section.
            if (!mesh.sectionPhysics.count(mesh.PhysicsSurface(other))) { return candidate; }
        }
        return {section, MeshComponent::AllSections};
    }
}
