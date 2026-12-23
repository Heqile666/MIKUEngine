#include "mikupch.h"
#include "GltfSceneImporter.h"
#include "MeshTangents.h"
#include "Engine/AssetManagement/GltfFileUri.h"
#include "GltfSkinImporter.h"
#include "Engine/Materials/Material.h"
#include "Engine/AssetManagement/SkeletonAsset.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Foundation/Hash/Sha256.h"
#include <nlohmann/json.hpp>
#define CGLTF_IMPLEMENTATION
#include <cgltf/cgltf.h>
#include "Foundation/Mathematics/MathUtility.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <numeric>
#include <string_view>

namespace MIKU
{
    namespace
    {
        using Bytes = std::vector<std::uint8_t>;

        struct ImportDiagnostic
        {
            const std::string& filename;
            std::string* output;

            bool Fail(const std::string& message) const
            {
                return Log::Error(filename + ": " + message, output);
            }

            bool Check(cgltf_result result, const char* operation) const
            {
                return result == cgltf_result_success ||
                       Fail(std::string("glTF ") + operation + " failed (cgltf " + std::to_string(result) + ")");
            }
        };

        // cgltf passes UTF-8 file names, including decoded external buffer URIs.
        cgltf_result ReadFile(const cgltf_memory_options*, const cgltf_file_options*, const char* filename,
                              cgltf_size* size, void** data)
        {
            try
            {
                std::ifstream input(std::filesystem::u8path(filename), std::ios::binary | std::ios::ate);
                if (!input) { return cgltf_result_file_not_found; }
                const std::streamoff available = input.tellg();
                if (available <= 0 || (*size && *size > static_cast<cgltf_size>(available))) { return cgltf_result_data_too_short; }
                const cgltf_size length = *size ? *size : static_cast<cgltf_size>(available);
                std::unique_ptr<void, decltype(&std::free)> bytes(std::malloc(length), &std::free);
                if (!bytes) { return cgltf_result_out_of_memory; }
                input.seekg(0);
                if (!input.read(static_cast<char*>(bytes.get()), static_cast<std::streamsize>(length))) { return cgltf_result_io_error; }
                *size = length;
                *data = bytes.release();
                return cgltf_result_success;
            }
            catch (...) { return cgltf_result_io_error; }
        }

        bool FitsBuffer(cgltf_size length, cgltf_size offset, cgltf_size count, cgltf_size stride, cgltf_size element)
        {
            return count && stride && element && offset <= length && element <= length - offset &&
                   count - 1 <= (length - offset - element) / stride;
        }

        // Check declared sizes before cgltf reads indices or decodes accessor data.
        bool ValidateBufferRanges(const cgltf_data& data, const ImportDiagnostic& error)
        {
            for (cgltf_size i = 0; i < data.buffer_views_count; ++i)
            {
                const cgltf_buffer_view& view = data.buffer_views[i];
                if (!view.buffer || view.offset > view.buffer->size || view.size > view.buffer->size - view.offset)
                { return error.Fail("glTF buffer view exceeds its buffer"); }
            }
            for (cgltf_size i = 0; i < data.accessors_count; ++i)
            {
                const cgltf_accessor& accessor = data.accessors[i];
                const cgltf_size element = cgltf_calc_size(accessor.type, accessor.component_type);
                if (accessor.buffer_view && !FitsBuffer(accessor.buffer_view->size, accessor.offset, accessor.count, accessor.stride, element))
                { return error.Fail("glTF accessor exceeds its buffer view"); }
                if (!accessor.is_sparse) { continue; }
                const cgltf_accessor_sparse& sparse = accessor.sparse;
                const cgltf_size indexSize = cgltf_component_size(sparse.indices_component_type);
                if (!sparse.indices_buffer_view || !sparse.values_buffer_view || sparse.count > accessor.count ||
                    !FitsBuffer(sparse.indices_buffer_view->size, sparse.indices_byte_offset, sparse.count, indexSize, indexSize) ||
                    !FitsBuffer(sparse.values_buffer_view->size, sparse.values_byte_offset, sparse.count, element, element))
                { return error.Fail("Invalid glTF sparse accessor range"); }
            }
            return true;
        }

