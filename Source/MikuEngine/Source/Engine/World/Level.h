#pragma once
#include "WorldSettings.h"
#include <cstdint>
#include <memory>
#include <vector>

namespace MIKU
{
    class EntityRegistry;
    using LevelId = std::uint32_t;
    inline constexpr LevelId PersistentLevelId = 0;

    class Level final
    {
    public:
        // Map metadata travels with the package. The last saved revision is shared by undo snapshots.
        const std::string& GetUserData() const { return userData; }
        const std::string& SavedRevision() const { return *revision; }
        void MarkSaved(std::string hash) const { *revision = std::move(hash); }
        LevelId GetId() const { return id; }
        const WorldSettings& GetWorldSettings() const { return settings; }
        const std::vector<SceneEntity>& GetEntities() const { return entities; }

    private:
        friend class EntityRegistry;
        LevelId id = PersistentLevelId;
        std::string userData;
        std::shared_ptr<std::string> revision = std::make_shared<std::string>();
        WorldSettings settings;
        std::vector<SceneEntity> entities;
    };
}
