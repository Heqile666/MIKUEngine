#pragma once
#include "EntityRegistry.h"
#include <memory>

namespace MIKU
{
    class World;
    class Actor;

    // One persistent level per map. Keep the registry address stable for editor tools.
    class Level final
    {
    public:
        Level() = default;
        Level(const Level&) = delete;
        Level& operator=(const Level&) = delete;

        EntityRegistry& GetEntityRegistry() { return storage->registry; }
        const EntityRegistry& GetEntityRegistry() const { return storage->registry; }
        const WorldSettings& GetWorldSettings() const { return GetEntityRegistry().GetWorldSettings(); }
        const std::vector<SceneEntity>& GetActors() const { return GetEntityRegistry().GetEntities(); }
        Actor GetActor(SceneEntity id);
        Actor SpawnActor(std::string name);
        bool DestroyActor(const Actor& actor);

    private:
        friend class World;
        friend class Actor;
        struct Storage
        {
            EntityRegistry registry;
            std::uint64_t generation = 1;
        };
        void Replace(EntityRegistry&& registry)
        {
            storage->registry = std::move(registry);
            ++storage->generation;
        }
        std::shared_ptr<Storage> storage = std::make_shared<Storage>();
    };

    // Non-owning game-thread handle. EnTT versions guard deletion, the generation guards map swaps.
    class Actor
    {
    public:
        Actor() = default;
        bool IsValid() const { return Registry() != nullptr; }
        SceneEntity GetId() const { return IsValid() ? id : NullSceneEntity; }
        template<class T> T* FindComponent() const
        {
            EntityRegistry* registry = Registry();
            return registry ? registry->TryGet<T>(id) : nullptr;
        }
        template<class T, class... Args> T* AddComponent(Args&&... args) const
        {
            EntityRegistry* registry = Registry();
            return registry ? &registry->Add<T>(id, std::forward<Args>(args)...) : nullptr;
        }
        template<class T> bool RemoveComponent() const
        {
            EntityRegistry* registry = Registry();
            return registry && registry->Remove<T>(id);
        }

        // A single root transform drives all attached components in the simplified model.
        TransformComponent* GetRootComponent() const { return FindComponent<TransformComponent>(); }
        glm::mat4 GetActorTransform() const
        {
            const EntityRegistry* registry = Registry();
            return registry ? registry->GetWorldTransform(id) : glm::mat4(1.f);
        }
        Actor GetAttachParentActor() const
        {
            const EntityRegistry* registry = Registry();
            return registry ? Actor(storage.lock(), registry->GetParent(id)) : Actor{};
        }
        bool AttachToActor(const Actor& parent) const
        {
            EntityRegistry* registry = Registry();
            return registry && registry == parent.Registry() && registry->SetParent(id, parent.id);
        }
        bool DetachFromActor() const
        {
            EntityRegistry* registry = Registry();
            return registry && registry->SetParent(id, NullSceneEntity);
        }
    private:
        friend class Level;
        Actor(const std::shared_ptr<Level::Storage>& level, SceneEntity entity)
            : storage(level), generation(level->generation), id(entity) {}
        EntityRegistry* Registry() const
        {
            const auto level = storage.lock();
            if (!level || generation != level->generation || !level->registry.IsValid(id)) { return nullptr; }
            return &level->registry;
        }
        std::weak_ptr<Level::Storage> storage;
        std::uint64_t generation = 0;
        SceneEntity id = NullSceneEntity;
    };

    inline Actor Level::GetActor(SceneEntity id) { return Actor(storage, id); }
    inline Actor Level::SpawnActor(std::string name) { return GetActor(storage->registry.CreateEntity(std::move(name))); }
    inline bool Level::DestroyActor(const Actor& actor)
    {
        return actor.Registry() == &storage->registry && storage->registry.DestroyEntity(actor.id);
    }
}
