#pragma once
#include "SceneEnvironment.h"
#include <optional>
#include "PrimitiveSceneProxy.h"
#include "LightSceneProxy.h"
#include <list>
#include <map>
#include <unordered_map>

namespace MIKU
{
    // IDs are opaque and local to one render scene.
    using PrimitiveId = uint32;
    struct PrimitiveSceneInfo
    {
        PrimitiveId id;
        PrimitiveSceneProxy proxy;
    };

    struct SceneEnvironmentProxy : SceneEnvironment
    {
        ShaderBindings shadingMask, lighting;
        bool UsesHdr() const { return sceneColor != SceneColorFormat::Automatic || shadingMask.shader || lighting.shader; }
    };

    struct SceneUpdateBatch
    {
        struct Transform { PrimitiveId id; glm::mat4 localToWorld; };
        struct Visibility { PrimitiveId id; bool visible; };
        struct InstanceUpdate { PrimitiveId id; InstanceFrame frame; };
        struct EmitterTime { PrimitiveId id; double cycles; };
        struct DynamicData
        {
            PrimitiveId id;
            GeometryRef deformation;
            std::vector<std::pair<glm::vec3, glm::vec3>> sectionBounds;
            using PrimitiveVectors = std::vector<std::pair<std::string, glm::vec4>>;
            PrimitiveVectors primitiveVectors;
            std::map<uint32, PrimitiveVectors> sectionPrimitiveVectors;
        };
        std::vector<PrimitiveId> removed;
        std::vector<PrimitiveSceneInfo> addedOrChanged;
        std::vector<Transform> transforms;
        std::vector<Visibility> visibility;
        std::vector<InstanceUpdate> instanceUpdates;
        std::vector<EmitterTime> emitterTimes;
        std::vector<DynamicData> dynamicData;
        std::optional<std::vector<LightSceneProxy>> lights;
        std::optional<SceneEnvironmentProxy> environment;
        bool IsEmpty() const
        {
            return removed.empty() && addedOrChanged.empty() && transforms.empty() && visibility.empty() &&
                   dynamicData.empty() && instanceUpdates.empty() && emitterTimes.empty() && !lights && !environment;
        }
    };

    // Persistent primitives, lights and environment shared by views of the same world.
    class Scene
    {
    public:
        Scene() = default;
        Scene(const Scene&) = delete;
        Scene& operator=(const Scene&) = delete;
        void Reset();
        void ApplyUpdates(SceneUpdateBatch&& updates);
        // Shared between views until a resource-bearing update is applied.
        using FrameResources = std::vector<std::shared_ptr<const ResourceVersion>>;
        std::shared_ptr<const FrameResources> GetFrameResources() const;
        uint64 GetRevision() const { return revision; }
        uint64 GetGeneration() const { return generation; }
        uint64 GetPrimitiveBuildCount() const { return primitiveBuildCount; }
        const PrimitiveSceneProxy* FindPrimitive(PrimitiveId id) const
        {
            const auto it = byId.find(id);
            return it == byId.end() ? nullptr : &it->second->proxy;
        }
        const std::vector<const PrimitiveSceneProxy*>& GetPrimitives() const { return primitives; }
        bool HasShadowLights() const;
        const std::vector<LightSceneProxy>& GetLights() const { return lights; }
        const SceneEnvironmentProxy& GetEnvironment() const { return environment; }
    private:
        // Keep draw order and proxy addresses stable when IDs are reused or visibility changes.
        using PrimitiveList = std::list<PrimitiveSceneInfo>;
        PrimitiveList registered;
        std::unordered_map<PrimitiveId, PrimitiveList::iterator> byId;
        std::vector<const PrimitiveSceneProxy*> primitives;
        mutable std::shared_ptr<const FrameResources> frameResources;
        uint64 generation = 1, revision = 0, primitiveBuildCount = 0;
        std::vector<LightSceneProxy> lights;
        SceneEnvironmentProxy environment;
    };
}
