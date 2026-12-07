#pragma once
#include "EditorShortcuts.h"
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace MIKU
{
    class EditorSceneDocument;

    struct RecoveryFile
    {
        std::filesystem::path backup;
        std::filesystem::path original;
        std::string savedAtLocal;
    };

    class EditorSession
    {
    public:
        ~EditorSession();
        void LoadPreferences();
        void Open(const std::filesystem::path& root, const std::filesystem::path& content,
                  const std::filesystem::path& descriptor);
        void SavePreferences() const;
        void RememberScene(const std::filesystem::path& scene, const std::filesystem::path& content);
        void AddRecentProject(const std::filesystem::path& descriptor);
        void Autosave(EditorSceneDocument& document, bool dirty, std::uint64_t revision,
                      std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now());
        void ClearCurrentBackup();
        bool DismissRecovery(bool removeFile, std::string* error = nullptr);
        const RecoveryFile* NextRecovery() const;
        int autosaveSeconds = 120;
        int contentThumbnailSize = 1;
        bool autosave = true;
        bool restoreLayout = true;
        std::string layoutPath;
        EditorShortcuts shortcuts;
        std::vector<std::filesystem::path> recentScenes;
        std::filesystem::path savedDirectory, projectFile;
        std::vector<std::filesystem::path> recentProjects;
    private:
        std::filesystem::path preferencesFile, sessionDirectory, currentBackup;
        std::multimap<std::uint64_t, RecoveryFile> recoveries;
        void* lease = nullptr;
        std::chrono::steady_clock::time_point nextSave;
        std::optional<std::uint64_t> backedUpRevision;
    };
}
