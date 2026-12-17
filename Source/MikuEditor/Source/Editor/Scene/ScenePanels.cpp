#include "ScenePanels.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Editor/Details/MeshDetails.h"
#include "Engine/World/World.h"
#include <imgui_internal.h>
#include <algorithm>

namespace MIKU
{
    void ScenePanels::SelectEntity(SceneEntity entity)
    {
        selection.clear();
        AddToSelection(entity);
        anchor = entity;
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
        animationDrop.clear();
        pendingShader = {};
        pendingParameter = {};
        pendingTexture = {};
        selectedBone.clear();
        lightDirectionDrag = {};
        focusName = false;
        SelectEntity(NullSceneEntity);
        revealDetails = false;
        SetViewportCamera(registry.GetActiveCamera());
    }

    std::vector<SceneEntity> ScenePanels::GetSelectedMeshes(const EntityRegistry& registry) const
    {
        return Inspector::MeshEntities(registry, selection);
    }

    bool ScenePanels::HideUnselected(EntityRegistry& registry) const
    {
        if (selection.empty()) { return false; }
        bool edited = false;
        for (const SceneEntity entity : registry.GetEntities())
        {
            if (!registry.IsLevelVisible(registry.GetLevelId(entity))) { continue; }
            VisibilityComponent& visibility = *registry.TryGet<VisibilityComponent>(entity);
            if (visibility.visible && std::find(selection.begin(), selection.end(), entity) == selection.end())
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
        selection.erase(std::remove(selection.begin(), selection.end(), entity), selection.end());
        selection.push_back(entity);
        anchor = entity;
        revealDetails = true;
    }

    void ScenePanels::ToggleSelection(SceneEntity entity)
    {
        const std::vector<SceneEntity>::iterator found = std::find(selection.begin(), selection.end(), entity);
        if (found == selection.end()) { AddToSelection(entity); }
        else { selection.erase(found); anchor = GetSelectedEntity(); }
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
        bool edited = false;
        for (const SceneEntity entity : selection) { edited |= registry.DestroyEntity(entity); }
        SelectEntity(NullSceneEntity);
        return edited;
    }

    bool ScenePanels::DuplicateSelection(EntityRegistry& registry)
    {
        const std::vector<SceneEntity> copies = registry.CopyEntitiesTo(selection, registry, true);
        if (copies.empty()) { return false; }
        SetSelection(copies);
        return true;
    }

    bool ScenePanels::CopySelection(const EntityRegistry& registry)
    {
        EntityRegistry next;
        if (registry.CopyEntitiesTo(selection, next).empty()) { return false; }
        std::vector<SceneEntity> parents;
        parents.reserve(selection.size());
        for (const SceneEntity entity : selection) { parents.push_back(registry.GetParent(entity)); }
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
        const std::vector<SceneEntity> copies = clipboard.CopyEntitiesTo(clipboard.GetEntities(), registry, true);
        if (copies.empty()) { return false; }
        for (std::size_t i = 0; i < copies.size() && i < clipboardParents.size(); ++i)
        {
            if (registry.GetParent(copies[i]) == NullSceneEntity && registry.IsValid(clipboardParents[i]))
            { registry.SetParent(copies[i], clipboardParents[i]); }
        }
        SetSelection(copies);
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
                    world.GetAssetManager().GetLightParameterLayout(world.GetEntityRegistry().GetRenderSettings().sceneLighting.shader), levels,
                    [&world](SceneEntity entity) { return world.FindPrimitiveSceneProxy(entity); });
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
        if (unavailable(viewportCamera) || !registry.TryGet<CameraComponent>(viewportCamera)) { viewportCamera = NullSceneEntity; }
        if (selection.empty()) { focusName = false; }
    }

    bool ScenePanels::Draw(EntityRegistry& registry, const std::vector<PanelMeshOption>& models, const ShaderLayoutLookup& layouts,
                           const TextureThumbnailLookup& thumbnails, const AssetReveal& reveal, const TextureBrowserActions& textures,
                           const InspectorAssetSelection& assets, const ShaderParameterLayout* lightLayout, const LevelEditor& levels,
                           const PrimitiveLookup& findPrimitive)
    {
        PruneSelection(registry);
        bool edited = false;
        LevelAction action;
        if (ImGui::Begin("Outliner")) { edited = DrawOutliner(registry, reveal, levels, action); }
        ImGui::End();
        // Selecting a row updates visible details without taking keyboard focus from the tree.
        const ImGuiWindow* details = revealDetails ? ImGui::FindWindowByName("Details") : nullptr;
        if (focusName || (details && details->DockNode && !details->DockTabIsVisible)) { ImGui::SetNextWindowFocus(); }
        revealDetails = false;
        if (ImGui::Begin("Details"))
        {
            const auto entity = InspectedEntity();
            const auto* primitive = entity != NullSceneEntity && findPrimitive ? findPrimitive(entity) : nullptr;
            edited |= DrawDetails(registry, models, {layouts, thumbnails, reveal, textures, assetPicker, assets, lightLayout, primitive});
        }
        ImGui::End();
        // Both panels borrow actor and mesh data. Finish drawing before streaming can invalidate it.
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
