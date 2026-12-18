#include "mikupch.h"
#include "Rendering/Renderer/View/SceneDepth.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/Mesh/MeshPassProcessor.h"
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>
#include <algorithm>
#include <limits>

namespace MIKU
{
    static void AppendShadowRegions(const Scene& scene, SceneViewMode mode, const SceneShadowProjection& layout, ShadowTile& tile)
    {
        // Use the rotated light basis, with an optional roll for each crop.
        // A shared layer covers the union of its instances, without splitting
        // one light into multiple illumination sources.
        const auto axes = glm::transpose(tile.projection);
        const glm::vec3 z = glm::normalize(glm::vec3(axes[2]));
        const glm::vec3 y = glm::normalize(glm::cross(z, glm::vec3(axes[0])));
        const glm::vec3 x = glm::cross(y, z);
        for (const auto& region : layout.regions)
        {
            const uint32 mask = 1u << region.layer;
            tile.defaultMask &= ~mask;
            const float theta = glm::radians(region.rollDegrees);
            const glm::mat3 basis = glm::transpose(glm::mat3(x * std::cos(theta) + y * std::sin(theta),
                y * std::cos(theta) - x * std::sin(theta), z));
            glm::vec3 minimum((std::numeric_limits<float>::max)());
            glm::vec3 maximum(-(std::numeric_limits<float>::max)());
            for (const PrimitiveSceneProxy* primitive : scene.GetPrimitives())
            {
                if (!primitive->visible || !primitive->castsShadow || primitive->isSky) { continue; }
                bool member = false;
                for (const MeshBatch& batch : primitive->meshBatches)
                {
                    if (!batch.surface) { continue; }
                    const auto& state = batch.surface->renderState;
                    if (state.castsDirectionalShadow && state.directionalShadowLayer == region.layer &&
                        MeshPassProcessor::CanCastShadow(batch, mode)) { member = true; break; }
                }
                if (!member) { continue; }
                for (size_t i = 0; i < primitive->InstanceCount(); ++i)
                {
                    const auto world = primitive->InstanceToWorld(i);
                    const glm::vec3 center = basis * glm::vec3(world * glm::vec4(region.center, 1));
                    const float scale = (std::max)({glm::length(glm::vec3(world[0])), glm::length(glm::vec3(world[1])),
                                                     glm::length(glm::vec3(world[2]))});
                    const glm::vec3 radius = region.size * (0.5f * scale);
                    minimum = glm::min(minimum, center - radius);
                    maximum = glm::max(maximum, center + radius);
                }
            }
            if (glm::any(glm::lessThanEqual(maximum, minimum))) { continue; }
            const glm::mat4 clip = glm::orthoLH_ZO(minimum.x, maximum.x, minimum.y, maximum.y, minimum.z, maximum.z);
            const auto rect = region.viewport;
            const auto origin = glm::uvec2(tile.viewport) - glm::uvec2(layout.viewport);
            tile.regions.push_back({clip * glm::mat4(basis), {origin.x + rect.x, origin.y + rect.y, rect.z, rect.w}, mask});
        }
    }

    static bool DirectionalTile(const Scene& scene, const LightSceneProxy& light, ShadowTile& tile, glm::uvec2& extent)
    {
        const std::optional<SceneShadowProjection>& projectionOverride = light.shadow.projection;
        if (projectionOverride)
        {
            tile.projection = projectionOverride->matrix;
            if (projectionOverride->referenceDirection)
            {
                const glm::vec3 direction = glm::normalize(light.direction);
                const glm::quat rotation = glm::rotation(direction, glm::normalize(*projectionOverride->referenceDirection));
                const glm::vec4 center = glm::inverse(projectionOverride->matrix) * glm::vec4(0, 0, .5f, 1);
                if (std::abs(center.w) < 1e-6f) { return Log::Error("Directional shadow projection has no finite center"); }
                const glm::vec3 pivot = glm::vec3(center) / center.w;
                tile.projection *= glm::translate(glm::mat4(1), pivot) * glm::mat4_cast(rotation) *
                    glm::translate(glm::mat4(1), -pivot);
            }
            extent = projectionOverride->atlasExtent;
            tile.viewport = projectionOverride->viewport;
        }
        else
        {
            glm::vec3 minimum((std::numeric_limits<float>::max)());
            glm::vec3 maximum(-(std::numeric_limits<float>::max)());
            bool foundBounds = false;
            for (const PrimitiveSceneProxy* primitive : scene.GetPrimitives())
            {
                if (!primitive->visible || !primitive->castsShadow || primitive->isSky) { continue; }
                for (size_t instance = 0; instance < primitive->InstanceCount(); ++instance)
                {
                    const auto world = primitive->InstanceToWorld(instance);
                    for (const MeshBatch& batch : primitive->meshBatches)
                    {
                        for (uint32 corner = 0; corner < 8; ++corner)
                        {
                            const glm::vec3 signs(corner & 1 ? 1.0f : -1.0f, corner & 2 ? 1.0f : -1.0f, corner & 4 ? 1.0f : -1.0f);
                            const glm::vec3 position = world * glm::vec4(batch.localCenter + signs * batch.localExtent, 1.0f);
                            minimum = glm::min(minimum, position);
                            maximum = glm::max(maximum, position);
                            foundBounds = true;
                        }
                    }
                }
            }
            if (!foundBounds) { return true; }
            const glm::vec3 center = (minimum + maximum) * 0.5f;
            const float radius = (std::max)(glm::length(maximum - minimum) * 0.55f, 0.1f);
            const glm::vec3 direction = glm::normalize(light.direction);
            const glm::vec3 up = std::abs(direction.y) < 0.95f ? glm::vec3(0, 1, 0) : glm::vec3(0, 0, 1);
            const float distance = radius * 2.0f;
            const glm::mat4 lightView = glm::lookAtRH(center + direction * distance, center, up);
            const glm::mat4 projection = glm::orthoRH_ZO(-radius, radius, -radius, radius, radius * 4.0f, 0.01f);
            tile.projection = projection * lightView;
            extent = glm::uvec2(light.shadow.resolution);
            tile.viewport = {0, 0, light.shadow.resolution, light.shadow.resolution};
        }
        return true;
    }

