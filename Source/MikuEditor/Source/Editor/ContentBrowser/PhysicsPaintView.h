#pragma once
#include "PhysicsPaintCanvas.h"
#include "Editor/SectionPhysicsTarget.h"
#include "Engine/Animation/ChainDynamics.h"
#include "Engine/Animation/GarmentPlayer.h"
#include "Engine/Animation/HairBinding.h"
#include "Engine/World/World.h"

namespace MIKU
{
    // Paint stays attached to the bind pose, even when playback moves the material view.
    class PhysicsPaintView
    {
        // Cloth has a separate layer so one section can carry both fabric and metal links.
        enum Layer { Cloth, SoftBody, Hair, Chain };
        static constexpr const char* names[] = {"Cloth", "Soft body", "Hair", "Chain"};
        static Layer FromKind(PhysicsKind kind)
        { return kind == PhysicsKind::Hair ? Hair : kind == PhysicsKind::Chain ? Chain : SoftBody; }
        static PhysicsKind Kind(Layer layer)
        { return layer == Hair ? PhysicsKind::Hair : layer == Chain ? PhysicsKind::Chain : PhysicsKind::SoftBody; }

    public:
        void Close() { canvas.reset(); layout = {}; requested = false; lastSkin = nullptr; replace = false; }
        void Open() { requested = true; }

        bool Draw(EditorImages& images, World& world, SceneEntity entity, uint32 section, bool& edited)
        {
            auto* rig = world.GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity);
            if (!rig) { Close(); return false; }
            const auto& meshes = world.GetAssetManager().GetMeshes();
            const auto asset = meshes.find(rig->asset);
            if (asset == meshes.end() || !asset->second.skin || section >= asset->second.sections.size())
            { Close(); return false; }
            const auto& mesh = asset->second;
            const bool follower = world.GetPoseSource(entity) != entity;
            const auto* profile = world.GetSectionPhysicsProfile(entity, section);
            const auto* panel = Inspector::FindClothSection(profile, mesh.info, section);
            const bool cloth = panel && (panel->role == ClothRole::Skirt || panel->role == ClothRole::Train);
            const auto surfaces = Inspector::PaintSurfaces(&mesh, section, panel);
            const auto surface = surfaces.surface;
            const auto& settings = rig->PhysicsSettings(section);
            const auto it = settings.physicsPaint.find(surface);
            const bool painted = it != settings.physicsPaint.end();
            const bool hair = profile && surface < profile->groups.size() && (profile->groups[surface] & SectionPhysicsProfile::Hair);
            const auto fallback = [&]() {
                if (follower) { return Chain; }
                if (painted) { return FromKind(it->second.kind); }
                if (cloth) { return Cloth; }
                if (hair) { return Hair; }
                if (Inspector::ChainSlot(mesh.info, surface)) { return Chain; }
                return SoftBody;
            };
            if (!canvas)
            {
                if (!requested && !ImGui::Button(cloth ? "Cloth paint" : "Physics paint"))
                {
                    ImGui::SetItemTooltip("Paint the rest mesh. Save the map to keep your changes.");
                    if (ImGui::GetContentRegionAvail().x > ImGui::GetFontSize() * 15.f) { ImGui::SameLine(); }
                    return false;
                }
                requested = false;
                layer = fallback();
                canvas = std::make_unique<PhysicsPaintCanvas>(images);
            }
            if ((layer == Cloth && !cloth) || (follower && layer != Chain)) { layer = fallback(); }
            if (ImGui::Button("Material view")) { Close(); return false; }
            if (ImGui::GetContentRegionAvail().x > 15.f * ImGui::GetFontSize()) { ImGui::SameLine(); }
            ImGui::SetNextItemWidth((std::min)(ImGui::GetContentRegionAvail().x, 9.f * ImGui::GetFontSize()));
            if (ImGui::BeginCombo("##PaintKind", names[layer]))
            {
                for (const Layer choice : {Cloth, SoftBody, Hair, Chain})
                {
                    if ((choice == Cloth && !cloth) || (follower && choice != Chain)) { continue; }
                    if (ImGui::Selectable(names[choice], choice == layer)) { layer = choice; }
                    if (choice == layer) { ImGui::SetItemDefaultFocus(); }
                }
                ImGui::EndCombo();
            }
            ImGui::SetItemTooltip("Physics type. Cloth and one other layer can coexist on the same section.");
            const bool current = layer == Cloth ? settings.clothPaint.count(surface) != 0 :
                                 painted && FromKind(it->second.kind) == layer;
            if (ImGui::GetContentRegionAvail().x > ImGui::GetFontSize() * 17.f) { ImGui::SameLine(); }
            ImGui::TextDisabled("Rest pose   /   Section #%u   /   %s", section, current ? "Painted" : "Automatic");
            ImGui::SetItemTooltip("Each released stroke is one scene edit. Save the map to keep your changes.");
            const auto tuningIt = settings.clothSections.find(surface);
            const auto tuning = tuningIt != settings.clothSections.end() ? tuningIt->second :
                                panel ? panel->defaults : ClothSectionTuning{};
            if (lastSkin != mesh.skin.get() || preset != settings.asset || lastSurface != surface ||
                layer != lastLayer || (layer == Cloth && !(lastTuning == tuning)) ||
                (layer == Hair && lastHairSolver != settings.hairPhysics.solver))
            {
                lastSkin = mesh.skin.get();
                lastSurface = surface;
                lastTuning = tuning;
                lastHairSolver = settings.hairPhysics.solver;
                preset = settings.asset;
                lastLayer = layer;
                replace = false;
                error.clear();
                if (layer == Cloth) { GarmentBinding::BuildPaintLayout(mesh, settings, surface, layout, error); }
                else if (BuildPhysicsPaintLayout(mesh, surface, layout, error))
                {
                    if (layer == Chain && !ChainDynamics::Layout(mesh, surface, layout.pin))
                    { error = "No chain links detected on this section. Choose a mesh with connected rigid links."; }
                    if (layer == Hair && !BuildHairPaintLayout(mesh, surface, settings, layout.pin))
                    { error = "Choose a preset with hair chains bound to this section."; }
                }
            }
            const auto weight = rig->sectionMotionWeights.find(section);
            if (rig->animationOnlySections.count(section) || (weight != rig->sectionMotionWeights.end() && weight->second == 0.f))
            { ImGui::TextWrapped("To see motion, choose Physics and raise Physics weight in Details."); }