        bool ReadEmbeddedImage(const cgltf_image& image, std::shared_ptr<const Bytes>& result, const ImportDiagnostic& error)
        {
            if (image.buffer_view)
            {
                const std::uint8_t* bytes = cgltf_buffer_view_data(image.buffer_view);
                if (!bytes || !image.buffer_view->size) { return error.Fail("Empty glTF image buffer"); }
                result = std::make_shared<Bytes>(bytes, bytes + image.buffer_view->size);
                return true;
            }
            const std::string_view uri(image.uri);
            const std::size_t marker = uri.find(";base64,");
            if (marker == uri.npos) { return error.Fail("Expected a base64 glTF image data URI"); }
            const std::string_view encoded = uri.substr(marker + 8);
            if (encoded.empty() || encoded.size() % 4) { return error.Fail("Invalid glTF base64 image length"); }
            const int padding = (encoded.back() == '=') + (encoded[encoded.size() - 2] == '=');
            const std::size_t size = encoded.size() / 4 * 3 - padding;
            cgltf_options options{};
            void* raw = nullptr;
            if (!error.Check(cgltf_load_buffer_base64(&options, size, encoded.data(), &raw), "image data URI")) { return false; }
            std::unique_ptr<void, decltype(&std::free)> buffer(raw, &std::free);
            const std::uint8_t* bytes = static_cast<const std::uint8_t*>(buffer.get());
            result = std::make_shared<Bytes>(bytes, bytes + size);
            return true;
        }

        bool ResolveAssetUri(const nlohmann::json& value, const std::filesystem::path& directory,
                                const std::filesystem::path& contentRoot, std::filesystem::path& file,
                                const ImportDiagnostic& error)
        {
            const std::string* text = value.get_ptr<const std::string*>();
            std::filesystem::path relative;
            if (!text || !DecodeGltfFileUri(*text, relative)) { return error.Fail("Expected a model-relative file URI"); }
            std::error_code ec;
            file = std::filesystem::weakly_canonical(directory / relative, ec);
            const std::string key = file.lexically_relative(contentRoot).generic_u8string();
            if (ec || key.empty() || !IsValidAssetKey(key)) { return error.Fail("Invalid project content path: " + *text); }
            return true;
        }

        bool ReadMaterialReference(const cgltf_extras& extras, Material& material, SceneAsset& scene,
                                   const std::filesystem::path& directory, const ImportDiagnostic& error)
        {
            if (!extras.data) { return true; }
            const nlohmann::json values = nlohmann::json::parse(extras.data, nullptr, false);
            if (values.contains("mikuShader") || values.contains("mikuSurface") || values.contains("mikuRenderState"))
            { return error.Fail("Obsolete glTF surface fields. Reference a .mat file with mikuMaterial"); }
            if (!values.contains("mikuMaterial")) { return true; }
            if (scene.contentRoot.empty()) { return error.Fail("Material references require a project content directory"); }
            std::filesystem::path file;
            if (!ResolveAssetUri(values["mikuMaterial"], directory, scene.contentRoot, file, error)) { return false; }
            const auto key = file.lexically_relative(scene.contentRoot).generic_u8string();
            auto loaded = Material::Load(scene.contentRoot, key, error.output);
            if (!loaded) { return false; }
            if (loaded->domain != MaterialDomain::Surface) { return error.Fail("Expected a Surface material: " + key); }
            material = std::move(*loaded);
            return true;
        }

        bool LoadMaterials(SceneAsset& scene, const cgltf_data& data, const std::filesystem::path& directory,
                           const ImportDiagnostic& error)
        {
            std::map<const cgltf_image*, ShaderParameterValue> embedded;
            for (cgltf_size i = 0; i < data.materials_count; ++i)
            {
                const cgltf_material& source = data.materials[i];
                auto& slot = scene.slots.emplace_back();
                slot.name = source.name ? source.name : "Material " + std::to_string(i + 1);
                auto& material = slot.material;
                if (!ReadMaterialReference(source.extras, material, scene, directory, error)) { return false; }
                // A .mat completely defines the surface, including the absence of a base texture.
                if (!material.asset.empty()) { continue; }
                material.renderState.doubleSided = source.double_sided != 0;
                if (source.alpha_mode == cgltf_alpha_mode_mask) { material.renderState.alphaMode = SurfaceBlendMode::Mask; }
                if (source.alpha_mode == cgltf_alpha_mode_blend) { material.renderState.alphaMode = SurfaceBlendMode::Blend; }
                material.renderState.alphaCutoff = source.alpha_cutoff;
                const cgltf_pbr_metallic_roughness& pbr = source.pbr_metallic_roughness;
                if (source.has_pbr_metallic_roughness) { material.baseColorFactor = glm::make_vec4(pbr.base_color_factor); }
                if (!std::isfinite(material.renderState.alphaCutoff) || !glm::all(glm::isfinite(material.baseColorFactor)))
                { return error.Fail("Non-finite glTF material parameters"); }
                if (const cgltf_texture* texture = pbr.base_color_texture.texture)
                {
                    auto& input = material.parameters[DefaultSurfaceTextureName];
                    input.type = ShaderParameterType::Texture2D;
                    const cgltf_image* image = texture->image;
                    if (!image || (!image->buffer_view && !image->uri)) { return error.Fail("glTF base color image is unavailable"); }
                    if (image->buffer_view || std::string_view(image->uri).substr(0, 5) == "data:")
                    {
                        auto& cached = embedded[image];
                        if (!cached.embeddedImage)
                        {
                            if (!ReadEmbeddedImage(*image, cached.embeddedImage, error)) { return false; }
                            const auto& bytes = *cached.embeddedImage;
                            const auto hash = Sha256({std::string_view(reinterpret_cast<const char*>(bytes.data()), bytes.size())});
                            if (hash.empty()) { return error.Fail("Cannot hash embedded glTF image"); }
                            cached.type = ShaderParameterType::Texture2D;
                            cached.resourceKey = "embedded:" + hash;
                        }
                        input = cached;
                    }
                    else
                    {
                        std::filesystem::path file;
                        const auto root = scene.contentRoot.empty() ? directory : scene.contentRoot;
                        if (!ResolveAssetUri(image->uri, directory, root, file, error)) { return false; }
                        input.resourceKey = file.lexically_relative(root).generic_u8string();
                    }
                }
            }
            return true;
        }

