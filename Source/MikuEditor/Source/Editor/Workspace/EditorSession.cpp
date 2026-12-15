#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "EditorSession.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Foundation/IO/TextFile.h"
#include "Foundation/Log/Log.h"
#include <Windows.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <fstream>
#include <memory>

namespace MIKU
{
    namespace fs = std::filesystem;

    static std::optional<FILETIME> GetFileWriteTime(const fs::path& path)
    {
        WIN32_FILE_ATTRIBUTE_DATA attributes{};
        if (path.empty() || !GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &attributes) ||
            (attributes.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) { return std::nullopt; }
        return attributes.ftLastWriteTime;
    }

    static std::string FormatLocalWriteTime(const FILETIME& time)
    {
        SYSTEMTIME utc{}, local{};
        if (!FileTimeToSystemTime(&time, &utc) || !SystemTimeToTzSpecificLocalTimeEx(nullptr, &utc, &local)) { return {}; }
        return fmt::format("{:04}-{:02}-{:02} {:02}:{:02}", local.wYear, local.wMonth, local.wDay, local.wHour, local.wMinute);
    }

    EditorSession::~EditorSession()
    {
        if (!lease) { return; }
        CloseHandle(lease);
        std::error_code ec;
        fs::remove(sessionDirectory / "lock", ec);
        fs::remove(sessionDirectory, ec); // An unexpected exit leaves its recovery document available.
    }

