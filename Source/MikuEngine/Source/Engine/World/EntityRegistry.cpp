#include "mikupch.h"
#include "EntityRegistry.h"
#include "Foundation/Mathematics/MathUtility.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <map>

namespace MIKU
{
    SceneEntity EntityRegistry::GetActiveEnvironment() const
    {
        // Resolve ties in level order so duplication, undo and map reload have the same result.
        if (registry.view<const WorldEnvironmentComponent>().empty()) { return NullSceneEntity; }
        for (const auto entity : entities)
        {
            if (TryGet<WorldEnvironmentComponent>(entity) && IsVisible(entity)) { return entity; }
        }
        return NullSceneEntity;
    }

    const WorldEnvironmentSettings& EntityRegistry::GetRenderSettings() const
    {
        static const WorldEnvironmentSettings defaults;
        const auto* environment = TryGet<WorldEnvironmentComponent>(GetActiveEnvironment());
        return environment ? environment->settings : defaults;
    }

    MeshComponent* EntityRegistry::GetMesh(SceneEntity entity)
    {
        if (StaticMeshComponent* mesh = TryGet<StaticMeshComponent>(entity)) { return mesh; }
        return TryGet<SkeletalMeshComponent>(entity);
    }

    const MeshComponent* EntityRegistry::GetMesh(SceneEntity entity) const
    {
        if (const StaticMeshComponent* mesh = TryGet<StaticMeshComponent>(entity)) { return mesh; }
        return TryGet<SkeletalMeshComponent>(entity);
    }

    void EntityRegistry::SetMeshType(SceneEntity entity, bool skeletal)
    {
        if (!IsValid(entity)) { return; }
        if (skeletal)
        {
            MeshComponent& target = registry.get_or_emplace<SkeletalMeshComponent>(entity);
            if (StaticMeshComponent* previous = TryGet<StaticMeshComponent>(entity))
            {
                target = std::move(static_cast<MeshComponent&>(*previous));
                registry.remove<StaticMeshComponent>(entity);
            }
        }
        else
        {
            MeshComponent& target = registry.get_or_emplace<StaticMeshComponent>(entity);
            if (SkeletalMeshComponent* previous = TryGet<SkeletalMeshComponent>(entity))
            {
                target = std::move(static_cast<MeshComponent&>(*previous));
                registry.remove<SkeletalMeshComponent>(entity);
            }
        }
    }

    namespace
    {
        using EntityTraits = entt::entt_traits<SceneEntity>;

        // Independent maps can have the same slot numbers. Give new slots and recycled
        // ones distinct generations, skipping EnTT's tombstone version. IDs are still
        // transient and registry-local: generations eventually wrap.
        EntityTraits::version_type NextGeneration()
        {
            static std::atomic_uint32_t sequence{0};
            return static_cast<EntityTraits::version_type>(
                sequence.fetch_add(1, std::memory_order_relaxed) % EntityTraits::version_mask);
        }
    }

    void EntityRegistry::ReleaseEntity(SceneEntity entity)
    {
        auto version = NextGeneration();
        if (version == EntityTraits::to_version(entity)) { version = NextGeneration(); }
        registry.destroy(entity, version);
    }

    SceneEntity EntityRegistry::CreateEntityInLevel(LevelId id, std::string name)
    {
        Level* level = LoadedLevel(id);
        if (!level) { return NullSceneEntity; }
        SceneEntity entity = NullSceneEntity;
        try
        {
            const auto& slots = registry.storage<SceneEntity>();
            if (slots.empty()) { initialVersion = NextGeneration(); }
            if (slots.free_list() < slots.size()) { entity = registry.create(); }
            else
            {
                const auto index = static_cast<EntityTraits::entity_type>(slots.size());
                entity = registry.create(EntityTraits::construct(index, initialVersion));
            }
            registry.emplace<NameComponent>(entity, NameComponent{name.empty() ? "Entity" : std::move(name)});
            registry.emplace<TransformComponent>(entity);
            registry.emplace<VisibilityComponent>(entity);
            registry.emplace<Membership>(entity, Membership{id});
            level->entities.push_back(entity);
            if (entities.empty() || GetLevelId(entities.back()) <= id) { entities.push_back(entity); }
            else
            {
                const auto next = std::upper_bound(entities.begin(), entities.end(), id,
                    [&](LevelId key, SceneEntity other) { return key < GetLevelId(other); });
                entities.insert(next, entity);
            }
        }
        catch (const std::bad_alloc&)
        {
            if (entity != NullSceneEntity)
            {
                if (!level->entities.empty() && level->entities.back() == entity) { level->entities.pop_back(); }
                ReleaseEntity(entity);
            }
            MIKU_CORE_ERROR("Insufficient memory for a scene entity");
            return NullSceneEntity;
        }
        return entity;
    }

