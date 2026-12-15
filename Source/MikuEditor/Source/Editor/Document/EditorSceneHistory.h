#pragma once
#include "Engine/Scene/EntityRegistry.h"
#include <deque>
#include <functional>
#include <memory>

namespace MIKU
{
    class World;

    // Only ECS state belongs to a revision. World mesh data and GPU resources stay shared.
    class EditorSceneHistory
    {
    public:
        explicit EditorSceneHistory(std::size_t capacity = 64);
        bool Reset(const EntityRegistry& registry, const std::vector<SceneEntity>& selection, bool clean);
        void RememberSelection(const std::vector<SceneEntity>& selection);
        void NotifyEdit() { pending = true; }
        bool Commit(const EntityRegistry& registry, const std::vector<SceneEntity>& selection);
        bool Undo(World& world, std::vector<SceneEntity>& selection);
        bool Redo(World& world, std::vector<SceneEntity>& selection);
        bool CanUndo() const { return pending || current > 0; }
        bool CanRedo() const { return !pending && current + 1 < revisions.size(); }
        bool IsDirty() const;
        std::size_t GetSnapshotCount() const;
        void MarkSaved();
        std::uint64_t GetRevision() const { return revisions.empty() ? 0 : revisions[current].number; }
    private:
        struct Revision
        {
            // Each transition stores just the other side. Undo and redo exchange the values.
            std::unique_ptr<EntityRegistry> structural;
            using Change = std::function<bool(EntityRegistry&, const EntityRegistry*)>;
            std::vector<Change> changes;
            void Flip(EntityRegistry& state);
            bool Diff(const EntityRegistry& before, const EntityRegistry& after);
            std::vector<SceneEntity> selection;
            std::uint64_t number = 0;
        };
        bool Restore(World& world, std::size_t target, std::vector<SceneEntity>& selection);
        EntityRegistry baseline;
        std::deque<Revision> revisions;
        std::size_t current = 0;
        std::size_t capacity;
        std::uint64_t sequence = 0;
        std::uint64_t saved = 0;
        bool pending = false;
    };
}
