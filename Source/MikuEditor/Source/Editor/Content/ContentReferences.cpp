#include "ContentReferences.h"
#include "ProjectContent.h"
#include "MapAssetReferences.h"
#include "Engine/Animation/AnimationClip.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Engine/AssetManagement/GltfFileUri.h"
#include "Engine/AssetManagement/Importers/FbxSceneImporter.h"
#include "Engine/AssetManagement/SceneAsset.h"
#include "Engine/AssetManagement/ShaderAssetCompiler.h"
#include "Engine/Scene/MapJson.h"
#include "Engine/Project/ProjectDescriptor.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cstring>
#include <fstream>
#include <limits>
#include <utility>

namespace MIKU::ContentReferences
{
    using Json = nlohmann::json;

    bool Inside(const fs::path& path, const fs::path& folder)
    {
        const fs::path relative = path.lexically_relative(folder);
        return !relative.empty() && !relative.is_absolute() && *relative.begin() != "..";
    }

    using AssetFileExtensions::Extension;

    fs::path RemapPath(const fs::path& path, const fs::path& from, const fs::path& to)
    {
        if (path == from) { return to; }
        return Inside(path, from) ? to / path.lexically_relative(from) : path;
    }

    bool ReadOriginalBytes(const fs::path& file, std::string& text, std::string& error)
    {
        std::ifstream stream(file, std::ios::binary);
        if (!stream) { return Log::Error("Cannot open " + file.u8string(), &error); }
        text.assign(std::istreambuf_iterator<char>(stream), {});
        return !stream.bad() || Log::Error("Cannot read " + file.u8string(), &error);
    }

    namespace
    {
        bool SourceDocument(const fs::path& file)
        {
            const std::string ext = Extension(file);
            return AssetFileExtensions::IsGltf(ext) || ext == AssetFileExtensions::Json || ext == AnimationClipExtension ||
                AssetFileExtensions::IsMap(ext) || AssetFileExtensions::IsShaderAssetFile(file);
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
            if (Extension(file) == AssetFileExtensions::Glb)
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
            const fs::path target = file.parent_path() / relative;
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
                if (!key || !IsValidAssetKey(*key)) { return Log::Error("Invalid skeleton reference in " + file.u8string(), &error); }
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
                if (key.empty() || (!path.is_absolute() && !IsValidAssetKey(key)))
                { return Log::Error("Invalid import source in " + file.u8string(), &error); }
                if (!visit(source[name], projectRoot, (projectRoot / path).lexically_normal())) { return false; }
            }
            return true;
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
    }