    void EntityRegistry::CopyComponents(SceneEntity source, EntityRegistry& destination, SceneEntity target) const
    {
        VisitComponentTypes([&](auto* type) {
            CopyComponent<std::remove_pointer_t<decltype(type)>>(source, destination, target);
        });
    }

    SceneEntity EntityRegistry::DuplicateEntity(SceneEntity source)
    {
        const std::vector<SceneEntity> copies = CopyEntitiesTo({source}, *this, true);
        return copies.empty() ? NullSceneEntity : copies.front();
    }

    std::vector<SceneEntity> EntityRegistry::CopyEntitiesTo(const std::vector<SceneEntity>& sources,
                                                            EntityRegistry& destination, bool appendCopySuffix) const
    {
        std::vector<SceneEntity> copies;
        std::map<SceneEntity, SceneEntity> remap;
        try
        {
            // Duplicating a level's own entity list can grow the very vector we are traversing.
            if (&sources == &destination.entities || &sources == &destination.persistentLevel.entities ||
                std::any_of(destination.streamingLevels.begin(), destination.streamingLevels.end(),
                    [&](const auto& entry) { return entry.level && &entry.level->entities == &sources; }))
            {
                const std::vector<SceneEntity> originals = sources;
                return CopyEntitiesTo(originals, destination, appendCopySuffix);
            }
            copies.reserve(sources.size());
            for (const SceneEntity source : sources)
            {
                if (!IsValid(source) || remap.count(source)) { continue; }
                const SceneEntity copy = (&destination == this)
                    ? destination.CreateEntityInLevel(GetLevelId(source), "Entity") : destination.CreateEntity();
                if (copy == NullSceneEntity) { break; }
                copies.push_back(copy);
                remap.emplace(source, copy);
                CopyComponents(source, destination, copy);
                if (appendCopySuffix) { destination.registry.get<NameComponent>(copy).name += " Copy"; }
            }
            if (copies.size() == sources.size())
            {
                for (const std::pair<const SceneEntity, SceneEntity>& entry : remap)
                {
                    const SceneEntity parent = GetParent(entry.first);
                    const std::map<SceneEntity, SceneEntity>::const_iterator found = remap.find(parent);
                    if (found != remap.end()) { destination.SetParent(entry.second, found->second); }
                    else if (&destination == this && parent != NullSceneEntity) { destination.SetParent(entry.second, parent); }
                }
                return copies;
            }
        }
        catch (const std::bad_alloc&) { MIKU_CORE_ERROR("Insufficient memory to copy scene entities"); }
        for (const SceneEntity copy : copies) { destination.DestroyEntity(copy); }
        return {};
    }

    SceneEntity EntityRegistry::GetParent(SceneEntity entity) const
    {
        const HierarchyComponent* link = TryGet<HierarchyComponent>(entity);
        return link && IsValid(link->parent) ? link->parent : NullSceneEntity;
    }

    static bool ComputeRelativeTransform(const EntityRegistry& registry, SceneEntity child, SceneEntity parent,
                                         TransformComponent& result)
    {
        const glm::mat4 world = registry.GetWorldTransform(child);
        const glm::mat4 target = registry.GetWorldTransform(parent);
        const glm::mat3 basis(target);
        const float volume = glm::length(basis[0]) * glm::length(basis[1]) * glm::length(basis[2]);
        if (std::abs(glm::determinant(basis)) <= 1.e-6f * volume) { return false; }

        result.position = glm::vec3(glm::inverse(target) * world[3]);
        const glm::quat rotation = glm::normalize(glm::inverse(registry.GetWorldRotation(parent)) *
                                                  registry.GetWorldRotation(child));
        // Keep the paired Euler angles consistent when yaw is close to +/-90 degrees.
        result.rotationDegrees = glm::vec3(glm::degrees(glm::eulerAngles(glm::normalize(glm::dquat(rotation)))));
        // A rotated child under nonuniform scale can acquire shear. Our TRS representation
        // keeps the camera/light orientation and the world length of each mesh axis.
        const glm::mat3 axes = basis * glm::mat3_cast(rotation);
        for (int i = 0; i < 3; ++i)
        {
            const glm::vec3 previous(world[i]);
            result.scale[i] = std::copysign(glm::length(previous) / glm::length(axes[i]), glm::dot(previous, axes[i]));
        }
        return glm::all(glm::isfinite(result.position)) && glm::all(glm::isfinite(result.rotationDegrees)) &&
               glm::all(glm::isfinite(result.scale));
    }

