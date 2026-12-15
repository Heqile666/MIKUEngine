#pragma once
#include <nlohmann/json.hpp>

namespace MIKU
{
    inline constexpr int MapFileVersion = 4;

    // Shared by the loader and asset reference visitors. Never manufacture missing JSON fields.
    template<class Json> Json* FindPersistentLevel(Json& document)
    {
        const auto version = document.find("version");
        const auto level = document.find("persistentLevel");
        if (version == document.end() || !version->is_number_integer() || *version != MapFileVersion ||
            level == document.end() || !level->is_object()) { return nullptr; }
        const auto actors = level->find("actors");
        const auto settings = level->find("worldSettings");
        if (actors == level->end() || !actors->is_array() || settings == level->end() || !settings->is_object() ||
            settings->size() != 1 || !settings->contains("activeCamera"))
        { return nullptr; }
        for (const auto& actor : *actors)
        {
            const auto components = actor.find("components");
            if (components == actor.end() || !components->is_object()) { return nullptr; }
        }
        return &*level;
    }
}