    static glm::mat4 LocalLightView(const glm::vec3& position, const glm::vec3& direction)
    {
        const glm::vec3 up = std::abs(direction.y) < .95f ? glm::vec3(0, 1, 0) : glm::vec3(0, 0, 1);
        return glm::lookAtRH(position, position + direction, up);
    }

    bool SceneRenderer::PrepareShadowDepths(RenderGraph& graph)
    {
        const Scene& scene = *view.GetScene();
        if (!scene.HasShadowLights() || scene.GetPrimitives().empty()) { return true; }
        const auto& lights = scene.GetLights();
        shadows.tiles.resize(lights.size());
        std::vector<glm::uvec2> sizes(lights.size());
        bool highPrecision = false;
        constexpr uint32 maxDimension = 16384;
        uint32 widest = 0;
        uint64 area = 0;
        for (uint32 index = 0; index < lights.size(); ++index)
        {
            const auto& light = lights[index];
            if (!light.castsShadow || light.intensity <= 0.f || light.shadow.strength <= 0.f) { continue; }
            ShadowTile& tile = shadows.tiles[index];
            glm::uvec2& size = sizes[index];
            if (light.type == RenderLightType::Directional)
            {
                if (!DirectionalTile(scene, light, tile, size)) { return false; }
                if (!size.x) { continue; }
                if (shadows.primaryDirectional == UINT32_MAX ||
                    light.shadow.priority > lights[shadows.primaryDirectional].shadow.priority)
                { shadows.primaryDirectional = index; }
            }
            else
            {
                if (light.range <= 0.f) { continue; }
                const bool point = light.type == RenderLightType::Point;
                const float fov = point ? glm::radians(90.f) : 2.f * std::acos(glm::clamp(light.coneCosine, 0.f, .999999f));
                const float nearPlane = (std::min)(light.range * .05f, .05f);
                tile.projection = glm::perspectiveRH_ZO(fov, 1.f, light.range, nearPlane);
                if (!point)
                {
                    // Reserve the border for filter taps without changing the light cone.
                    const auto& settings = light.shadow;
                    if (!settings.resolution || settings.borderTexels > (settings.resolution - 1) / 2)
                    { return Log::Error("Spotlight projection has no usable shadow texels"); }
                    const float fraction = 1.f - 2.f * settings.borderTexels / settings.resolution;
                    tile.projection[0][0] *= fraction;
                    tile.projection[1][1] *= fraction;
                    // A line emitter and its shadow projection rotate together.
                    // Retain the original view for lights with no authored roll.
                    if (light.sourceTangent == glm::vec3(0.f))
                    {
                        tile.projection *= LocalLightView(light.position, light.direction);
                    }
                    else
                    {
                        const glm::vec3 up = glm::cross(light.direction, light.GetSourceTangent());
                        tile.projection *= glm::lookAtRH(light.position, light.position + light.direction, up);
                    }
                }
                tile.viewport = {0, 0, light.shadow.resolution, light.shadow.resolution};
                size = (point ? glm::uvec2(3, 2) : glm::uvec2(1)) * light.shadow.resolution;
            }
            highPrecision |= !light.shadow.projection || light.shadow.projection->highPrecisionDepth;
            widest = (std::max)(widest, size.x);
            area += uint64(size.x) * size.y;
        }
        if (!area) { return true; }
        // Preserve the authored rectangle for a single sun. Pack additional lights without overlapping it.
        auto pack = [&](uint32 width) {
            uint32 x = 0, y = 0, row = 0;
            glm::uvec2 extent(0);
            for (uint32 index = 0; index < sizes.size(); ++index)
            {
                const glm::uvec2 size = sizes[index];
                if (!size.x) { continue; }
                if (x + size.x > width) { y += row; x = row = 0; }
                if (size.x > width || y + size.y > maxDimension) { return false; }
                const auto& projection = lights[index].shadow.projection;
                auto& rect = shadows.tiles[index].viewport;
                rect.x = x + (projection ? projection->viewport.x : 0);
                rect.y = y + (projection ? projection->viewport.y : 0);
                x += size.x;
                row = (std::max)(row, size.y);
                extent = glm::max(extent, glm::uvec2(x, y + row));
            }
            shadows.atlasExtent = extent;
            return true;
        };
        const auto width = (std::max)(widest, static_cast<uint32>(std::ceil(std::sqrt(double(area)))));
        if (area > uint64(maxDimension) * maxDimension || (!pack(width) && !pack(maxDimension)))
        { return Log::Error("Shadow atlas exceeds the texture size limit. Reduce light shadow resolutions."); }

        const auto format = highPrecision ? RenderBackendTextureFormat::D32Float : RenderBackendTextureFormat::D16Unorm;
        RenderBackendTextureDesc description = RenderBackendTextureDesc::CreateTexture2D(
            shadows.atlasExtent.x, shadows.atlasExtent.y, 1, format,
            RenderBackendTextureClearValue::CreateDepthValue(SceneDepth::Far));
        description.flags = RenderBackendTextureCreateFlags::DepthStencil | RenderBackendTextureCreateFlags::ShaderResource;
        shadows.depth = graph.CreateTexture(description, "ShadowDepthAtlas");

        for (uint32 index = 0; index < lights.size(); ++index)
        {
            ShadowTile& tile = shadows.tiles[index];
            if (!tile.viewport.z) { continue; }
            const LightSceneProxy& light = lights[index];
            if (light.type == RenderLightType::Directional && light.shadow.projection && !light.shadow.projection->regions.empty())
            {
                const auto& layout = *light.shadow.projection;
                AppendShadowRegions(scene, view.GetViewMode(), layout, tile);
                for (const auto& region : tile.regions)
                {
                    shadowDraws.push_back({region.viewport, region.projection, &layout, true, region.mask, {}});
                }
            }
            const bool point = light.type == RenderLightType::Point;
            for (uint32 face = 0; face < (point ? 6u : 1u); ++face)
            {
                glm::uvec4 rect = tile.viewport;
                glm::mat4 projection = tile.projection;
                if (point)
                {
                    // Face order and up axes match PointShadowPosition in MeshSurface.hlsli.
                    glm::vec3 direction(0);
                    direction[face / 2] = face % 2 == 0 ? 1.f : -1.f;
                    projection *= LocalLightView(light.position, direction);
                    rect.x += (face % 3) * rect.z;
                    rect.y += (face / 3) * rect.w;
                }
                shadowDraws.push_back({rect, projection,
                    light.shadow.projection ? &*light.shadow.projection : nullptr,
                    light.type == RenderLightType::Directional, tile.defaultMask, {}});
            }
        }
        return graph.IsValid();
    }

