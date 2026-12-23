#include "ScenePanels.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Editor/Details/MeshDetails.h"
#include "Engine/World/World.h"
#include <imgui_internal.h>
#include <algorithm>
#include <unordered_set>

namespace MIKU
{
    void ScenePanels::SelectEntity(SceneEntity entity)
    {
        meshSection.reset();
        selection.clear();
        AddToSelection(entity);
        anchor = entity;
    }

    void ScenePanels::SelectFromViewport(SceneEntity entity, bool additive, bool toggle)
    {
        if (entity == NullSceneEntity) { return; }
        meshSection.reset();
        if (toggle && std::find(selection.begin(), selection.end(), entity) != selection.end())
        {
            ToggleSelection(entity);
            return;
        }
        if (GetSelectedEntity() == entity && (additive || selection.size() == 1)) { return; }
        if (additive || toggle) { AddToSelection(entity); }
        else { SelectEntity(entity); }
        pendingOutlinerReveal = entity;
    }

    void ScenePanels::RenameSelection()
    {
        if (locked != GetSelectedEntity()) { locked = NullSceneEntity; }
        focusName = GetSelectedEntity() != NullSceneEntity;
    }

    void ScenePanels::ResetForScene(const EntityRegistry& registry)
    {
        levelError.clear();
        previewStreaming = false;
        locked = NullSceneEntity;
        detailsCategory = DetailsCategory::All;
        clipboardParents.clear();
        clipboard = EntityRegistry{};
        propertyClipboard = std::monostate{};
        pendingMesh = {};
        animationTarget = NullSceneEntity;
        postProcessDraft = {};
        pendingLighting = {};
        pendingShader = {};
        pendingParameter = {};
        selectedBone.clear();
        motionResponse = {};
        lightDirectionDrag = {};
        focusName = false;
        SelectEntity(NullSceneEntity);
        pendingOutlinerReveal = NullSceneEntity;
        revealDetails = false;
        SetViewportCamera(registry.GetActiveCamera());
    }

    std::vector<SceneEntity> ScenePanels::GetSelectedMeshes(const EntityRegistry& registry) const
    {
        return Inspector::MeshEntities(registry, selection);
    }

    std::vector<SceneEntity> ScenePanels::GetOutlineMeshes(const World& world) const
    {
        if (selection.empty()) { return {}; }
        const auto& registry = world.GetEntityRegistry();
        const std::unordered_set<SceneEntity> selected(selection.begin(), selection.end());
        std::vector<SceneEntity> result;
        for (const auto entity : registry.GetEntities())
        {
            if (!registry.GetMesh(entity) || !registry.IsVisible(entity)) { continue; }
            // A mesh and its pose followers share one silhouette. Independent attachments
            // (e.g. a sky dome around a stage) could otherwise fill the selection mask.
            if (selected.count(entity) || selected.count(world.GetPoseSource(entity)))
            {
                result.push_back(entity);
                continue;
            }
            // A group without geometry still represents its entire visible branch.
            for (auto parent = registry.GetParent(entity); parent != NullSceneEntity; parent = registry.GetParent(parent))
            {
                if (selected.count(parent) && !registry.GetMesh(parent)) { result.push_back(entity); break; }
            }
        }
        return result;
    }

    std::optional<PrimitiveSectionSelection> ScenePanels::GetOutlineSection(const EntityRegistry& registry) const
    {
        if (!meshSection) { return {}; }
        const auto& section = *meshSection;
        if (section.owner != InspectedEntity() || !registry.IsValid(section.owner) ||
            !registry.IsLevelVisible(registry.GetLevelId(section.owner))) { return {}; }
        const auto* mesh = registry.GetMesh(section.owner);
        if (!mesh || mesh->asset != section.asset || mesh->sectionIndex != section.componentSection ||
            (registry.TryGet<SkeletalMeshComponent>(section.owner) != nullptr) != section.skeletal) { return {}; }
        return PrimitiveSectionSelection{entt::to_integral(section.owner), section.section};
    }

    std::vector<SceneEntity> ScenePanels::GetSelectedHierarchy(const EntityRegistry& registry) const
    {
        // Scan in level order. A selected child of a selected root only contributes once.
        // Keep selection itself explicit so the gizmo and Details don't edit descendants twice.
        if (selection.empty()) { return {}; }
        std::vector<SceneEntity> result;
        const std::unordered_set<SceneEntity> selected(selection.begin(), selection.end());
        for (const SceneEntity entity : registry.GetEntities())
        {
            for (auto node = entity; node != NullSceneEntity; node = registry.GetParent(node))
            {
                if (selected.count(node)) { result.push_back(entity); break; }
            }
        }
        return result;
    }

