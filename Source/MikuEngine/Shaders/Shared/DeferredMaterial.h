#pragma once
#ifdef __cplusplus
#include "SceneDrawData.h"
namespace MIKU::SceneShader
{
#endif
struct DeferredMaterial
{
#define MIKU_VALUE(Type, Name) Type Name;
#define MIKU_TEXTURE(Type, Name) uint Name;
#include "DeferredMaterial.inc"
#undef MIKU_TEXTURE
#undef MIKU_VALUE
};
#ifdef __cplusplus
}
#endif
