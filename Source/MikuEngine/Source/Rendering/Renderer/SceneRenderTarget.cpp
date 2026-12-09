#include "mikupch.h"
#include "SceneRenderTarget.h"
#include "SceneViewState.h"
#include "Rendering/RenderGraph/RenderGraphResourcePool.h"

namespace MIKU
{
    SceneRenderTarget::SceneRenderTarget() = default;
    SceneRenderTarget::~SceneRenderTarget() { Reset(); }

    uint32 SceneRenderTarget::GetWidth() const { return texture ? texture->GetDesc().width : 0; }
    uint32 SceneRenderTarget::GetHeight() const { return texture ? texture->GetDesc().height : 0; }

    RenderBackendTextureHandle SceneRenderTarget::GetHandle() const
    {
        return texture ? texture->GetHandle() : RenderBackendTextureHandle{};
    }

    void SceneRenderTarget::Reset()
    {
        viewState.reset();
        if (texture) { owner->ReleaseTexture(texture); }
        texture = nullptr;
        owner = nullptr;
    }

    bool SceneRenderTarget::Resize(RenderGraphResourcePool& pool, uint32 width, uint32 height, const char* name)
    {
        if (!width || !height) { return Log::Error("Scene render targets require a nonzero size"); }
        if (owner && owner != &pool) { return Log::Error("Scene render target belongs to another renderer"); }
        if (texture && GetWidth() == width && GetHeight() == height) { return true; }
        RenderBackendTextureDesc desc = RenderBackendTextureDesc::CreateTexture2D(
            width, height, 1, RenderBackendTextureFormat::R8G8B8A8Unorm);
        desc.initialState = RenderBackendResourceState::ShaderResource;
        RenderGraphPersistentTexture* next = pool.AllocateTexture(desc, name ? name : "SceneRenderTarget");
        if (!next) { return false; }
        Reset();
        owner = &pool;
        texture = next;
        viewState = std::make_unique<SceneViewState>(pool);
        return true;
    }
}
