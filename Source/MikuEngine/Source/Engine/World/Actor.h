#pragma once
#include "EntityRegistry.h"

namespace MIKU
{
    // Non-owning game-thread handle. EnTT versions guard deletion, the weak world context guards map swaps.
    class Actor
    {
    public:
        Actor() = default;
        LevelId GetLevelId() const;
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
        glm::mat4 GetActorTransform() const;
        Actor GetAttachParentActor() const;
        bool AttachToActor(const Actor& parent) const;
        bool DetachFromActor() const;
    private:
        friend class Level;
        friend class World;
        Actor(const std::shared_ptr<ActorContext>& owner, SceneEntity entity) : storage(owner), id(entity) {}
        EntityRegistry* Registry() const;
        std::weak_ptr<ActorContext> storage;
        SceneEntity id = NullSceneEntity;
    };
}
