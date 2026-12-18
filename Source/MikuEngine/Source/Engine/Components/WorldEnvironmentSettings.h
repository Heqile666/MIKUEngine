#pragma once
#include "Engine/AssetManagement/LightingSettings.h"
#include "Rendering/Renderer/Scene/SceneEnvironment.h"

namespace MIKU
{
    struct WorldEnvironmentSettings : SceneEnvironment, LightingSettings
    {
        void SetLightingModel(LightingModel model)
        {
            if (model == lightingModel) { return; }
            lightingModel = model;
            shadowParameters.clear();
            lightingParameters.clear();
            lightingDownsample = model == LightingModel::ContactShadows || model == LightingModel::Silhouette ? 1 : 2;
        }

        bool UsesHdr() const
        { return sceneColor != SceneColorFormat::Automatic || lightingModel != LightingModel::Default; }
        bool operator==(const WorldEnvironmentSettings& other) const
        {
            return worldToReference == other.worldToReference && sceneColor == other.sceneColor &&
                   separateTranslucency == other.separateTranslucency &&
                   additiveDistortion == other.additiveDistortion && clearColor == other.clearColor &&
                   lightingModel == other.lightingModel && shadowParameters == other.shadowParameters &&
                   lightingParameters == other.lightingParameters &&
                   lightingDownsample == other.lightingDownsample;
        }
    };
}