        bool ReadAttribute(const cgltf_accessor* attribute, cgltf_type type, cgltf_size vertexCount,
                           std::vector<float>& values, const ImportDiagnostic& error)
        {
            if (!attribute) { return true; }
            if (attribute->type != type || attribute->count != vertexCount) { return error.Fail("Invalid glTF vertex attribute"); }
            values.resize(vertexCount * cgltf_num_components(type));
            cgltf_accessor base = *attribute;
            base.is_sparse = false;
            if (cgltf_accessor_unpack_floats(&base, values.data(), values.size()) != values.size())
            { return error.Fail("Cannot decode glTF vertex attribute"); }
            if (attribute->is_sparse)
            {
                const cgltf_accessor_sparse& sparse = attribute->sparse;
                cgltf_accessor indices{};
                indices.buffer_view = sparse.indices_buffer_view;
                indices.offset = sparse.indices_byte_offset;
                indices.stride = cgltf_component_size(sparse.indices_component_type);
                indices.type = cgltf_type_scalar;
                indices.component_type = sparse.indices_component_type;
                base.buffer_view = sparse.values_buffer_view;
                base.offset = sparse.values_byte_offset;
                base.stride = cgltf_calc_size(base.type, base.component_type);
                base.count = indices.count = sparse.count;
                const cgltf_size components = cgltf_num_components(type);
                cgltf_size previous = 0;
                for (cgltf_size i = 0; i < sparse.count; ++i)
                {
                    const cgltf_size index = cgltf_accessor_read_index(&indices, i);
                    if ((i != 0 && index <= previous) || index >= vertexCount ||
                        !cgltf_accessor_read_float(&base, i, values.data() + index * components, components))
                    { return error.Fail("Cannot decode sparse glTF vertex attribute"); }
                    previous = index;
                }
            }
            for (const float value : values) { if (!std::isfinite(value)) { return error.Fail("Non-finite glTF vertex attribute"); } }
            return true;
        }

        bool ReadSkinWeights(const cgltf_primitive& primitive, const std::vector<std::uint32_t>& jointToBone,
                             cgltf_size count, std::vector<SkinInfluences>& result, const ImportDiagnostic& error)
        {
            const cgltf_accessor* joints = cgltf_find_accessor(&primitive, cgltf_attribute_type_joints, 0);
            const cgltf_accessor* weights = cgltf_find_accessor(&primitive, cgltf_attribute_type_weights, 0);
            if (!joints || !weights || joints->normalized ||
                (joints->component_type != cgltf_component_type_r_8u && joints->component_type != cgltf_component_type_r_16u))
            { return error.Fail("Expected JOINTS_0 as an unsigned VEC4 and matching WEIGHTS_0"); }
            if (weights->component_type != cgltf_component_type_r_32f &&
                (!weights->normalized || (weights->component_type != cgltf_component_type_r_8u && weights->component_type != cgltf_component_type_r_16u)))
            { return error.Fail("Expected float or normalized unsigned WEIGHTS_0"); }
            for (std::size_t index = 0; index < primitive.attributes_count; ++index)
            {
                const cgltf_attribute& attribute = primitive.attributes[index];
                if ((attribute.type == cgltf_attribute_type_joints || attribute.type == cgltf_attribute_type_weights) && attribute.index != 0)
                { return error.Fail("Only four glTF joint influences per vertex are supported"); }
            }
            std::vector<float> palette, factors;
            if (!ReadAttribute(joints, cgltf_type_vec4, count, palette, error) ||
                !ReadAttribute(weights, cgltf_type_vec4, count, factors, error)) { return false; }
            result.resize(count);
            for (std::size_t vertex = 0; vertex < count; ++vertex)
            {
                SkinInfluences& influence = result[vertex];
                float total = 0.f;
                for (int channel = 0; channel < 4; ++channel)
                {
                    const std::size_t offset = vertex * 4 + channel;
                    const std::size_t id = static_cast<std::size_t>(palette[offset]);
                    const float weight = factors[offset];
                    if (id >= jointToBone.size() || weight < 0.f || weight > 1.f)
                    { return error.Fail("Invalid glTF joint index or weight"); }
                    influence.joints[channel] = jointToBone[id];
                    influence.weights[channel] = weight;
                    total += weight;
                }
                if (total <= 0.f) { return error.Fail("Skinned glTF vertex has no joint influence"); }
                influence.weights /= total;
            }
            return true;
        }

