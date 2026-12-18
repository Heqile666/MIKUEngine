#include "mikupch.h"
#include "FbxSceneImporter.h"
#include "MeshTangents.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Foundation/Log/Log.h"
#include "Foundation/Mathematics/MathUtility.h"
#include <fstream>
#include <limits>
#include <unordered_map>
#include <nlohmann/json.hpp>
#include <ufbx.h>

namespace MIKU
{
    namespace
    {
        ufbx_unique_ptr<ufbx_scene> ReadFbx(const std::filesystem::path& file, std::string* diagnostic)
        {
            ufbx_load_opts options{};
            options.target_axes = ufbx_axes_right_handed_y_up;
            options.target_unit_meters = 1.0;
            options.generate_missing_normals = true;
            options.evaluate_skinning = true;
            ufbx_error error{};
            ufbx_unique_ptr<ufbx_scene> scene(ufbx_load_file(file.u8string().c_str(), &options, &error));
            if (!scene)
            {
                char message[1024]{};
                ufbx_format_error(message, sizeof(message), &error);
                Log::Error("FBX load failed for " + file.u8string() + ": " + message, diagnostic);
            }
            return scene;
        }

        bool AppendFbxPart(SceneAsset& result, const ufbx_node& node, const ufbx_mesh_part& part,
                           unsigned int materialIndex, std::vector<uint32_t>& triangleIndices,
                           const ufbx_matrix& attachment, const std::filesystem::path& file, std::string* error)
        {
            const ufbx_mesh* mesh = node.mesh;
            const ufbx_matrix normalMatrix = ufbx_matrix_for_normals(&node.geometry_to_world);
            const ufbx_matrix attachmentNormals = ufbx_matrix_for_normals(&attachment);
            constexpr std::size_t maxVertices = (std::numeric_limits<std::uint32_t>::max)() / sizeof(SceneVertex);
            if (part.num_triangles > (maxVertices - result.vertices.size()) / 3)
            { return Log::Error("FBX mesh exceeds vertex buffer capacity: " + file.u8string(), error); }
            SceneMeshSection section = {static_cast<unsigned int>(result.vertices.size()), 0, materialIndex};
            for (uint32_t faceIndex : part.face_indices)
            {
                const ufbx_face face = mesh->faces[faceIndex];
                if (face.num_indices < 3)
                {
                    continue;
                }
                const uint32_t triangles = ufbx_triangulate_face(triangleIndices.data(), triangleIndices.size(), mesh, face);
                for (uint32_t i = 0; i < triangles * 3; ++i)
                {
                    const uint32_t index = triangleIndices[i];
                    ufbx_vec3 position = ufbx_get_vertex_vec3(&mesh->skinned_position, index);
                    ufbx_vec3 normal = ufbx_get_vertex_vec3(&mesh->skinned_normal, index);
                    // Evaluated skinning is world-space; static meshes still need the node transform.
                    if (mesh->skinned_is_local)
                    {
                        position = ufbx_transform_position(&node.geometry_to_world, position);
                        normal = ufbx_transform_direction(&normalMatrix, normal);
                    }
                    position = ufbx_transform_position(&attachment, position);
                    normal = ufbx_transform_direction(&attachmentNormals, normal);
                    const ufbx_vec2 uv = mesh->vertex_uv.exists ? ufbx_get_vertex_vec2(&mesh->vertex_uv, index) : ufbx_vec2{};
                    SceneVertex vertex = {{float(position.x), float(position.y), float(position.z)},
                                          glm::normalize(glm::vec3(float(normal.x), float(normal.y), float(normal.z))),
                                          {float(uv.x), 1.0f - float(uv.y)}};
                    vertex.tangent = glm::vec4(0.0f);
                    vertex.uv1 = vertex.uv;
                    if (mesh->uv_sets.count > 1 && mesh->uv_sets[1].vertex_uv.exists)
                    {
                        const ufbx_vec2 second = ufbx_get_vertex_vec2(&mesh->uv_sets[1].vertex_uv, index);
                        vertex.uv1 = {float(second.x), 1.0f - float(second.y)};
                    }
                    if (mesh->vertex_color.exists)
                    {
                        const ufbx_vec4 color = ufbx_get_vertex_vec4(&mesh->vertex_color, index);
                        vertex.color = {float(color.x), float(color.y), float(color.z), float(color.w)};
                    }
                    if (!glm::all(glm::isfinite(vertex.uv1)) || !glm::all(glm::isfinite(vertex.color)) ||
                        !glm::all(glm::isfinite(vertex.position)) || !glm::all(glm::isfinite(vertex.normal)) ||
                        !glm::all(glm::isfinite(vertex.uv)))
                    { return Log::Error("Non-finite FBX vertex: " + file.u8string(), error); }
                    result.boundsMin = glm::min(result.boundsMin, vertex.position);
                    result.boundsMax = glm::max(result.boundsMax, vertex.position);
                    result.vertices.push_back(vertex);
                    if (i % 3 == 2) { BuildMissingTangents(&result.vertices[result.vertices.size() - 3]); }
                }
            }
            section.vertexCount = static_cast<unsigned int>(result.vertices.size()) - section.firstVertex;
            result.sections.push_back(section);
            return true;
        }
    }

