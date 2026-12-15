#include "mikupch.h"
#include "RenderTarget.h"
#include "Rendering/Renderer/View/SceneViewState.h"
#include "Rendering/RenderGraph/RenderGraphResourcePool.h"

namespace MIKU
{
    RenderTarget::RenderTarget() = default;
    RenderTarget::~RenderTarget() { Reset(); }

    uint32 RenderTarget::GetWidth() const { return texture ? texture->GetDesc().width : 0; }
    uint32 RenderTarget::GetHeight() const { return texture ? texture->GetDesc().height : 0; }

    RenderBackendTextureHandle RenderTarget::GetHandle() const
    {
        return texture ? texture->GetHandle() : RenderBackendTextureHandle{};
    }

    void RenderTarget::Reset()
    {
        viewState.reset();
        if (texture) { owner->ReleaseTexture(texture); }
        texture = nullptr;
        owner = nullptr;
    }

    bool RenderTarget::Resize(RenderGraphResourcePool& pool, uint32 width, uint32 height, const char* name)
    {
        if (!width || !height) { return Log::Error("Scene render targets require a nonzero size"); }
        if (owner && owner != &pool) { return Log::Error("Scene render target belongs to another renderer"); }
        if (texture && GetWidth() == width && GetHeight() == height) { return true; }
        RenderBackendTextureDesc desc = RenderBackendTextureDesc::CreateTexture2D(
            width, height, 1, RenderBackendTextureFormat::R8G8B8A8Unorm);
        desc.initialState = RenderBackendResourceState::ShaderResource;
        RenderGraphPersistentTexture* next = pool.AllocateTexture(desc, name ? name : "RenderTarget");
        if (!next) { return false; }
        Reset();
        owner = &pool;
        texture = next;
        viewState = std::make_unique<SceneViewState>(pool);
        return true;
    }
}
