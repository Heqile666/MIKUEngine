#pragma once

#include "PrimitiveSceneProxy.h"
#include "SceneRenderSettings.h"
#include "Rendering/Material/LightShading.h"

namespace MIKU
{
    struct RenderDirectionalLight
    {
        glm::vec3 direction{-0.4f, 0.8f, 0.6f};
        glm::vec3 color{1.0f};
        float intensity = 1.0f;
    };

    enum class RenderLightType { Directional, Point, Spot };
    struct RenderLight
    {
        RenderLightType type;
        glm::vec3 position, direction, color;
        float intensity, range, coneCosine;
        float innerConeCosine = 1.0f;
        float sourceRadius = 0.0f, sourceLength = 0.0f, falloffExponent = 2.0f;
        bool inverseSquaredFalloff = false, castsShadow = true;
        LightShadingSettings shading;
        std::optional<LightShadowBias> shadowBias;
    };

    class RenderScene
    {
    public:
        RenderScene();
        bool AddPrimitive(PrimitiveSceneProxy* primitive);
        void RemovePrimitive(PrimitiveSceneProxy* primitive);
        const std::vector<PrimitiveSceneProxy*>& GetPrimitives() const { return primitives; }
        const RenderDirectionalLight& GetDirectionalLight() const { return light; }
        void SetDirectionalLight(const RenderDirectionalLight& value);
        void SetLights(std::vector<RenderLight> values);
        const std::vector<RenderLight>& GetLights() const { return lights; }
        const SceneRenderSettings& GetRenderSettings() const { return settings; }
        void SetRenderSettings(const SceneRenderSettings& value) { settings = value; }
        void SetPostProcessShader(RenderBackendShaderHandle shader, ShaderParameterBindings parameters)
        { postProcessShader = shader; postProcessParameters = std::move(parameters); }
        RenderBackendShaderHandle GetPostProcessShader() const { return postProcessShader; }
        const ShaderParameterBindings& GetPostProcessParameters() const { return postProcessParameters; }
        void SetShadingMaskShader(RenderBackendShaderHandle shader, ShaderParameterBindings parameters)
        { shadingMaskShader = shader; shadingMaskParameters = std::move(parameters); }
        RenderBackendShaderHandle GetShadingMaskShader() const { return shadingMaskShader; }
        const ShaderParameterBindings& GetShadingMaskParameters() const { return shadingMaskParameters; }
        void SetLightingShader(RenderBackendShaderHandle shader, ShaderParameterBindings parameters)
        { lightingShader = shader; lightingParameters = std::move(parameters); }
        RenderBackendShaderHandle GetLightingShader() const { return lightingShader; }
        const ShaderParameterBindings& GetLightingParameters() const { return lightingParameters; }
    private:
        // The world owns registered proxies and keeps their addresses stable until removal.
        std::vector<PrimitiveSceneProxy*> primitives;
        RenderDirectionalLight light;
        std::vector<RenderLight> lights;
        SceneRenderSettings settings;
        RenderBackendShaderHandle postProcessShader;
        ShaderParameterBindings postProcessParameters;
        RenderBackendShaderHandle shadingMaskShader;
        ShaderParameterBindings shadingMaskParameters;
        RenderBackendShaderHandle lightingShader;
        ShaderParameterBindings lightingParameters;
    };
}
