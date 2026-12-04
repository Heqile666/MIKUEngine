#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "ProjectContent.h"
#include "Engine/Animation/AnimationClip.h"
#include "Engine/AssetManagement/GltfFileUri.h"
#include "Engine/AssetManagement/GltfSceneImporter.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Engine/AssetManagement/SceneAsset.h"
#include "Engine/AssetManagement/SkeletonAsset.h"
#include "Engine/AssetManagement/ShaderAsset.h"
#include "Engine/AssetManagement/SurfaceShaderCompiler.h"
#include "Engine/Core/MikuEngine.h"
#include "Engine/Core/RenderSystem.h"
#include "Rendering/Renderer/ShaderCollection.h"
#include <Windows.h>
#include "Engine/Scene/EntityRegistry.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Foundation/Log/Log.h"
#include "Foundation/IO/TextFile.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <fstream>
#include <cstring>
#include <limits>
#include <map>
#include <set>

namespace MIKU
{
    namespace fs = std::filesystem;
    using Json = nlohmann::json;

    bool IsGltf(const std::string& extension)
    {
        return AssetFileExtensions::Equals(extension, ".gltf") || AssetFileExtensions::Equals(extension, ".glb");
    }

    namespace
    {
        constexpr const char* ShaderDependencyFields[] = {"pixelShader", "rampTexture", "sphereTexture"};

        bool Inside(const fs::path& path, const fs::path& folder)
        {
            const fs::path relative = path.lexically_relative(folder);
            return !relative.empty() && !relative.is_absolute() && *relative.begin() != "..";
        }

