#pragma once
#ifdef __cplusplus
#include <cstddef>
#include <cstdint>
namespace MIKU::SceneShader
{
    using uint = std::uint32_t;
#endif

// b999 is owned by the RHI. Offsets into raw material data are bytes;
// the other blocks are structured buffers and use element indices.
struct ShaderRoot
{
    uint viewBuffer;
    uint viewIndex;
    uint passBuffer;
    uint passIndex;
    uint drawBuffer;
    uint drawIndex;
    uint materialBuffer;
    uint materialOffset;
    uint vertexMaterialOffset;
    // Older hosts zero the remaining push constants. Keep the view buffer stride unchanged.
    uint selectionDepthPass;
};

#ifdef __cplusplus
    static_assert(sizeof(ShaderRoot) == 40 && offsetof(ShaderRoot, selectionDepthPass) == 36);
    static_assert(offsetof(ShaderRoot, passBuffer) == 8 && offsetof(ShaderRoot, drawBuffer) == 16);
    static_assert(offsetof(ShaderRoot, materialBuffer) == 24 && offsetof(ShaderRoot, materialOffset) == 28);
}
#else
ConstantBuffer<ShaderRoot> bindings : register(b999);
#endif
