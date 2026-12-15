#include "mikupch.h"
#include "SceneAssets.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Engine/Scene/Components.h"

namespace MIKU
{

    bool MeshAssetInfo::UsesSlot(const MeshComponent& mesh, size_t index) const
    {
        if (mesh.sectionIndex != MeshComponent::AllSections)
        {
            return mesh.sectionIndex < sectionSlots.size() && sectionSlots[mesh.sectionIndex] == index;
        }
        return std::find(sectionSlots.begin(), sectionSlots.end(), index) != sectionSlots.end();
    }

    const MeshSlotOverrides* MeshAsset::FindOverride(const MeshComponent& mesh, size_t section) const
    {
        return mesh.FindSlotOverride(info.slots[info.sectionSlots[section]].name);
    }

    bool MeshAsset::IsVisibleSection(const MeshComponent& mesh, size_t section,
                                     const MeshSlotOverrides* override) const
    {
        const bool included = mesh.sectionIndex == MeshComponent::AllSections
            ? !sections[section].outlineOnly : mesh.sectionIndex == section;
        return included && (!override || override->visible);
    }

    std::shared_ptr<const AlphaMask> AlphaMask::FromImage(const DecodedImage& image)
    {
        const size_t pixels = size_t(image.GetWidth()) * image.GetHeight();
        const unsigned char* rgba = image.Data();
        size_t pixel = 0;
        while (pixel < pixels && rgba[4 * pixel + 3] == 255) { ++pixel; }
        if (pixel == pixels) { return {}; }
        std::shared_ptr<AlphaMask> mask = std::make_shared<AlphaMask>();
        mask->width = image.GetWidth();
        mask->height = image.GetHeight();
        mask->values.resize(pixels, 255);
        for (; pixel < pixels; ++pixel) { mask->values[pixel] = rgba[4 * pixel + 3]; }
        return mask;
    }

    float AlphaMask::Sample(glm::vec2 uv) const
    {
        const glm::vec2 pixel = glm::fract(uv) * glm::vec2(width, height) - 0.5f;
        const glm::ivec2 base(glm::floor(pixel));
        const glm::vec2 fraction = glm::fract(pixel);
        const auto value = [&](int x, int y)
        { return values[size_t((y + height) % height) * width + (x + width) % width] / 255.0f; };
        return glm::mix(glm::mix(value(base.x, base.y), value(base.x + 1, base.y), fraction.x),
                        glm::mix(value(base.x, base.y + 1), value(base.x + 1, base.y + 1), fraction.x), fraction.y);
    }