    bool ScenePanels::HideUnselected(EntityRegistry& registry) const
    {
        if (selection.empty()) { return false; }
        const auto hierarchy = GetSelectedHierarchy(registry);
        std::unordered_set<SceneEntity> keep(hierarchy.begin(), hierarchy.end());
        for (auto entity : selection)
        {
            for (auto parent = registry.GetParent(entity); parent != NullSceneEntity; parent = registry.GetParent(parent))
            { keep.insert(parent); }
        }
        bool edited = false;
        for (const SceneEntity entity : registry.GetEntities())
        {
            if (!registry.IsLevelVisible(registry.GetLevelId(entity))) { continue; }
            VisibilityComponent& visibility = *registry.TryGet<VisibilityComponent>(entity);
            if (visibility.visible && !keep.count(entity))
            { visibility.visible = false; edited = true; }
        }
        return edited;
    }

    bool ScenePanels::ShowAll(EntityRegistry& registry) const
    {
        bool edited = false;
        for (const SceneEntity entity : registry.GetEntities())
        {
            if (!registry.IsLevelVisible(registry.GetLevelId(entity))) { continue; }
            VisibilityComponent& visibility = *registry.TryGet<VisibilityComponent>(entity);
            if (!visibility.visible) { visibility.visible = true; edited = true; }
        }
        return edited;
    }

    void ScenePanels::SetSelection(const std::vector<SceneEntity>& entities)
    {
        meshSection.reset();
        std::vector<SceneEntity> restored;
        for (const SceneEntity entity : entities)
        {
            if (entity != NullSceneEntity && std::find(restored.begin(), restored.end(), entity) == restored.end())
            { restored.push_back(entity); }
        }
        selection.swap(restored);
        anchor = GetSelectedEntity();
    }

    void ScenePanels::AddToSelection(SceneEntity entity)
    {
        if (entity == NullSceneEntity) { return; }
        meshSection.reset();
        selection.erase(std::remove(selection.begin(), selection.end(), entity), selection.end());
        selection.push_back(entity);
        anchor = entity;
        revealDetails = true;
    }

    void ScenePanels::ToggleSelection(SceneEntity entity)
    {
        const std::vector<SceneEntity>::iterator found = std::find(selection.begin(), selection.end(), entity);
        if (found == selection.end()) { AddToSelection(entity); }
        else { meshSection.reset(); selection.erase(found); anchor = GetSelectedEntity(); }
    }

    void ScenePanels::SelectRange(const std::vector<SceneEntity>& visible, SceneEntity target, bool additive)
    {
        const SceneEntity first = anchor;
        const std::vector<SceneEntity>::const_iterator a = std::find(visible.begin(), visible.end(), first);
        const std::vector<SceneEntity>::const_iterator b = std::find(visible.begin(), visible.end(), target);
        if (a == visible.end() || b == visible.end()) { SelectEntity(target); return; }
        if (!additive) { selection.clear(); }
        for (std::vector<SceneEntity>::const_iterator row = (std::min)(a,b); row <= (std::max)(a,b); ++row)
        { AddToSelection(*row); }
        AddToSelection(target);
        anchor = first;
    }

    bool ScenePanels::DeleteSelection(EntityRegistry& registry)
    {
        const auto hierarchy = GetSelectedHierarchy(registry);
        // Break internal links first. Destruction otherwise tries to preserve child world
        // transforms, which can fail under non-uniform scale and leave orphaned parts.
        for (const auto entity : hierarchy) { registry.SetParent(entity, NullSceneEntity); }
        bool edited = false;
        for (const auto entity : hierarchy) { edited |= registry.DestroyEntity(entity); }
        SelectEntity(NullSceneEntity);
        return edited;
    }

    void ScenePanels::SelectCopies(EntityRegistry& registry, const std::vector<SceneEntity>& copies)
    {
        const std::unordered_set<SceneEntity> copied(copies.begin(), copies.end());
        std::vector<SceneEntity> roots;
        for (const auto entity : copies)
        {
            if (copied.count(registry.GetParent(entity))) { continue; }
            registry.TryGet<NameComponent>(entity)->name += " Copy";
            roots.push_back(entity);
        }
        SetSelection(roots);
    }

    bool ScenePanels::DuplicateSelection(EntityRegistry& registry)
    {
        const auto copies = registry.CopyEntitiesTo(GetSelectedHierarchy(registry), registry);
        if (copies.empty()) { return false; }
        SelectCopies(registry, copies);
        return true;
    }

    bool ScenePanels::CopySelection(const EntityRegistry& registry)
    {
        EntityRegistry next;
        const auto hierarchy = GetSelectedHierarchy(registry);
        if (registry.CopyEntitiesTo(hierarchy, next).empty()) { return false; }
        std::vector<SceneEntity> parents;
        parents.reserve(hierarchy.size());
        for (const auto entity : hierarchy) { parents.push_back(registry.GetParent(entity)); }
        clipboard = std::move(next);
        clipboardParents.swap(parents);
        return true;
    }

    bool ScenePanels::CutSelection(EntityRegistry& registry)
    {
        return CopySelection(registry) && DeleteSelection(registry);
    }

