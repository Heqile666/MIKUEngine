#pragma once
#include "WorldSettings.h"
#include <cstdint>
#include <memory>
#include <vector>

namespace MIKU
{
    class EntityRegistry;
    class World;
    class Actor;
    using LevelId = std::uint32_t;
    inline constexpr LevelId PersistentLevelId = 0;

    // Worlds keep a stable registry address. Replacing the entire map retires this token.
    struct ActorContext
    {
        EntityRegistry* registry;
    };

    class Level final
    {
    public:
        // Map metadata travels with the package. The last saved revision is shared by undo snapshots.
        const std::string& GetUserData() const { return userData; }
        const std::string& SavedRevision() const { return *revision; }
        void MarkSaved(std::string hash) const { *revision = std::move(hash); }
        LevelId GetId() const { return id; }
        const WorldSettings& GetWorldSettings() const { return settings; }
        const std::vector<SceneEntity>& GetActors() const { return actors; }
        Actor GetActor(SceneEntity entity) const;
        Actor SpawnActor(std::string name);
        bool DestroyActor(const Actor& actor);

    private:
        friend class World;
        friend class EntityRegistry;
        LevelId id = PersistentLevelId;
        std::string userData;
        std::shared_ptr<std::string> revision = std::make_shared<std::string>();
        WorldSettings settings;
        std::vector<SceneEntity> actors;
        std::weak_ptr<ActorContext> context;
    };
}
