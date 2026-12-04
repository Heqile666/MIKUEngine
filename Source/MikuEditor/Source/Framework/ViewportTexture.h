#pragma once
#include "Rendering/RenderGraph/RenderGraphResourcePool.h"

namespace MIKU
{
    inline bool EnsureViewportTexture(RenderGraphResourcePool& pool, RenderGraphPersistentTexture*& texture,
                                      uint32 width, uint32 height, const char* name)
    {
        if (texture && texture->GetDesc().width == width && texture->GetDesc().height == height) { return true; }
        RenderBackendTextureDesc desc = RenderBackendTextureDesc::CreateTexture2D(width, height, 1, RenderBackendTextureFormat::R8G8B8A8Unorm);
        desc.initialState = RenderBackendResourceState::ShaderResource;
        RenderGraphPersistentTexture* next = pool.AllocateTexture(desc, name);
        if (!next) { return false; }
        if (texture) { pool.ReleaseTexture(texture); }
        texture = next;
        return true;
    }
}
