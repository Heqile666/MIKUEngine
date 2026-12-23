#include "mikupch.h"
#include "World.h"
#include "SecondaryMotionInstance.h"
#include "Engine/Animation/SkeletalMeshPose.h"
#include "Engine/Animation/ContactTransform.h"
#include "Engine/Animation/GarmentMesh.h"
#include "Engine/Animation/FittedTissue.inl"
#include "Engine/Animation/HairPlayer.inl"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace MIKU
{
    namespace
    {
        std::uint32_t MotionKey(const SkeletalMeshComponent& component, std::uint32_t section)
        {
            const auto surface = component.PhysicsSurface(section);
            return component.sectionPhysics.count(surface) ? surface : MeshComponent::AllSections;
        }

        constexpr double StepSeconds = 1.0 / 120.0;
        constexpr unsigned MaxSteps = 4;
        constexpr double MaxFrameSeconds = .1;

        MotionQuality SelectQuality(MotionQuality request, MotionQuality previous,
                                    const std::optional<glm::vec3>& view, const glm::mat4& world)
        {
            if (request != MotionQuality::Auto) { return request; }
            if (!view) { return MotionQuality::Near; }
            const float size = (std::max)(.001f, glm::length(glm::vec3(world[1])));
            const float distance = glm::distance(*view, glm::vec3(world[3])) / size;
            // Use different entry/exit distances so a moving camera cannot toggle a boundary every tick.
            if (distance > (previous == MotionQuality::Far ? 11.f : 12.f)) { return MotionQuality::Far; }
            if (distance > (previous == MotionQuality::Medium || previous == MotionQuality::Far ? 4.5f : 5.5f))
            { return MotionQuality::Medium; }
            return MotionQuality::Near;
        }

        bool Discontinuous(const glm::mat4& previous, const glm::mat4& current)
        {
            if (glm::distance(glm::vec3(previous[3]), glm::vec3(current[3])) > .5f) { return true; }
            for (int i = 0; i < 3; ++i)
            {
                const glm::vec3 a(previous[i]), b(current[i]);
                const float u = glm::length(a), v = glm::length(b);
                if (!(u > 1.e-6f && v > .8f * u && v < 1.25f * u && glm::dot(a, b) > .5f * u * v)) { return true; }
            }
            return false;
        }

        // Only the channels owned by Replace groups lose their authored keys. Manual edits
        // and IK are composed afterwards and are never fed back from a previous solved pose.
        bool Sample(SecondaryMotionInstance& state, const MeshSkinning& skin, float time, bool display)
        {
            if (state.clip && !state.sampler.Sample(*state.clip, time, state.sampled)) { return false; }
            if (state.clip)
            {
                for (auto joint : state.binding.replaced)
                {
                    // Baked hair is overlaid by GetPose, including while paused.
                    // Preserve the original animation until its cache is ready.
                    if (display && state.settings.hairPhysics.solver == HairSolver::Baked &&
                        std::find(state.binding.hairReplaced.begin(),state.binding.hairReplaced.end(),joint)
                            !=state.binding.hairReplaced.end()) { continue; }
                    auto& value = state.sampled[joint];
                    float mix = state.fade * (state.binding.nearOnly[joint] ? state.nearBlend : 1.f);
                    // A live Replace chain starts from its rest shape. Fade
                    // in the solver rotations below, never the clip's scale
                    // or translation, which would change the segment lengths.
                    if (display && state.settings.hairPhysics.solver==HairSolver::Hybrid &&
                        state.debug.quality!=MotionQuality::Far &&
                        std::find(state.binding.hairReplaced.begin(),state.binding.hairReplaced.end(),joint)
                            !=state.binding.hairReplaced.end())
                    { mix=state.binding.nearOnly[joint] ? state.nearBlend : 1.f; }
                    const auto& cloth = state.binding.garmentReplaced;
                    if (display && std::find(cloth.begin(), cloth.end(), joint) != cloth.end())
                    {
                        // GetPose masks baked joints only after the requested samples pass validation.
                        // Keep the authored tracks here so a failed read falls back on this frame.
                        if (state.settings.garment == GarmentMode::Baked || !state.garment.Ready()) { continue; }
                        mix = state.fade * state.nearBlend;
                    }
                    if (!display || mix >= 1.f) { value = {}; }
                    else
                    {
                        value.translation *= 1.f - mix;
                        value.rotation = glm::slerp(value.rotation, glm::quat(1.f, 0.f, 0.f, 0.f), mix);
                        value.scale = glm::mix(value.scale, glm::vec3(1.f), mix);
                    }
                }
            }
            auto local = skin.ComposePose(state.sampled, state.adjustments, state.clip && state.clip->HasBakedConstraints());
            if (display)
            {
                if (local.empty()) { local.resize(skin.skeleton.bones.size()); }
                if (state.settings.solver != MotionSolver::Legacy && !state.binding.rig.springs.empty())
                { skin.ComputeGlobals(local, state.cleanGlobals); }
                const auto rotate = [&](std::uint32_t j, float weight)
                {
                    local[j].rotation = glm::normalize(local[j].rotation *
                        glm::slerp(glm::quat(1.f, 0.f, 0.f, 0.f), state.offsets[j].rotation, weight));
                };
                for (unsigned c = 0; c < state.debug.simulatedChains; ++c)
                {
                    const auto& chain = state.binding.rig.chains[c];
                    const float weight = state.fade * (c >= state.binding.mediumChains ? state.nearBlend : 1.f);
                    for (std::size_t i = 0; i < chain.Driven(); ++i)
                    { rotate(chain.joints[i], weight); }
                }
                for (auto joint : state.binding.skirt.joints) { rotate(joint, state.fade); }
                for (const auto& spring : state.binding.rig.springs)
                {
                    local[spring.write].translation += state.offsets[spring.write].translation * state.fade;
                    if (spring.sample != spring.write)
                    {
                        rotate(spring.write, state.fade);
                        local[spring.sample].translation += state.offsets[spring.sample].translation * state.fade;
                        rotate(spring.sample, state.fade);
                    }
                    else if (spring.thigh) { rotate(spring.write, state.fade); }
                }
                state.finalPose = std::move(local);
            }
            else { skin.ComputeGlobals(local, state.globals); }
            return true;
        }

        bool ContinuousLoop(SecondaryMotionInstance& state, const MeshSkinning& skin)
        {
            if (!Sample(state, skin, state.clip->Duration(), false)) { return false; }
            const auto end = state.globals;
            if (!Sample(state, skin, 0.f, false)) { return false; }
            const auto close = [&](auto joint)
            {
                return glm::distance(glm::vec3(end[joint][3]), glm::vec3(state.globals[joint][3])) < .02f;
            };
            for (const auto& chain : state.binding.rig.chains)
            { if (!close(chain.joints.front()) || !close(chain.joints.back())) { return false; } }
            for (const auto& spring : state.binding.rig.springs) { if (!close(spring.sample)) { return false; } }
            for (auto joint : state.binding.skirt.joints) { if (!close(joint)) { return false; } }
            if (state.binding.garment && state.settings.garment == GarmentMode::Realtime)
            {
                GarmentFrame a, b;
                state.binding.garment->Sample(end, a);
                state.binding.garment->Sample(state.globals, b);
                for (size_t i = 0; i < a.targets.size(); ++i)
                { if (glm::distance(a.targets[i], b.targets[i]) >= .01f) { return false; } }
            }
            if (state.binding.train.Active())
            {
                for (std::uint32_t i = 0; i < end.size(); ++i)
                { if (state.binding.train.InfluencedBy(i) && !close(i)) { return false; } }
            }
            return true;
        }
    }

    void World::RemoveSkeletalMesh(entt::registry&, SceneEntity entity)
    {
        secondaryMotion.erase(entity);
        players.erase(entity);
        poses.erase(entity);
    }

    void World::ResetSecondaryMotion(SceneEntity entity, std::uint32_t section)
    {
        const auto source = GetPoseSource(entity);
        if (section == MeshComponent::AllSections) { secondaryMotion.erase(source); return; }
        auto it = secondaryMotion.find(source);
        const auto* component = registry.TryGet<SkeletalMeshComponent>(source);
        if (it != secondaryMotion.end() && component) { it->second.erase(MotionKey(*component, section)); }
    }

    void World::SeekMotion(SceneEntity entity)
    {
        const auto it = secondaryMotion.find(entity);
        if (it == secondaryMotion.end()) { return; }
        for (auto slot = it->second.begin(); slot != it->second.end();)
        {
            auto& state = *slot->second;
            if (!state.binding.garment && state.settings.hairPhysics.solver != HairSolver::Baked)
            { slot = it->second.erase(slot); continue; }
            // Keep each independent bake job and disk cache across a seek.
            state.seeded = state.trainSeeded = false;
            state.suspended = false;
            state.finalPose.clear();
            state.remainder = state.fade = state.nearBlend = 0.f;
            state.debug.points.clear();
            state.debug.segments.clear();
            state.debug.tissueContacts = state.debug.tissueTets = state.debug.tissuePairContacts = 0;
            state.debug.tissueVolumeError = 0.f;
            ++slot;
        }
    }

    SecondaryMotionInstance* World::FindMotion(SceneEntity entity, const SkeletalMeshComponent& component,
                                               std::uint32_t section) const
    {
        const auto it = secondaryMotion.find(entity);
        if (it == secondaryMotion.end()) { return nullptr; }
        const auto slot = it->second.find(MotionKey(component, section));
        return slot == it->second.end() ? nullptr : slot->second.get();
    }

    SecondaryMotionInstance& World::BindMotion(SceneEntity entity, const SkeletalMeshComponent& component,
                                               const MeshAsset& mesh, const AnimationPlayer* player, std::uint32_t section) const
    {
        const auto& settings = component.PhysicsSettings(section);
        const auto clip = player ? player->clip : nullptr;
        const bool loop = player ? player->previewLoop.value_or(component.animationLoop) : component.animationLoop;
        const auto key = MotionKey(component, section);
        // Linking a previously isolated outline changes the skin embedding
        // even if the surface's authored channels are byte-for-byte identical.
        const auto outline = key == MeshComponent::AllSections ? MeshComponent::AllSections : component.sectionPhysics.at(key).outline;
        auto& slot = secondaryMotion[entity][key];
        // A prop only occupies space while it is visible and following
        // this exact skeleton. Rebind on attach/detach, never on a keyframe.
        const auto placement = [&](const std::string& asset) -> std::optional<glm::mat4>
        {
            for (const auto child : registry.registry.view<const SkeletalMeshComponent>())
            {
                const auto& prop = registry.registry.get<SkeletalMeshComponent>(child);
                if (prop.followParentPose && prop.asset == asset && registry.IsVisible(child) &&
                    GetPoseSource(child) == entity)
                {
                    glm::mat4 relative(1.f);
                    for (auto node=child; node!=entity; node=registry.GetParent(node))
                    {
                        const auto* t=registry.TryGet<TransformComponent>(node);
                        if (!t) { return std::nullopt; }
                        relative=t->GetRelativeTransform()*relative;
                    }
                    if (ContactScale(relative,relative)>0.f) { return relative; }
                }
            }
            return std::nullopt;
        };
        bool changed=false;
        if (slot)
        {
            for (auto& [asset,attachment] : slot->binding.attachments)
            {
                const auto relative=placement(asset);
                if (relative.has_value()!=attachment.visible) { changed=true; break; }
                if (relative) { attachment.relative=*relative; }
            }
        }
        if (!slot || changed || slot->meshKey != component.asset || slot->clip != clip ||
            (settings.HasSoftPaint() && slot->boundOutline != outline) ||
            slot->clipKey != component.animationClip || !slot->settings.SameSimulation(settings) ||
            ((settings.garment == GarmentMode::Baked || settings.hairPhysics.solver == HairSolver::Baked) &&
             (loop != slot->loop || slot->adjustments != component.boneRotations)))
        {
            slot = std::make_unique<SecondaryMotionInstance>();
            slot->clip = clip;
            slot->meshKey = component.asset;
            slot->clipKey = component.animationClip;
            slot->settings = settings;
            slot->loop = loop;
            slot->adjustments = component.boneRotations;
            auto& binding = slot->binding;
            if (!settings.asset.empty())
            { binding.Load(mesh, settings, player && player->preview ? "" : component.animationClip, clip.get(), slot->debug, key); }
            for (auto& [asset, attachment] : binding.attachments)
            {
                const auto relative=placement(asset);
                attachment.visible=relative.has_value();
                if (!attachment.visible) { continue; }
                attachment.relative=*relative;
                attachment.firstTouch=binding.rig.touches.size();
                attachment.firstHair=binding.rig.hairColliders.size();
                for (const auto& touch : attachment.touches)
                {
                    binding.rig.touches.push_back(touch);
                    if (touch.shape.mask) { binding.rig.hairColliders.push_back(touch.shape); }
                }
            }
            slot->boundOutline = outline;
            slot->fitted.Bind(mesh, settings, outline, binding.rig, slot->debug, &binding.profile, key);
            auto root = animationCacheDirectory;
            if (root.empty() && !mesh.contentRoot.empty())
            { root = mesh.contentRoot.parent_path() / "Saved" / "DerivedDataCache" / "Animation"; }
            if (settings.enabled && settings.hair.enabled && settings.hairPhysics.solver!=HairSolver::Legacy)
            {
                slot->hair.Bind(binding.rig,*mesh.skin,settings.hairPhysics,clip,slot->adjustments,
                                binding.hairReplaced,root.empty() ? root : root / "Hair",loop);
            }
            if (binding.garment)
            {
                if (!root.empty()) { root /= "Garments"; }
                slot->garment.Bind(binding.garment, mesh, settings, binding.profile.material, clip,
                                   slot->adjustments, binding.replaced, root, loop);
            }
        }
        return *slot;
    }

    SecondaryMotionInstance* World::GarmentSource(SceneEntity entity, std::uint32_t section) const
    {
        const auto* c = registry.TryGet<SkeletalMeshComponent>(entity);
        if (!c || GetPoseSource(entity) != entity) { return nullptr; }
        const auto& settings = c->PhysicsSettings(section);
        if (!settings.enabled || settings.garment == GarmentMode::Proxy) { return nullptr; }
        auto it = assetManager.GetMeshes().find(c->asset);
        if (it == assetManager.GetMeshes().end() || !it->second.skin) { return nullptr; }
        return &BindMotion(entity, *c, it->second, ResolvePlayer(entity), section);
    }

    const SectionPhysicsProfile* World::GetSectionPhysicsProfile(SceneEntity entity, std::uint32_t section) const
    {
        const auto* c = registry.TryGet<SkeletalMeshComponent>(entity);
        if (!c || c->PhysicsSettings(section).asset.empty() || GetPoseSource(entity) != entity)
        { return nullptr; }
        const auto mesh = assetManager.GetMeshes().find(c->asset);
        if (mesh == assetManager.GetMeshes().end() || !mesh->second.skin) { return nullptr; }
        auto& state = BindMotion(entity, *c, mesh->second, ResolvePlayer(entity), section);
        return &state.binding.InspectSections(mesh->second);
    }

    HairStatus World::GetHairStatus(SceneEntity entity, std::uint32_t section) const
    {
        const auto* c = registry.TryGet<SkeletalMeshComponent>(entity);
        HairStatus status;
        status.message="Enable hair physics and select a compatible preset.";
        if (!c || GetPoseSource(entity)!=entity) { return status; }
        const auto& settings=c->PhysicsSettings(section);
        if (!settings.enabled || !settings.hair.enabled || settings.asset.empty()) { return status; }
        const auto it=assetManager.GetMeshes().find(c->asset);
        if (it==assetManager.GetMeshes().end() || !it->second.skin) { return status; }
        auto& state=BindMotion(entity,*c,it->second,ResolvePlayer(entity),section);
        if (settings.hairPhysics.solver!=HairSolver::Legacy) { return state.hair.Status(); }
        status.chains=state.debug.activeChains;
        status.ready=status.chains!=0;
        status.message=status.ready ? "Legacy guides" : "No active guides. Check Hair drive and the preset.";
        return status;
    }

    GarmentStatus World::GetGarmentStatus(SceneEntity entity, std::uint32_t section) const
    {
        auto* source = GarmentSource(entity, section);
        if (source && source->binding.garment)
        {
            auto status = source->garment.Status();
            const auto& mask = source->binding.garmentReplaced;
            if (source->clip && !mask.empty())
            {
                for (auto joint : source->clip->TargetBoneIndices())
                {
                    if (std::find(mask.begin(), mask.end(), joint) != mask.end()) { ++status.replacedClothTracks; }
                }
            }
            return status;
        }
        GarmentStatus status;
        status.message = source && !source->binding.garmentError.empty() ? source->binding.garmentError :
                         "Choose an enabled, compatible garment preset.";
        return status;
    }

    bool World::BakeGarment(SceneEntity entity, std::string& error, std::uint32_t section)
    {
        auto* source = GarmentSource(entity, section);
        if (!source || source->settings.garment != GarmentMode::Baked)
        { error = "Choose Baked garment mode first"; return false; }
        if (!source->binding.garment) { error = GetGarmentStatus(entity, section).message; return false; }
        return source->garment.Start(error);
    }

    void World::CancelGarmentBake(SceneEntity entity, std::uint32_t section)
    {
        const auto* component = registry.TryGet<SkeletalMeshComponent>(entity);
        if (!component) { return; }
        if (auto* state = FindMotion(entity, *component, section)) { state->garment.Cancel(); }
    }

    const SecondaryMotionDebug* World::GetSecondaryMotionDebug(SceneEntity entity, std::uint32_t section) const
    {
        const auto source = GetPoseSource(entity);
        const auto* component = registry.TryGet<SkeletalMeshComponent>(source);
        if (!component) { return nullptr; }
        const auto& settings = component->PhysicsSettings(section);
        const auto* state = FindMotion(source, *component, section);
        if (!settings.enabled || !state || !state->settings.SameSimulation(settings)) { return nullptr; }
        return &state->debug;
    }

    const SecondaryMotionInstance* World::GetMotionPose(SceneEntity source, const SkeletalMeshComponent& component,
        const AnimationPlayer* player, std::uint32_t section) const
    {
        const auto& settings = component.PhysicsSettings(section);
        if (!settings.enabled) { return nullptr; }
        const auto* state = FindMotion(source, component, section);
        if (!state || state->finalPose.empty() || state->meshKey != component.asset || state->clipKey != component.animationClip ||
            !state->settings.SameSimulation(settings) || state->adjustments != component.boneRotations ||
            state->clip.get() != (player ? player->clip.get() : nullptr) ||
            (player && state->sampleTime != player->seconds)) { return nullptr; }
        return state;
    }

    void World::AdvanceSecondaryMotion(float dt)
    {
        if (!std::isfinite(dt) || dt <= 0.f) { return; }
        auto view = motionView;
        bool checkedCamera = false;
        for (const auto entity : registry.registry.view<const SkeletalMeshComponent>())
        {
            const auto& component = registry.registry.get<SkeletalMeshComponent>(entity);
            if (GetPoseSource(entity) != entity)
            { secondaryMotion.erase(entity); continue; }
            if (component.secondaryMotion.asset.empty() && !component.secondaryMotion.HasSoftPaint() && component.sectionPhysics.empty())
            { secondaryMotion.erase(entity); continue; }
            const auto asset = assetManager.GetMeshes().find(component.asset);
            if (asset == assetManager.GetMeshes().end() || !asset->second.skin) { secondaryMotion.erase(entity); continue; }
            const auto count = asset->second.sections.size();
            const bool visible = registry.IsVisible(entity);
            // Release removed overrides and obsolete jobs, including on hidden meshes.
            // Disabled inspector-only bindings can still describe the section layout.
            const auto it = secondaryMotion.find(entity);
            if (it != secondaryMotion.end())
            {
                auto& instances = it->second;
                for (auto slot = instances.begin(); slot != instances.end();)
                {
                    const auto key = slot->first;
                    const auto& settings = component.PhysicsSettings(key);
                    auto& state = *slot->second;
                    if ((key != MeshComponent::AllSections && (key >= count || !component.sectionPhysics.count(key))) ||
                        (settings.asset.empty() && !settings.HasSoftPaint()) || !state.settings.SameSimulation(settings))
                    { slot = instances.erase(slot); continue; }
                    if (!visible) { state.suspended = true; state.garment.Poll(); state.hair.Poll(); }
                    ++slot;
                }
            }
            if (!visible) { continue; }
            const auto& skin = *asset->second.skin;
            const auto* player = ResolvePlayer(entity);
            const auto clip = player ? player->clip : nullptr;
            const auto advance = [&](std::uint32_t section, const SecondaryMotionSettings& settings)
            {
                if (!settings.enabled || (settings.asset.empty() && !settings.HasSoftPaint())) { return; }
                auto& state = BindMotion(entity, component, asset->second, player, section);
                const bool live = state.binding.garment && settings.garment == GarmentMode::Realtime;
                const auto hair = settings.hairPhysics.solver;
                if (hair==HairSolver::Baked) { state.hair.Poll(); }
                if (state.binding.garment && settings.garment == GarmentMode::Baked) { state.garment.Poll(); }
                auto& debug = state.debug;
                debug.solveMs = 0;
                if ((!debug.activeChains || hair==HairSolver::Baked) &&
                    !debug.activeSprings && !debug.skirtColumns && !debug.trainNodes && !live) { return; }
                if (player && !player->advanced)
                {
                    if (state.binding.hairObjects) { state.binding.hairObjects->Suspend(); }
                    return;
                }

                const auto begin = std::chrono::steady_clock::now();
                const glm::mat4 world = registry.GetWorldTransform(entity);
                if (!view && !checkedCamera && settings.quality == MotionQuality::Auto)
                {
                    SceneCameraPose camera{};
                    if (registry.TryGetActiveCamera(camera)) { view = camera.position; }
                    checkedCamera = true;
                }
                debug.quality = SelectQuality(settings.quality, debug.quality, view, world);
                const bool high = debug.quality == MotionQuality::Near;
                const bool distant = debug.quality == MotionQuality::Far;
                const auto clear = [&]
                {
                    state.seeded = state.trainSeeded = false;
                    state.epoch = 0;
                    state.finalPose.clear();
                    state.remainder = 0;
                    state.fade = state.nearBlend = debug.blend = debug.nearBlend = 0.f;
                    debug.simulatedChains = debug.skirtIterations = 0;
                    debug.tissueTets = debug.tissueContacts = debug.tissuePairContacts = 0;
                    debug.tissueVolumeError = 0.f;
                    debug.points.clear();
                    debug.segments.clear();
                };
                const bool onlyTrain = debug.trainNodes && !debug.activeChains && !debug.activeSprings && !debug.skirtColumns;
                if ((distant && state.fade <= 0.f) || (onlyTrain && !high && state.nearBlend <= 0.f))
                {
                    if (state.seeded || !state.finalPose.empty()) { clear(); }
                    return;
                }
                const float start = player ? player->tickStart : 0.f;
                const float end = player ? player->seconds : 0.f;
                const bool looped = player && player->playing && double(start) + dt >= clip->Duration();
                // Keep continuous cloth and hybrid playback on the same
                // bounded substep path even if a render frame takes >100 ms.
                // Seeks, teleports and true stalls still reset the state.
                const bool continuous = !distant && (live || (hair == HairSolver::Hybrid &&
                    debug.activeChains && !debug.activeSprings && !debug.skirtColumns && !debug.trainNodes &&
                    !state.binding.garment && !settings.fittedTissue && !settings.HasSoftPaint()));
                const bool longFrame = dt > MaxFrameSeconds && !(continuous && dt <= .25f);
                const bool reset = state.suspended || (state.seeded && (state.sampleTime != start ||
                    Discontinuous(state.transform, world))) || longFrame ||
                    !(glm::determinant(glm::mat3(world)) > 1.e-10f);
                state.adjustments = component.boneRotations;
                state.suspended = false;
                const bool seam = !reset && looped && !ContinuousLoop(state, skin);
                if (reset || (seam && !live))
                {
                    clear();
                    return;
                }
                if (seam)
                {
                    // Refit at the new pose, without a one-frame switch to
                    // uncollided animation or a second cloth fade-in.
                    const float weight=state.fade;
                    clear();
                    state.fade=weight;
                }
                if (!state.seeded) { state.nearBlend = high ? 1.f : 0.f; }
                const bool details = high || state.nearBlend > 0.f;
                debug.simulatedChains = details ? debug.activeChains : state.binding.mediumChains;
                auto* objects=state.binding.hairObjects.get();
                if (objects && debug.simulatedChains)
                {
                    // Snapshot visible scene geometry once per tick. Never
                    // request a second pose from inside a contact query.
                    objects->Begin(world,!state.seeded);
                    using V=glm::vec3;
                    const auto& info=asset->second.info;
                    const V center(world*glm::vec4(.5f*(info.boundsMin+info.boundsMax),1.f));
                    const V extent=.5f*(info.boundsMax-info.boundsMin);
                    const V reach(glm::length(extent)*1.5f*(std::max)({glm::length(V(world[0])),
                        glm::length(V(world[1])),glm::length(V(world[2]))}));
                    for (auto other : registry.GetEntities())
                    {
                        const auto* mesh=registry.GetMesh(other);
                        if (!mesh || other==entity || mesh->shadowOnly || mesh->isSky || !registry.IsVisible(other) ||
                            registry.TryGet<ParticleEmitterComponent>(other)) { continue; }
                        const auto found=assetManager.GetMeshes().find(mesh->asset);
                        if (found==assetManager.GetMeshes().end()) { continue; }
                        const auto& prop=found->second;
                        const auto transform=registry.GetWorldTransform(other);
                        const SkeletalMeshPose* pose=nullptr;
                        if (registry.TryGet<SkeletalMeshComponent>(other))
                        {
                            if (GetPoseSource(other)==entity || (mesh->asset==component.asset && transform==world)) { continue; }
                            const auto previous=poses.find(other);
                            if (previous!=poses.end() && previous->second && previous->second->asset==&prop &&
                                !previous->second->vertices.empty()) { pose=previous->second.get(); }
                        }
                        V lo=prop.info.boundsMin,hi=prop.info.boundsMax;
                        if (pose) for (const auto& bounds : pose->sectionBounds)
                        {
                            lo=glm::min(lo,bounds.first);
                            hi=glm::max(hi,bounds.second);
                        }
                        std::vector<size_t> sections;
                        for (size_t k=0;k<prop.sections.size();++k)
                        {
                            if (!prop.sections[k].outlineOnly && mesh->IsVisibleSection(prop,k,mesh->FindSectionOverride(prop,k)))
                            { sections.push_back(k); }
                        }
                        if (sections.empty()) { continue; }
                        for (size_t instance=0;instance<mesh->InstanceCount();++instance)
                        {
                            const auto matrix=mesh->instances.empty() ? transform :
                                transform*mesh->instances[instance].transform.GetRelativeTransform();
                            if (!(std::abs(glm::determinant(glm::mat3(matrix)))>1.e-12f)) { continue; }
                            const auto vertex=[&](size_t i){ return pose ? pose->vertices[i].position : prop.pickVertices[i].position; };
                            objects->Add(std::uint32_t(other),instance,matrix,center-reach,center+reach,lo,hi,[&](auto face){
                                for (const auto k : sections)
                                {
                                    const auto& part=prop.sections[k];
                                    const size_t end=part.firstVertex+size_t(part.vertexCount);
                                    if (end>(pose ? pose->vertices.size() : prop.pickVertices.size())) { continue; }
                                    for (size_t i=part.firstVertex;i+2<end;i+=3) { face(vertex(i),vertex(i+1),vertex(i+2)); }
                                }
                            },pose ? nullptr : prop.geometry,sections);
                        }
                    }
                }
                if (hair==HairSolver::Baked) { debug.simulatedChains=0; }
                debug.skirtIterations = debug.skirtColumns ? (details ? 5u : 2u) : 0;
                if (!details) { state.trainSeeded = false; }
                const double elapsed = player && !player->playing ? (std::max)(0.f, end - start) : dt;
                const bool spreadHair = continuous && !seam && elapsed > MaxSteps * StepSeconds + 1.e-7;
                // The fixed-step budget covers a whole slow frame. Align the
                // last guide sample to the displayed head and collar, even
                // after a non-integral number of steps in the previous frame.
                if (spreadHair) { state.remainder = 0.; }
                float lastFraction=0.f;
                const auto step = [&](float time, const glm::mat4& transform, float stepTime,float fraction,
                                      bool publishCloth)
                {
                    if (!Sample(state, skin, time, false)) { return false; }
                    for (const auto& entry : state.binding.attachments)
                    {
                        const auto& prop=entry.second;
                        if (!prop.visible) { continue; }
                        auto& rig=state.binding.rig;
                        auto next=prop.firstTouch, hairIndex=prop.firstHair;
                        for (const auto& touch : prop.touches)
                        {
                            auto& shape=rig.touches[next++].shape;
                            shape=PlaceContact(touch.shape,prop.relative,state.globals);
                            if (shape.mask) { rig.hairColliders[hairIndex++]=shape; }
                        }
                    }
                    state.offsets.assign(skin.skeleton.bones.size(), BonePose{});
                    auto* overlay = settings.debug ? &debug : nullptr;
                    state.solver.Step(state.binding.rig, skin, state.globals, transform, stepTime, state.offsets,
                                      overlay, hair==HairSolver::Legacy ? debug.simulatedChains : 0u, settings.solver,
                                      state.trainSeeded && details ? &state.binding.train : nullptr);
                    if (IsLiveHair(hair) && debug.simulatedChains)
                    {
                        if (overlay) { overlay->segments.clear(); }
                        // Give sole velocity its actual sampling interval.
                        // Rods and collision iterations keep their fixed step.
                        const float sampleDt = spreadHair && stepTime > 0.f ?
                            float(elapsed / MaxSteps) : stepTime;
                        state.hair.Step(state.binding.rig,skin,state.globals,transform,stepTime,
                                        debug.simulatedChains,state.offsets,overlay,objects,lastFraction,fraction,sampleDt);
                        lastFraction=fraction;
                    }
                    state.fitted.Step(state.globals, transform, stepTime, state.binding.rig, overlay);
                    if (debug.skirtIterations)
                    {
                        state.skirtSolver.Step(state.binding.skirt, state.solver.GarmentColliders(), skin, state.globals,
                                               transform, stepTime, debug.skirtIterations, state.offsets, overlay);
                    }
                    if (details && state.binding.train.Active())
                    {
                        state.binding.train.Step(state.globals, transform, state.trainSeeded ? stepTime : 0.f,
                                                 state.solver.GarmentColliders(), overlay);
                        state.trainSeeded = true;
                    }
                    if (details && live)
                    {
                        state.garment.Step(state.globals, transform, state.trainSeeded ? stepTime : 0.f,
                                           publishCloth, state.binding.rig.touches);
                        state.trainSeeded = true;
                    }
                    return true;
                };
                if (!state.seeded)
                {
                    if (!step(seam ? end : start, world, 0.f,0.f,true)) { return; }
                    state.transform = world;
                    state.seeded = true;
                    state.epoch = ++motionRevision;
                }

                // Sample the clip at each actual fixed time. Differentiating repeated render-frame
                // poses here would introduce acceleration spikes at 30/60 Hz.
                const double duration = clip ? clip->Duration() : 0.;
                // Below 30 fps distribute the bounded work across the frame. Keep the solver
                // step fixed and discard excess time instead of permanently resetting motion.
                const double budget = seam ? 0. : (std::min)(elapsed, MaxSteps * StepSeconds);
                const double spacing = budget > 0. ? elapsed / budget : 1.;
                double cursor = StepSeconds - state.remainder;
                state.remainder += budget;
                const auto canStep = [](unsigned i, double remaining) {
                    return i < MaxSteps && remaining + 1.e-8 >= StepSeconds;
                };
                for (unsigned i = 0; canStep(i, state.remainder); ++i)
                {
                    double time = start + cursor * spacing;
                    if (looped && duration > 0.) { time = std::fmod(time, duration); }
                    const float t = std::clamp(float(cursor * spacing / dt), 0.f, 1.f);
                    const auto transform = state.transform * (1.f - t) + world * t;
                    const double remaining = (std::max)(0., state.remainder - StepSeconds);
                    const bool publish = settings.debug || settings.collisionDebug || !canStep(i + 1, remaining);
                    if (!step(float(time), transform, float(StepSeconds),t,publish)) { state.seeded = false; break; }
                    state.remainder = remaining;
                    const float increment = float(StepSeconds * 10.);
                    state.fade = std::clamp(state.fade + (distant ? -increment : increment), 0.f, 1.f);
                    state.nearBlend = std::clamp(state.nearBlend + (high ? increment : -increment), 0.f, 1.f);
                    ++debug.steps;
                    cursor += StepSeconds;
                }
                state.sampleTime = end;
                if (objects) { objects->Interval(0.f,1.f); }
                state.transform = world;
                debug.blend = state.fade;
                debug.nearBlend = state.nearBlend;
                if (!state.seeded || (distant && state.fade <= 0.f) ||
                    (onlyTrain && !high && state.nearBlend <= 0.f) || !Sample(state, skin, end, true))
                { clear(); return; }
                state.revision = ++motionRevision;
                debug.solveMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count();
            };
            advance(MeshComponent::AllSections, component.secondaryMotion);
            for (const auto& [section, physics] : component.sectionPhysics)
            { if (section < count) { advance(section, physics.settings); } }
        }
    }
}