    void SceneRenderer::RenderShadowDepths(RenderGraph& graph)
    {
        if (!shadows.depth) { return; }
        // Keep atlas coordinates and light indices fixed while drawing local
        // shadow tiles before the directional cascades.
        std::stable_partition(shadowDraws.begin(), shadowDraws.end(), [](const ShadowDraw& draw) { return !draw.directional; });
        const glm::uvec2 extent = shadows.atlasExtent;
        graph.AddPass("ShadowDepths", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            for (const auto& draw : shadowDraws) { draw.meshes->DeclareDepthReads(builder); }
            builder.SetRenderArea(0, 0, extent.x, extent.y);
            builder.SetDepthStencilBinding(shadows.depth,
                RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store,
                RenderBackendRenderPassLoadOperation::None, RenderBackendRenderPassStoreOperation::None,
                RenderBackendDepthStencilAccessType::DepthWrite_StencilNoAccess);
            return [draws = std::move(shadowDraws)](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                for (const auto& draw : draws)
                {
                    const auto& rect = draw.viewport;
                    const RenderBackendViewport viewport(static_cast<float>(rect.x), static_cast<float>(rect.y),
                        static_cast<float>(rect.z), static_cast<float>(rect.w));
                    const RenderBackendScissor scissor(static_cast<int32>(rect.x), static_cast<int32>(rect.y), rect.z, rect.w);
                    commands.SetViewports(&viewport, 1);
                    commands.SetScissors(&scissor, 1);
                    draw.meshes->DrawDepth(commands, registry);
                }
            };
        });
    }
}
