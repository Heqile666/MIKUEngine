#include "mikupch.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "EntityRegistry.h"
#include "Foundation/Mathematics/MathUtility.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <string_view>

namespace MIKU
{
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

    bool IsValidMeshAssetKey(const std::string& key)
    {
        if (key.empty()) { return true; }
        if (key.find_first_of("\\:*?\"<>|") != std::string::npos ||
            std::any_of(key.begin(), key.end(), [](unsigned char c) { return c < 32; })) { return false; }
        size_t start = 0;
        while (start < key.size())
        {
            const std::size_t slash = key.find('/', start);
            const std::size_t end = slash == std::string::npos ? key.size() : slash;
            if (end == start || key[end - 1] == '.' || key[end - 1] == ' ') { return false; }
            if (end == key.size()) { return true; }
            start = end + 1;
        }
        return false;
    }

    bool IsValidAnimationAssetKey(const std::string& key)
    {
        if (!IsValidMeshAssetKey(key)) { return false; }
        const std::size_t filename = key.find_last_of('/') + 1;
        const std::size_t dot = key.rfind('.');
        return dot != std::string::npos && dot > filename &&
               AssetFileExtensions::Equals(std::string_view(key).substr(dot), AssetFileExtensions::Animation);
    }

    bool IsValidShaderAssetKey(const std::string& key)
    {
        if (key.empty()) { return true; }
        if (!IsValidMeshAssetKey(key)) { return false; }
        const std::size_t filename = key.find_last_of('/') + 1;
        const std::size_t dot = key.rfind('.');
        return dot != std::string::npos && dot > filename && AssetFileExtensions::IsShader(std::string_view(key).substr(dot));
    }

    glm::mat4 TransformComponent::LocalToWorld() const
    {
        const glm::mat4 rotation = glm::mat4_cast(glm::quat(glm::radians(rotationDegrees)));
        return glm::scale(glm::translate(glm::mat4(1.0f), position) * rotation, scale);
    }

    glm::vec3 TransformComponent::RotateDirection(const glm::vec3& direction) const
    {
        return glm::quat(glm::radians(rotationDegrees)) * direction;
    }

    bool CameraComponent::HasValidProjection() const
    {
        return verticalFovDegrees > 0.0f && verticalFovDegrees < 180.0f && nearClip > 0.0f &&
               farClip > nearClip && std::isfinite(farClip);
    }

    SceneEntity EntityRegistry::CreateEntity(std::string name)
    {
        SceneEntity entity = NullSceneEntity;
        try
        {
            entity = registry.create();
            registry.emplace<NameComponent>(entity, NameComponent{name.empty() ? "Entity" : std::move(name)});
            registry.emplace<TransformComponent>(entity);
            registry.emplace<VisibilityComponent>(entity);
            entities.push_back(entity);
        }
        catch (const std::bad_alloc&)
        {
            if (entity != NullSceneEntity) { registry.destroy(entity); }
            MIKU_CORE_ERROR("Insufficient memory for a scene entity");
            return NullSceneEntity;
        }
        return entity;
    }

    void EntityRegistry::CopyComponents(SceneEntity source, EntityRegistry& destination, SceneEntity target) const
    {
        CopyComponent<NameComponent>(source, destination, target);
        CopyComponent<TransformComponent>(source, destination, target);
        CopyComponent<VisibilityComponent>(source, destination, target);
        CopyComponent<StaticMeshComponent>(source, destination, target);
        CopyComponent<SkeletalMeshComponent>(source, destination, target);
        CopyComponent<CameraComponent>(source, destination, target);
        CopyComponent<DirectionalLightComponent>(source, destination, target);
        CopyComponent<PointLightComponent>(source, destination, target);
        CopyComponent<SpotLightComponent>(source, destination, target);
        CopyComponent<FolderComponent>(source, destination, target);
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
            if (&sources == &destination.entities)
            {
                const std::vector<SceneEntity> originals = sources;
                return CopyEntitiesTo(originals, destination, appendCopySuffix);
            }
            copies.reserve(sources.size());
            for (const SceneEntity source : sources)
            {
                if (!IsValid(source) || remap.count(source)) { continue; }
                const SceneEntity copy = destination.CreateEntity();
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

    bool EntityRegistry::SetParent(SceneEntity child, SceneEntity parent)
    {
        if (!IsValid(child) || (parent != NullSceneEntity && !IsValid(parent))) { return false; }
        for (SceneEntity next = parent; next != NullSceneEntity; next = GetParent(next))
        {
            if (next == child) { return false; }
        }
        if (parent == NullSceneEntity) { registry.remove<HierarchyComponent>(child); }
        else { registry.emplace_or_replace<HierarchyComponent>(child, HierarchyComponent{parent}); }
        return true;
    }

    glm::mat4 EntityRegistry::GetWorldTransform(SceneEntity entity) const
    {
        glm::mat4 matrix{1.0f};
        for (SceneEntity next = entity; IsValid(next); next = GetParent(next))
        { matrix = registry.get<TransformComponent>(next).LocalToWorld() * matrix; }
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

    bool EntityRegistry::CloneTo(EntityRegistry& destination) const
    {
        if (this == &destination) { return true; }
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
            snapshot.entities.reserve(entities.size());
            for (const SceneEntity entity : entities)
            {
                CopyComponents(entity, snapshot, entity);
                CopyComponent<HierarchyComponent>(entity, snapshot, entity);
                snapshot.entities.push_back(entity);
            }
        }
        catch (const std::bad_alloc&) { return Log::Error("Insufficient memory to copy scene state"); }
        snapshot.activeCamera = activeCamera;
        destination = std::move(snapshot);
        return true;
    }

    bool EntityRegistry::DestroyEntity(SceneEntity entity)
    {
        if (!IsValid(entity)) { return false; }
        if (activeCamera == entity) { activeCamera = NullSceneEntity; }
        for (const SceneEntity child : entities)
        { if (GetParent(child) == entity) { registry.remove<HierarchyComponent>(child); } }
        registry.destroy(entity);
        entities.erase(std::find(entities.begin(), entities.end(), entity));
        return true;
    }

    bool EntityRegistry::SetActiveCamera(SceneEntity entity)
    {
        if (entity != NullSceneEntity && !TryGet<CameraComponent>(entity)) { return false; }
        activeCamera = entity;
        return true;
    }

    bool EntityRegistry::TryGetActiveCamera(SceneCameraPose& pose) const
    {
        return TryGetCameraPose(activeCamera, pose);
    }

    bool EntityRegistry::TryGetCameraPose(SceneEntity entity, SceneCameraPose& pose) const
    {
        const CameraComponent* camera = TryGet<CameraComponent>(entity);
        if (!camera || !TryGet<VisibilityComponent>(entity)->visible ||
            !camera->HasValidProjection())
        { return false; }
        const glm::vec3 position = GetWorldTransform(entity)[3];
        const glm::quat rotation = GetWorldRotation(entity);
        const glm::vec3 forward = rotation * glm::vec3(0, 0, -1), up = rotation * glm::vec3(0, 1, 0);
        if (!glm::all(glm::isfinite(position)) || !glm::all(glm::isfinite(forward)) || !glm::all(glm::isfinite(up))) { return false; }
        pose = {position, forward, up,
                camera->verticalFovDegrees, camera->nearClip, camera->farClip};
        return true;
    }
}