            // Only create an independent section setting on a completed edit.
            // An unlinked outline still uses the original surface's corner order.
            const auto pair = Inspector::ResolvePair(*rig, section, surfaces);
            const auto save = [&](auto& draft, auto member) {
                auto next = settings;
                auto& layers = next.*member;
                if (draft.Empty()) { layers.erase(surface); }
                else
                {
                    if (layer != Cloth && !current)
                    {
                        next.enabled = true;
                        if (layer == Chain) { next.chainDynamics = true; }
                        if (layer == Hair)
                        {
                            next.hair.enabled = true;
                            if (next.hair.mode != MotionMode::Replace) { next.hair.mode = MotionMode::Blend; }
                            if (next.hair.weight <= 0.f) { next.hair.weight = 1.f; }
                        }
                        if (layer == SoftBody && next.solver == MotionSolver::Legacy) { next.solver = MotionSolver::XPBD; }
                    }
                    layers[surface] = std::move(draft);
                }
                if (next.asset.empty() && !next.chainDynamics && !next.HasSoftPaint()) { next.enabled = false; }
                if (!(next == settings))
                {
                    rig->sectionPhysics[pair.surface] = {std::move(next), pair.outline};
                    edited = true;
                }
                replace = false;
            };
            if (current)
            {
                if (ImGui::GetContentRegionAvail().x > 7.f * ImGui::GetFontSize()) { ImGui::SameLine(); }
                if (ImGui::SmallButton("Reset layer")) { ImGui::OpenPopup("Reset painted layer"); }
                ImGui::SetItemTooltip("Remove all channels for this layer. Other layers are preserved.");
                if (ImGui::BeginPopup("Reset painted layer"))
                {
                    ImGui::Text("Clear all %s channels for section #%u?", names[layer], section);
                    if (ImGui::Button("Clear layer"))
                    {
                        if (layer == Cloth) { ClothPaint empty; save(empty, &SecondaryMotionSettings::clothPaint); }
                        else { PhysicsPaint empty; save(empty, &SecondaryMotionSettings::physicsPaint); }
                        ImGui::CloseCurrentPopup();
                        ImGui::EndPopup();
                        return true;
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("Cancel")) { ImGui::CloseCurrentPopup(); }
                    ImGui::EndPopup();
                }
            }
            if (!error.empty()) { ImGui::TextWrapped("%s", error.c_str()); return true; }
            if (layer == Cloth)
            {
                layout.maxDistance = settings.garment == GarmentMode::Baked ? profile->material.bakedLimit : profile->material.limit;
                layout.thickness = profile->material.thickness;
                if (!settings.enabled || settings.garment == GarmentMode::Proxy)
                { ImGui::TextWrapped("To preview paint, enable Simulation and choose Realtime or Baked in Details."); }
                else if (settings.garment == GarmentMode::Baked)
                { ImGui::TextWrapped("Baked mode. Use Bake clip in Details after editing."); }
                else if (settings.quality == MotionQuality::Far || settings.quality == MotionQuality::Medium ||
                         (panel->role == ClothRole::Skirt ? !profile->skirtBound : !profile->trainBound))
                { ImGui::TextWrapped("For a live preview, choose Near and enable this cloth group or choose Replace."); }
                ClothPaint draft = current ? settings.clothPaint.at(surface) : ClothPaint{};
                if (DrawDraft(draft) && (draft.Empty() || ValidClothPaint(draft)))
                { save(draft, &SecondaryMotionSettings::clothPaint); }
                return true;
            }
            if (painted && !current)
            {
                ImGui::TextWrapped("This section already has %s weights.", names[FromKind(it->second.kind)]);
                ImGui::Checkbox("Replace those weights on the next stroke", &replace);
                if (!replace) { return true; }
            }
            if (current && !settings.enabled) { ImGui::TextWrapped("Enable Simulation in Details to preview changes."); }
            if (layer == Hair)
            {
                layout.thickness = settings.hair.limits.y;
                if (!hair) { ImGui::TextWrapped("Select a matching hair preset in Details to preview these weights."); }
                else if (!current) { ImGui::TextWrapped("The first stroke enables hair and uses Blend unless Replace is selected."); }
            }
            else if (layer == Chain)
            {
                if (current && !settings.chainDynamics) { ImGui::TextWrapped("Enable Chain dynamics in Details to preview changes."); }
                else { ImGui::TextWrapped("Each link uses its average vertex weights. End links are anchored by default."); }
            }
            else if (!current || it->second.mask.empty())
            { ImGui::TextWrapped("Paint the mask to define the soft body. Unpainted vertices follow the animated pose."); }
            PhysicsPaint draft = current ? it->second : PhysicsPaint{};
            draft.kind = Kind(layer);
            if (DrawDraft(draft) && (draft.Empty() || ValidPhysicsPaint(draft)))
            { save(draft, &SecondaryMotionSettings::physicsPaint); }
            return true;
        }

    private:
        template<class Paint> bool DrawDraft(Paint& draft)
        {
            if (!draft.Empty() && (draft.topology != layout.topology || draft.VertexCount() != layout.positions.size()))
            {
                ImGui::TextWrapped("This mesh was reimported with different corners. Old weights cannot be applied.");
                if (!ImGui::Button("Clear stale paint")) { return false; }
                draft = {};
                return true;
            }
            if (!canvas->Draw(layout, draft)) { return false; }
            draft.Compact();
            return true;
        }

        bool requested = false, replace = false;
        Layer layer = Cloth, lastLayer = Cloth;
        HairSolver lastHairSolver = HairSolver::Legacy;
        std::unique_ptr<PhysicsPaintCanvas> canvas;
        ClothPaintLayout layout;
        std::string preset, error;
        const MeshSkinning* lastSkin = nullptr;
        uint32 lastSurface = MeshComponent::AllSections;
        ClothSectionTuning lastTuning;
    };
}
