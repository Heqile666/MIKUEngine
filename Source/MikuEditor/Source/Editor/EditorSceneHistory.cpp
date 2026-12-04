#include "EditorSceneHistory.h"
#include "Engine/Scene/World.h"
#include <algorithm>

namespace MIKU
{
    EditorSceneHistory::EditorSceneHistory(std::size_t capacity) : capacity((std::max)(std::size_t(2), capacity)) {}

    bool EditorSceneHistory::Reset(const EntityRegistry& registry, const std::vector<SceneEntity>& selection, bool clean)
    {
        revisions.clear();
        current = 0;
        saved = 0;
        pending = true;
        if (!Commit(registry, selection)) { return false; }
        if (clean) { MarkSaved(); }
        return true;
    }

    void EditorSceneHistory::RememberSelection(const std::vector<SceneEntity>& selection)
    {
        if (!pending && !revisions.empty() && revisions[current].selection != selection)
        { revisions[current].selection = selection; }
    }

    bool EditorSceneHistory::Commit(const EntityRegistry& registry, const std::vector<SceneEntity>& selection)
    {
        if (!pending) { return true; }
        Revision next;
        if (!registry.CloneTo(next.registry)) { return false; }
        next.number = ++sequence;
        next.selection = selection;
        while (revisions.size() > current + 1) { revisions.pop_back(); }
        revisions.push_back(std::move(next));
        if (revisions.size() > capacity) { revisions.pop_front(); }
        current = revisions.size() - 1;
        pending = false;
        return true;
    }

    bool EditorSceneHistory::Restore(World& world, std::size_t target, std::vector<SceneEntity>& selection)
    {
        EntityRegistry restored;
        if (!revisions[target].registry.CloneTo(restored) || !world.ReplaceWorld(std::move(restored))) { return false; }
        current = target;
        selection = revisions[current].selection;
        return true;
    }

    bool EditorSceneHistory::Undo(World& world, std::vector<SceneEntity>& selection)
    {
        if (!Commit(world.GetEntityRegistry(), selection) || current == 0) { return false; }
        return Restore(world, current - 1, selection);
    }

    bool EditorSceneHistory::Redo(World& world, std::vector<SceneEntity>& selection)
    {
        return CanRedo() && Restore(world, current + 1, selection);
    }

    bool EditorSceneHistory::IsDirty() const
    {
        return pending || (!revisions.empty() && revisions[current].number != saved);
    }

    void EditorSceneHistory::MarkSaved()
    {
        if (!pending && !revisions.empty()) { saved = revisions[current].number; }
    }
}