    bool CollectDependencies(const fs::path& file, const fs::path& content, const fs::path& shaderDirectory,
                             std::vector<fs::path>& result, std::string& error, bool loose)
    {
        if (!SourceDocument(file)) { return true; }
        if (AssetFileExtensions::IsShader(Extension(file)))
        {
            const std::optional<ShaderAsset> shader = ShaderAsset::Load(file, &error);
            if (!shader) { return false; }
            if (!shader->source.empty())
            {
                std::vector<fs::path> sources;
                if (!CollectSurfaceShaderSources(*shader, file, content, shaderDirectory, sources, &error)) { return false; }
                for (const fs::path& source : sources)
                {
                    if (source != file && std::find(result.begin(), result.end(), source) == result.end())
                    { result.push_back(source); }
                }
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
        if (AssetFileExtensions::IsGltf(ext))
        {
            return VisitGltfUris(doc, file, [&](const Json& uri, GltfUri kind) {
                fs::path dependency;
                if (!ResolveGltfUri(uri, kind, file, content, loose, dependency, error)) { return false; }
                if (!dependency.empty() && std::find(result.begin(), result.end(), dependency) == result.end())
                { result.push_back(dependency); }
                return true;
            }, error);
        }
        const fs::path base = AssetFileExtensions::IsMap(ext) ? content : file.parent_path();
        const auto add = [&](const Json& value) {
            if (!value.is_string()) { return Log::Error("Invalid file reference in " + file.u8string(), &error); }
            std::string reference = value.get<std::string>();
            if (reference.empty()) { return true; }
            if (reference.find('\0') != reference.npos) { return Log::Error("Invalid file reference in " + file.u8string(), &error); }
            std::error_code ec;
            const fs::path ref = fs::u8path(reference);
            if (ref.has_root_path()) { return Log::Error("Expected a relative reference in " + file.u8string(), &error); }
            const fs::path path = fs::weakly_canonical(base / ref, ec);
            if (ec) { return Log::Error("Cannot resolve " + reference + " in " + file.u8string(), &error); }
            if (std::find(result.begin(), result.end(), path) == result.end()) { result.push_back(path); }
            return true;
        };
        if (AssetFileExtensions::IsMap(ext))
        {
            const Json* level = FindPersistentLevel(doc);
            if (!level) { return Log::Error("Invalid map in " + file.u8string(), &error); }
            if (!VisitMapAssets(*level, [&](const Json& object, const char* key, bool) {
                return add(object.at(key));
            }, error)) { return false; }
        }
        else if (ext == AssetFileExtensions::Json && IsFbxSceneManifest(doc))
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

    // Light layout directives are Content-relative, unlike #include paths. Rebase only the
    // validated header token. Leave shader code and comments byte-for-byte intact.
    bool RebaseLightLayout(ReferenceEdit& edit, const std::string& oldKey, const std::string& newKey, std::string& error)
    {
        if (oldKey == newKey) { return true; }
        const auto directive = edit.original.find("@lightParameters");
        if (directive == std::string::npos || !IsValidAssetKey(newKey))
        { return Log::Error("Invalid light layout dependency: " + oldKey, &error); }
        const auto offset = edit.original.find(oldKey, directive);
        if (offset == std::string::npos || offset > edit.original.find_first_of("\r\n", directive))
        { return Log::Error("Cannot remap light layout dependency: " + oldKey, &error); }
        edit.updated = edit.original;
        edit.updated.replace(offset, oldKey.size(), newKey);
        return true;
    }

    namespace
    {
        bool PrepareReferenceEdit(const fs::path& file, const fs::path& root, const fs::path& shaderDirectory,
                                  const fs::path& from, const fs::path& to, std::vector<ReferenceEdit>& edits, std::string& error)
        {
            ReferenceEdit edit;
            edit.fileAfterMove = RemapPath(file, from, to);
            if (!ReadOriginalBytes(file, edit.original, error)) { return false; }
            const std::string extension = Extension(file);
            if (extension == AssetFileExtensions::ShaderSource)
            {
                const auto shader = ShaderAsset::Load(file, &error);
                if (!shader) { return false; }
                if (!shader->standalone || shader->standalone->lightParameterFile.empty()) { return true; }
                const auto& key = shader->standalone->lightParameterFile;
                const auto next = RemapPath(root / fs::u8path(key), from, to).lexically_relative(root);
                if (!RebaseLightLayout(edit, key, next.generic_u8string(), error)) { return false; }
                if (!edit.updated.empty()) { edits.push_back(std::move(edit)); }
                return true;
            }
            const bool binary = extension == AssetFileExtensions::Glb;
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
                if (!key || !(shaderKey ? IsValidShaderAssetKey(*key) : IsValidAssetKey(*key)))
                { return Log::Error("Invalid " + std::string(field) + " path in " + file.u8string(), &error); }
                if (key->empty()) { return true; }
                const fs::path source = ResolveContentPath(root, root / fs::u8path(*key), error);
                if (source.empty()) { return false; }
                if (!Inside(source, from)) { return true; }
                const fs::path moved = RemapPath(source, from, to);
                if (Extension(moved) != Extension(source))
                { return Log::Error("Keep the extension of the referenced asset: " + source.u8string(), &error); }
                object[field] = moved.lexically_relative(root).generic_u8string();
                changed = true;
                return true;
            };
            if (AssetFileExtensions::IsGltf(extension))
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
                        if (!CollectDependencies(file, root, shaderDirectory, dependencies, error)) { return false; }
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
            }
            else
            {
                Json* level = FindPersistentLevel(document);
                if (!level) { return Log::Error("Cannot update map references in " + file.u8string(), &error); }
                if (!VisitMapAssets(*level, remapField, error)) { return false; }
            }
            if (changed)
            {
                if (!EncodeDocument(document, binary, header, edit, error)) { return false; }
                edits.push_back(std::move(edit));
            }
            return true;
        }
    }

    bool PrepareSkeletonEdit(const fs::path& file, const fs::path& link, MeshSkeleton& mesh,
                             ReferenceEdit& edit, std::string& error)
    {
        std::size_t skinIndex = 0;
        Json document;
        if (!ReadOriginalBytes(file, edit.original, error) || !ReadDocument(file, document, error) ||
            !LoadGltfReferenceSkeleton(file, mesh, skinIndex, &error)) { return false; }
        if (!document.contains("skins") || !document["skins"].is_array() || skinIndex >= document["skins"].size())
        { return Log::Error("The model changed while reading its skeleton", &error); }
        Json& skin = document["skins"][skinIndex];
        if (skin.contains("extras") && !skin["extras"].is_object())
        { return Log::Error("Cannot add a skeleton reference to non-object skin extras", &error); }
        skin["extras"]["mikuSkeleton"] = EncodeUri(link.lexically_relative(file.parent_path()));
        const bool binary = Extension(file) == AssetFileExtensions::Glb;
        GlbHeader header{};
        if (binary && edit.original.size() >= sizeof(header)) { std::memcpy(&header, edit.original.data(), sizeof(header)); }
        return EncodeDocument(document, binary, header, edit, error);
    }

    bool PrepareRelocation(const fs::path& root, const fs::path& shaderDirectory,
                           const fs::path& from, const fs::path& to, const std::vector<fs::path>& files,
                           std::set<fs::path> documents, std::vector<ReferenceEdit>& edits, std::string& error)
    {
        for (const fs::path& file : files)
        {
            if (!SourceDocument(file)) { continue; }
            if (AssetFileExtensions::IsMap(Extension(file)) || Extension(file) == AnimationClipExtension ||
                AssetFileExtensions::IsShaderDescriptor(Extension(file)))
            {
                documents.insert(file);
                continue;
            }
            std::vector<fs::path> deps;
            if (!CollectDependencies(file, root, shaderDirectory, deps, error)) { return false; }
            const fs::path target = RemapPath(file, from, to);
            fs::path layout;
            if (Extension(file) == AssetFileExtensions::ShaderSource)
            {
                const auto shader = ShaderAsset::Load(file, &error);
                if (!shader) { return false; }
                if (shader->standalone && !shader->standalone->lightParameterFile.empty())
                {
                    layout = root / fs::u8path(shader->standalone->lightParameterFile);
                    if (Inside(layout, from)) { documents.insert(file); }
                }
            }
            for (const fs::path& dep : deps)
            {
                if (dep == layout) { continue; }
                const fs::path relocated = RemapPath(dep, from, to);
                const fs::path expected = (target.parent_path() / dep.lexically_relative(file.parent_path())).lexically_normal();
                if (relocated.lexically_normal() != expected)
                {
                    if (AssetFileExtensions::IsGltf(Extension(file))) { documents.insert(file); break; }
                    return Log::Error("Moving this asset would break its reference to " + dep.u8string() + ". Select the containing folder.", &error);
                }
            }
        }
        for (const fs::path& document : documents)
        {
            if (!PrepareReferenceEdit(document, root, shaderDirectory, from, to, edits, error)) { return false; }
        }
        return true;
    }
}