        bool ReadSphericalDeforms(const cgltf_primitive& primitive, const std::vector<std::uint32_t>& indices,
                                  std::vector<SkinInfluences>& weights, std::vector<SphericalDeform>& deforms,
                                  const ImportDiagnostic& error)
        {
            const cgltf_accessor* centers = nullptr;
            const cgltf_accessor* radius0 = nullptr;
            const cgltf_accessor* radius1 = nullptr;
            for (cgltf_size i = 0; i < primitive.attributes_count; ++i)
            {
                const cgltf_attribute& attribute = primitive.attributes[i];
                if (!attribute.name) { continue; }
                const std::string_view name(attribute.name);
                if (name == "_MIKU_SDEF_C") { centers = attribute.data; }
                else if (name == "_MIKU_SDEF_R0") { radius0 = attribute.data; }
                else if (name == "_MIKU_SDEF_R1") { radius1 = attribute.data; }
            }
            if (!centers && !radius0 && !radius1) { return true; }
            if (!centers || !radius0 || !radius1 || weights.empty()) { return error.Fail("Incomplete glTF SDEF attributes or weights"); }
            std::vector<float> c, r0, r1;
            if (!ReadAttribute(centers, cgltf_type_vec4, weights.size(), c, error) ||
                !ReadAttribute(radius0, cgltf_type_vec3, weights.size(), r0, error) ||
                !ReadAttribute(radius1, cgltf_type_vec3, weights.size(), r1, error)) { return false; }
            for (const std::uint32_t index : indices)
            {
                if (index >= weights.size()) { return error.Fail("glTF triangle index exceeds position count"); }
                SkinInfluences& influence = weights[index];
                const glm::vec4 center = glm::make_vec4(c.data() + std::size_t(index) * 4);
                if (center.w == 0.f || influence.sphericalDeform != UINT32_MAX) { continue; }
                if (center.w != 1.f || influence.weights.z != 0.f || influence.weights.w != 0.f)
                { return error.Fail("SDEF requires an enabled pivot and two joint weights"); }
                const glm::vec3 first = glm::make_vec3(r0.data() + std::size_t(index) * 3);
                const glm::vec3 second = glm::make_vec3(r1.data() + std::size_t(index) * 3);
                const glm::vec3 mean = first * influence.weights.x + second * influence.weights.y;
                const glm::vec3 pivot(center);
                influence.sphericalDeform = static_cast<std::uint32_t>(deforms.size());
                deforms.push_back({pivot, pivot + .5f * (first - mean), pivot + .5f * (second - mean)});
            }
            return true;
        }

        bool AppendMorphTargets(SceneAsset& scene, const cgltf_mesh& mesh, const cgltf_primitive& primitive,
                                const glm::mat3& linear, cgltf_size vertexCount, const std::vector<std::uint32_t>& corners,
                                const ImportDiagnostic& error)
        {
            // The animation channel is named on the mesh. A face, lashes and pupils
            // may supply disjoint parts of the same expression in different sections.
            std::vector<float> offsets;
            const auto first = static_cast<std::uint32_t>(scene.vertices.size() - corners.size());
            for (cgltf_size i = 0; i < mesh.target_names_count; ++i)
            {
                const char* name = mesh.target_names[i];
                if (!name || !name[0]) { return error.Fail("Empty glTF morph target name"); }
                const cgltf_morph_target& target = primitive.targets[i];
                const cgltf_accessor* position = nullptr;
                for (cgltf_size j = 0; j < target.attributes_count; ++j)
                {
                    const cgltf_attribute& attribute = target.attributes[j];
                    if (attribute.type != cgltf_attribute_type_position) { continue; }
                    if (position || attribute.index != 0 || !attribute.data)
                    { return error.Fail("Invalid glTF morph POSITION"); }
                    position = attribute.data;
                }
                if (!position) { continue; }
                if (position->type != cgltf_type_vec3 || position->component_type != cgltf_component_type_r_32f ||
                    position->normalized || position->count != vertexCount)
                { return error.Fail("Expected float VEC3 glTF morph POSITION matching base vertex count"); }
                // A missing buffer view without sparse overrides is an all-zero placeholder.
                if (!position->buffer_view && !position->is_sparse) { continue; }
                if (!ReadAttribute(position, cgltf_type_vec3, vertexCount, offsets, error)) { return false; }
                auto found = std::find_if(scene.morphTargets.begin(), scene.morphTargets.end(),
                    [name](const MorphTarget& candidate) { return candidate.name == name; });
                if (found == scene.morphTargets.end())
                {
                    scene.morphTargets.push_back({name, {}});
                    found = std::prev(scene.morphTargets.end());
                }
                for (std::size_t corner = 0; corner < corners.size(); ++corner)
                {
                    const glm::vec3 delta = glm::make_vec3(offsets.data() + std::size_t(corners[corner]) * 3);
                    if (delta == glm::vec3(0.f)) { continue; }
                    const glm::vec3 transformed = linear * delta;
                    if (!glm::all(glm::isfinite(transformed))) { return error.Fail("Non-finite glTF morph offset"); }
                    found->deltas.push_back({first + static_cast<std::uint32_t>(corner), transformed});
                }
            }
            return true;
        }

