#pragma once
#include "MeshDrawCommand.h"
#include "Rendering/Renderer/View/SceneView.h"
#include "Rendering/Shader/ShaderLibrary.h"

namespace MIKU
{
    enum class MeshPass { PrePass, BasePass, TranslucencyDepth, Translucency, ShadowDepth, CustomDepth, SelectionDepth, Distortion };

    struct MeshPassProcessor
    {
        const ShaderLibrary& shaders;
        SceneViewMode viewMode;
        bool depthPrimed;
        const SceneShadowProjection* shadow;
        bool separateTranslucency = false;
        bool directionalShadow = false;

        static bool CanCastShadow(const MeshBatch& batch, SceneViewMode mode);

        MeshDrawCommand* Add(std::vector<MeshDrawCommand>& list, MeshPass pass, const MeshBatch& batch,
                 bool sky, bool mirrored, float distance, uint32 index) const;
    };
}
