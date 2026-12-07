#include "ProjectCreation.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/Scene/EntityRegistry.h"
#include "Engine/Scene/SceneWorldFile.h"
#include "Foundation/IO/TextFile.h"
#include "Foundation/Log/Log.h"
#include <Windows.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <atomic>
#include <cwctype>


namespace MIKU
{
    namespace fs = std::filesystem;

    bool GetNewProjectPath(const fs::path& location, const fs::path& name, fs::path& descriptor, std::string& error)
    {
        error.clear();
        descriptor.clear();
        const std::wstring text = name.wstring();
        if (text.empty()) { error = "Enter a project name."; return false; }
        if (text.find_first_of(L"<>:\"/\\|?*") != std::wstring::npos || text.back() == L'.' || text.back() == L' ' ||
            std::any_of(text.begin(), text.end(), [](wchar_t c) { return c < 32; }))
        { error = "Choose a name valid for a Windows folder."; return false; }
        std::wstring base = text.substr(0, text.find(L'.'));
        std::transform(base.begin(), base.end(), base.begin(), [](wchar_t c) { return std::towupper(c); });
        if (base == L"CON" || base == L"NUL" || base == L"PRN" || base == L"AUX" ||
            (base.size() == 4 && (base.compare(0, 3, L"COM") == 0 || base.compare(0, 3, L"LPT") == 0) &&
             base[3] >= L'1' && base[3] <= L'9'))
        { error = "This name is reserved by Windows."; return false; }
        std::error_code ec;
        if (!location.is_absolute() || !fs::is_directory(location, ec))
        { error = "Choose an existing folder for the project location."; return false; }
        fs::path filename = name;
        filename += AssetFileExtensions::Project;
        descriptor = (location / name / filename).lexically_normal();
        if (fs::exists(descriptor.parent_path(), ec) || ec)
        { error = "The project folder already exists or is unavailable. Choose another name or location."; return false; }
        return true;
    }

    static bool InstallStarterShaders(const fs::path& source, const fs::path& destination, std::string* error)
    {
        std::error_code ec;
        fs::create_directory(destination, ec);
        if (ec) { return Log::Error("Cannot create Shaders: " + ec.message(), error); }
        for (fs::recursive_directory_iterator it(source, ec), end; !ec && it != end; it.increment(ec))
        {
            fs::path target = destination / it->path().lexically_relative(source);
            if (it->is_directory(ec)) { fs::create_directory(target, ec); }
            else if (!ec)
            {
                // Older editor builds copied templates into the same output directory.
                if (AssetFileExtensions::Equals(target.extension().u8string(), AssetFileExtensions::LegacyShader))
                {
                    fs::path canonical = it->path();
                    canonical.replace_extension(AssetFileExtensions::Shader);
                    if (fs::exists(canonical, ec) && !ec) { continue; }
                    canonical.replace_extension(AssetFileExtensions::ShaderSource);
                    if (AssetFileExtensions::IsShaderAssetFile(canonical)) { continue; }
                    target.replace_extension(AssetFileExtensions::Shader);
                }
                if (!ec) { fs::copy_file(it->path(), target, ec); }
            }
            if (ec) { break; }
        }
        return !ec || Log::Error("Cannot install starter shaders: " + ec.message(), error);
    }

    std::optional<ProjectDescriptor> CreateBlankProject(const fs::path& chosenFile, const fs::path& starterShaders,
                                                         std::string* error)
    {
        if (error) { error->clear(); }
        std::error_code ec;
        const fs::path resolved = fs::absolute(chosenFile, ec).lexically_normal();
        const fs::path name = resolved.stem();
        fs::path descriptorFile;
        std::string validation;
        if (ec || !GetNewProjectPath(resolved.parent_path(), name, descriptorFile, validation))
        { Log::Error(ec ? ec.message() : validation, error); return std::nullopt; }
        const fs::path destination = descriptorFile.parent_path();
        if (!fs::is_directory(starterShaders, ec))
        { Log::Error("Starter shaders are unavailable: " + starterShaders.u8string(), error); return std::nullopt; }

        // Only publish the folder after every file exists; a failed create can be retried in place.
        static std::atomic<unsigned> sequence{0};
        const fs::path staging = resolved.parent_path() / (L".miku-create-" + std::to_wstring(GetCurrentProcessId()) +
            L"-" + std::to_wstring(GetTickCount64()) + L"-" + std::to_wstring(sequence.fetch_add(1)));
        if (!fs::create_directory(staging, ec))
        { Log::Error("Cannot create a temporary project folder: " + staging.u8string() + " " + ec.message(), error); return std::nullopt; }
        const fs::path descriptorName = descriptorFile.filename();
        const fs::path sceneKey = "Scenes/Untitled.scene";
        const fs::path content = staging / "Content";
        const fs::path scene = content / sceneKey;
        fs::create_directories(scene.parent_path(), ec);
        bool ready = !ec;
        if (!ready) { Log::Error("Cannot install project content: " + ec.message(), error); }
        if (ready) { ready = InstallStarterShaders(starterShaders, content / "Shaders", error); }
        if (ready)
        {
            EntityRegistry empty;
            const nlohmann::json descriptor{{"version", 1}, {"name", name.u8string()}, {"contentDirectory", "Content"},
                                            {"startupScene", sceneKey.generic_u8string()}};
            ready = SaveSceneWorld(scene, empty, {}, error) &&
                    WriteTextFileAtomically(staging / descriptorName, descriptor.dump(2), error);
        }
        if (ready && MoveFileExW(staging.c_str(), destination.c_str(), MOVEFILE_WRITE_THROUGH))
        { return ProjectDescriptor::Load(destination / descriptorName, error); }
        if (ready) { Log::Error("Cannot publish project folder: " + std::system_category().message(GetLastError()), error); }
        fs::remove_all(staging, ec);
        if (ec) { MIKU_CORE_WARN("Cannot remove project staging folder {}: {}", staging.u8string(), ec.message()); }
        return std::nullopt;
    }

}
