#pragma once

// 引擎对外聚合头：把引擎当“库”使用时可包含
#include "Foundation/Log/Log.h"
#include "Engine/Core/MikuEngine.h"
#include "Engine/Core/AssetSystem.h"
#include "Engine/Core/RenderSystem.h"
#include "Engine/Scene/World.h"
#include "Engine/Core/Scene.h"  // Legacy Scene alias.
#include "Rendering/Renderer/SceneView.h"
#include "Rendering/Renderer/RasterizationRenderer/RasterizationRenderer.h"
