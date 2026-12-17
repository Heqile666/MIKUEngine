#include "mikupch.h"
#include "Actor.h"

namespace MIKU
{
    LevelId Actor::GetLevelId() const
    {
        const auto* registry = Registry();
        return registry ? registry->GetLevelId(id) : PersistentLevelId;
    }

    glm::mat4 Actor::GetActorTransform() const
    {
        const EntityRegistry* registry = Registry();
        return registry ? registry->GetWorldTransform(id) : glm::mat4(1.f);
    }

    Actor Actor::GetAttachParentActor() const
    {
        const EntityRegistry* registry = Registry();
        return registry ? Actor(storage.lock(), registry->GetParent(id)) : Actor{};
    }

    bool Actor::AttachToActor(const Actor& parent) const
    {
        EntityRegistry* registry = Registry();
        return registry && registry == parent.Registry() && registry->SetParent(id, parent.id);
    }

    bool Actor::DetachFromActor() const
    {
        EntityRegistry* registry = Registry();
        return registry && registry->SetParent(id, NullSceneEntity);
    }

    EntityRegistry* Actor::Registry() const
    {
        const auto owner = storage.lock();
        return owner && owner->registry->IsValid(id) ? owner->registry : nullptr;
    }
}
