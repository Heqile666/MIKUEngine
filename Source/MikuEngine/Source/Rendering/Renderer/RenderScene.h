#pragma once

#include "PrimitiveSceneProxy.h"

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
    private:
        // The world owns registered proxies and keeps their addresses stable until removal.
        std::vector<PrimitiveSceneProxy*> primitives;
        RenderDirectionalLight light;
        std::vector<RenderLight> lights;
    };
}
