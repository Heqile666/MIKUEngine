#pragma once
#include "Rendering/RenderBackend/RenderBackendTypes.h"

namespace MIKU
{
    struct SceneDepth
    {
        // Scene depth increases towards the camera, including in orthographic views.
        static constexpr float Far = 0.0f;
        static constexpr RenderBackendCompareOp Test = RenderBackendCompareOp::Greater;
        static constexpr RenderBackendCompareOp TestOrEqual = RenderBackendCompareOp::GreaterOrEqual;
    };
}