    bool SceneAssets::PrepareMeshAsset(const SceneAsset& asset, MeshAsset& prepared, std::string* error)
    {
        if (asset.vertices.empty() || asset.sections.empty() || asset.slots.empty() ||
            asset.vertices.size() > (std::numeric_limits<uint32>::max)() ||
            asset.sections.size() > (std::numeric_limits<uint32>::max)())
        { return Log::Error("Scene requires valid static mesh data", error); }
        for (const SceneMeshSection& section : asset.sections)
        {
            if (section.slotIndex >= asset.slots.size() || !section.vertexCount || section.vertexCount % 3 != 0 ||
                uint64(section.firstVertex) + section.vertexCount > asset.vertices.size())
            { return Log::Error("Invalid mesh section", error); }
        }
        if (asset.skeleton)
        {
            prepared.skin = std::make_unique<MeshSkinning>();
            if (!prepared.skin->Initialize(asset, error)) { return false; }
            prepared.contentRoot = asset.contentRoot;
            prepared.info.skeletonAsset = asset.skeletonAsset;
            prepared.sharedSkeleton = asset.sharedSkeleton;
            // glTF allows identity inverse-bind matrices with translated bind joints.
            // Both a rigid instance and an unedited rig display this evaluated reference surface.
            for (const MeshBone& bone : asset.skeleton->bones) { prepared.info.boneNames.push_back(bone.name); }
        }
        else if (!asset.skinWeights.empty()) { return Log::Error("Skin weights require a skeleton", error); }
        const std::vector<SceneVertex>& reference = prepared.skin ? prepared.skin->referenceVertices : asset.vertices;
        std::vector<std::uint32_t> slots(asset.slots.size(), UINT32_MAX);
        std::set<std::string> reservedNames;
        for (const SceneMeshSection& section : asset.sections)
        {
            slots[section.slotIndex] = 0;
            if (!asset.slots[section.slotIndex].name.empty()) { reservedNames.insert(asset.slots[section.slotIndex].name); }
        }
        std::set<std::string> assignedNames;
        for (size_t i = 0; i < asset.slots.size(); ++i)
        {
            if (slots[i] == UINT32_MAX) { continue; }
            const MeshSlot& defaults = asset.slots[i];
            const std::string base = defaults.name.empty() ? "Material " + std::to_string(i + 1) : defaults.name;
            std::string slot = base;
            if (assignedNames.count(slot) || (defaults.name.empty() && reservedNames.count(slot)))
            {
                size_t suffix = 2;
                do { slot = base + " [" + std::to_string(suffix++) + "]"; }
                while (reservedNames.count(slot) || assignedNames.count(slot));
            }
            assignedNames.insert(slot);
            slots[i] = static_cast<std::uint32_t>(prepared.info.slots.size());
            prepared.info.slots.push_back(defaults);
            prepared.info.slots.back().name = std::move(slot);
        }
        if (!renderResources) { return Log::Error("This world has no render resources", error); }
        auto& resources = *renderResources;
        if (!RegisterModelTexture({}, {}, error)) { return false; }
        std::map<std::filesystem::path, TextureRef> textureCache;
        textureCache[{}] = modelTextures.at("").resource;
        std::map<const std::vector<std::uint8_t>*, TextureRef> embeddedTextures;
        prepared.slotTextures.reserve(prepared.info.slots.size());
        std::map<uint64, std::shared_ptr<const AlphaMask>> alphaMasks;
        for (size_t i = 0; i < asset.slots.size(); ++i)
        {
            if (slots[i] == UINT32_MAX) { continue; }
            const MeshSlot& defaults = asset.slots[i];
            TextureRef& texture = defaults.embeddedBaseColor ? embeddedTextures[defaults.embeddedBaseColor.get()] : textureCache[defaults.baseColor];
            if (!texture)
            {
                const DecodedImage image = defaults.embeddedBaseColor
                    ? DecodedImage(defaults.embeddedBaseColor->data(), defaults.embeddedBaseColor->size()) : DecodedImage(defaults.baseColor);
                if (!image.Data())
                {
                    if (error) { *error = image.GetError(); }
                    return false;
                }
                texture = resources.Color(defaults.name.c_str(), image.Data(), image.GetWidth(), image.GetHeight(), TextureColorSpace::Srgb);
                if (!texture) { return Log::Error("Cannot upload base color for " + defaults.name, error); }
                alphaMasks.emplace(texture->id, AlphaMask::FromImage(image));
            }
            auto& textures = prepared.slotTextures.emplace_back();
            textures.baseColor = texture;
            textures.alpha = alphaMasks[texture->id];
        }
        prepared.geometry = resources.UploadGeometry(reference, false);
        if (!prepared.geometry) { return Log::Error("Invalid mesh or custom vertex stream", error); }
        prepared.pickVertices.reserve(reference.size());
        for (const SceneVertex& vertex : reference) { prepared.pickVertices.push_back({vertex.position, vertex.uv}); }
        prepared.sections.reserve(asset.sections.size());
        prepared.info.sectionNames.reserve(asset.sections.size());
        for (size_t index = 0; index < asset.sections.size(); ++index)
        {
            const SceneMeshSection& section = asset.sections[index];
            const MeshSlot& defaults = asset.slots[section.slotIndex];
            std::string label = section.name.empty() ? defaults.name : section.name;
            if (label.empty()) { label = "Mesh"; }
            prepared.info.sectionSlots.push_back(slots[section.slotIndex]);
            prepared.info.sectionNames.push_back(label + " [" + std::to_string(index + 1) + "]");
            glm::vec3 minimum = reference[section.firstVertex].position, maximum = minimum;
            for (uint32 offset = 1; offset < section.vertexCount; ++offset)
            {
                const glm::vec3& position = reference[size_t(section.firstVertex) + offset].position;
                minimum = glm::min(minimum, position);
                maximum = glm::max(maximum, position);
            }
            prepared.info.boundsMin = index ? glm::min(prepared.info.boundsMin, minimum) : minimum;
            prepared.info.boundsMax = index ? glm::max(prepared.info.boundsMax, maximum) : maximum;
            prepared.sections.push_back({section.firstVertex, section.vertexCount, minimum, maximum, defaults.outlineOnly});
            auto& attributes = prepared.info.sectionAttributes.emplace_back();
            for (const auto& [name, attribute] : section.attributes)
            {
                const auto& values = attribute.values;
                if (name.empty() || attribute.components < 1 || attribute.components > 4 ||
                    values.size() != size_t(section.vertexCount) * attribute.components || values.size() > UINT32_MAX / sizeof(float) ||
                    !std::all_of(values.begin(), values.end(), [](float value) { return std::isfinite(value); }))
                { return Log::Error("Invalid vertex attribute: " + name, error); }
                auto buffer = resources.Buffer(name.c_str(), values.data(), static_cast<uint32>(values.size() * sizeof(float)));
                if (!buffer) { return Log::Error("Cannot upload vertex attribute: " + name, error); }
                attributes.emplace(name, attribute.components);
                prepared.sections.back().attributes.emplace(name, MeshAttributeStream{attribute.components, std::move(buffer)});
            }
        }
        return true;
    }

    bool SceneAssets::UpdatePose(GeometryRef& version, const std::vector<SceneVertex>& vertices,
                                 const std::vector<MeshVertexRange>& ranges) const
    {
        if (!renderResources) { return false; }
        if (!version)
        {
            version = renderResources->UploadGeometry(vertices, true);
            return bool(version);
        }
        return renderResources->UpdateGeometry(version, vertices, ranges);
    }
}
