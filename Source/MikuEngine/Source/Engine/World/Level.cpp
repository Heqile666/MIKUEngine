#include "mikupch.h"
#include "Level.h"
#include "Actor.h"

namespace MIKU
{
    Actor Level::GetActor(SceneEntity entity) const
    {
        const auto owner = context.lock();
        if (!owner || !owner->registry->IsValid(entity) || owner->registry->GetLevelId(entity) != id) { return {}; }
        return Actor(owner, entity);
    }

    Actor Level::SpawnActor(std::string name)
    {
        const auto owner = context.lock();
        return owner ? GetActor(owner->registry->CreateEntityInLevel(id, std::move(name))) : Actor{};
    }

    bool Level::DestroyActor(const Actor& actor)
    {
        const auto owner = context.lock();
        return owner && actor.Registry() == owner->registry && actor.GetLevelId() == id && owner->registry->DestroyEntity(actor.id);
    }
}
