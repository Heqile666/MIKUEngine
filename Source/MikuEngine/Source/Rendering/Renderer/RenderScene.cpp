#include "mikupch.h"
#include "RenderScene.h"

namespace MIKU
{
    RenderScene::RenderScene()
    {
        SetDirectionalLight(light);
    }

    bool RenderScene::AddPrimitive(PrimitiveSceneProxy* primitive)
    {
        if (!primitive) { return Log::Error("Cannot register a null primitive"); }
        if (std::find(primitives.begin(), primitives.end(), primitive) == primitives.end())
        { primitives.push_back(primitive); }
        return true;
    }

    void RenderScene::RemovePrimitive(PrimitiveSceneProxy* primitive)
    {
        primitives.erase(std::remove(primitives.begin(), primitives.end(), primitive), primitives.end());
    }
    void RenderScene::SetDirectionalLight(const RenderDirectionalLight& value)
    {
        SetLights({{RenderLightType::Directional, {}, value.direction, value.color, value.intensity, 0, 0}});
    }

    void RenderScene::SetLights(std::vector<RenderLight> values)
    {
        lights = std::move(values);
        std::stable_partition(lights.begin(), lights.end(), [](const RenderLight& value) { return value.type == RenderLightType::Directional; });
        light = {};
        light.intensity = 0;
        for (const RenderLight& entry : lights)
        {
            if (entry.type == RenderLightType::Directional)
            {
                light = {entry.direction, entry.color, entry.intensity};
                break;
            }
        }
    }
}
