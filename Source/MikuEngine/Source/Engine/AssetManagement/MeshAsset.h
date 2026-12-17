#pragma once
#include "SceneAsset.h"
#include "TextureAsset.h"
#include "Engine/Animation/MeshSkinning.h"
#include <map>

namespace MIKU
{
    struct MeshAssetInfo
    {
        std::vector<std::string> sectionNames;
        std::vector<MeshSlot> slots;
        std::optional<size_t> FindSlot(const std::string& name) const
        {
            for (size_t i = 0; i < slots.size(); ++i) { if (slots[i].name == name) { return i; } }
            return std::nullopt;
        }
        std::vector<std::string> boneNames;
        std::string skeletonAsset;
        std::vector<std::uint32_t> sectionSlots;
        glm::vec3 boundsMin{}, boundsMax{};
        std::vector<std::map<std::string, uint32>> sectionAttributes;
    };

    struct PickVertex { glm::vec3 position; glm::vec2 uv; };
    struct MeshSection
    {
        uint32 firstVertex, vertexCount;
        glm::vec3 boundsMin{}, boundsMax{};
        bool outlineOnly = false;
        std::map<std::string, MeshAttributeStream> attributes;
    };
    // GPU storage is kept out of the CPU slot metadata used by the editor.
    struct MeshSlotTextures : ResourceVersion
    {
        TextureRef baseColor;
        std::shared_ptr<const AlphaMask> alpha;
    };

    struct MeshAsset
    {
        MeshAssetInfo info;
        std::vector<MeshSlotTextures> slotTextures;
        std::vector<PickVertex> pickVertices;
        std::unique_ptr<MeshSkinning> skin;
        std::filesystem::path contentRoot;
        std::shared_ptr<const SkeletonAsset> sharedSkeleton;
        using ClipBindings = std::map<std::string, std::shared_ptr<const CompiledAnimation>>;
        mutable ClipBindings animations;
        GeometryRef geometry;
        std::vector<MeshSection> sections;
    };
    using MeshAssetMap = std::map<std::string, MeshAsset>;
}