    bool ScenePanels::PasteSelection(EntityRegistry& registry)
    {
        const auto copies = clipboard.CopyEntitiesTo(clipboard.GetEntities(), registry);
        if (copies.empty()) { return false; }
        for (std::size_t i = 0; i < copies.size() && i < clipboardParents.size(); ++i)
        {
            if (registry.GetParent(copies[i]) == NullSceneEntity && registry.IsValid(clipboardParents[i]))
            { registry.SetParent(copies[i], clipboardParents[i]); }
        }
        SelectCopies(registry, copies);
        return true;
    }

    bool ScenePanels::Draw(World& world, const TextureThumbnailLookup& thumbnails, const AssetReveal& reveal,
                           const TextureBrowserActions& textures, const InspectorAssetSelection& assets, const LevelEditor& levels)
    {
        std::vector<PanelMeshOption> models;
        for (const std::string& key : world.GetAssetManager().GetMeshAssetKeys())
        {
            if (const MeshAssetInfo* info = world.GetAssetManager().FindMeshAsset(key)) { models.push_back({key, *info}); }
        }
        return Draw(world.GetEntityRegistry(), models,
                    [&world](const std::string& key) { return world.GetAssetManager().GetShaderLayout(key); }, thumbnails, reveal, textures, assets,
                    world.GetAssetManager().GetLightParameterLayout(world.GetEntityRegistry().GetRenderSettings().GetLightingShader()), levels,
                    [&world](SceneEntity entity) { return world.FindPrimitiveSceneProxy(entity); }, &world);
    }

    void ScenePanels::UpdateLevelStreamingPreview(World& world, const glm::vec3& viewpoint)
    {
        streamingViewpoint = viewpoint;
        if (previewStreaming)
        {
            world.PreviewLevelStreaming(viewpoint);
            PruneSelection(world.GetEntityRegistry());
        }
        else { world.EndLevelStreamingPreview(); }
    }

    void ScenePanels::PruneSelection(const EntityRegistry& registry)
    {
        const auto unavailable = [&](SceneEntity entity) {
            return !registry.IsValid(entity) || !registry.IsLevelVisible(registry.GetLevelId(entity));
        };
        selection.erase(std::remove_if(selection.begin(), selection.end(), unavailable), selection.end());
        if (unavailable(anchor)) { anchor = GetSelectedEntity(); }
        if (unavailable(locked)) { locked = NullSceneEntity; }
        if (meshSection && !GetOutlineSection(registry)) { meshSection.reset(); }
        if (unavailable(viewportCamera) || !registry.TryGet<CameraComponent>(viewportCamera)) { viewportCamera = NullSceneEntity; }
        if (selection.empty()) { focusName = false; }
    }

    bool ScenePanels::Draw(EntityRegistry& registry, const std::vector<PanelMeshOption>& models, const ShaderLayoutLookup& layouts,
                           const TextureThumbnailLookup& thumbnails, const AssetReveal& reveal, const TextureBrowserActions& textures,
                           const InspectorAssetSelection& assets, const ShaderParameterLayout* lightLayout, const LevelEditor& levels,
                           const PrimitiveLookup& findPrimitive, World* world)
    {
        PruneSelection(registry);
        bool edited = false;
        LevelAction action;
        if (ImGui::Begin("Outliner")) { edited = DrawOutliner(registry, reveal, levels, action); }
        ImGui::End();
        pendingOutlinerReveal = NullSceneEntity;
        // Selecting a row updates visible details without taking keyboard focus from the tree.
        const ImGuiWindow* details = revealDetails ? ImGui::FindWindowByName("Details") : nullptr;
        if (focusName || (details && details->DockNode && !details->DockTabIsVisible)) { ImGui::SetNextWindowFocus(); }
        revealDetails = false;
        if (ImGui::Begin("Details"))
        {
            const auto entity = InspectedEntity();
            const auto* primitive = entity != NullSceneEntity && findPrimitive ? findPrimitive(entity) : nullptr;
            const auto outline = GetOutlineSection(registry);
            edited |= DrawDetails(registry, models, {layouts, thumbnails, reveal, textures, assetPicker, assets, lightLayout,
                primitive, world, outline ? std::optional<uint32>(outline->sectionIndex) : std::nullopt,
                [&, entity](uint32 section) {
                    if (entity != InspectedEntity()) { return; }
                    if (const auto* mesh = registry.GetMesh(entity))
                    {
                        meshSection = MeshSectionSelection{entity, mesh->asset, mesh->sectionIndex, section,
                                                           registry.TryGet<SkeletalMeshComponent>(entity) != nullptr};
                    }
                }});
        }
        ImGui::End();
        if (meshSection && !GetOutlineSection(registry)) { meshSection.reset(); }
        // Both panels borrow entity and mesh data. Finish drawing before streaming can invalidate it.
        if (levels.document && action.execute)
        {
            if (action.execute(*levels.document))
            {
                levelError.clear();
                PruneSelection(registry);
                edited |= action.changesMap;
            }
            else { levelError = levels.document->GetLastError(); }
        }
        return edited;
    }
}
