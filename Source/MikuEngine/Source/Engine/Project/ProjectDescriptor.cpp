#include "mikupch.h"
#include "ProjectDescriptor.h"
#include "Foundation/Log/Log.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cctype>
#include <fstream>
#include <vector>

namespace MIKU
{
    namespace fs = std::filesystem;

    namespace
    {
        using Project = std::optional<ProjectDescriptor>;

        Project Failure(std::string message, std::string* error)
        {
            Log::Error(std::move(message), error);
            return std::nullopt;
        }

        std::string ExtensionOf(const fs::path& path)
        {
            auto ext = path.extension().u8string();
            std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return char(std::tolower(c)); });
            return ext;
        }

        bool ReadRelativePath(const nlohmann::json& data, const char* key, fs::path& path)
        {
            const nlohmann::json::const_iterator it = data.find(key);
            if (it == data.end() || !it->is_string()) { return false; }
            path = fs::u8path(it->get_ref<const std::string&>());
            return !path.empty() && !path.has_root_path();
        }

        bool CollectProjectFiles(const fs::path& directory, std::vector<fs::path>& candidates, std::string* error)
        {
            std::error_code ec;
            for (fs::directory_iterator it(directory, ec), end; !ec && it != end; it.increment(ec))
            {
                if (!ProjectDescriptor::IsProjectFile(it->path())) { continue; }
                // During migration both names can exist beside one another. Opening the
                // legacy descriptor explicitly still loads exactly that file.
                if (ProjectDescriptor::PreferredPath(it->path()) != it->path()) { continue; }
                if (it->is_regular_file(ec)) { candidates.push_back(it->path()); }
                if (ec) { break; }
            }
            return !ec || Log::Error("Cannot list projects under " + directory.u8string() + ": " + ec.message(), error);
        }
    }

    bool ProjectDescriptor::IsProjectFile(const fs::path& path)
    {
        const auto ext = ExtensionOf(path);
        return ext == Extension || ext == LegacyExtension;
    }

    fs::path ProjectDescriptor::PreferredPath(const fs::path& path)
    {
        if (ExtensionOf(path) != LegacyExtension) { return path; }
        auto modern = path;
        modern.replace_extension(Extension);
        std::error_code ec;
        return fs::is_regular_file(modern, ec) ? modern : path;
    }

    std::optional<ProjectDescriptor> ProjectDescriptor::ReadMetadata(const fs::path& descriptorFile, std::string* error)
    {
        if (error) { error->clear(); }
        std::error_code ec;
        fs::path file = fs::absolute(descriptorFile, ec).lexically_normal();
        if (ec) { return Failure("Cannot resolve project path: " + ec.message(), error); }
        if (ExtensionOf(file) == LegacyExtension && !fs::exists(file, ec) && !ec) { file = PreferredPath(file); }
        if (!IsProjectFile(file)) { return Failure("Expected a .project file: " + file.u8string(), error); }
        std::ifstream input(file);
        if (!input) { return Failure("Cannot open project file: " + file.u8string(), error); }
        const nlohmann::json data = nlohmann::json::parse(input, nullptr, false);
        const std::string prefix = "Invalid project " + file.u8string() + ": ";
        if (!data.is_object()) { return Failure(prefix + "Expected a JSON object", error); }
        const nlohmann::json::const_iterator version = data.find("version");
        if (version == data.end() || !version->is_number_integer() || *version != 1)
        { return Failure(prefix + "Unsupported project version", error); }
        const nlohmann::json::const_iterator name = data.find("name");
        if (name == data.end() || !name->is_string() || name->get_ref<const std::string&>().empty())
        { return Failure(prefix + "Expected a nonempty project name", error); }
        fs::path content, startup;
        if (!ReadRelativePath(data, "contentDirectory", content))
        { return Failure(prefix + "contentDirectory must be a nonempty relative path", error); }
        if (!ReadRelativePath(data, "editorStartupMap", startup))
        { return Failure(prefix + "editorStartupMap must be a nonempty relative path", error); }
        ProjectDescriptor result;
        result.name = name->get<std::string>();
        result.descriptorPath = file;
        result.rootDirectory = file.parent_path();
        result.contentDirectory = (result.rootDirectory / content).lexically_normal();
        result.editorStartupMap = (result.contentDirectory / startup).lexically_normal();
        const auto relative = result.editorStartupMap.lexically_relative(result.contentDirectory);
        if (relative.empty() || *relative.begin() == "..")
        { return Failure(prefix + "editorStartupMap must be inside Content", error); }
        if (!fs::is_directory(result.contentDirectory, ec))
        { return Failure("Project content directory is unavailable: " + result.contentDirectory.u8string(), error); }
        return result;
    }

    std::optional<ProjectDescriptor> ProjectDescriptor::Load(const fs::path& descriptorFile, std::string* error)
    {
        Project result = ReadMetadata(descriptorFile, error);
        if (!result) { return std::nullopt; }
        std::error_code ec;
        if (!fs::is_regular_file(result->editorStartupMap, ec))
        { return Failure("Project startup map is unavailable: " + result->editorStartupMap.u8string(), error); }
        return result;
    }

    std::optional<ProjectDescriptor> ProjectDescriptor::FindOwner(const fs::path& contentFile, std::string* error)
    {
        if (error) { error->clear(); }
        std::error_code ec;
        const fs::path file = fs::canonical(contentFile, ec);
        if (ec) { return Failure("Cannot resolve " + contentFile.u8string() + ": " + ec.message(), error); }
        for (fs::path dir = file.parent_path(); !dir.empty(); dir = dir.parent_path())
        {
            std::vector<fs::path> candidates;
            if (!CollectProjectFiles(dir, candidates, error)) { return std::nullopt; }
            Project owner;
            for (const fs::path& candidate : candidates)
            {
                Project project = ReadMetadata(candidate, error);
                if (!project) { return std::nullopt; }
                const fs::path content = fs::canonical(project->contentDirectory, ec);
                if (ec) { return Failure("Cannot resolve " + project->contentDirectory.u8string() + ": " + ec.message(), error); }
                const fs::path relative = file.lexically_relative(content);
                if (relative.empty() || *relative.begin() == "..") { continue; }
                if (owner) { return Failure("Several projects own this scene. Specify --project.", error); }
                owner = std::move(project);
            }
            if (owner) { return owner; }
            if (dir == dir.root_path()) { break; }
        }
        return std::nullopt;
    }

    bool ProjectDescriptor::ListProjects(const fs::path& root, std::vector<fs::path>& projects, std::string* error)
    {
        if (error) { error->clear(); }
        std::error_code ec;
        if (!fs::is_directory(root, ec))
        {
            if (ec && ec != std::errc::no_such_file_or_directory)
            { return Log::Error("Cannot inspect " + root.u8string() + ": " + ec.message(), error); }
            return true;
        }
        std::vector<fs::path> candidates;
        if (!CollectProjectFiles(root, candidates, error)) { return false; }
        const fs::path projectsDirectory = root / "Projects";
        if (fs::is_directory(projectsDirectory, ec))
        {
            for (fs::directory_iterator it(projectsDirectory, ec), end; !ec && it != end; it.increment(ec))
            {
                if (it->is_directory(ec) && !CollectProjectFiles(it->path(), candidates, error)) { return false; }
                if (ec) { break; }
            }
        }
        if (ec && ec != std::errc::no_such_file_or_directory)
        { return Log::Error("Cannot inspect " + projectsDirectory.u8string() + ": " + ec.message(), error); }
        std::sort(candidates.begin(), candidates.end());
        projects.insert(projects.end(), candidates.begin(), candidates.end());
        return true;
    }

    std::optional<ProjectDescriptor> ProjectDescriptor::Discover(const fs::path& root, std::string* error)
    {
        std::vector<fs::path> candidates;
        if (!ListProjects(root, candidates, error)) { return std::nullopt; }
        if (candidates.empty()) { return std::nullopt; }
        if (candidates.size() > 1)
        {
            std::string message = "Multiple projects found. Select one with --project:";
            for (const fs::path& path : candidates) { message += "\n  " + path.u8string(); }
            return Failure(std::move(message), error);
        }
        return Load(candidates.front(), error);
    }
}
