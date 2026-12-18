#pragma once
#include "Rendering/Renderer/Resources/RenderResources.h"

namespace MIKU
{
    struct MeshBatch
    {
        GeometryRef geometry;
        GeometryRef deformation;
        SurfaceRef surface;
        ShaderBindings meshInputs;
        uint32 firstVertex = 0, vertexCount = 0, sectionIndex = 0;
        glm::vec3 localCenter{0.f}, localExtent{0.f};

        void BindInputs(const std::map<std::string, MeshAttributeStream>& attributes,
                        const ShaderParameterValues& primitive, const std::vector<const ShaderParameterValues*>& instances);
        void UpdatePrimitiveVector(const std::string& name, const glm::vec4& value);
        void UpdateInstanceVectors(const std::string& name, const std::vector<glm::vec4>& values);
        RenderGraphPersistentBuffer* Vertices() const
        { return deformation ? deformation->vertices : geometry->vertices; }
    };
}