    bool EntityRegistry::SetParent(SceneEntity child, SceneEntity parent, AttachmentRule rule)
    {
        if (!IsValid(child) || (parent != NullSceneEntity && !IsValid(parent))) { return false; }
        if (parent != NullSceneEntity && GetLevelId(child) != GetLevelId(parent)) { return false; }
        for (SceneEntity next = parent; next != NullSceneEntity; next = GetParent(next))
        {
            if (next == child) { return false; }
        }
        if (GetParent(child) == parent) { return true; }
        TransformComponent relative;
        if (rule == AttachmentRule::KeepWorld && !ComputeRelativeTransform(*this, child, parent, relative)) { return false; }
        if (parent == NullSceneEntity) { registry.remove<HierarchyComponent>(child); }
        else { registry.emplace_or_replace<HierarchyComponent>(child, HierarchyComponent{parent}); }
        if (rule == AttachmentRule::KeepWorld) { registry.get<TransformComponent>(child) = relative; }
        return true;
    }

    glm::mat4 EntityRegistry::GetWorldTransform(SceneEntity entity) const
    {
        glm::mat4 matrix{1.0f};
        for (SceneEntity next = entity; IsValid(next); next = GetParent(next))
        { matrix = registry.get<TransformComponent>(next).GetRelativeTransform() * matrix; }
        return matrix;
    }

    glm::quat EntityRegistry::GetWorldRotation(SceneEntity entity) const
    {
        glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
        for (SceneEntity next = entity; IsValid(next); next = GetParent(next))
        { rotation = glm::quat(glm::radians(registry.get<TransformComponent>(next).rotationDegrees)) * rotation; }
        return rotation;
    }

    bool EntityRegistry::AimWorldDirection(SceneEntity entity, glm::vec3 localAxis, glm::vec3 worldDirection)
    {
        TransformComponent* transform = TryGet<TransformComponent>(entity);
        const float axisLength = glm::length(localAxis);
        const float directionLength = glm::length(worldDirection);
        if (!transform || !std::isfinite(axisLength) || !std::isfinite(directionLength) ||
            axisLength < 1e-6f || directionLength < 1e-6f) { return false; }
        localAxis /= axisLength;
        const glm::vec3 desired = glm::inverse(GetWorldRotation(entity)) * (worldDirection / directionLength);
        const glm::vec3 difference = desired - localAxis;
        if (glm::dot(difference, difference) < 1e-12f) { return false; }
        const glm::quat rotation(glm::radians(transform->rotationDegrees));
        const glm::quat correction(localAxis, glm::normalize(desired));
        transform->rotationDegrees = glm::degrees(glm::eulerAngles(glm::normalize(rotation * correction)));
        return true;
    }

    bool EntityRegistry::TryGetLightAimRotation(SceneEntity entity, glm::quat& orientation) const
    {
        glm::vec3 ray;
        if (const DirectionalLightComponent* sun = TryGet<DirectionalLightComponent>(entity)) { ray = sun->LocalRay(); }
        else if (const SpotLightComponent* spot = TryGet<SpotLightComponent>(entity)) { ray = spot->LocalRay(); }
        else { return false; }
        const float length = glm::length(ray);
        if (length < 1e-6f || !std::isfinite(length)) { return false; }
        // A legacy light may have any authored local direction. Align the gizmo's +Z with its rays.
        orientation = GetWorldRotation(entity) * glm::quat(glm::vec3(0, 0, 1), ray / length);
        return true;
    }

    bool EntityRegistry::HasSameEntities(const EntityRegistry& other) const
    {
        if (entities != other.entities || persistentLevel.entities != other.persistentLevel.entities ||
            streamingLevels.size() != other.streamingLevels.size() || nextLevel != other.nextLevel) { return false; }
        for (size_t i = 0; i < streamingLevels.size(); ++i)
        {
            const auto& a = streamingLevels[i];
            const auto& b = other.streamingLevels[i];
            if (a.id != b.id || a.map != b.map || a.visible != b.visible || a.alwaysLoaded != b.alwaysLoaded ||
                a.loaded != b.loaded || a.volumes != b.volumes) { return false; }
            if (a.loaded && (a.level->entities != b.level->entities ||
                a.level->settings.activeCamera != b.level->settings.activeCamera)) { return false; }
        }
        // Also catch a spawn/delete pair within one transaction that only changes the free list.
        const auto* a = registry.storage<SceneEntity>();
        const auto* b = other.registry.storage<SceneEntity>();
        if (!a || !b) { return a == b; }
        return a->size() == b->size() && a->free_list() == b->free_list() &&
               (!a->size() || std::equal(a->data(), a->data() + a->size(), b->data()));
    }

