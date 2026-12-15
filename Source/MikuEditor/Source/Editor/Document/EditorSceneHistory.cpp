#include "EditorSceneHistory.h"
#include "Engine/Scene/World.h"
#include <algorithm>

namespace MIKU
{
    EditorSceneHistory::EditorSceneHistory(std::size_t capacity) : capacity((std::max)(std::size_t(2), capacity)) {}

    std::size_t EditorSceneHistory::GetSnapshotCount() const
    {
        return (revisions.empty() ? 0 : 1) + std::count_if(revisions.begin(), revisions.end(),
            [](const auto& revision) { return revision.structural != nullptr; });
    }

    bool EditorSceneHistory::Revision::Diff(const EntityRegistry& before, const EntityRegistry& after)
    {
        if (!before.HasSameEntities(after)) { return false; }
        for (const auto entity : before.GetEntities())
        {
            bool structuralChange = false;
            auto compare = [&](auto* tag) {
                using T = std::remove_pointer_t<decltype(tag)>;
                const auto* old = before.TryGet<T>(entity);
                const auto* next = after.TryGet<T>(entity);
                if (!old || !next) { structuralChange |= old != next; return; }
                if (*old == *next) { return; }
                changes.emplace_back([entity, value = *next](EntityRegistry& state, const EntityRegistry* source) mutable {
                    auto* component = state.TryGet<T>(entity);
                    if (!component) { return false; }
                    if (source) { *component = *source->TryGet<T>(entity); }
                    else { std::swap(*component, value); }
                    return true;
                });
            };
            EntityRegistry::VisitComponentTypes(compare);
            compare(static_cast<HierarchyComponent*>(nullptr));
            if (structuralChange) { changes.clear(); return false; }
        }
        if (before.GetActiveCamera() != after.GetActiveCamera())
        {
            changes.emplace_back([camera = after.GetActiveCamera()](EntityRegistry& state, const EntityRegistry* source) mutable {
                const auto previous = state.GetActiveCamera();
                if (!state.SetActiveCamera(source ? source->GetActiveCamera() : camera)) { return false; }
                if (!source) { camera = previous; }
                return true;
            });
        }
        return true;
    }

    void EditorSceneHistory::Revision::Flip(EntityRegistry& state)
    {
        if (structural) { std::swap(state, *structural); }
        else { for (auto& change : changes) { change(state, nullptr); } }
    }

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
        if (revisions.empty())
        {
            if (!registry.CloneTo(baseline)) { return false; }
        }
        else if (next.Diff(baseline, registry)) { next.Flip(baseline); }
        else
        {
            next.structural = std::make_unique<EntityRegistry>();
            if (!registry.CloneTo(*next.structural)) { return false; }
            next.Flip(baseline);
        }
        next.number = ++sequence;
        next.selection = selection;
        while (revisions.size() > current + 1) { revisions.pop_back(); }
        revisions.push_back(std::move(next));
        if (revisions.size() > capacity)
        {
            revisions.pop_front();
            revisions.front().structural.reset();
            revisions.front().changes.clear();
        }
        current = revisions.size() - 1;
        pending = false;
        return true;
    }

    bool EditorSceneHistory::Restore(World& world, std::size_t target, std::vector<SceneEntity>& selection)
    {
        auto& transition = revisions[(std::max)(current, target)];
        transition.Flip(baseline);
        if (transition.structural)
        {
            EntityRegistry restored;
            if (!baseline.CloneTo(restored) || !world.ReplacePersistentLevel(std::move(restored)))
            { transition.Flip(baseline); return false; }
        }
        else
        {
            // Validate the complete candidate before publishing any changed component.
            auto& live = world.GetEntityRegistry();
            if (!live.HasSameEntities(baseline) || !world.ValidateLevelAssets(baseline))
            { transition.Flip(baseline); return false; }
            for (auto it = transition.changes.begin(); it != transition.changes.end(); ++it)
            {
                if ((*it)(live, &baseline)) { continue; }
                // The editor may have removed a target outside this transaction. Revert the
                // already published fields and keep the cursor on the original revision.
                transition.Flip(baseline);
                for (auto done = transition.changes.begin(); done != it; ++done) { (*done)(live, &baseline); }
                return false;
            }
        }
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