        bool AppendPrimitive(SceneAsset& scene, const cgltf_data& data, const cgltf_node& node, const cgltf_primitive& primitive,
                             const glm::mat4& world, const glm::mat3& normalMatrix, bool mirrored,
                             const std::vector<std::uint32_t>& jointToBone, const ImportDiagnostic& error)
        {
            const cgltf_primitive_type mode = primitive.type;
            if (mode != cgltf_primitive_type_triangles && mode != cgltf_primitive_type_triangle_strip &&
                mode != cgltf_primitive_type_triangle_fan) { return true; }
            if (primitive.has_draco_mesh_compression) { return error.Fail("Draco-compressed glTF geometry is unsupported"); }
            const cgltf_accessor* position = cgltf_find_accessor(&primitive, cgltf_attribute_type_position, 0);
            if (!position || !position->count) { return error.Fail("glTF mesh primitive has no positions"); }
            const cgltf_texture_view& uvView = primitive.material ? primitive.material->pbr_metallic_roughness.base_color_texture : cgltf_texture_view{};
            const cgltf_int uvSet = uvView.has_transform && uvView.transform.has_texcoord ? uvView.transform.texcoord : uvView.texcoord;
            const cgltf_accessor* texcoord = cgltf_find_accessor(&primitive, cgltf_attribute_type_texcoord, uvSet);
            const cgltf_accessor* secondTexcoord = cgltf_find_accessor(&primitive, cgltf_attribute_type_texcoord, 1);
            if (uvView.texture && !texcoord) { return error.Fail("glTF base color texture has no matching UV set"); }
            const cgltf_size count = primitive.indices ? primitive.indices->count : position->count;
            if (count < 3 || (mode == cgltf_primitive_type_triangles && count % 3)) { return error.Fail("Invalid glTF triangle count"); }
            const cgltf_size triangles = mode == cgltf_primitive_type_triangles ? count / 3 : count - 2;
            const std::size_t maximum = (std::numeric_limits<std::uint32_t>::max)() / sizeof(SceneVertex);
            if (triangles > (maximum - scene.vertices.size()) / 3) { return error.Fail("glTF mesh exceeds vertex buffer capacity"); }
            if (position->count > maximum) { return error.Fail("glTF vertex attributes exceed vertex buffer capacity"); }
            std::vector<SkinInfluences> weights;
            if (node.skin && !ReadSkinWeights(primitive, jointToBone, position->count, weights, error)) { return false; }
            std::vector<float> positions, normals, uvs;
            const cgltf_accessor* tangent = cgltf_find_accessor(&primitive, cgltf_attribute_type_tangent, 0);
            const cgltf_accessor* color = cgltf_find_accessor(&primitive, cgltf_attribute_type_color, 0);
            const cgltf_type colorType = color && color->type == cgltf_type_vec3 ? cgltf_type_vec3 : cgltf_type_vec4;
            std::map<std::string, MeshAttribute> attributes;
            for (cgltf_size i = 0; i < primitive.attributes_count; ++i)
            {
                const auto& attribute = primitive.attributes[i];
                // Keep the fixed vertex format small. Materials can request additional
                // UV sets by their glTF semantic, including on mirrored sections.
                const bool extraUV = attribute.type == cgltf_attribute_type_texcoord && attribute.index >= 2;
                if (!attribute.name || (!extraUV && attribute.name[0] != '_')) { continue; }
                const std::string name(extraUV ? attribute.name : attribute.name + 1);
                if (extraUV && (!attribute.data || attribute.data->type != cgltf_type_vec2))
                { return error.Fail("Invalid glTF texture coordinate: " + name); }
                if (name == "MIKU_SDEF_C" || name == "MIKU_SDEF_R0" || name == "MIKU_SDEF_R1") { continue; }
                if (name.empty() || !attribute.data || attributes.count(name) ||
                    attribute.data->type < cgltf_type_scalar || attribute.data->type > cgltf_type_vec4)
                { return error.Fail("Invalid or duplicate custom glTF attribute: " + name); }
                auto& stream = attributes[name];
                stream.components = static_cast<std::uint32_t>(cgltf_num_components(attribute.data->type));
                if (!ReadAttribute(attribute.data, attribute.data->type, position->count, stream.values, error)) { return false; }
            }
            std::vector<float> tangents, colors;
            if (!ReadAttribute(tangent, cgltf_type_vec4, position->count, tangents, error) ||
                !ReadAttribute(color, colorType, position->count, colors, error)) { return false; }
            std::vector<float> secondUVs;
            if (!ReadAttribute(secondTexcoord, cgltf_type_vec2, position->count, secondUVs, error)) { return false; }
            if (!ReadAttribute(position, cgltf_type_vec3, position->count, positions, error) ||
                !ReadAttribute(cgltf_find_accessor(&primitive, cgltf_attribute_type_normal, 0), cgltf_type_vec3, position->count, normals, error) ||
                !ReadAttribute(texcoord, cgltf_type_vec2, position->count, uvs, error)) { return false; }
            std::vector<std::uint32_t> indices(count);
            if (primitive.indices)
            {
                if (cgltf_accessor_unpack_indices(primitive.indices, indices.data(), sizeof(indices.front()), count) != count)
                { return error.Fail("Cannot decode glTF triangle indices"); }
            }
            else { std::iota(indices.begin(), indices.end(), 0u); }
            if (!ReadSphericalDeforms(primitive, indices, weights, scene.sphericalDeforms, error)) { return false; }

            SceneMeshSection section{};
            bool keepSources = false;
            if (node.skin && primitive.extras.data)
            {
                const auto extras = nlohmann::json::parse(primitive.extras.data, nullptr, false);
                keepSources = extras.contains("mikuSourceCorners") && extras["mikuSourceCorners"] == true;
            }
            // The same corner order must survive winding changes and skipped degenerate faces.
            std::vector<std::uint32_t> sourceCorners;
            if (keepSources || node.mesh->target_names_count) { sourceCorners.reserve(3 * triangles); }
            std::vector<std::pair<const MeshAttribute*, MeshAttribute*>> streams;
            for (const auto& [name, input] : attributes)
            {
                auto& output = section.attributes[name];
                output.components = input.components;
                streams.emplace_back(&input, &output);
            }
            section.firstVertex = static_cast<unsigned>(scene.vertices.size());
            section.slotIndex = primitive.material ? static_cast<unsigned>(primitive.material - data.materials) : static_cast<unsigned>(data.materials_count);
            if (!primitive.material && scene.slots.size() == data.materials_count) { scene.slots.push_back({"Default material"}); }
            if (node.name) { section.name = node.name; }
            else if (node.mesh->name) { section.name = node.mesh->name; }
            for (std::size_t triangle = 0; triangle < triangles; ++triangle)
            {
                const std::size_t first = mode == cgltf_primitive_type_triangles ? 3 * triangle : triangle;
                std::array<std::uint32_t, 3> corners{indices[mode == cgltf_primitive_type_triangle_fan ? 0 : first],
                                                      indices[first + 1], indices[first + 2]};
                if ((mode == cgltf_primitive_type_triangle_strip && triangle % 2 != 0) != mirrored) { std::swap(corners[0], corners[1]); }
                std::array<SceneVertex, 3> face{};
                for (std::size_t corner = 0; corner < face.size(); ++corner)
                {
                    const std::size_t index = std::size_t(corners[corner]);
                    if (index >= position->count) { return error.Fail("glTF triangle index exceeds position count"); }
                    SceneVertex& vertex = face[corner];
                    vertex.position = world * glm::vec4(glm::make_vec3(positions.data() + index * 3), 1.0f);
                    if (!glm::all(glm::isfinite(vertex.position)))
                    { return error.Fail("Non-finite transformed glTF position"); }
                    vertex.normal = normals.empty() ? glm::vec3(0.0f) : normalMatrix * glm::make_vec3(normals.data() + index * 3);
                    vertex.uv = uvs.empty() ? glm::vec2(0.0f) : glm::make_vec2(uvs.data() + index * 2);
                    vertex.tangent = glm::vec4(0.0f);
                    if (tangent)
                    {
                        const glm::vec4 source = glm::make_vec4(tangents.data() + index * 4);
                        const glm::vec3 axis = glm::mat3(world) * glm::vec3(source);
                        if (glm::dot(axis, axis) > 1e-16f)
                        {
                            const float sign = (source.w < 0.0f) != mirrored ? -1.0f : 1.0f;
                            vertex.tangent = glm::vec4(glm::normalize(axis), sign);
                        }
                    }
                    if (color)
                    {
                        vertex.color = colorType == cgltf_type_vec3
                            ? glm::vec4(glm::make_vec3(colors.data() + index * 3), 1.0f)
                            : glm::make_vec4(colors.data() + index * 4);
                    }
                    if (uvView.has_transform)
                    {
                        const glm::vec2 uv = vertex.uv * glm::make_vec2(uvView.transform.scale);
                        const float c = std::cos(uvView.transform.rotation), s = std::sin(uvView.transform.rotation);
                        vertex.uv = glm::make_vec2(uvView.transform.offset) + glm::vec2(c * uv.x - s * uv.y, s * uv.x + c * uv.y);
                    }
                    vertex.uv1 = secondUVs.empty() ? vertex.uv : glm::make_vec2(secondUVs.data() + index * 2);
                    if (!glm::all(glm::isfinite(vertex.uv1)) || !glm::all(glm::isfinite(vertex.color))) { return error.Fail("Non-finite glTF mesh attribute"); }
                    if (!glm::all(glm::isfinite(vertex.uv))) { return error.Fail("Non-finite transformed glTF UV"); }
                }
                const glm::vec3 flat = glm::cross(face[1].position - face[0].position, face[2].position - face[0].position);
                if (glm::dot(flat, flat) == 0.0f) { continue; }
                if (keepSources || node.mesh->target_names_count) { sourceCorners.insert(sourceCorners.end(), corners.begin(), corners.end()); }
                for (const auto& [input, output] : streams)
                {
                    for (const auto index : corners)
                    {
                        const float* value = input->values.data() + size_t(index) * input->components;
                        output->values.insert(output->values.end(), value, value + input->components);
                    }
                }
                if (!weights.empty())
                {
                    for (const std::uint32_t index : corners) { scene.skinWeights.push_back(weights[index]); }
                }
                for (SceneVertex& vertex : face)
                {
                    if (glm::dot(vertex.normal, vertex.normal) <= 0.0f) { vertex.normal = flat; }
                    vertex.normal = glm::dot(vertex.normal, vertex.normal) > 0.0f ? glm::normalize(vertex.normal) : glm::vec3(0, 1, 0);
                    if (!glm::all(glm::isfinite(vertex.normal))) { return error.Fail("Non-finite transformed glTF normal"); }
                    scene.boundsMin = glm::min(scene.boundsMin, vertex.position);
                    scene.boundsMax = glm::max(scene.boundsMax, vertex.position);
                }
                BuildMissingTangents(face.data());
                for (const auto& vertex : face)
                {
                    if (!glm::all(glm::isfinite(vertex.tangent))) { return error.Fail("Non-finite glTF tangent"); }
                    scene.vertices.push_back(vertex);
                }
            }
            section.vertexCount = static_cast<unsigned>(scene.vertices.size()) - section.firstVertex;
            if (node.mesh->target_names_count && !sourceCorners.empty() &&
                !AppendMorphTargets(scene, *node.mesh, primitive, glm::mat3(world), position->count, sourceCorners, error))
            { return false; }
            if (keepSources && section.vertexCount)
            {
                section.sourceCorners = std::make_shared<SkinCornerMap>(SkinCornerMap{
                    static_cast<std::uint32_t>(&node - data.nodes), static_cast<std::uint32_t>(position - data.accessors),
                    std::move(sourceCorners)});
            }
            if (section.vertexCount) { scene.sections.push_back(std::move(section)); }
            return true;
        }