    std::optional<SceneAsset> SceneAsset::LoadFbxGeometry(const std::filesystem::path& file, std::string* error)
    {
        if (error) { error->clear(); }
        ufbx_unique_ptr<ufbx_scene> scene = ReadFbx(file, error);
        if (!scene) { return std::nullopt; }
        SceneAsset result;
        result.name = file.stem().u8string();
        result.boundsMin = glm::vec3((std::numeric_limits<float>::max)());
        result.boundsMax = -result.boundsMin;
        result.slots.emplace_back();
        for (const ufbx_node* node : scene->nodes)
        {
            const ufbx_mesh* mesh = node->mesh;
            if (!mesh) { continue; }
            std::vector<uint32_t> triangleIndices(mesh->max_face_triangles * 3);
            for (const ufbx_mesh_part& part : mesh->material_parts)
            {
                if (part.num_triangles && !AppendFbxPart(result, *node, part, 0, triangleIndices, ufbx_identity_matrix, file, error))
                { return std::nullopt; }
            }
        }
        if (result.vertices.empty())
        {
            Log::Error("FBX contains no drawable triangles: " + file.u8string(), error);
            return std::nullopt;
        }
        return result;
    }

    bool IsFbxSceneManifest(const nlohmann::json& document)
    {
        return document.is_object() && document.contains("materials") && document["materials"].is_array() &&
            document.contains("meshes") && document["meshes"].is_array() &&
            (!document.contains("attachments") || document["attachments"].is_object());
    }

