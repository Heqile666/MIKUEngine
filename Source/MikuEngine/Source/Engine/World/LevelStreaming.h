#pragma once
#include "Level.h"
#include <cmath>
#include <optional>

namespace MIKU
{
    struct LevelStreamingVolume
    {
        glm::vec3 center{}, halfExtent{};
        bool Contains(const glm::vec3& point) const
        {
            return glm::all(glm::lessThanEqual(glm::abs(point - center), halfExtent));
        }
        bool IsValid() const
        {
            for (int i = 0; i < 3; ++i)
            { if (!std::isfinite(center[i]) || !std::isfinite(halfExtent[i]) || halfExtent[i] <= 0.f) { return false; } }
            return true;
        }
        bool operator==(const LevelStreamingVolume& rhs) const
        { return center == rhs.center && halfExtent == rhs.halfExtent; }
    };

    // The reference survives unload. A loaded Level owns its entity list and local world settings.
    struct LevelStreaming
    {
        LevelStreaming() = default;
        LevelStreaming(LevelStreaming&&) noexcept = default;
        LevelStreaming& operator=(LevelStreaming&&) noexcept = default;
        LevelStreaming(const LevelStreaming& rhs)
            : id(rhs.id), map(rhs.map), alwaysLoaded(rhs.alwaysLoaded), loaded(rhs.loaded), visible(rhs.visible),
              volumes(rhs.volumes), level(rhs.level ? std::make_unique<Level>(*rhs.level) : nullptr) {}
        LevelStreaming& operator=(const LevelStreaming& rhs)
        {
            if (this != &rhs) { *this = LevelStreaming(rhs); }
            return *this;
        }

        LevelId id = PersistentLevelId;
        std::string map;
        bool alwaysLoaded = false;
        bool loaded = false;
        bool visible = false;
        std::vector<LevelStreamingVolume> volumes;
        bool Contains(const glm::vec3& viewpoint) const
        {
            for (const auto& volume : volumes) { if (volume.Contains(viewpoint)) { return true; } }
            return false;
        }
        const Level* GetLoadedLevel() const { return level.get(); }

    private:
        friend class EntityRegistry;
        // Adding or removing another reference must not relocate an already loaded level.
        std::unique_ptr<Level> level;
    };
}
