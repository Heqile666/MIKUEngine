#pragma once
#include "ShaderParameters.h"
#include "Rendering/SurfaceState.h"
#include <utility>

namespace MIKU
{
    // One flag per 32-bit word in the shared layout. Each compiled entry has its own usage.
    struct ShaderParameterUsage
    {
        std::string mask;
        bool Uses(std::uint32_t offset) const { return offset / 4 < mask.size() && mask[offset / 4] == '1'; }
        void Mark(const ShaderParameter& parameter)
        {
            const auto first = parameter.byteOffset / 4;
            const auto count = ShaderParameterComponents(parameter.defaultValue.type);
            for (std::uint32_t i = 0; i < count; ++i) { mask[first + i] = '1'; }
        }
        std::size_t WordCount() const
        {
            const auto last = mask.rfind('1');
            return last == std::string::npos ? 0 : last + 1;
        }
    };

    struct ShaderParameterLayout
    {
        std::vector<ShaderParameter> parameters;
        std::uint32_t byteSize = 0;

        bool Append(ShaderParameter parameter)
        {
            const std::uint32_t bytes = sizeof(std::uint32_t) * ShaderParameterComponents(parameter.defaultValue.type);
            if (byteSize > UINT32_MAX - bytes) { return false; }
            parameter.byteOffset = byteSize;
            parameters.push_back(std::move(parameter));
            byteSize += bytes;
            return true;
        }

        const ShaderParameter* Find(const std::string& name) const
        {
            for (const ShaderParameter& parameter : parameters)
            {
                if (parameter.name == name) { return &parameter; }
            }
            return nullptr;
        }
    };

    enum class MeshInputKind { VertexAttribute, PrimitiveData, InstanceData };

    struct MeshInput
    {
        MeshInputKind kind;
        ShaderParameter field;
        std::string attribute;
        bool positionFromOffset = false;
    };

    // Each section has one descriptor/primitive header followed by tightly packed instance rows.
    // Offsets are internal to the current compiled layout. Assets store names only.
    struct MeshInputLayout
    {
        std::vector<MeshInput> fields;
        std::uint32_t headerBytes = 0;
        std::uint32_t instanceStride = 0;

        bool HasVertexAttributes() const
        {
            for (const auto& input : fields) { if (input.kind == MeshInputKind::VertexAttribute) { return true; } }
            return false;
        }

        const MeshInput* Find(const std::string& name) const
        {
            for (const auto& input : fields) { if (input.field.name == name) { return &input; } }
            return nullptr;
        }

        void Append(MeshInputKind kind, ShaderParameter parameter, std::string attribute, bool positionFromOffset = false)
        {
            auto& offset = kind == MeshInputKind::InstanceData ? instanceStride : headerBytes;
            parameter.byteOffset = offset;
            offset += kind == MeshInputKind::VertexAttribute ? 4u : 4u * ShaderParameterComponents(parameter.defaultValue.type);
            fields.push_back({kind, std::move(parameter), std::move(attribute), positionFromOffset});
        }
    };

    enum class LightWrapMaskMode { Native, Aligned, PixelOffsets };

    // One interface is shared by the importer, compilation, binding and the inspector.
    // Only vertex attributes consume interpolators. Other mesh fields are addressed by draw/instance.
    struct ShaderLayout : ShaderParameterLayout
    {
        // Unspecified options inherit the slot. Declaring a blend mode selects a complete
        // standard pipeline so custom stencil/depth rules cannot leak from the previous surface.
        SurfacePass surfacePass = SurfacePass::Default;
        std::optional<SurfaceBlendMode> blendMode;
        std::optional<bool> twoSided;
        MeshInputLayout inputs;
        ShaderParameterLayout lightParameters;
        bool hasCoverage = false;
        bool hasGBufferEntry = false;
        bool gBufferRequiresLayer = false; // An isolated color layer supplies the remaining forward terms.
        bool hasDepthNormalsEntry = false;
        bool hasShadowDepthEntry = false;
        bool hasCustomDepthEntry = false;
        bool hasColorGradingEntry = false;
        bool hasLocalExposureEntry = false;
        bool hasAmbientOcclusion = false;
        bool hasScreenFog = false;
        bool readsSurfaceMask = false;
        LightWrapMaskMode lightWrapMask = LightWrapMaskMode::Native;
        bool hasLightWrapSetup = false;
        bool hasLightWrapComposite = false;
        bool staticColorGrading = false;
        bool vertexModifier = false;
        bool localExposure = false;
        std::string convolutionBloom;

        // These entries affect the scene before arbitrary post-process materials can run.
        bool RequiresReplacingTonemapper() const
        { return hasScreenFog || hasLightWrapSetup || !convolutionBloom.empty(); }
    };

    inline SurfaceRenderState ResolveSurfaceState(const SurfaceRenderState& imported, const ShaderLayout* shader)
    {
        if (!shader) { return imported; }
        SurfaceRenderState state = shader->blendMode ? SurfaceRenderState{} : imported;
        state.alphaMode = shader->blendMode.value_or(imported.alphaMode);
        state.doubleSided = shader->twoSided.value_or(imported.doubleSided);
        state.alphaCutoff = imported.alphaCutoff;
        state.customDepth = imported.customDepth;
        state.castsDirectionalShadow = imported.castsDirectionalShadow;
        state.castsLocalShadow = imported.castsLocalShadow;
        state.receivesShadowMaps = imported.receivesShadowMaps;
        state.directionalShadowLayer = imported.directionalShadowLayer;
        state.directionalShadowMask = imported.directionalShadowMask;
        return state;
    }
}