    bool EntityRegistry::CloneTo(EntityRegistry& destination) const
    {
        if (this == &destination) { return true; }
        if (destination.IsWorldRegistry()) { return Log::Error("Cannot clone over a live world"); }
        EntityRegistry snapshot;
        try
        {
            // Preserve the free list as well as live handles. Recreating only live IDs
            // would let an expired handle refer to a new object after the next edit.
            using EntityStorage = entt::registry::storage_for_type<SceneEntity>;
            const EntityStorage& source = *registry.storage<SceneEntity>();
            EntityStorage& target = snapshot.registry.storage<SceneEntity>();
            target.reserve(source.size());
            for (std::size_t index = 0; index < source.size(); ++index)
            {
                const SceneEntity handle = source.data()[index];
                if (target.emplace(handle) != handle) { return Log::Error("Cannot preserve scene entity identity"); }
            }
            target.free_list(source.free_list());
            snapshot.initialVersion = initialVersion;
            snapshot.entities.reserve(entities.size());
            for (const SceneEntity entity : entities)
            {
                CopyComponents(entity, snapshot, entity);
                CopyComponent<HierarchyComponent>(entity, snapshot, entity);
                CopyComponent<Membership>(entity, snapshot, entity);
                snapshot.entities.push_back(entity);
            }
            snapshot.persistentLevel = persistentLevel;
            snapshot.streamingLevels = streamingLevels;
            snapshot.currentLevel = currentLevel;
            snapshot.nextLevel = nextLevel;
        }
        catch (const std::bad_alloc&) { return Log::Error("Insufficient memory to copy scene state"); }
        destination = std::move(snapshot);
        return true;
    }

    bool EntityRegistry::DestroyEntity(SceneEntity entity)
    {
        if (!IsValid(entity)) { return false; }
        // Resolve every direct child while the complete ancestor chain still exists.
        auto& levelEntities = LoadedLevel(GetLevelId(entity))->entities;
        std::vector<std::pair<SceneEntity, TransformComponent>> detached;
        for (const SceneEntity child : levelEntities)
        {
            if (GetParent(child) != entity) { continue; }
            TransformComponent relative;
            if (!ComputeRelativeTransform(*this, child, NullSceneEntity, relative)) { return false; }
            detached.emplace_back(child, relative);
        }
        for (const auto& [child, transform] : detached)
        {
            registry.remove<HierarchyComponent>(child);
            registry.get<TransformComponent>(child) = transform;
        }
        ClearCamera(entity);
        levelEntities.erase(std::find(levelEntities.begin(), levelEntities.end(), entity));
        ReleaseEntity(entity);
        entities.erase(std::find(entities.begin(), entities.end(), entity));
        return true;
    }

    bool EntityRegistry::SetActiveCamera(SceneEntity entity)
    {
        if (entity != NullSceneEntity && !TryGet<CameraComponent>(entity)) { return false; }
        if (entity != NullSceneEntity && GetLevelId(entity) != PersistentLevelId) { return false; }
        persistentLevel.settings.activeCamera = entity;
        return true;
    }

    bool EntityRegistry::TryGetActiveCamera(SceneCameraPose& pose) const
    {
        return TryGetCameraPose(GetActiveCamera(), pose);
    }

    bool EntityRegistry::TryGetCameraPose(SceneEntity entity, SceneCameraPose& pose) const
    {
        const CameraComponent* camera = TryGet<CameraComponent>(entity);
        if (!camera || !IsVisible(entity) ||
            !camera->HasValidProjection())
        { return false; }
        const glm::vec3 position = GetWorldTransform(entity)[3];
        const glm::quat rotation = GetWorldRotation(entity);
        const glm::vec3 forward = rotation * glm::vec3(0, 0, -1), up = rotation * glm::vec3(0, 1, 0);
        if (!glm::all(glm::isfinite(position)) || !glm::all(glm::isfinite(forward)) || !glm::all(glm::isfinite(up))) { return false; }
        pose = {position, forward, up,
                camera->verticalFovDegrees, camera->nearClip, camera->farClip, camera->projectionOffset, camera->infiniteFarPlane};
        return true;
    }
}