        std::string Extension(const fs::path& path)
        {
            std::string ext = path.extension().u8string();
            std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char ch) { return char(std::tolower(ch)); });
            return ext;
        }

        bool SourceDocument(const fs::path& file)
        {
            const std::string ext = Extension(file);
            return IsGltf(ext) || ext == ".json" || ext == AnimationClipExtension ||
                AssetFileExtensions::IsScene(ext) || AssetFileExtensions::IsShaderAssetFile(file);
        }

        struct GlbHeader
        {
            std::uint32_t magic, version, fileBytes, jsonBytes, jsonType;

            bool Valid(std::size_t actualSize) const
            {
                return magic == 0x46546c67 && version == 2 && jsonType == 0x4e4f534a &&
                       fileBytes == actualSize && fileBytes >= sizeof(GlbHeader) && jsonBytes <= fileBytes - sizeof(GlbHeader);
            }
        };
        static_assert(sizeof(GlbHeader) == 20);

        bool ReadDocument(const fs::path& file, Json& document, std::string& error)
        {
            std::ifstream stream(file, std::ios::binary);
            if (!stream) { return Log::Error("Cannot open " + file.u8string(), &error); }
            if (Extension(file) == ".glb")
            {
                GlbHeader header{};
                stream.read(reinterpret_cast<char*>(&header), sizeof(header));
                stream.seekg(0, std::ios::end);
                if (!stream || !header.Valid(static_cast<std::size_t>(stream.tellg())))
                { return Log::Error("Invalid GLB JSON chunk: " + file.u8string(), &error); }
                stream.seekg(sizeof(header));
                std::string json(header.jsonBytes, '\0');
                if (!stream.read(json.data(), header.jsonBytes)) { return Log::Error("Cannot read GLB: " + file.u8string(), &error); }
                document = Json::parse(json, nullptr, false);
            }
            else { document = Json::parse(stream, nullptr, false); }
            return !document.is_discarded() || Log::Error("Cannot read JSON references in " + file.u8string(), &error);
        }

        std::string EncodeUri(const fs::path& path)
        {
            constexpr char hex[] = "0123456789ABCDEF";
            std::string uri;
            for (unsigned char c : path.generic_u8string())
            {
                if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                    c == '/' || c == '-' || c == '_' || c == '.' || c == '~') { uri.push_back(static_cast<char>(c)); }
                else { uri.push_back('%'); uri.push_back(hex[c >> 4]); uri.push_back(hex[c & 15]); }
            }
            return uri;
        }

        enum class GltfUri { BufferOrImage, Shader, SlotTexture, Skeleton };

        template<typename Object, typename Visitor>
        bool VisitParameterTextures(Object& object, const char* field, Visitor&& visit, std::string& error)
        {
            if (!object.contains(field)) { return true; }
            Object& values = object[field];
            if (!values.is_object()) { return Log::Error("Expected a shader parameter object", &error); }
            using Iterator = decltype(values.begin());
            for (Iterator entry = values.begin(); entry != values.end(); ++entry)
            {
                const std::string* texture = entry->template get_ptr<const std::string*>();
                if (texture && *texture != ShaderDefaultWhiteTexture && !visit(entry.key(), *entry)) { return false; }
            }
            return true;
        }

        template<typename Object, typename Visitor>
        bool VisitSlotTextures(Object& slot, Visitor&& visit, std::string& error)
        {
            if (!slot.contains("textures")) { return true; }
            Object& textures = slot["textures"];
            if (!textures.is_object()) { return Log::Error("Expected a texture override object", &error); }
            using Iterator = decltype(textures.begin());
            for (Iterator entry = textures.begin(); entry != textures.end(); ++entry)
            {
                const std::string* path = entry->template get_ptr<const std::string*>();
                if (!path || !IsValidMeshAssetKey(*path)) { return Log::Error("Invalid material slot texture path", &error); }
                if (!path->empty() && !visit(entry.key(), *entry)) { return false; }
            }
            return true;
        }

        template<typename Visitor>
        bool VisitGltfUris(Json& doc, const fs::path& file, Visitor&& visit, std::string& error)
        {
            for (const char* key : {"buffers", "images"})
            {
                if (!doc.contains(key)) { continue; }
                if (!doc[key].is_array()) { return Log::Error("Invalid " + std::string(key) + " in " + file.u8string(), &error); }
                for (Json& entry : doc[key])
                { if (entry.contains("uri") && !visit(entry["uri"], GltfUri::BufferOrImage)) { return false; } }
            }
            if (doc.contains("skins"))
            {
                if (!doc["skins"].is_array()) { return Log::Error("Invalid skins in " + file.u8string(), &error); }
                for (Json& skin : doc["skins"])
                {
                    if (!skin.contains("extras") || !skin["extras"].contains("mikuSkeleton")) { continue; }
                    if (!visit(skin["extras"]["mikuSkeleton"], GltfUri::Skeleton)) { return false; }
                }
            }
            if (!doc.contains("materials")) { return true; }
            if (!doc["materials"].is_array()) { return Log::Error("Invalid materials in " + file.u8string(), &error); }
            for (Json& material : doc["materials"])
            {
                if (!material.contains("extras")) { continue; }
                Json& extras = material["extras"];
                if (extras.contains("mikuShader") && !visit(extras["mikuShader"], GltfUri::Shader)) { return false; }
                if (!extras.contains("mikuSurface")) { continue; }
                Json& surface = extras["mikuSurface"];
                if (!surface.is_object()) { return Log::Error("Invalid mikuSurface in " + file.u8string(), &error); }
                if (!VisitParameterTextures(surface, "parameters", [&](const std::string&, Json& uri) {
                        return visit(uri, GltfUri::SlotTexture);
                    }, error)) { return false; }
                for (const char* field : {"rampTexture", "sphereTexture"})
                { if (surface.contains(field) && !visit(surface[field], GltfUri::SlotTexture)) { return false; } }
            }
            return true;
        }

        bool ResolveGltfUri(const Json& value, GltfUri kind, const fs::path& file, const fs::path& content,
                            bool loose, fs::path& dependency, std::string& error)
        {
            const std::string* uri = value.get_ptr<const std::string*>();
            if (!uri || uri->empty()) { return Log::Error("Expected a nonempty URI in " + file.u8string(), &error); }
            if (kind == GltfUri::BufferOrImage && uri->rfind("data:", 0) == 0) { return true; }
            fs::path relative;
            if (!DecodeGltfFileUri(*uri, relative) || (kind == GltfUri::Shader && !AssetFileExtensions::IsShader(Extension(relative))) ||
                (kind == GltfUri::Skeleton && Extension(relative) != AssetFileExtensions::Skeleton))
            { return Log::Error("Invalid model-relative URI in " + file.u8string() + ": " + *uri, &error); }
            const fs::path target = AssetFileExtensions::ResolveForRead(file.parent_path() / relative);
            if (!loose || kind == GltfUri::SlotTexture) { dependency = ResolveContentPath(content, target, error); return !dependency.empty(); }
            std::error_code ec;
            dependency = fs::weakly_canonical(target, ec);
            return !ec || Log::Error("Cannot resolve " + *uri + " in " + file.u8string(), &error);
        }

        template<typename Visitor>
        bool VisitAnimationPaths(Json& doc, const fs::path& file, const fs::path& content, Visitor visit, std::string& error)
        {
            if (doc.contains("skeleton"))
            {
                Json& field = doc["skeleton"];
                const std::string* key = field.get_ptr<const std::string*>();
                if (!key || !IsValidMeshAssetKey(*key)) { return Log::Error("Invalid skeleton reference in " + file.u8string(), &error); }
                if (!key->empty() && !visit(field, content, content / fs::u8path(*key))) { return false; }
            }
            if (!doc.contains("importSource")) { return true; }
            const std::optional<ProjectDescriptor> project = ProjectDescriptor::FindOwner(file, &error);
            if (!error.empty()) { return false; }
            const fs::path projectRoot = project ? project->rootDirectory : content.parent_path();
            Json& source = doc["importSource"];
            for (const char* name : {"motion", "model", "targetMesh"})
            {
                if (!source.contains(name) || !source[name].is_string())
                { return Log::Error("Missing import source " + std::string(name) + " in " + file.u8string(), &error); }
                const std::string& key = source[name].get_ref<const std::string&>();
                const fs::path path = fs::u8path(key);
                if (key.empty() || (!path.is_absolute() && !IsValidMeshAssetKey(key)))
                { return Log::Error("Invalid import source in " + file.u8string(), &error); }
                if (!visit(source[name], projectRoot, (projectRoot / path).lexically_normal())) { return false; }
            }
            return true;
        }

        bool CollectDependencies(const fs::path& file, const fs::path& content, std::vector<fs::path>& result,
                                 std::string& error, bool loose = false)
        {
            if (!SourceDocument(file)) { return true; }
            if (AssetFileExtensions::IsShader(Extension(file)))
            {
                const std::optional<ShaderAsset> shader = ShaderAsset::Load(file, &error);
                if (!shader) { return false; }
                if (!shader->source.empty())
                {
                    const MikuEngine* engine = MikuEngine::GetInstance();
                    const RenderSystem* renderer = engine ? engine->GetSubsystem<RenderSystem>() : nullptr;
                    const ShaderCollection* library = renderer ? renderer->GetShaderLibrary() : nullptr;
                    const fs::path shaderDirectory = library ? library->GetDirectory() : fs::path{};
                    std::vector<fs::path> sources;
                    if (!CollectSurfaceShaderSources(*shader, file, content, shaderDirectory, sources, &error)) { return false; }
                    for (const fs::path& source : sources)
                    {
                        if (source != file && std::find(result.begin(), result.end(), source) == result.end())
                        { result.push_back(source); }
                    }
                }
                for (const fs::path* key : {&shader->pixelShader, &shader->legacy.rampTexture, &shader->legacy.sphereTexture})
                {
                    if (key->empty()) { continue; }
                    const fs::path dependency = ResolveContentPath(content, *key, error);
                    if (dependency.empty()) { return false; }
                    if (std::find(result.begin(), result.end(), dependency) == result.end()) { result.push_back(dependency); }
                }
                return true;
            }
            Json doc;
            if (!ReadDocument(file, doc, error)) { return false; }
            const std::string ext = Extension(file);
            if (ext == AnimationClipExtension)
            {
                return VisitAnimationPaths(doc, file, content, [&](Json&, const fs::path&, const fs::path& dep) {
                    if (std::find(result.begin(), result.end(), dep) == result.end()) { result.push_back(dep); }
                    return true;
                }, error);
            }
            if (IsGltf(ext))
            {
                return VisitGltfUris(doc, file, [&](const Json& uri, GltfUri kind) {
                    fs::path dependency;
                    if (!ResolveGltfUri(uri, kind, file, content, loose, dependency, error)) { return false; }
                    if (!dependency.empty() && std::find(result.begin(), result.end(), dependency) == result.end())
                    { result.push_back(dependency); }
                    return true;
                }, error);
            }
            const fs::path base = AssetFileExtensions::IsScene(ext) ? content : file.parent_path();
            const auto add = [&](const Json& value) {
                if (!value.is_string()) { return Log::Error("Invalid file reference in " + file.u8string(), &error); }
                std::string reference = value.get<std::string>();
                if (reference.empty()) { return true; }
                if (reference.find('\0') != reference.npos) { return Log::Error("Invalid file reference in " + file.u8string(), &error); }
                std::error_code ec;
                const fs::path ref = fs::u8path(reference);
                if (ref.has_root_path()) { return Log::Error("Expected a relative reference in " + file.u8string(), &error); }
                const fs::path path = fs::weakly_canonical(AssetFileExtensions::ResolveForRead(base / ref), ec);
                if (ec) { return Log::Error("Cannot resolve " + reference + " in " + file.u8string(), &error); }
                if (std::find(result.begin(), result.end(), path) == result.end()) { result.push_back(path); }
                return true;
            };
            if (AssetFileExtensions::IsScene(ext) && doc.contains("entities") && doc["entities"].is_array())
            {
                for (const Json& ent : doc["entities"])
                {
                    if (!ent.contains("meshRenderer") && !ent.contains("skeletalMesh")) { continue; }
                    const Json& mesh = ent[ent.contains("skeletalMesh") ? "skeletalMesh" : "meshRenderer"];
                    if (mesh.contains("shaderAsset") && !add(mesh["shaderAsset"])) { return false; }
                    if (mesh.contains("animation") && mesh["animation"].contains("clip") && !add(mesh["animation"]["clip"])) { return false; }
                    const auto addTexture = [&](const std::string&, const Json& value) { return add(value); };
                    if (!VisitParameterTextures(mesh, "shaderParameters", addTexture, error)) { return false; }
                    if (mesh.contains("materialOverrides"))
                    {
                        const Json& slots = mesh["materialOverrides"];
                        if (!slots.is_object()) { return Log::Error("Invalid material overrides in " + file.u8string(), &error); }
                        for (const Json& slot : slots)
                        {
                            if (slot.contains("shaderAsset") && !add(slot["shaderAsset"])) { return false; }
                            if (!VisitParameterTextures(slot, "shaderParameters", addTexture, error) ||
                                !VisitSlotTextures(slot, addTexture, error)) { return false; }
                        }
                    }
                    if (mesh.contains("asset") && mesh["asset"].is_string() && !mesh["asset"].get_ref<const std::string&>().empty())
                    { if (!add(mesh["asset"])) { return false; } }
                    else
                    {
                        for (const char* model : {".gltf", ".glb", ".json"})
                        {
                            fs::path sidecar = file;
                            sidecar.replace_extension(model);
                            std::error_code ec;
                            if (fs::is_regular_file(sidecar, ec) && std::find(result.begin(), result.end(), sidecar) == result.end())
                            { result.push_back(sidecar); }
                        }
                    }
                }
            }
            else if (ext == ".json" && doc.contains("meshes") && doc["meshes"].is_array() && doc.contains("materials") && doc["materials"].is_array())
            {
                for (const Json& mesh : doc["meshes"]) { if (!add(mesh)) { return false; } }
                for (const Json& material : doc["materials"])
                {
                    if (!material.contains("textures")) { continue; }
                    for (const Json& texture : material["textures"]) { if (!add(texture)) { return false; } }
                }
            }
            return true;
        }

        bool ListFiles(const fs::path& folder, std::vector<fs::path>& files, std::string& error)
        {
            std::error_code ec;
            if (fs::is_regular_file(folder, ec)) { files.push_back(folder); return true; }
            for (fs::recursive_directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec))
            {
                if (it->is_symlink(ec)) { it.disable_recursion_pending(); continue; }
                if (it->is_regular_file(ec)) { files.push_back(it->path()); }
                if (ec) { break; }
            }
            return !ec || Log::Error("Cannot enumerate " + folder.u8string() + ": " + ec.message(), &error);
        }

        std::set<fs::path> FindDescriptorSources(const std::vector<fs::path>& files)
        {
            std::set<fs::path> sources;
            for (const fs::path& file : files)
            {
                if (!AssetFileExtensions::IsShaderDescriptor(Extension(file))) { continue; }
                const fs::path source = AssetFileExtensions::DescriptorShaderSource(file);
                if (!source.empty()) { sources.insert(source); }
            }
            return sources;
        }
    }

    fs::path ResolveContentPath(const fs::path& root, const fs::path& input, std::string& error)
    {
        std::error_code ec;
        const fs::path path = fs::weakly_canonical(input.is_absolute() ? input : root / input, ec);
        const fs::path relative = path.lexically_relative(root);
        if (ec || root.empty() || !Inside(path, root) || (path != root && !IsValidMeshAssetKey(relative.generic_u8string())))
        { Log::Error("Expected a path inside project content: " + input.u8string(), &error); return {}; }
        return path;
    }

    bool CanPlaceMesh(const fs::path& file)
    {
        const std::string ext = Extension(file);
        if (IsGltf(ext)) { return true; }
        if (ext != ".json") { return false; }
        std::ifstream stream(file, std::ios::binary);
        if (!stream) { return false; }
        const Json doc = Json::parse(stream, nullptr, false);
        return doc.is_object() && doc.contains("meshes") && doc["meshes"].is_array() &&
               doc.contains("materials") && doc["materials"].is_array();
    }

    ProjectContent::ProjectContent(fs::path directory)
    {
        std::error_code ec;
        root = fs::canonical(directory, ec);
    }

    std::set<fs::path> ProjectContent::DescriptorSources(std::string& error) const
    {
        error.clear();
        std::vector<fs::path> files;
        if (!ListFiles(root, files, error)) { return {}; }
        return FindDescriptorSources(files);
    }

    bool ProjectContent::Dependencies(const fs::path& file, std::vector<fs::path>& result, std::string& error) const
    {
        result.clear(); error.clear();
        const fs::path path = ResolveContentPath(root, file, error);
        return !path.empty() && CollectDependencies(path, root, result, error);
    }

    bool ProjectContent::Referencers(const fs::path& item, std::vector<fs::path>& result, std::string& error) const
    {
        result.clear(); error.clear();
        const fs::path target = ResolveContentPath(root, item, error);
        if (target.empty()) { return false; }
        std::vector<fs::path> files;
        if (!ListFiles(root, files, error)) { return false; }
        const std::set<fs::path> descriptorSources = FindDescriptorSources(files);
        for (const fs::path& file : files)
        {
            if (Inside(file, target) || descriptorSources.count(file)) { continue; }
            std::vector<fs::path> dependencies;
            if (!CollectDependencies(file, root, dependencies, error)) { return false; }
            if (std::any_of(dependencies.begin(), dependencies.end(), [&](const fs::path& dep) { return Inside(dep, target); }))
            { result.push_back(file); }
        }
        const std::optional<ProjectDescriptor> project = ProjectDescriptor::FindOwner(target, &error);
        if (project && Inside(project->startupScene, target)) { result.push_back(project->descriptorPath); }
        return error.empty();
    }

    namespace
    {
        struct CopyStage
        {
            fs::path directory;
            ~CopyStage() { if (!directory.empty()) { std::error_code ec; fs::remove_all(directory, ec); } }
            bool Begin(const fs::path& parent, std::string& error)
            {
                static std::atomic<unsigned> nonce{0};
                std::error_code ec;
                for (unsigned i = 0; i < 32; ++i)
                {
                    const fs::path candidate = parent / (".miku-copy-" + std::to_string(GetCurrentProcessId()) + "-" + std::to_string(nonce++));
                    if (fs::create_directory(candidate, ec)) { directory = candidate; return true; }
                    if (ec && ec != std::errc::file_exists) { break; }
                }
                return Log::Error("Cannot reserve a copy directory under " + parent.u8string(), &error);
            }
        };

        bool CommitNew(const fs::path& from, const fs::path& to, std::string& error)
        {
            if (MoveFileW(from.c_str(), to.c_str())) { return true; }
            return Log::Error("Cannot create " + to.u8string() + ": " +
                              std::system_category().message(static_cast<int>(GetLastError())), &error);
        }

        fs::path RemapPath(const fs::path& path, const fs::path& from, const fs::path& to)
        {
            if (path == from) { return to; }
            return Inside(path, from) ? to / path.lexically_relative(from) : path;
        }

        struct ReferenceEdit
        {
            fs::path fileAfterMove;
            std::string original;
            std::string updated;
        };

        bool ReadOriginalBytes(const fs::path& file, std::string& text, std::string& error)
        {
            std::ifstream stream(file, std::ios::binary);
            if (!stream) { return Log::Error("Cannot open " + file.u8string(), &error); }
            text.assign(std::istreambuf_iterator<char>(stream), {});
            return !stream.bad() || Log::Error("Cannot read " + file.u8string(), &error);
        }

        bool EncodeDocument(const Json& document, bool binary, GlbHeader header, ReferenceEdit& edit, std::string& error)
        {
            if (!binary) { edit.updated = document.dump(2) + "\n"; return true; }
            if (!header.Valid(edit.original.size())) { return Log::Error("Invalid GLB JSON chunk", &error); }
            std::string json = document.dump();
            json.append((4 - json.size() % 4) % 4, ' ');
            const std::size_t suffix = sizeof(header) + header.jsonBytes;
            const std::size_t length = sizeof(header) + json.size() + (edit.original.size() - suffix);
            if (length > (std::numeric_limits<std::uint32_t>::max)()) { return Log::Error("Updated GLB exceeds 4 GB", &error); }
            header.fileBytes = static_cast<std::uint32_t>(length);
            header.jsonBytes = static_cast<std::uint32_t>(json.size());
            edit.updated.assign(reinterpret_cast<const char*>(&header), sizeof(header));
            edit.updated.append(json);
            edit.updated.append(edit.original, suffix, std::string::npos);
            return true;
        }

        bool PrepareReferenceEdit(const fs::path& file, const fs::path& root, const fs::path& from, const fs::path& to,
                              std::vector<ReferenceEdit>& edits, std::string& error)
        {
            ReferenceEdit edit;
            edit.fileAfterMove = RemapPath(file, from, to);
            if (!ReadOriginalBytes(file, edit.original, error)) { return false; }
            const std::string extension = Extension(file);
            const bool binary = extension == ".glb";
            GlbHeader header{};
            std::string_view jsonBytes(edit.original);
            if (binary)
            {
                if (jsonBytes.size() >= sizeof(header)) { std::memcpy(&header, jsonBytes.data(), sizeof(header)); }
                if (!header.Valid(jsonBytes.size())) { return Log::Error("Invalid GLB JSON chunk: " + file.u8string(), &error); }
                jsonBytes = jsonBytes.substr(sizeof(header), header.jsonBytes);
            }
            Json document = Json::parse(jsonBytes.begin(), jsonBytes.end(), nullptr, false);
            if (!document.is_object()) { return Log::Error("Cannot update references in " + file.u8string(), &error); }
            bool changed = false;
            const auto remapField = [&](Json& object, const char* field, bool shaderKey) {
                if (!object.contains(field)) { return true; }
                const std::string* key = object[field].get_ptr<const std::string*>();
                if (!key || !(shaderKey ? IsValidShaderAssetKey(*key) : IsValidMeshAssetKey(*key)))
                { return Log::Error("Invalid " + std::string(field) + " path in " + file.u8string(), &error); }
                if (key->empty()) { return true; }
                const fs::path source = ResolveContentPath(root, AssetFileExtensions::ResolveForRead(root / fs::u8path(*key)), error);
                if (source.empty()) { return false; }
                if (!Inside(source, from)) { return true; }
                const fs::path moved = RemapPath(source, from, to);
                if (Extension(moved) != Extension(source))
                { return Log::Error("Keep the extension of the referenced asset: " + source.u8string(), &error); }
                object[field] = moved.lexically_relative(root).generic_u8string();
                changed = true;
                return true;
            };
            if (IsGltf(extension))
            {
                const auto remapUri = [&](Json& uri, GltfUri kind) {
                    fs::path original;
                    if (!ResolveGltfUri(uri, kind, file, root, false, original, error)) { return false; }
                    if (original.empty()) { return true; }
                    const fs::path moved = RemapPath(original, from, to);
                    if (Extension(moved) != Extension(original))
                    { return Log::Error("Keep the extension of the referenced asset: " + original.u8string(), &error); }
                    const fs::path relative = moved.lexically_relative(edit.fileAfterMove.parent_path());
                    if (relative != original.lexically_relative(file.parent_path()))
                    {
                        uri = EncodeUri(relative);
                        changed = true;
                    }
                    return true;
                };
                if (!VisitGltfUris(document, file, remapUri, error)) { return false; }
            }
            else if (extension == AnimationClipExtension)
            {
                if (!VisitAnimationPaths(document, file, root, [&](Json& field, const fs::path& base, const fs::path& original) {
                    if (!Inside(original, from)) { return true; }
                    const fs::path moved = RemapPath(original, from, to);
                    if (Extension(moved) != Extension(original))
                    { return Log::Error("Keep the extension of the animation dependency: " + original.u8string(), &error); }
                    field = moved.lexically_relative(base).generic_u8string();
                    changed = true;
                    return true;
                }, error)) { return false; }
            }
            else if (AssetFileExtensions::IsShaderDescriptor(extension))
            {
                if (document.contains("source"))
                {
                    const std::string* source = document["source"].get_ptr<const std::string*>();
                    if (!source || source->empty()) { return Log::Error("Invalid HLSL source in " + file.u8string(), &error); }
                    const fs::path original = ResolveContentPath(root, file.parent_path() / fs::u8path(*source), error);
                    if (original.empty()) { return false; }
                    const fs::path moved = RemapPath(original, from, to);
                    if (Extension(moved) != AssetFileExtensions::ShaderSource) { return Log::Error("Keep the .hlsl extension of the shader source", &error); }
                    if (moved.parent_path() != original.parent_path())
                    {
                        std::vector<fs::path> dependencies;
                        if (!CollectDependencies(file, root, dependencies, error)) { return false; }
                        for (const fs::path& include : dependencies)
                        {
                            if (include != original && RemapPath(include, from, to).lexically_relative(moved.parent_path())
                                != include.lexically_relative(original.parent_path()))
                            { return Log::Error("Move the HLSL source and its included headers together: " + include.u8string(), &error); }
                        }
                    }
                    const std::string relative = moved.lexically_relative(edit.fileAfterMove.parent_path()).generic_u8string();
                    if (relative != *source) { document["source"] = relative; changed = true; }
                }
                for (const char* field : ShaderDependencyFields)
                {
                    if (!remapField(document, field, false)) { return false; }
                }
            }
            else
            {
                if (!document.contains("entities") || !document["entities"].is_array())
                { return Log::Error("Cannot update scene references in " + file.u8string(), &error); }
                for (Json& entity : document["entities"])
                {
                    if (!entity.contains("meshRenderer") && !entity.contains("skeletalMesh")) { continue; }
                    Json& mesh = entity[entity.contains("skeletalMesh") ? "skeletalMesh" : "meshRenderer"];
                    if (!remapField(mesh, "shaderAsset", true) || !remapField(mesh, "asset", false)) { return false; }
                    if (mesh.contains("animation") && !remapField(mesh["animation"], "clip", false)) { return false; }
                    const auto remapTextures = [&](Json& object) {
                        return VisitParameterTextures(object, "shaderParameters", [&](const std::string& name, Json&) {
                            return remapField(object["shaderParameters"], name.c_str(), false);
                        }, error);
                    };
                    if (!remapTextures(mesh)) { return false; }
                    if (mesh.contains("materialOverrides"))
                    {
                        Json& slots = mesh["materialOverrides"];
                        if (!slots.is_object()) { return Log::Error("Invalid material overrides in " + file.u8string(), &error); }
                        for (Json& slot : slots)
                        {
                            if (!remapField(slot, "shaderAsset", true) || !remapTextures(slot)) { return false; }
                            if (!VisitSlotTextures(slot, [&](const std::string& channel, Json&) {
                                    return remapField(slot["textures"], channel.c_str(), false);
                                }, error)) { return false; }
                        }
                    }
                    if (mesh.contains("asset") && !mesh["asset"].get_ref<const std::string&>().empty()) { continue; }
                    // Older scenes find their mesh by basename. Retain this convention if the pair moves together.
                    for (const char* extension : {".gltf", ".glb", ".json"})
                    {
                        fs::path companion = file;
                        companion.replace_extension(extension);
                        std::error_code ec;
                        if (!fs::is_regular_file(companion, ec)) { continue; }
                        fs::path expected = edit.fileAfterMove;
                        expected.replace_extension(extension);
                        if (RemapPath(companion, from, to) != expected)
                        { return Log::Error("Open and save the legacy scene to record explicit model paths first: " + file.u8string(), &error); }
                    }
                }
            }
            if (changed)
            {
                if (!EncodeDocument(document, binary, header, edit, error)) { return false; }
                edits.push_back(std::move(edit));
            }
            return true;
        }

        bool PrepareImportedAnimation(const fs::path& original, const fs::path& staged,
                                      const fs::path& content, std::string& error)
        {
            AnimationClip clip;
            if (!clip.Load(staged, &error)) { return false; }
            if (clip.skeletonAsset.empty() && !clip.importSource) { return true; }
            std::error_code ec;
            fs::path targetRig;
            if (!clip.skeletonAsset.empty())
            {
                targetRig = ResolveContentPath(content, fs::u8path(clip.skeletonAsset), error);
                if (targetRig.empty()) { return false; }
                if (!fs::is_regular_file(targetRig, ec))
                { return Log::Error("Import the referenced skeleton into Content first: " + clip.skeletonAsset, &error); }
            }
            const std::optional<ProjectDescriptor> owner = ProjectDescriptor::FindOwner(original, &error);
            if (!owner) { return error.empty(); }
            if (fs::equivalent(owner->contentDirectory, content, ec)) { return true; }
            if (ec) { return Log::Error("Cannot compare project content directories: " + ec.message(), &error); }
            if (!targetRig.empty())
            {
                const fs::path sourceRig = ResolveContentPath(owner->contentDirectory, fs::u8path(clip.skeletonAsset), error);
                SkeletonAsset source, target;
                if (sourceRig.empty() || !source.Load(sourceRig, &error) || !target.Load(targetRig, &error)) { return false; }
                const std::string difference = source.CompatibilityError(target);
                if (!difference.empty()) { return Log::Error(clip.skeletonAsset + ": " + difference, &error); }
                for (const BoneTrack& track : clip.tracks)
                {
                    if (!source.bones.count(track.bone)) { return Log::Error("Unknown source skeleton bone: " + track.bone, &error); }
                }
            }
            if (!clip.importSource) { return true; }
            const std::optional<ProjectDescriptor> destination = ProjectDescriptor::FindOwner(content, &error);
            if (!destination) { return Log::Error("Cannot resolve the destination project for animation reimport", &error); }
            AnimationImportSource& recipe = *clip.importSource;
            const fs::path originalTarget = ResolveContentPath(owner->contentDirectory, owner->rootDirectory / fs::u8path(recipe.targetMesh), error);
            if (originalTarget.empty()) { return false; }
            const fs::path meshKey = originalTarget.lexically_relative(owner->contentDirectory);
            const fs::path targetMesh = ResolveContentPath(content, meshKey, error);
            if (targetMesh.empty()) { return false; }
            recipe.targetMesh = targetMesh.lexically_relative(destination->rootDirectory).generic_u8string();
            for (std::string* reference : {&recipe.motion, &recipe.model})
            {
                const fs::path path = fs::u8path(*reference);
                if (!path.is_absolute()) { *reference = (owner->rootDirectory / path).lexically_normal().generic_u8string(); }
            }
            return clip.Save(staged, &error);
        }

        bool MoveWithReferenceEdits(const fs::path& from, const fs::path& to,
                                const std::vector<ReferenceEdit>& edits, std::string& error)
        {
            if (!CommitNew(from, to, error)) { return false; }
            std::size_t written = 0;
            for (const ReferenceEdit& edit : edits)
            {
                std::string current;
                if (!ReadOriginalBytes(edit.fileAfterMove, current, error)) { break; }
                const DWORD attributes = GetFileAttributesW(edit.fileAfterMove.c_str());
                if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_READONLY))
                {
                    Log::Error("Cannot update read-only or inaccessible file: " + edit.fileAfterMove.u8string(), &error);
                    break;
                }
                if (current != edit.original)
                {
                    Log::Error("File changed during the move: " + edit.fileAfterMove.u8string(), &error);
                    break;
                }
                if (!WriteTextFileAtomically(edit.fileAfterMove, edit.updated, &error)) { break; }
                ++written;
            }
            if (written == edits.size()) { return true; }
            std::string recovery;
            while (written > 0)
            {
                const ReferenceEdit& edit = edits[--written];
                if (!WriteTextFileAtomically(edit.fileAfterMove, edit.original, &recovery)) { error += "\n" + recovery; }
            }
            if (!CommitNew(to, from, recovery)) { error += "\n" + recovery; }
            return false;
        }
    }

    bool ProjectContent::Import(const fs::path& source, const fs::path& folder, fs::path& imported, std::string& error) const
    {
        error.clear(); imported.clear();
        const fs::path parent = ResolveContentPath(root, folder, error);
        if (parent.empty()) { return false; }
        std::error_code ec;
        const fs::path file = fs::canonical(source, ec);
        if (ec || !fs::is_regular_file(file, ec) || !fs::is_directory(parent, ec))
        { return Log::Error("Choose a readable source file and a project destination folder", &error); }
        const std::string ext = Extension(file);
        const bool mesh = CanPlaceMesh(file);
        const bool shader = AssetFileExtensions::IsShaderAssetFile(file);
        const bool animation = ext == AnimationClipExtension;
        const bool skeleton = ext == AssetFileExtensions::Skeleton;
        if (!mesh && !shader && !animation && !skeleton && ext != ".vmd" && ext != ".png" && ext != ".jpg" && ext != ".jpeg" && ext != ".tga")
        { return Log::Error("Choose a model, skeleton, animation clip, VMD, surface shader or image", &error); }
        fs::path sourceRoot = file.parent_path();
        std::optional<ProjectDescriptor> owner;
        if (mesh || shader)
        {
            owner = ProjectDescriptor::FindOwner(file, &error);
            if (!error.empty()) { return false; }
            if (owner) { sourceRoot = fs::canonical(owner->contentDirectory, ec); }
            if (ec) { return Log::Error("Cannot resolve source Content: " + ec.message(), &error); }
        }
        std::vector<fs::path> inputs{file};
        if (mesh && !CollectDependencies(file, sourceRoot, inputs, error, !owner)) { return false; }
        std::vector<fs::path> shaderFiles;
        for (const fs::path& input : inputs)
        {
            if (AssetFileExtensions::IsShader(Extension(input))) { shaderFiles.push_back(input); }
        }
        if (!shaderFiles.empty())
        {
            for (const fs::path& descriptor : shaderFiles)
            {
                // Loose models can carry a sibling Shaders folder. Its common parent acts as Content.
                while (!owner && !Inside(descriptor, sourceRoot) && sourceRoot != sourceRoot.root_path())
                { sourceRoot = sourceRoot.parent_path(); }
                if (!Inside(descriptor, sourceRoot)) { return Log::Error("Shader is outside the source project: " + descriptor.u8string(), &error); }
            }
            for (const fs::path& descriptor : shaderFiles)
            {
                if (!CollectDependencies(descriptor, sourceRoot, inputs, error)) { return false; }
            }
        }
        fs::path common = file.parent_path();
        for (const fs::path& input : inputs)
        {
            if (!fs::is_regular_file(input, ec)) { return Log::Error("Missing import dependency: " + input.u8string(), &error); }
            if (shader && !Inside(input, sourceRoot)) { return Log::Error("Shader dependency is outside its source project: " + input.u8string(), &error); }
            while (!Inside(input, common))
            {
                if (common == common.root_path()) { return Log::Error("Dependencies must share a volume", &error); }
                common = common.parent_path();
            }
        }
        const bool bundle = inputs.size() > 1;
        const fs::path destination = ResolveContentPath(root, parent / (bundle ? file.stem() : file.filename()), error);
        if (destination.empty()) { return false; }
        if (fs::exists(destination, ec) || ec) { return Log::Error("Destination already exists: " + destination.u8string(), &error); }
        CopyStage stage;
        if (!stage.Begin(parent, error)) { return false; }
        const fs::path staged = stage.directory / "asset";
        for (const fs::path& input : inputs)
        {
            const fs::path target = bundle ? staged / input.lexically_relative(common) : staged;
            fs::create_directories(target.parent_path(), ec);
            if (ec || !fs::copy_file(input, target, fs::copy_options::none, ec))
            { return Log::Error("Cannot copy " + input.u8string() + ": " + ec.message(), &error); }
        }
        // Validate the staged inputs before publishing a top-level file or directory.
        const fs::path stagedModel = bundle ? staged / file.lexically_relative(common) : stage.directory / file.filename();
        if (!bundle)
        {
            fs::rename(staged, stagedModel, ec);
            if (ec) { return Log::Error("Cannot prepare " + file.u8string() + ": " + ec.message(), &error); }
        }
        for (const fs::path& original : shaderFiles)
        {
            const fs::path stagedShader = bundle ? staged / original.lexically_relative(common) : stagedModel;
            if (!ShaderAsset::Load(stagedShader, &error)) { return false; }
            if (!AssetFileExtensions::IsShaderDescriptor(Extension(stagedShader))) { continue; }
            Json descriptor;
            if (!ReadDocument(stagedShader, descriptor, error)) { return false; }
            for (const char* field : ShaderDependencyFields)
            {
                if (!descriptor.contains(field)) { continue; }
                const fs::path dep = ResolveContentPath(sourceRoot, fs::u8path(descriptor[field].get_ref<const std::string&>()), error);
                if (dep.empty()) { return false; }
                const fs::path stagedDependency = staged / dep.lexically_relative(common);
                if (std::find(inputs.begin(), inputs.end(), dep) == inputs.end() || !fs::is_regular_file(stagedDependency, ec))
                { return Log::Error("Shader dependencies changed during import: " + dep.u8string(), &error); }
                descriptor[field] = (destination / dep.lexically_relative(common)).lexically_relative(root).generic_u8string();
            }
            if (!WriteTextFileAtomically(stagedShader, descriptor.dump(2) + "\n", &error)) { return false; }
        }
        if (mesh && !SceneAsset::Load(stagedModel, &error)) { return false; }
        if (skeleton)
        {
            SkeletonAsset asset;
            if (!asset.Load(stagedModel, &error)) { return false; }
        }
        else if (animation)
        {
            if (!PrepareImportedAnimation(file, stagedModel, root, error)) { return false; }
        }
        else if (!shader && !mesh && ext != ".vmd")
        {
            const DecodedImage image(stagedModel);
            if (!image.Data()) { error = image.GetError(); return false; }
        }
        if (!CommitNew(bundle ? staged : stagedModel, destination, error)) { return false; }
        imported = bundle ? destination / file.lexically_relative(common) : destination;
        return true;
    }

    bool ProjectContent::AssignSkeleton(const fs::path& model, const fs::path& skeleton, std::string& error,
                                        const std::function<bool()>& reload) const
    {
        error.clear();
        const fs::path file = ResolveContentPath(root, model, error);
        if (file.empty()) { return false; }
        const fs::path link = ResolveContentPath(root, skeleton, error);
        if (link.empty()) { return false; }
        if (!IsGltf(Extension(file)) || Extension(link) != AssetFileExtensions::Skeleton)
        { return Log::Error("Choose a glTF model and a .skeleton destination in Content", &error); }
        MeshSkeleton mesh;
        std::size_t skinIndex = 0;
        ReferenceEdit edit;
        Json document;
        if (!ReadOriginalBytes(file, edit.original, error) || !ReadDocument(file, document, error) ||
            !LoadGltfReferenceSkeleton(file, mesh, skinIndex, &error)) { return false; }
        if (!document.contains("skins") || !document["skins"].is_array() || skinIndex >= document["skins"].size())
        { return Log::Error("The model changed while reading its skeleton", &error); }
        Json& skin = document["skins"][skinIndex];
        if (skin.contains("extras") && !skin["extras"].is_object())
        { return Log::Error("Cannot add a skeleton reference to non-object skin extras", &error); }
        skin["extras"]["mikuSkeleton"] = EncodeUri(link.lexically_relative(file.parent_path()));
        const bool binary = Extension(file) == ".glb";
        GlbHeader header{};
        if (binary && edit.original.size() >= sizeof(header)) { std::memcpy(&header, edit.original.data(), sizeof(header)); }
        if (!EncodeDocument(document, binary, header, edit, error)) { return false; }

        std::error_code ec;
        const bool exists = fs::exists(link, ec);
        if (ec) { return Log::Error("Cannot inspect " + link.u8string() + ": " + ec.message(), &error); }
        CopyStage stage;
        if (exists)
        {
            SkeletonAsset shared;
            if (!shared.Load(link, &error) || !shared.Matches(mesh, &error)) { return false; }
        }
        else
        {
            if (!stage.Begin(link.parent_path(), error)) { return false; }
            const fs::path staged = stage.directory / link.filename();
            if (!SkeletonAsset::FromMesh(mesh).Save(staged, &error) || !CommitNew(staged, link, error)) { return false; }
        }
        std::string current;
        bool wrote = false;
        if (ReadOriginalBytes(file, current, error))
        {
            if (current != edit.original) { Log::Error("The model changed while assigning the skeleton", &error); }
            else { wrote = WriteTextFileAtomically(file, edit.updated, &error); }
        }
        if (wrote && (!reload || reload())) { return true; }
        std::string recovery;
        if (wrote && !WriteTextFileAtomically(file, edit.original, &recovery)) { error += "\n" + recovery; return false; }
        if (!exists && !fs::remove(link, ec) && ec) { error += "\nCannot remove unused skeleton: " + ec.message(); }
        return false;
    }

    bool ProjectContent::Create(const fs::path& file, bool directory, std::string& error) const
    {
        error.clear();
        const fs::path path = ResolveContentPath(root, file, error);
        if (path.empty()) { return false; }
        std::error_code ec;
        if (path == root || !fs::is_directory(path.parent_path(), ec) || fs::exists(path, ec) || ec)
        { return Log::Error("Choose an unused name in an existing project folder", &error); }
        if (directory) { return fs::create_directory(path, ec) || Log::Error("Cannot create " + path.u8string(), &error); }
        CopyStage stage;
        if (!stage.Begin(path.parent_path(), error)) { return false; }
        const fs::path staged = stage.directory / "file";
        std::ofstream stream(staged, std::ios::binary);
        if (AssetFileExtensions::IsScene(Extension(path))) { stream << R"({"version":2,"activeCamera":null,"entities":[]})"; }
        else if (Extension(path) == AssetFileExtensions::ShaderSource)
        {
            stream << "float Strength = 1.0;\n\n"
                      "float4 PSMain(VertexOutput input) : SV_Target0\n"
                      "{\n"
                      "    float4 color = SampleSurface(input);\n"
                      "    return SurfaceOutput(color.rgb * Strength, color.a);\n"
                      "}\n";
        }
        else if (AssetFileExtensions::IsShaderDescriptor(Extension(path))) { stream << R"({"version":2,"program":"lit"})"; }
        else if (Extension(path) == ".json") { stream << "{}"; }
        stream.close();
        return (stream && CommitNew(staged, path, error)) || (!stream && Log::Error("Cannot create " + path.u8string(), &error));
    }

    fs::path ProjectContent::SuggestDuplicate(const fs::path& source, std::string& error) const
    {
        error.clear();
        const fs::path from = ResolveContentPath(root, source, error);
        if (from.empty()) { return {}; }
        std::error_code ec;
        const fs::file_status status = fs::status(from, ec);
        if (from == root || ec || (!fs::is_directory(status) && !fs::is_regular_file(status)))
        { Log::Error("Choose an existing content item", &error); return {}; }
        const bool folder = fs::is_directory(status);
        const std::string stem = (folder ? from.filename() : from.stem()).u8string() + " Copy";
        const std::string extension = folder ? std::string{} : from.extension().u8string();
        for (unsigned number = 1; ; ++number)
        {
            const std::string suffix = number == 1 ? std::string{} : " " + std::to_string(number);
            const fs::path next = from.parent_path() / fs::u8path(stem + suffix + extension);
            const fs::file_status candidate = fs::symlink_status(next, ec);
            if (candidate.type() == fs::file_type::not_found) { return next; }
            if (ec) { Log::Error(ec.message(), &error); return {}; }
        }
    }

    bool ProjectContent::Change(ContentChange operation, const fs::path& source, const fs::path& destination,
                                const std::vector<fs::path>& inUse, std::string& error) const
    {
        error.clear();
        const fs::path from = ResolveContentPath(root, source, error);
        if (from.empty()) { return false; }
        std::error_code ec;
        if (from == root || !fs::exists(from, ec)) { return Log::Error("Choose an existing content item", &error); }
        const fs::path to = operation == ContentChange::Delete ? fs::path{} : ResolveContentPath(root, destination, error);
        if (operation != ContentChange::Delete &&
            (to.empty() || Inside(to, from) || !fs::is_directory(to.parent_path(), ec) || fs::exists(to, ec) || ec))
        { return Log::Error("Choose an unused destination outside the selected item", &error); }
        std::set<fs::path> documentsToUpdate;
        if (operation != ContentChange::Copy)
        {
            for (const fs::path& used : inUse)
            {
                if (Inside(AssetFileExtensions::ResolveForRead(used), from))
                { return Log::Error("The editor session or project startup still uses " + used.u8string() +
                                    ". Save your work and reopen the editor without loading this asset. Change the startup asset first if needed.", &error); }
            }
            std::vector<fs::path> refs;
            if (!Referencers(from, refs, error)) { return false; }
            for (const fs::path& reference : refs)
            {
                const std::string ext = Extension(reference);
                bool canRewrite = AssetFileExtensions::IsScene(ext) || IsGltf(ext) || ext == AnimationClipExtension;
                if (operation == ContentChange::Move && AssetFileExtensions::IsShaderDescriptor(ext))
                {
                    const std::optional<ShaderAsset> shader = ShaderAsset::Load(reference, &error);
                    if (!shader) { return false; }
                    if (!shader->source.empty())
                    {
                        const fs::path source = ResolveContentPath(root, reference.parent_path() / shader->source, error);
                        if (source.empty()) { return false; }
                        canRewrite = Inside(source, from);
                    }
                }
                if (operation == ContentChange::Delete || !canRewrite)
                { return Log::Error("Referenced by " + reference.u8string(), &error); }
                if (std::find(inUse.begin(), inUse.end(), reference) != inUse.end())
                { return Log::Error("Save and close the referencing asset first: " + reference.u8string(), &error); }
                documentsToUpdate.insert(reference);
            }
        }
        if (operation == ContentChange::Delete)
        {
            fs::remove_all(from, ec);
            return !ec || Log::Error("Cannot delete " + from.u8string() + ": " + ec.message(), &error);
        }
        std::vector<fs::path> files;
        if (!ListFiles(from, files, error)) { return false; }
        for (const fs::path& file : files)
        {
            if (!SourceDocument(file)) { continue; }
            if (AssetFileExtensions::IsScene(Extension(file)) || Extension(file) == AnimationClipExtension ||
                AssetFileExtensions::IsShaderDescriptor(Extension(file)))
            {
                documentsToUpdate.insert(file);
                continue;
            }
            std::vector<fs::path> deps;
            if (!CollectDependencies(file, root, deps, error)) { return false; }
            const fs::path target = RemapPath(file, from, to);
            for (const fs::path& dep : deps)
            {
                const fs::path relocated = RemapPath(dep, from, to);
                const fs::path expected = (target.parent_path() / dep.lexically_relative(file.parent_path())).lexically_normal();
                if (relocated.lexically_normal() != expected)
                {
                    if (IsGltf(Extension(file))) { documentsToUpdate.insert(file); break; }
                    return Log::Error("Moving this asset would break its reference to " + dep.u8string() + ". Select the containing folder.", &error);
                }
            }
        }
        std::vector<ReferenceEdit> edits;
        for (const fs::path& document : documentsToUpdate)
        {
            if (!PrepareReferenceEdit(document, root, from, to, edits, error)) { return false; }
        }
        if (operation == ContentChange::Move) { return MoveWithReferenceEdits(from, to, edits, error); }
        CopyStage stage;
        if (!stage.Begin(to.parent_path(), error)) { return false; }
        const fs::path staged = stage.directory / "copy";
        fs::copy(from, staged, fs::copy_options::recursive | fs::copy_options::skip_symlinks, ec);
        if (ec) { return Log::Error("Cannot copy " + from.u8string() + ": " + ec.message(), &error); }
        for (const ReferenceEdit& edit : edits)
        {
            if (!WriteTextFileAtomically(RemapPath(edit.fileAfterMove, to, staged), edit.updated, &error)) { return false; }
        }
        return CommitNew(staged, to, error);
    }
}
