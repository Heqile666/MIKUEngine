#pragma once
#include "Editor/Animation/AnimationEditor.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Editor/Document/EditorSceneHistory.h"
#include "Engine/Serialization/MapFile.h"
#include "Engine/World/World.h"
#include <chrono>
#include <cstdio>

namespace MIKU
{
    inline void CheckAnimationAssignment(AnimationEditor& panel, World& world, EditorSceneDocument& document,
                                         SceneEntity first, SceneEntity second, void (*require)(bool, const std::string&))
    {
        namespace fs = std::filesystem;
        auto& registry = world.GetEntityRegistry();
        const auto rig = [&](SceneEntity id) -> const SkeletalMeshComponent& {
            return *registry.TryGet<SkeletalMeshComponent>(id);
        };
        const std::string original = rig(first).animationClip, replacement = rig(second).animationClip;
        require(first != second && !original.empty() && !replacement.empty() && original != replacement,
                "MotionStudy contains two different animations on the same rig");
        const bool autoPlay = rig(first).animationAutoPlay, loop = rig(first).animationLoop;
        const auto scenePath = document.GetPath();
        const auto writeTime = fs::last_write_time(scenePath);
        const auto checkSaved = [&](const std::string& expected) {
            const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
            const auto backup = fs::temp_directory_path() / ("MikuAnimation-" + std::to_string(stamp) + ".map");
            require(document.WriteRecoveryCopy(backup), document.GetLastError());
            EntityRegistry restored;
            std::string error;
            const bool loaded = LoadMap(backup, restored, &error, document.GetContentRoot(), true);
            fs::remove(backup);
            require(loaded, error);
            // Reloading creates new entity generations. MotionStudy has unique names for the two actors.
            const auto& name = registry.TryGet<NameComponent>(first)->name;
            const SkeletalMeshComponent* saved = nullptr;
            for (SceneEntity id : restored.GetEntities())
            {
                if (restored.TryGet<NameComponent>(id)->name == name)
                { saved = restored.TryGet<SkeletalMeshComponent>(id); break; }
            }
            require(saved && saved->animationClip == expected && saved->animationLoop == loop &&
                    saved->animationAutoPlay == autoPlay && saved->secondaryMotion == rig(first).secondaryMotion &&
                    saved->sectionPhysics == rig(first).sectionPhysics &&
                    saved->animationOnlySections == rig(first).animationOnlySections &&
                    saved->sectionMotionWeights == rig(first).sectionMotionWeights,
                    "round-trip the clip assignment, actor playback and secondary motion settings");
            require(document.GetPath() == scenePath && fs::last_write_time(scenePath) == writeTime,
                    "saving a test copy leaves the project map untouched");
        };
        std::vector<SceneEntity> selection{first};
        EditorSceneHistory history;
        require(history.Reset(registry, selection, true), "start animation assignment history");
        const auto* binding = world.GetBoundAnimation(first);
        const float time = world.GetAnimationTime(first);
        const bool playing = world.IsAnimationPlaying(first);
        const std::string preview = panel.GetClipKey();
        for (const char* invalid : {"Characters/Alf/Animations/Showcase.anim", "Animations/Missing.anim", "Scenes/MotionStudy.map"})
        {
            require(!panel.Assign(first, invalid) && !panel.GetStatus().empty() &&
                    rig(first).animationClip == original && world.GetBoundAnimation(first) == binding &&
                    world.GetAnimationTime(first) == time && world.IsAnimationPlaying(first) == playing &&
                    panel.GetClipKey() == preview, "a failed assignment preserves the old binding, playhead and open preview");
        }
        AnimationClip expectedClip;
        require(expectedClip.Load(document.GetContentRoot() / fs::u8path(replacement)), "load replacement clip metadata");
        require(panel.Assign(first, fs::u8path(replacement)) && rig(first).animationClip == replacement &&
                rig(second).animationClip == replacement && world.GetBoundAnimation(first) &&
                world.GetBoundAnimation(first)->Duration() == expectedClip.duration &&
                world.GetBoundAnimation(first)->TargetBoneIndices().size() == expectedClip.tracks.size() &&
                world.GetAnimationTime(first) == 0.f && world.IsAnimationPlaying(first) == autoPlay &&
                rig(first).animationLoop == loop && rig(first).animationAutoPlay == autoPlay && !panel.IsDirty(),
                "rebind the character at frame zero with its own playback settings");
        history.NotifyEdit();
        require(history.Commit(registry, selection) && history.IsDirty(), "record a direct animation assignment");
        checkSaved(replacement);
        world.SetAnimationTime(first, .1f);
        require(!panel.Assign(first, fs::u8path(replacement)) && panel.GetStatus().empty() &&
                world.GetAnimationTime(first) == .1f, "choosing the current clip does not rewind or dirty the scene");
        require(history.Undo(world, selection) && rig(first).animationClip == original && world.GetBoundAnimation(first) &&
                !history.IsDirty() && history.Redo(world, selection) && rig(first).animationClip == replacement,
                "undo and redo the clip change");
        require(panel.Assign(first, {}) && rig(first).animationClip.empty() && !world.GetBoundAnimation(first) &&
                !panel.Assign(first, {}) && rig(second).animationClip == replacement && world.GetBoundAnimation(second),
                "clearing an assignment stops only the selected rig and clearing again is a no-op");
        checkSaved({});
        history.NotifyEdit();
        require(history.Undo(world, selection) && rig(first).animationClip == replacement && world.GetBoundAnimation(first) &&
                history.Undo(world, selection) && rig(first).animationClip == original, "undo clear and restore the original rig");
        const auto initial = rig(first).secondaryMotion;
        auto changed = initial;
        changed.solver = initial.solver == MotionSolver::VBD ? MotionSolver::XPBD : MotionSolver::VBD;
        registry.TryGet<SkeletalMeshComponent>(first)->secondaryMotion.solver = changed.solver;
        history.NotifyEdit();
        checkSaved(original);
        require(history.Undo(world, selection) && rig(first).secondaryMotion == initial && !history.IsDirty() &&
                history.Redo(world, selection) && rig(first).secondaryMotion == changed && history.IsDirty() &&
                history.Undo(world, selection) && rig(first).animationClip == original,
                "undo and redo a solver-only change on the animated rig");
        changed = initial;
        changed.garment = GarmentMode::Baked;
        changed.fabric = GarmentFabric::Chiffon;
        changed.clothOverrides = {{"gravityScale", .32f}, {"friction", .22f}};
        changed.clothSections[1] = {.016f, .08f, .6f, .8f};
        registry.TryGet<SkeletalMeshComponent>(first)->secondaryMotion = changed;
        history.NotifyEdit();
        checkSaved(original);
        require(history.Undo(world, selection) && rig(first).secondaryMotion == initial &&
                history.Redo(world, selection) && rig(first).secondaryMotion == changed && history.Undo(world, selection),
                "undo and redo cloth mode and fabric independently of the solver");
        const auto initialPhysics = rig(first).sectionPhysics;
        const std::map<std::uint32_t, SectionPhysicsSettings> changedPhysics{{1, {changed, 2}}};
        registry.TryGet<SkeletalMeshComponent>(first)->sectionPhysics = changedPhysics;
        history.NotifyEdit();
        checkSaved(original);
        require(history.Undo(world, selection) && rig(first).sectionPhysics == initialPhysics && !history.IsDirty() &&
                history.Redo(world, selection) && rig(first).sectionPhysics == changedPhysics &&
                rig(first).PhysicsSettings(2) == changed && rig(first).secondaryMotion == initial,
                "undo and redo a linked section override without changing inherited settings");
        auto stroke = changed;
        stroke.clothPaint[1] = {0xfedcba9876543210ULL, {1.f, -1.f, 0.f}, {}, {}, {}};
        require(!stroke.SameSimulation(changed), "paint-only edits must invalidate the simulation");
        registry.TryGet<SkeletalMeshComponent>(first)->sectionPhysics.at(1).settings = stroke;
        history.NotifyEdit();
        checkSaved(original);
        require(history.Undo(world, selection) && rig(first).sectionPhysics == changedPhysics &&
                history.Redo(world, selection) && rig(first).PhysicsSettings(1) == stroke &&
                rig(first).PhysicsSettings(2) == stroke && rig(first).secondaryMotion == initial &&
                history.Undo(world, selection) && history.Undo(world, selection) && !history.IsDirty(),
                "undo and redo a paint stroke independently of the linked section and inherited settings");
        const auto initialSections = rig(first).animationOnlySections;
        const auto initialWeights = rig(first).sectionMotionWeights;
        auto changedWeights = initialWeights;
        changedWeights[1] = .4f;
        registry.TryGet<SkeletalMeshComponent>(first)->sectionMotionWeights = changedWeights;
        auto changedSections = initialSections;
        if (!changedSections.erase(0)) { changedSections.insert(0); }
        registry.TryGet<SkeletalMeshComponent>(first)->animationOnlySections = changedSections;
        history.NotifyEdit();
        checkSaved(original);
        require(history.Undo(world, selection) && rig(first).animationOnlySections == initialSections &&
                rig(first).sectionMotionWeights == initialWeights &&
                history.Redo(world, selection) && rig(first).animationOnlySections == changedSections &&
                rig(first).sectionMotionWeights == changedWeights &&
                rig(first).secondaryMotion == initial && history.Undo(world, selection),
                "undo and redo one animation section without changing the preset or playback");
        std::fprintf(stderr, "Verified clip replacement, rejection, clear, motion settings history and map persistence\n");
    }
}