        bool ReadSkeletonReference(const cgltf_skin& skin, const std::filesystem::path& model,
                                   SceneAsset& result, const ImportDiagnostic& error)
        {
            if (!skin.extras.data) { return true; }
            const nlohmann::json extras = nlohmann::json::parse(skin.extras.data, nullptr, false);
            if (!extras.contains("mikuSkeleton")) { return true; }
            if (result.contentRoot.empty()) { return error.Fail("A shared skeleton requires an owning project"); }
            std::filesystem::path file;
            if (!ResolveAssetUri(extras["mikuSkeleton"], model.parent_path(), result.contentRoot, file, error)) { return false; }
            if (!AssetFileExtensions::Equals(file.extension().u8string(), AssetFileExtensions::Skeleton))
            { return error.Fail("Expected a .skeleton reference on the glTF skin"); }
            std::shared_ptr<SkeletonAsset> reference = std::make_shared<SkeletonAsset>();
            if (!reference->Load(file, error.output) || !reference->Matches(*result.skeleton, error.output)) { return false; }
            result.sharedSkeleton = std::move(reference);
            result.skeletonAsset = file.lexically_relative(result.contentRoot).generic_u8string();
            return true;
        }

        bool ImportGltfScene(const std::filesystem::path& path, SceneAsset& result, const ImportDiagnostic& error,
                             std::size_t* editingSkin = nullptr)
        {
            cgltf_options options{};
            options.file.read = &ReadFile;
            const std::string& filename = error.filename;
            cgltf_data* raw = nullptr;
            if (!error.Check(cgltf_parse_file(&options, filename.c_str(), &raw), "parse")) { return false; }
            const std::unique_ptr<cgltf_data, decltype(&cgltf_free)> data(raw, &cgltf_free);
            if (!ValidateBufferRanges(*data, error) || !error.Check(cgltf_validate(raw), "validate") ||
                !error.Check(cgltf_load_buffers(&options, raw, filename.c_str()), "load buffers") ||
                !error.Check(cgltf_validate(raw), "validate loaded geometry")) { return false; }

            result.boundsMin = glm::vec3((std::numeric_limits<float>::max)());
            result.boundsMax = -result.boundsMin;
            const auto directory = std::filesystem::absolute(path).lexically_normal().parent_path();
            if (const auto owner = ProjectDescriptor::FindOwner(path)) { result.contentRoot = owner->contentDirectory; }
            if (!LoadMaterials(result, *data, directory, error)) { return false; }
            const cgltf_scene* scene = data->scene ? data->scene : (data->scenes_count ? &data->scenes[0] : nullptr);
            std::vector<const cgltf_node*> nodes;
            const cgltf_skin* skin = nullptr;
            std::vector<std::uint32_t> jointToBone;
            if (scene)
            {
                for (cgltf_size i = scene->nodes_count; i > 0; --i) { nodes.push_back(scene->nodes[i - 1]); }
            }
            else
            {
                for (cgltf_size i = data->nodes_count; i > 0; --i) { if (!data->nodes[i - 1].parent) { nodes.push_back(&data->nodes[i - 1]); } }
            }
            while (!nodes.empty())
            {
                const cgltf_node* node = nodes.back();
                nodes.pop_back();
                for (cgltf_size i = node->children_count; i > 0; --i) { nodes.push_back(node->children[i - 1]); }
                if (!node->mesh) { continue; }
                if (node->has_mesh_gpu_instancing) { return error.Fail("EXT_mesh_gpu_instancing is unsupported"); }
                if (node->skin && skin && node->skin != skin) { return error.Fail("Only one glTF skin is supported per model"); }
                if ((skin && !node->skin) || (!skin && node->skin && !result.vertices.empty()))
                { return error.Fail("Mixed skinned and unskinned mesh nodes are unsupported"); }
                if (node->skin)
                {
                    const float* morphWeights = node->weights_count ? node->weights : node->mesh->weights;
                    const std::size_t morphCount = node->weights_count ? node->weights_count : node->mesh->weights_count;
                    for (std::size_t i = 0; i < morphCount; ++i)
                    { if (morphWeights[i] != 0.f) { return error.Fail("Skinned meshes with an active morph target are unsupported"); } }
                }
                glm::mat4 world(1.f);
                if (node->skin && !skin)
                {
                    skin = node->skin;
                    std::string diagnostic;
                    if (!ImportGltfSkeleton(*data, *skin, result.skeleton.emplace(), jointToBone, diagnostic))
                    { return error.Fail(diagnostic); }
                    if (editingSkin) { *editingSkin = cgltf_skin_index(data.get(), skin); }
                    else if (!ReadSkeletonReference(*skin, path, result, error)) { return false; }
                }
                // For a skinned node, joints and inverse binds act directly on the mesh's bind-space positions.
                if (!node->skin) { cgltf_node_transform_world(node, glm::value_ptr(world)); }
                const glm::mat3 linear(world);
                const float determinant = glm::determinant(linear);
                const glm::mat3 normalMatrix = determinant != 0.0f ? glm::transpose(glm::inverse(linear)) : glm::mat3(0.0f);
                for (cgltf_size i = 0; i < node->mesh->primitives_count; ++i)
                {
                    if (!AppendPrimitive(result, *data, *node, node->mesh->primitives[i], world, normalMatrix, determinant < 0.0f, jointToBone, error))
                    { return false; }
                }
            }
            if (result.vertices.empty()) { return error.Fail("No triangle geometry in glTF scene"); }
            if (result.contentRoot.empty()) { result.contentRoot = directory; }
            return true;
        }
    }

    std::optional<SceneAsset> LoadGltfScene(const std::filesystem::path& path, std::string* diagnostic)
    {
        const std::string filename = path.u8string();
        SceneAsset result;
        if (!ImportGltfScene(path, result, {filename, diagnostic})) { return std::nullopt; }
        result.name = path.stem().u8string();
        return result;
    }

    bool LoadGltfReferenceSkeleton(const std::filesystem::path& path, MeshSkeleton& mesh,
                                   std::size_t& skinIndex, std::string* error)
    {
        const std::string file = path.u8string();
        SceneAsset result;
        if (!ImportGltfScene(path, result, {file, error}, &skinIndex)) { return false; }
        if (!result.skeleton) { return Log::Error("The model has no skinned mesh: " + file, error); }
        mesh = std::move(*result.skeleton);
        return true;
    }
}
