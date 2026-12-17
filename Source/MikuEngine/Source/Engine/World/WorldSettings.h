#pragma once
#include "Engine/Components/Components.h"

namespace MIKU
{
    // Stored with the registry so undo, load and map replacement are atomic.
    struct WorldSettings
    {
        SceneEntity activeCamera = NullSceneEntity;
    };
}
