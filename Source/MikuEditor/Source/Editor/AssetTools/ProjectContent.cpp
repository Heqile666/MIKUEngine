#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "ProjectContent.h"
#include "ContentReferences.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Engine/Animation/AnimationClip.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Engine/AssetManagement/DdsTexture.h"
#include "Engine/AssetManagement/SceneAsset.h"
#include "Engine/AssetManagement/SkeletonAsset.h"
#include "Engine/AssetManagement/ShaderAsset.h"
#include <Windows.h>
#include "Engine/Serialization/MapFile.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Foundation/Log/Log.h"
#include "Foundation/IO/TextFile.h"
#include <algorithm>
#include <atomic>
#include <fstream>
#include <set>
#include <utility>

namespace MIKU
{
    namespace fs = std::filesystem;
    using ContentReferences::CollectDependencies;
    using AssetFileExtensions::Extension;
    using ContentReferences::Inside;
    using ContentReferences::ReadOriginalBytes;
    using ContentReferences::ReferenceEdit;
    using ContentReferences::RemapPath;

    namespace
    {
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
        if (ec || root.empty() || !Inside(path, root) || (path != root && !IsValidAssetKey(relative.generic_u8string())))
        { Log::Error("Expected a path inside project content: " + input.u8string(), &error); return {}; }
        return path;
    }

    ProjectContent::ProjectContent(fs::path directory, fs::path shaderDirectory)
        : shaderDirectory(std::move(shaderDirectory))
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
        return !path.empty() && CollectDependencies(path, root, shaderDirectory, result, error);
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
            if (!CollectDependencies(file, root, shaderDirectory, dependencies, error)) { return false; }
            if (std::any_of(dependencies.begin(), dependencies.end(), [&](const fs::path& dep) { return Inside(dep, target); }))
            { result.push_back(file); }
        }
        const std::optional<ProjectDescriptor> project = ProjectDescriptor::FindOwner(target, &error);
        if (project && Inside(project->editorStartupMap, target)) { result.push_back(project->descriptorPath); }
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
        const bool mesh = AssetFileExtensions::IsMeshAssetFile(file);
        const bool shader = AssetFileExtensions::IsShaderAssetFile(file);
        const bool animation = ext == AnimationClipExtension;
        const bool skeleton = ext == AssetFileExtensions::Skeleton;
        const bool buffer = ext == AssetFileExtensions::Buffer;
        if (!mesh && !shader && !animation && !skeleton && !buffer &&
            ext != AssetFileExtensions::MmdMotion && !AssetFileExtensions::IsTexture(ext))
        { return Log::Error("Choose a model, skeleton, animation clip, VMD, shader, buffer or image", &error); }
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
        if (mesh && !CollectDependencies(file, sourceRoot, shaderDirectory, inputs, error, !owner)) { return false; }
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
                if (!CollectDependencies(descriptor, sourceRoot, shaderDirectory, inputs, error)) { return false; }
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
            const auto shaderAsset = ShaderAsset::Load(stagedShader, &error);
            if (!shaderAsset) { return false; }
            if (bundle && shaderAsset->standalone && !shaderAsset->standalone->lightParameterFile.empty())
            {
                const auto& key = shaderAsset->standalone->lightParameterFile;
                const auto relocated = destination / (sourceRoot / fs::u8path(key)).lexically_relative(common);
                ReferenceEdit edit;
                if (!ReadOriginalBytes(stagedShader, edit.original, error) ||
                    !ContentReferences::RebaseLightLayout(edit, key, relocated.lexically_relative(root).generic_u8string(), error)) { return false; }
                if (!edit.updated.empty())
                {
                    std::ofstream out(stagedShader, std::ios::binary | std::ios::trunc);
                    if (!(out << edit.updated).flush()) { return Log::Error("Cannot stage light layout reference", &error); }
                }
            }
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
        else if (buffer)
        {
            if (!IsValidShaderBufferSize(fs::file_size(stagedModel, ec)) || ec)
            { return Log::Error("A shader buffer must contain complete 32-bit words and fit in a 32-bit byte count", &error); }
        }
        else if (ext == AssetFileExtensions::Dds)
        {
            if (!LoadDdsTexture(stagedModel, &error)) { return false; }
        }
        else if (!shader && !mesh && ext != AssetFileExtensions::MmdMotion)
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
        if (!AssetFileExtensions::IsGltf(Extension(file)) || Extension(link) != AssetFileExtensions::Skeleton)
        { return Log::Error("Choose a glTF model and a .skeleton destination in Content", &error); }
        MeshSkeleton mesh;
        ReferenceEdit edit;
        if (!ContentReferences::PrepareSkeletonEdit(file, link, mesh, edit, error)) { return false; }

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
        if (AssetFileExtensions::IsMap(Extension(path)))
        {
            const fs::path mapFile = stage.directory / "file.map";
            return SaveMap(mapFile, EntityRegistry{}, &error) && CommitNew(mapFile, path, error);
        }
        std::ofstream stream(staged, std::ios::binary);
        if (Extension(path) == AssetFileExtensions::ShaderSource)
        {
            stream << "// @domain Surface\nfloat Strength = 1.0;\n\n"
                      "float4 PSMain(VertexOutput input) : SV_Target0\n"
                      "{\n"
                      "    float4 color = SampleSurface(input);\n"
                      "    return SurfaceOutput(color.rgb * Strength, color.a);\n"
                      "}\n";
        }
        else if (AssetFileExtensions::IsShaderDescriptor(Extension(path))) { return Log::Error("Create an .hlsl shader source", &error); }
        else if (Extension(path) == AssetFileExtensions::Json) { stream << "{}"; }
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
                if (Inside(used, from))
                { return Log::Error("The editor session or project startup still uses " + used.u8string() +
                                    ". Save your work and reopen the editor without loading this asset. Change the startup asset first if needed.", &error); }
            }
            std::vector<fs::path> refs;
            if (!Referencers(from, refs, error)) { return false; }
            for (const fs::path& reference : refs)
            {
                const std::string ext = Extension(reference);
                bool canRewrite = AssetFileExtensions::IsMap(ext) || AssetFileExtensions::IsGltf(ext) || ext == AnimationClipExtension;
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
        std::vector<ReferenceEdit> edits;
        if (!ContentReferences::PrepareRelocation(root, shaderDirectory, from, to, files, std::move(documentsToUpdate),
                                                  edits, error)) { return false; }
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
