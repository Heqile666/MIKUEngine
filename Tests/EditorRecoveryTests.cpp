#include "Editor/Workspace/EditorSession.h"
#include "Editor/Scene/EditorSceneDocument.h"
#include "Engine/AssetManagement/RuntimeAssetDatabase.h"
#include "Engine/Scene/SceneWorldFile.h"
#include "Engine/Scene/World.h"
#include <Windows.h>
#include <fstream>

namespace
{
    namespace fs = std::filesystem;

    bool WriteDatedScene(const fs::path& file, WORD second)
    {
        std::error_code ec;
        fs::create_directories(file.parent_path(), ec);
        if (ec || !std::ofstream(file).put('\n')) { return false; }
        const SYSTEMTIME local{2021, 11, 0, 16, 13, 24, second, 0};
        SYSTEMTIME utc{};
        FILETIME fileTime{};
        if (!TzSpecificLocalTimeToSystemTimeEx(nullptr, &local, &utc) || !SystemTimeToFileTime(&utc, &fileTime)) { return false; }
        HANDLE handle = CreateFileW(file.c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (handle == INVALID_HANDLE_VALUE) { return false; }
        const bool set = SetFileTime(handle, nullptr, nullptr, &fileTime) != FALSE;
        CloseHandle(handle);
        return set;
    }

    bool CheckRecoveryQueue(const fs::path& root)
    {
        const fs::path content = root / "Content";
        const fs::path named = root / "Saved/Autosaves/previous/Named";
        const fs::path newer = named / "A.scene", older = named / "Z.scene", stale = named / "Stale.scene";
        if (!WriteDatedScene(newer, 40) || !WriteDatedScene(older, 10) || !WriteDatedScene(stale, 10) ||
            !WriteDatedScene(content / "Stale.scene", 10)) { return false; }
        {
            MIKU::EditorSession session;
            session.Open(root, content, {});
            const MIKU::RecoveryFile* first = session.NextRecovery();
            if (!first || first->backup != newer || first->savedAtLocal != "2021-11-16 13:24") { return false; }
            HANDLE locked = CreateFileW(newer.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
            if (locked == INVALID_HANDLE_VALUE) { return false; }
            std::string error;
            const bool deleted = session.DismissRecovery(true, &error);
            CloseHandle(locked);
            if (deleted || error.empty() || session.NextRecovery() != first || !fs::exists(newer)) { return false; }
            if (!session.DismissRecovery(true, &error) || !error.empty() || fs::exists(newer)) { return false; }
            const MIKU::RecoveryFile* second = session.NextRecovery();
            if (!second || second->backup != older || !session.DismissRecovery(false) || !fs::exists(older) || session.NextRecovery()) { return false; }
        }
        MIKU::EditorSession reopened;
        reopened.Open(root, content, {});
        const MIKU::RecoveryFile* deferred = reopened.NextRecovery();
        if (!deferred || deferred->backup != older) { return false; }
        std::error_code ec;
        return fs::remove(older, ec) && reopened.DismissRecovery(true) && !reopened.NextRecovery();
    }
}

bool CheckEditorRecovery(const std::filesystem::path& parent)
{
    using namespace MIKU;
    namespace fs = std::filesystem;
    const fs::path root = parent / "RecoveryTest";
    const fs::path content = root / "Content";
    const fs::path original = content / "Test.scene";
    std::error_code ec;
    fs::create_directories(content, ec);
    if (ec) { return false; }
    World world("Autosave");
    RuntimeAssetDatabase database;
    EditorSceneDocument document(world, database, content, {});
    if (!document.NewWorld() || !document.SaveAs(original)) { return false; }
    world.GetEntityRegistry().CreateEntity("Unsaved entity");
    {
        EditorSession owner;
        owner.Open(root, content, {});
        owner.autosave = true;
        owner.Autosave(document, true, 1, std::chrono::steady_clock::now() + std::chrono::hours(2));
        EditorSession other;
        other.Open(root, content, {});
        if (other.NextRecovery()) { return false; }
    }
    EntityRegistry disk;
    if (!LoadSceneWorld(original, disk) || !disk.GetEntities().empty()) { return false; }
    {
        EditorSession restarted;
        restarted.Open(root, content, {});
        const RecoveryFile* file = restarted.NextRecovery();
        if (!file || file->original != original || !document.RestoreRecoveryCopy(file->backup, file->original) ||
            document.GetPath() != original || world.GetEntityRegistry().GetEntities().size() != 1) { return false; }
        restarted.DismissRecovery(true);
        if (restarted.NextRecovery() || !document.NewWorld()) { return false; }
        world.GetEntityRegistry().CreateEntity("First untitled edit");
        restarted.autosave = true;
        restarted.Autosave(document, true, 2, std::chrono::steady_clock::now() + std::chrono::hours(2));
    }
    EditorSession finalSession;
    finalSession.Open(root, content, {});
    const RecoveryFile* unnamed = finalSession.NextRecovery();
    if (!unnamed || !unnamed->original.empty() || !document.RestoreRecoveryCopy(unnamed->backup, {}) ||
        !document.GetPath().empty() || document.HasSavedFile()) { return false; }
    return finalSession.DismissRecovery(true) && CheckRecoveryQueue(parent / "RecoveryQueue");
}