    std::optional<SceneAsset> LoadFbxSceneManifest(const std::filesystem::path& manifestPath, std::string* diagnostic)
    {
        const auto fail = [&](const std::string& message) -> std::optional<SceneAsset>
        {
            Log::Error(manifestPath.u8string() + ": " + message, diagnostic);
            return std::nullopt;
        };
        std::ifstream manifestFile(manifestPath);
        if (!manifestFile)
        {
            return fail("Cannot open scene manifest");
        }
        const nlohmann::json manifest = nlohmann::json::parse(manifestFile, nullptr, false);
        if (!IsFbxSceneManifest(manifest))
        { return fail("Expected a scene manifest with materials and meshes arrays and optional attachments object"); }
        const auto directory = std::filesystem::absolute(manifestPath).lexically_normal().parent_path();
        SceneAsset result;
        const auto owner = ProjectDescriptor::FindOwner(manifestPath);
        result.contentRoot = owner ? owner->contentDirectory : directory;
        using MaterialIndices = std::unordered_map<std::string, unsigned int>;
        MaterialIndices materialIndices;
        for (const nlohmann::json& material : manifest.at("materials"))
        {
            if (!material.is_object() || !material.contains("name") || !material["name"].is_string() ||
                !material.contains("source_parameters") || !material["source_parameters"].is_object() || !material.contains("textures"))
            { return fail("Invalid material entry"); }
            MeshSlot entry;
            entry.name = material.at("name").get<std::string>();
            entry.outlineOnly = material.at("source_parameters").contains("OutlineMap");
            const nlohmann::json& textures = material.at("textures");
            if (!textures.is_object() && !textures.is_array()) { return fail("Invalid material textures: " + entry.name); }
            if (!textures.empty())
            {
                // The exporter includes albedo textures only, never masks or matcaps.
                if (!textures.begin()->is_string()) { return fail("Invalid texture path for material: " + entry.name); }
                const auto path = directory / std::filesystem::u8path(textures.begin()->get_ref<const std::string&>());
                auto& value = entry.material.parameters[DefaultSurfaceTextureName];
                value.type = ShaderParameterType::Texture2D;
                value.resourceKey = path.lexically_normal().lexically_relative(result.contentRoot).generic_u8string();
                if (value.resourceKey.empty() || !IsValidAssetKey(value.resourceKey))
                { return fail("Invalid texture path for material: " + entry.name); }
            }
            materialIndices.emplace(entry.name, static_cast<unsigned int>(result.slots.size()));
            result.slots.push_back(std::move(entry));
        }

        result.boundsMin = glm::vec3((std::numeric_limits<float>::max)());
        result.boundsMax = -result.boundsMin;
        using NodeTransforms = std::unordered_map<std::string, ufbx_matrix>;
        using MeshNodes = std::unordered_map<std::string, NodeTransforms>;
        MeshNodes meshNodes;
        for (const nlohmann::json& meshFile : manifest.at("meshes"))
        {
            if (!meshFile.is_string()) { return fail("Invalid mesh path"); }
            const std::string& filename = meshFile.get_ref<const std::string&>();
            const std::filesystem::path meshPath = directory / std::filesystem::u8path(filename);
            ufbx_unique_ptr<ufbx_scene> scene = ReadFbx(meshPath, diagnostic);
            if (!scene) { return std::nullopt; }
            ufbx_matrix attachment = ufbx_identity_matrix;
            if (manifest.contains("attachments") && manifest.at("attachments").contains(filename))
            {
                const nlohmann::json& link = manifest.at("attachments").at(filename);
                if (!link.is_object() || !link.contains("mesh") || !link["mesh"].is_string() ||
                    !link.contains("node") || !link["node"].is_string())
                { return fail("Invalid attachment for mesh: " + filename); }
                const std::string& meshName = link["mesh"].get_ref<const std::string&>();
                const std::string& boneName = link["node"].get_ref<const std::string&>();
                const MeshNodes::const_iterator parent = meshNodes.find(meshName);
                if (parent == meshNodes.end()) { return fail("Unknown attachment mesh: " + meshName); }
                const NodeTransforms::const_iterator bone = parent->second.find(boneName);
                if (bone == parent->second.end()) { return fail("Unknown attachment node: " + boneName); }
                // Undo the child FBX axis/unit conversion before applying the parent's bone transform.
                const ufbx_matrix inverseRoot = ufbx_matrix_invert(&scene->root_node->node_to_world);
                attachment = ufbx_matrix_mul(&bone->second, &inverseRoot);
            }
            for (const ufbx_node* node : scene->nodes)
            {
                const std::string nodeName(node->name.data, node->name.length);
                meshNodes[filename].emplace(nodeName, ufbx_matrix_mul(&attachment, &node->node_to_world));
                const ufbx_mesh* mesh = node->mesh;
                if (!mesh)
                {
                    continue;
                }
                std::vector<uint32_t> triangleIndices(mesh->max_face_triangles * 3);
                for (const ufbx_mesh_part& part : mesh->material_parts)
                {
                    if (part.num_triangles == 0)
                    {
                        continue;
                    }
                    if (part.index >= node->materials.count || !node->materials[part.index])
                    {
                        return fail("FBX material slot missing");
                    }
                    const ufbx_string name = node->materials[part.index]->name;
                    const std::string materialName(name.data, name.length);
                    const MaterialIndices::const_iterator found = materialIndices.find(materialName);
                    if (found == materialIndices.end())
                    {
                        return fail("Manifest missing FBX material: " + materialName);
                    }
                    if (!AppendFbxPart(result, *node, part, found->second, triangleIndices, attachment, meshPath, diagnostic))
                    { return std::nullopt; }
                    const SceneMeshSection& section = result.sections.back();
                    MIKU_CORE_INFO("Mesh section {}: {} triangles{}", materialName, section.vertexCount / 3,
                                   result.slots[section.slotIndex].outlineOnly ? " (UE outline shell, excluded from base pass)" : "");
                }
            }
        }
        if (result.vertices.empty())
        {
            return fail("FBX contains no drawable triangles");
        }
        MIKU_CORE_INFO("Scene loaded: {} triangles, {} sections, {} materials; bounds ({}, {}, {}) to ({}, {}, {})",
                       result.vertices.size() / 3, result.sections.size(), result.slots.size(), result.boundsMin.x, result.boundsMin.y,
                       result.boundsMin.z, result.boundsMax.x, result.boundsMax.y, result.boundsMax.z);
        result.name = manifestPath.stem().u8string();
        return result;
    }
} // namespace MIKU