    void EditorSession::Open(const fs::path& root, const fs::path& content, const fs::path& descriptor)
    {
        projectFile = descriptor;
        savedDirectory = root / "Saved";
        std::error_code ec;
        fs::create_directories(savedDirectory / "Editor", ec);
        layoutPath = (savedDirectory / "Editor/Layout.ini").u8string();
        std::ifstream sceneList(savedDirectory / "Editor/RecentScenes.json");
        if (sceneList)
        {
            const nlohmann::json recent = nlohmann::json::parse(sceneList, nullptr, false);
            if (recent.is_array())
            {
                for (const nlohmann::json& item : recent)
                {
                    if (!item.is_string() || recentScenes.size() >= 12) { continue; }
                    const fs::path key = fs::u8path(item.get<std::string>()).lexically_normal();
                    if (key.empty() || key.has_root_path() || *key.begin() == "..") { continue; }
                    const fs::path file = content / key;
                    if (fs::is_regular_file(file, ec)) { recentScenes.push_back(file.lexically_relative(content)); }
                }
            }
            ec.clear();
        }
        LoadPreferences();
        AddRecentProject(descriptor);
        const fs::path autosaves = savedDirectory / "Autosaves";
        fs::create_directories(autosaves, ec);
        if (ec) { Log::Error("Cannot create autosave directory: " + ec.message()); return; }
        for (fs::directory_iterator it(autosaves, ec), end; !ec && it != end; it.increment(ec))
        {
            if (!it->is_directory(ec)) { continue; }
            const fs::path folder = it->path();
            const fs::path lock = folder / "lock";
            HANDLE probe = CreateFileW(lock.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (probe == INVALID_HANDLE_VALUE && GetLastError() != ERROR_FILE_NOT_FOUND) { continue; }
            if (probe != INVALID_HANDLE_VALUE) { CloseHandle(probe); }
            for (fs::recursive_directory_iterator entry(folder, ec), finish; !ec && entry != finish; entry.increment(ec))
            {
                if (!AssetFileExtensions::IsMap(entry->path().extension().u8string()) || !entry->is_regular_file(ec)) { continue; }
                const fs::path relative = entry->path().lexically_relative(folder / "Named");
                fs::path original;
                if (!relative.empty() && *relative.begin() != "..") { original = content / relative; }
                const std::optional<FILETIME> backupTime = GetFileWriteTime(entry->path());
                const std::optional<FILETIME> originalTime = GetFileWriteTime(original);
                if (backupTime && originalTime && CompareFileTime(&*originalTime, &*backupTime) >= 0) { continue; }
                // Compare UTC ticks, including sub-minute precision across daylight-saving clock changes.
                const std::uint64_t ticks = backupTime ? (std::uint64_t(backupTime->dwHighDateTime) << 32) | backupTime->dwLowDateTime : 0;
                recoveries.emplace(ticks, RecoveryFile{entry->path(), original, backupTime ? FormatLocalWriteTime(*backupTime) : std::string{}});
            }
        }
        static std::atomic<unsigned> sequence{0};
        const std::string unique = std::to_string(GetCurrentProcessId()) + "-" + std::to_string(GetTickCount64())
                                 + "-" + std::to_string(sequence.fetch_add(1));
        sessionDirectory = autosaves / unique;
        fs::create_directories(sessionDirectory, ec);
        HANDLE lock = CreateFileW((sessionDirectory / "lock").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (lock != INVALID_HANDLE_VALUE) { lease = lock; }
        else { Log::Error("Cannot acquire the editor autosave session"); }
        nextSave = std::chrono::steady_clock::now() + std::chrono::seconds(autosaveSeconds);
    }

    void EditorSession::LoadPreferences()
    {
        if (!preferencesFile.empty()) { return; }
        wchar_t* directory = nullptr;
        std::size_t length = 0;
        if (_wdupenv_s(&directory, &length, L"LOCALAPPDATA") != 0) { return; }
        const std::unique_ptr<wchar_t, decltype(&std::free)> local(directory, std::free);
        if (local && *local.get())
        {
            preferencesFile = fs::path(local.get()) / "MIKUEngine/Editor/settings.json";
            std::ifstream input(preferencesFile);
            if (input)
            {
                const nlohmann::json data = nlohmann::json::parse(input, nullptr, false);
                if (data.is_object())
                {
                    if (data.contains("autosave") && data["autosave"].is_boolean()) { autosave = data["autosave"].get<bool>(); }
                    if (data.contains("interval") && data["interval"].is_number_integer())
                    { autosaveSeconds = std::clamp(data["interval"].get<int>(), 10, 3600); }
                    if (data.contains("restoreLayout") && data["restoreLayout"].is_boolean())
                    { restoreLayout = data["restoreLayout"].get<bool>(); }
                    if (data.contains("contentThumbnailSize") && data["contentThumbnailSize"].is_number_integer())
                    { contentThumbnailSize = std::clamp(data["contentThumbnailSize"].get<int>(), 0, 2); }
                    if (data.contains("shortcuts") && data["shortcuts"].is_object())
                    {
                        EditorShortcuts loaded;
                        for (ShortcutBinding& binding : loaded.entries)
                        {
                            const nlohmann::json::const_iterator entry = data["shortcuts"].find(binding.name);
                            if (entry != data["shortcuts"].end() && entry->is_number_integer()) { binding.chord = entry->get<int>(); }
                        }
                        // A newer command's default must not displace a shortcut saved by the user.
                        for (ShortcutBinding& added : loaded.entries)
                        {
                            if (data["shortcuts"].contains(added.name)) { continue; }
                            for (const ShortcutBinding& saved : loaded.entries)
                            {
                                if (saved.chord == added.chord && data["shortcuts"].contains(saved.name))
                                { added.chord = ImGuiKey_None; break; }
                            }
                        }
                        bool valid = true;
                        for (unsigned i = 0; i < loaded.entries.size(); ++i)
                        { valid &= !loaded.entries[i].chord || loaded.Assign(static_cast<EditorShortcut>(i), loaded.entries[i].chord); }
                        if (valid) { shortcuts = loaded; }
                    }
                    if (data.contains("recent") && data["recent"].is_array())
                    {
                        for (const nlohmann::json& entry : data["recent"])
                        { if (entry.is_string() && recentProjects.size() < 12) { recentProjects.push_back(fs::u8path(entry.get<std::string>())); } }
                    }
                }
            }
        }
    }

    void EditorSession::SavePreferences() const
    {
        if (preferencesFile.empty()) { return; }
        std::error_code ec;
        fs::create_directories(preferencesFile.parent_path(), ec);
        if (ec) { Log::Error("Cannot create preferences directory: " + ec.message()); return; }
        nlohmann::json recent = nlohmann::json::array();
        for (const fs::path& project : recentProjects) { recent.push_back(project.u8string()); }
        nlohmann::json keys = nlohmann::json::object();
        for (const ShortcutBinding& binding : shortcuts.entries) { keys[binding.name] = binding.chord; }
        const nlohmann::json data{{"shortcuts", keys}, {"autosave", autosave}, {"interval", autosaveSeconds},
                                  {"restoreLayout", restoreLayout}, {"contentThumbnailSize", contentThumbnailSize}, {"recent", recent}};
        WriteTextFileAtomically(preferencesFile, data.dump(2));
    }

    void EditorSession::RememberScene(const fs::path& scene, const fs::path& content)
    {
        if (savedDirectory.empty() || scene.empty()) { return; }
        const fs::path key = scene.lexically_relative(content);
        if (key.empty() || *key.begin() == ".." || (!recentScenes.empty() && recentScenes.front() == key)) { return; }
        recentScenes.erase(std::remove(recentScenes.begin(), recentScenes.end(), key), recentScenes.end());
        recentScenes.insert(recentScenes.begin(), key);
        if (recentScenes.size() > 12) { recentScenes.resize(12); }
        nlohmann::json data = nlohmann::json::array();
        for (const fs::path& item : recentScenes) { data.push_back(item.generic_u8string()); }
        WriteTextFileAtomically(savedDirectory / "Editor/RecentScenes.json", data.dump(2));
    }

    void EditorSession::AddRecentProject(const fs::path& file)
    {
        if (file.empty() || (!recentProjects.empty() && recentProjects.front() == file)) { return; }
        recentProjects.erase(std::remove(recentProjects.begin(), recentProjects.end(), file), recentProjects.end());
        recentProjects.insert(recentProjects.begin(), file);
        if (recentProjects.size() > 12) { recentProjects.resize(12); }
        SavePreferences();
    }

    void EditorSession::Autosave(EditorSceneDocument& document, bool dirty, std::uint64_t revision,
                                 std::chrono::steady_clock::time_point now)
    {
        if (!dirty) { if (!currentBackup.empty()) { ClearCurrentBackup(); } return; }
        if (!lease || !autosave || backedUpRevision == revision || now < nextSave) { return; }
        nextSave = now + std::chrono::seconds(autosaveSeconds);
        const fs::path relative = document.GetPath().lexically_relative(document.GetContentRoot());
        const fs::path target = relative.empty() || *relative.begin() == ".." ? sessionDirectory / "Untitled.map" : sessionDirectory / "Named" / relative;
        std::error_code ec;
        fs::create_directories(target.parent_path(), ec);
        if (ec || !document.WriteRecoveryCopy(target)) { Log::Error("Autosave failed for " + target.u8string()); return; }
        if (!currentBackup.empty() && currentBackup != target) { ClearCurrentBackup(); }
        currentBackup = target;
        backedUpRevision = revision;
    }

    void EditorSession::ClearCurrentBackup()
    {
        backedUpRevision.reset();
        if (currentBackup.empty()) { return; }
        std::error_code ec;
        fs::remove(currentBackup, ec);
        if (ec) { Log::Error("Cannot remove autosave: " + ec.message()); return; }
        for (fs::path dir = currentBackup.parent_path(); dir != sessionDirectory && dir != dir.root_path(); dir = dir.parent_path())
        { if (!fs::remove(dir, ec)) { break; } }
        currentBackup.clear();
    }

    const RecoveryFile* EditorSession::NextRecovery() const { return recoveries.empty() ? nullptr : &recoveries.rbegin()->second; }

    bool EditorSession::DismissRecovery(bool removeFile, std::string* error)
    {
        if (error) { error->clear(); }
        if (recoveries.empty()) { return true; }
        const std::multimap<std::uint64_t, RecoveryFile>::iterator current = std::prev(recoveries.end());
        if (removeFile && !DeleteFileW(current->second.backup.c_str()))
        {
            const DWORD code = GetLastError();
            if (code != ERROR_FILE_NOT_FOUND && code != ERROR_PATH_NOT_FOUND)
            {
                const std::error_code reason(static_cast<int>(code), std::system_category());
                return Log::Error("Cannot remove recovery copy " + current->second.backup.u8string() + ": " + reason.message(), error);
            }
        }
        recoveries.erase(current);
        return true;
    }
}
