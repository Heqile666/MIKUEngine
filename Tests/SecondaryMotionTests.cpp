#include "Engine/Animation/SecondaryMotion.h"
#include "Engine/Animation/ChainDynamics.h"
#include "Engine/Animation/FittedTissue.h"
#include "Engine/Animation/TriangleProjection.h"
#include "Engine/Animation/SkeletalMeshPose.h"
#include "Engine/Animation/HairBinding.h"
#include "Engine/Animation/HairDynamics.h"
#include "Engine/Animation/HairPlayer.h"
#include "Engine/Animation/HairObstacles.h"
#include "Engine/Animation/SecondaryMotionBinding.h"
#include "Engine/Animation/GarmentPlayer.h"
#include <thread>
#include "Engine/Core/MikuEngine.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Engine/Serialization/MapFile.h"
#include "Engine/World/World.h"
#include "Rendering/Renderer/Renderer.h"
#include "SkirtMotionCases.h"
#include "FeisiSkirtCases.h"
#include "TrainClothCases.h"
#include "GarmentCacheCases.h"
#include "GarmentOfflineCases.h"
#include "GarmentMeshCases.h"
#include "Engine/Animation/GarmentAir.h"
#include "GarmentGpuCases.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <fstream>
#include <glm/gtc/matrix_transform.hpp>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>

using namespace MIKU;
namespace fs = std::filesystem;

namespace
{
    using Pose = std::vector<glm::mat4>;
    std::ostringstream report;
    std::ostringstream contacts;

    void Check(bool ok, const std::string& message)
    {
        if (!ok) { throw std::runtime_error(message); }
    }

    const Pose& ReadPose(World& world, SceneEntity entity)
    {
        const auto pose = world.GetSkeletonPose(entity);
        Check(pose.bones && pose.modelTransforms && pose.modelTransforms->size() == pose.bones->size(), "Missing pose");
        for (const auto& transform : *pose.modelTransforms)
        {
            for (int i = 0; i < 4; ++i)
            {
                if (!std::isfinite(glm::dot(transform[i], transform[i])))
                { throw std::runtime_error("Non-finite bone transform"); }
            }
        }
        return *pose.modelTransforms;
    }

    const SecondaryMotionDebug& Debug(World& world, SceneEntity entity)
    {
        const auto* debug = world.GetSecondaryMotionDebug(entity);
        Check(debug != nullptr, "Missing motion state");
        return *debug;
    }

    void Tick(World& world, int count, int fps = 60)
    {
        for (int i = 0; i < count; ++i) { world.Tick(1.f / fps); }
    }

    struct Fixture
    {
        fs::path content;
        std::string key;
        World world;

        Fixture(const fs::path& root, const std::string& model, const fs::path& cache = {})
            : content(root), key("Characters/" + model + ".gltf"),
              world("Motion test", MikuEngine::GetInstance()->GetSubsystem<Renderer>()->GetResources(), cache)
        {
            LoadMesh(key);
        }

        void LoadMesh(const std::string& mesh, bool reload = false)
        {
            std::string error;
            auto scene = SceneAsset::Load(content / mesh, &error);
            Check(scene && scene->skeleton, mesh + " import failed: " + error);
            // Keep the actual hierarchy, IK, influences, morphs, topology and draw ranges.
            // This test uploads geometry but does not draw project-specific materials.
            for (auto& slot : scene->slots) { slot.material = {}; }
            for (auto& section : scene->sections) { section.attributes.clear(); }
            const bool ok = reload ? world.ReplaceMeshAsset(mesh, *scene, &error) :
                                     world.GetAssetManager().RegisterMeshAsset(mesh, *scene, &error);
            Check(ok, mesh + " registration failed: " + error);
        }

        std::string LoadClip(const std::string& path)
        {
            const std::string name = path + ".anim";
            std::string error;
            if (!world.LoadAnimationClip(content / name, name, &error)) { throw std::runtime_error(error); }
            return name;
        }

        SkeletalMeshComponent& Rig(SceneEntity id) { return *world.GetEntityRegistry().TryGet<SkeletalMeshComponent>(id); }
        const MeshAsset& Mesh() const { return world.GetAssetManager().GetMeshes().at(key); }
        size_t Index(const std::string& name) const
        {
            const auto& names = Mesh().info.boneNames;
            const auto it = std::find(names.begin(), names.end(), name);
            Check(it != names.end(), "Missing bone " + name);
            return static_cast<size_t>(it - names.begin());
        }

        void Enable(SceneEntity id)
        {
            auto& settings = Rig(id).secondaryMotion;
            settings.asset = fs::path(key).replace_extension(".secondarymotion").generic_u8string();
            settings.enabled = true;
        }

        SceneEntity Add(const std::string& clip, bool enabled)
        {
            const auto id = world.GetEntityRegistry().CreateEntity("Character");
            auto& rig = world.GetEntityRegistry().Add<SkeletalMeshComponent>(id);
            rig.SetModel(key);
            rig.animationClip = clip;
            rig.animationAutoPlay = true;
            if (enabled) { Enable(id); }
            return id;
        }
    };

    bool SameVertex(const SceneVertex& a, const SceneVertex& b)
    {
        return glm::distance(a.position, b.position) <= 1.e-6f && glm::distance(a.normal, b.normal) <= 1.e-6f &&
               glm::distance(a.tangent, b.tangent) <= 1.e-6f && a.uv == b.uv && a.uv1 == b.uv1 && a.color == b.color;
    }

    void CheckSectionOverride(Fixture& f, SceneEntity actor, SceneEntity control, std::uint32_t index)
    {
        auto& world = f.world;
        auto& rig = f.Rig(actor);
        const auto& section = f.Mesh().sections.at(index);
        const auto first = section.firstVertex, end = first + section.vertexCount;
        const bool playing = world.IsAnimationPlaying(actor);
        world.SetAnimationPlaying(actor, false);
        world.SyncScene();
        const auto original = *world.GetSkeletonPose(actor).vertices;
        const auto bones = ReadPose(world, actor);
        const auto& authored = *world.GetSkeletonPose(control).vertices;
        const auto steps = Debug(world, actor).steps;
        Check(!std::equal(original.begin() + first, original.begin() + end, authored.begin() + first, SameVertex),
              "Per-section test did not select a physically deformed section");

        constexpr float weight = .35f;
        rig.sectionMotionWeights[index] = weight;
        const auto& blended = *world.GetSkeletonPose(actor).vertices;
        for (auto v = first; v < end; ++v)
        {
            const auto expected = glm::mix(authored[v].position, original[v].position, weight);
            Check(glm::distance(blended[v].position, expected) <= 1.e-6f &&
                  std::isfinite(glm::length(blended[v].normal)) && std::isfinite(glm::length(blended[v].tangent)) &&
                  blended[v].tangent.w == authored[v].tangent.w, "Incorrect final section mix");
        }
        Check(std::equal(blended.begin(), blended.begin() + first, original.begin(), SameVertex) &&
              std::equal(blended.begin() + end, blended.end(), original.begin() + end, SameVertex),
              "Section mix changed a neighbouring section");
        world.SyncScene();
        Check(world.GetPoseStats(actor).uploadBytes > 0, "Paused section weight change did not upload");

        Check(rig.animationOnlySections.insert(index).second, "Section already had an animation override");
        const auto& mixed = *world.GetSkeletonPose(actor).vertices;
        Check(std::equal(mixed.begin() + first, mixed.begin() + end, authored.begin() + first, SameVertex),
              "Selected section did not restore the authored positions, normals and tangents");
        Check(std::equal(mixed.begin(), mixed.begin() + first, original.begin(), SameVertex) &&
              std::equal(mixed.begin() + end, mixed.end(), original.begin() + end, SameVertex) &&
              ReadPose(world, actor) == bones, "Animation-only corners changed another section or the shared rig");

        const auto previousSection = rig.sectionIndex;
        rig.sectionIndex = index;
        glm::vec3 expectedMin = authored[first].position, expectedMax = expectedMin;
        for (auto v = first + 1; v < end; ++v)
        {
            expectedMin = glm::min(expectedMin, authored[v].position);
            expectedMax = glm::max(expectedMax, authored[v].position);
        }
        glm::vec3 low, high;
        Check(world.GetEntityMeshBounds(actor, low, high) && glm::distance(low, expectedMin) <= 1.e-6f &&
              glm::distance(high, expectedMax) <= 1.e-6f, "Bounds still use the simulated corners");
        world.SyncScene();
        Check(world.GetPoseStats(actor).uploadBytes > 0, "A paused section override did not upload");

        rig.sectionIndex = previousSection;
        rig.animationOnlySections.erase(index);
        rig.sectionMotionWeights[index] = 0.f;
        const auto& zero = *world.GetSkeletonPose(actor).vertices;
        Check(std::equal(zero.begin() + first, zero.begin() + end, authored.begin() + first, SameVertex),
              "Zero section weight did not match the authored mesh");
        rig.sectionMotionWeights.erase(index);
        const auto& restored = *world.GetSkeletonPose(actor).vertices;
        Check(std::equal(restored.begin(), restored.end(), original.begin(), SameVertex) &&
              ReadPose(world, actor) == bones && Debug(world, actor).steps == steps,
              "Restoring Physics did not restore the same paused simulation");
        world.SyncScene();
        Check(world.GetPoseStats(actor).uploadBytes > 0, "Restoring a paused section did not upload");
        world.SetAnimationPlaying(actor, playing);
    }

    void TestSparseSectionSkinning()
    {
        // Multiple sections in one block, with geometry sharing the same joint,
        // and a morph on both selected and unselected corners.
        SceneAsset asset;
        asset.skeleton.emplace().bones.push_back({"Shared"});
        asset.vertices.resize(9);
        asset.skinWeights.resize(9);
        for (std::size_t i = 0; i < asset.vertices.size(); ++i)
        {
            asset.vertices[i].position = {float(i), 0.f, 0.f};
            asset.vertices[i].normal = {0.f, 0.f, 1.f};
            asset.vertices[i].uv = {float(i) / 9.f, .25f};
            asset.skinWeights[i].weights.x = 1.f;
        }
        asset.morphTargets.push_back({"Shape", {{1, {0, 1, 0}}, {4, {0, 2, 0}}, {7, {0, 3, 0}}}});
        MeshSkinning skin;
        std::string error;
        Check(skin.Initialize(asset, &error), error);
        BonePose key;
        key.translation = {0.f, 2.f, 0.f};
        const auto local = skin.ComposePose({key}, {{"Shared", {12.f, 28.f, -5.f}}}, true);
        auto simulated = local;
        simulated[0].translation.x += 1.f;
        std::vector<SceneVertex> authored, physics;
        std::vector<MeshSkinning::Bounds> bounds;
        std::vector<std::uint32_t> dirty;
        Pose cleanGlobals, physicsGlobals, separateGlobals;
        skin.UpdateLocalPose({}, local, authored, bounds, dirty, &cleanGlobals, {}, {.5f});
        skin.UpdateLocalPose({}, simulated, physics, bounds, dirty, &physicsGlobals, {}, {.5f});
        const auto solved = physics;
        const auto unselected = physics[4];
        dirty = skin.OverwriteVertices(local, {.5f}, {{6, 3}, {0, 3}}, physics, separateGlobals);
        Check(dirty.size() == 1 && dirty.front() == 0 && SameVertex(physics[4], unselected) &&
              std::equal(physics.begin(), physics.begin() + 3, authored.begin(), SameVertex) &&
              std::equal(physics.begin() + 6, physics.end(), authored.begin() + 6, SameVertex) &&
              separateGlobals == cleanGlobals && separateGlobals != physicsGlobals,
              "Section override dropped manual rotations or morphs, or touched another section in the same block");

        physics = solved;
        physics[1].normal = -authored[1].normal;
        physics[1].tangent = glm::vec4(-glm::vec3(authored[1].tangent), authored[1].tangent.w);
        dirty = skin.OverwriteVertices(local, {.5f}, {{3, 3, .25f}, {0, 3, .5f}, {6, 3, 1.f}}, physics, separateGlobals);
        Check(dirty.size() == 1 && dirty.front() == 0 &&
              glm::distance(physics[1].position, glm::mix(authored[1].position, solved[1].position, .5f)) < 1.e-6f &&
              glm::distance(physics[4].position, glm::mix(authored[4].position, solved[4].position, .25f)) < 1.e-6f &&
              std::abs(glm::length(physics[1].normal) - 1.f) < 1.e-6f &&
              std::abs(glm::length(glm::vec3(physics[1].tangent)) - 1.f) < 1.e-6f &&
              SameVertex(physics[7], solved[7]), "Adjacent mixes merged or produced a degenerate shading frame");

        MeshAsset mesh;
        mesh.skin = std::make_unique<MeshSkinning>();
        mesh.skin->skeleton = *asset.skeleton;
        SkeletalMeshComponent owner;
        owner.boneRotationInputs["Spin"] = owner.bonePositionInputs["Point"] = "Shared";
        SkeletalMeshPose pose;
        pose.asset = &mesh;
        pose.modelTransforms = {glm::translate(glm::mat4(1.f), glm::vec3(1.f, 0.f, 0.f)) *
                                glm::rotate(glm::mat4(1.f), glm::radians(90.f), glm::vec3(0.f, 1.f, 0.f))};
        pose.animationTransforms = {glm::mat4(1.f)};
        pose.sectionMotionWeights = {{0, 0.f}, {1, .5f}};
        Check(pose.UpdateBoneInputs(owner, true), "Failed to bind mixed primitive vectors");
        const auto& half = pose.PrimitiveVectorsForSection(1);
        Check(half.size() == 2 && std::abs(glm::length(half[0].second) - 1.f) < 1.e-6f &&
              std::abs(half[0].second.y - std::sin(glm::radians(22.5f))) < 1.e-6f &&
              half[1].second == glm::vec4(.5f, 0.f, 0.f, 1.f) &&
              pose.PrimitiveVectorsForSection(0)[1].second.x == 0.f &&
              pose.PrimitiveVectorsForSection(2)[1].second.x == 1.f,
              "Section mix did not reach the shader's position and rotation bindings");
        pose.sectionTransforms[1] = {glm::translate(glm::mat4(1.f), glm::vec3(0.f, 2.f, 0.f))};
        pose.sectionTransforms[3] = pose.sectionTransforms[1];
        Check(pose.UpdateBoneInputs(owner, true) &&
              pose.PrimitiveVectorsForSection(1)[1].second == glm::vec4(0.f, 1.f, 0.f, 1.f) &&
              pose.PrimitiveVectorsForSection(3)[1].second == glm::vec4(0.f, 2.f, 0.f, 1.f) &&
              pose.PrimitiveVectorsForSection(2)[1].second.x == 1.f,
              "Local primitive vectors were lost or blended with another section");
        pose.sectionTransforms.clear();
        pose.sectionMotionWeights.clear();
        Check(pose.UpdateBoneInputs(owner, true) && pose.sectionPrimitiveVectors.empty(),
              "Restoring full physics left stale shader inputs");
    }

    void TestHairAndLevels(Fixture& f)
    {
        const auto& root = f.content;
        World& world = f.world;
        auto& registry = world.GetEntityRegistry();
        const auto weightShift = f.LoadClip("Animations/WeightShift");
        f.LoadClip("Animations/Wave");
        std::string error;
        if (!world.OpenMap(root / "Scenes/MotionStudy.map", root, &error)) { throw std::runtime_error(error); }
        const auto a = registry.GetEntities().at(0), b = registry.GetEntities().at(1);
        Check(f.Rig(a).animationClip == weightShift && !f.Rig(a).secondaryMotion.enabled, "Unexpected MotionStudy setup");
        const auto control = f.Add(weightShift, false);
        f.Enable(a);
        f.Enable(b);
        f.Rig(a).secondaryMotion.debug = true;
        f.Rig(b).secondaryMotion.debug = true;
        Tick(world, 22);
        Check(Debug(world, a).activeChains > 0 && !Debug(world, a).segments.empty(), "No hair chains or collision display");
        const auto first = f.Index("左髮1"), tip = f.Index("左髮14");
        const auto pose = ReadPose(world, a);
        const auto& base = ReadPose(world, control);
        Check(Debug(world, a).skirtColumns == 16 && Debug(world, a).skirtIterations == 5, "No near skirt network");
        const auto worldA = registry.GetWorldTransform(a);
        contacts << std::setprecision(9);
        float skirtPeak = 0.f;
        for (unsigned row = 0; row < 5; ++row)
        {
            for (unsigned column = 0; column < 16; ++column)
            {
                const auto id = f.Index("スカート_" + std::to_string(row) + "_" + std::to_string(column));
                const float delta = glm::distance(pose[id][3], base[id][3]);
                if (row == 0) { Check(delta < 1.e-5f, "Skirt moved its waist pin"); continue; }
                skirtPeak = (std::max)(skirtPeak, delta);
                const auto v = worldA * pose[id][3];
                contacts << "p " << v.x << ' ' << v.y << ' ' << v.z << ' ' << f.Rig(a).secondaryMotion.skirt.limits.y << '\n';
            }
        }
        Check(skirtPeak > .0001f && skirtPeak < .20f, "Invalid skirt response");
        for (const auto& c : Debug(world, b).segments)
        {
            if (c.radius <= 0.f) { continue; }
            contacts << "c " << c.a.x << ' ' << c.a.y << ' ' << c.a.z << ' '
                     << c.b.x << ' ' << c.b.y << ' ' << c.b.z << ' ' << c.radius << '\n';
        }
        report << "MotionStudy frame 22: largest skirt node delta " << skirtPeak * 1000.f << " mm\n";
        const float moved = glm::distance(glm::vec3(pose[tip][3]), glm::vec3(base[tip][3]));
        Check(moved > .0001f, "Animated hair has not moved");
        const size_t parent = f.Mesh().skin->skeleton.bones[first].parent;
        Check(std::abs(glm::distance(pose[first][3], pose[parent][3]) -
                       glm::distance(base[first][3], base[parent][3])) < .00001f, "Changed hair length");
        const auto steps = Debug(world, a).steps;
        PrimitiveSceneProxy preview{};
        Check(world.BuildMeshPreviewProxy(a, preview) && !preview.meshBatches.empty(), "Missing mesh preview");
        WorldRayHit hit;
        world.RaycastMeshes({0.f, .9f, 2.f}, {0, 0, -1}, 10.f, hit);
        world.SyncScene();
        Check(ReadPose(world, a) == pose && Debug(world, a).steps == steps, "Preview, sync or picking advanced simulation");
        const auto& mesh = f.Mesh();
        const auto& physics = *world.GetSkeletonPose(a).vertices;
        const auto& cleanHair = *world.GetSkeletonPose(control).vertices;
        std::uint32_t hairSection = 0;
        for (; hairSection < mesh.sections.size(); ++hairSection)
        {
            const auto& section = mesh.sections[hairSection];
            if (section.outlineOnly || !f.Rig(a).IsVisibleSection(mesh, hairSection, f.Rig(a).FindSectionOverride(mesh, hairSection)))
            { continue; }
            bool movedHair = false;
            for (auto v = section.firstVertex; v < section.firstVertex + section.vertexCount && !movedHair; ++v)
            {
                if (glm::distance(physics[v].position, cleanHair[v].position) <= 1.e-6f) { continue; }
                const auto& influence = mesh.skin->influences[v];
                for (int j = 0; j < 4; ++j)
                {
                    if (influence.weights[j] > 0.f && mesh.info.boneNames[influence.joints[j]].find("髮") != std::string::npos)
                    { movedHair = true; break; }
                }
            }
            if (movedHair) { break; }
        }
        Check(hairSection < mesh.sections.size(), "No physically deformed hair render section");
        const auto* profile = world.GetSectionPhysicsProfile(a);
        Check(profile && profile->groups.size() == mesh.sections.size() &&
              (profile->groups[hairSection] & SectionPhysicsProfile::Hair),
              "Inspector did not resolve the actual skinned hair section");
        CheckSectionOverride(f, a, control, hairSection);
        auto& local = f.Rig(a).sectionPhysics[hairSection].settings;
        local = f.Rig(a).secondaryMotion;
        local.enabled = false;
        const auto& range = mesh.sections[hairSection];
        const auto* off = world.GetSkeletonPose(a).vertices;
        Check(std::equal(off->begin() + range.firstVertex, off->begin() + range.firstVertex + range.vertexCount,
                         cleanHair.begin() + range.firstVertex, SameVertex) && !world.GetSecondaryMotionDebug(a, hairSection),
              "Disabled local hair inherited the shared simulation");
        f.Rig(a).sectionPhysics.clear();
        world.GetSkeletonPose(a);
        const auto follower = f.Add("", false);
        f.Rig(follower).followParentPose = true;
        f.Rig(follower).sectionMotionWeights[hairSection] = .5f;
        Check(registry.SetParent(follower, a) && world.GetPoseSource(follower) == a, "No section mix pose source");
        const auto& hair = mesh.sections[hairSection];
        const auto& followed = *world.GetSkeletonPose(follower).vertices;
        for (auto v = hair.firstVertex; v < hair.firstVertex + hair.vertexCount; ++v)
        {
            Check(glm::distance(followed[v].position, glm::mix(cleanHair[v].position, physics[v].position, .5f)) < 1.e-6f,
                  "Follower did not use its own section weight");
        }
        Check(registry.DestroyEntity(follower), "Cannot remove weight test follower");
        world.SetAnimationPlaying(a, false);
        Tick(world, 3);
        Check(ReadPose(world, a) == pose && Debug(world, b).steps > steps, "Pausing one entity affected another");
        for (bool draw : {false, true})
        {
            f.Rig(a).secondaryMotion.debug = draw;
            Check(ReadPose(world, a) == pose && Debug(world, a).steps == steps, "Debug toggle invalidated a paused pose");
            Tick(world, 1);
            Check(ReadPose(world, a) == pose && Debug(world, a).steps == steps, "Debug toggle restarted a paused rig");
        }
        world.SetAnimationTime(a, .25f);
        world.SetAnimationTime(control, .25f);
        Check(ReadPose(world, a) == ReadPose(world, control), "Seek kept a previous hair pose");
        world.SetAnimationPlaying(a, true);
        Tick(world, 14);
        Check(ReadPose(world, a) != ReadPose(world, control), "Simulation did not resume");
        world.Tick(.3f);
        Check(ReadPose(world, a) == ReadPose(world, control), "A long frame left residual motion");
        Tick(world, 12);
        world.SetAnimationTime(a, .02f);
        world.SetAnimationTime(control, .02f);
        Check(ReadPose(world, a) == ReadPose(world, control), "Reverse seek retained motion");
        Tick(world, 12);
        registry.TryGet<TransformComponent>(a)->position.x += 3.f;
        Tick(world, 1);
        Check(ReadPose(world, a) == ReadPose(world, control), "Teleport retained motion");
        Tick(world, 12);
        Check(ReadPose(world, a) != ReadPose(world, control), "Teleport disabled subsequent simulation");
        for (int i = 0; i < 12; ++i)
        {
            const auto start = Debug(world, a).steps;
            Tick(world, 1, 24);
            Check(Debug(world, a).steps == start + 4, "24 fps frame did not use four substeps");
        }
        Check(ReadPose(world, a) != ReadPose(world, control), "Motion stopped at 24 fps");
        f.Rig(a).secondaryMotion.enabled = false;
        Check(ReadPose(world, a) == ReadPose(world, control), "Disable did not restore the animation");
        f.Rig(a).secondaryMotion.asset = "Characters/Feisi/Feisi-Skeletal.secondarymotion";
        f.Rig(a).secondaryMotion.enabled = true;
        Tick(world, 2);
        const auto& invalid = Debug(world, a);
        Check(!invalid.groups.empty() && !invalid.activeChains && !invalid.activeSprings &&
              ReadPose(world, a) == ReadPose(world, control), "Incompatible preset did not fall back to animation");

        world.NewMap();
        Check(!world.GetSecondaryMotionDebug(b), "Motion survived map replacement");
        const auto anchor = registry.CreateEntity("Moving parent");
        const auto child = f.Add("", true);
        Check(registry.SetParent(child, anchor), "Parenting failed");
        const auto rest = ReadPose(world, child);
        world.Tick(0.f);
        Check(ReadPose(world, child) == rest, "Zero delta changed the reference pose");
        Tick(world, 2);
        const size_t head = f.Index("頭");
        // Hair settles under the preset's downward force even when the head is stationary.
        const auto& stationary = ReadPose(world, child);
        Check(stationary[head] == rest[head] && glm::distance(stationary[tip][3], rest[tip][3]) < .005f,
              "Unanimated hair displaced its anchor or exceeded the settling range");
        f.Rig(child).boneRotations["頭"] = {0.f, 12.f, 0.f};
        const auto edited = ReadPose(world, child);
        Tick(world, 4);
        const auto& response = ReadPose(world, child);
        Check(edited[head] != rest[head] && response[head] == edited[head] &&
              glm::distance(response[tip][3], edited[tip][3]) > .0005f, "Hair did not respond to a manual head rotation");
        f.Rig(child).boneRotations.clear();
        world.ResetSecondaryMotion(child);
        Tick(world, 2);
        registry.TryGet<TransformComponent>(anchor)->position.x += .05f;
        Tick(world, 3);
        Check(ReadPose(world, child) != rest, "An unanimated mesh ignored parent motion");
        world.ResetSecondaryMotion(child);
        Check(ReadPose(world, child) == rest, "Reset left a simulated pose without a player");
        Tick(world, 8);
        f.LoadMesh(f.key, true);
        Check(ReadPose(world, child) == rest, "A mesh reload retained the old simulation");
        Tick(world, 8);
        Check(registry.DestroyEntity(child), "Cannot remove moving character");
        Tick(world, 1);
        Check(!world.GetSecondaryMotionDebug(child), "Deleted entity retained physics");

        LevelStreaming entry;
        entry.map = "Scenes/MotionStudy.map";
        entry.loaded = entry.visible = true;
        if (!world.AddStreamingLevel(entry, root, &error)) { throw std::runtime_error(error); }
        const auto id = world.GetStreamingLevels().front().id;
        const auto actor = world.GetLevel(id)->GetEntities().front();
        f.Enable(actor);
        Tick(world, 10);
        const auto before = ReadPose(world, actor);
        Check(world.SetLevelVisible(id, false, &error), "Cannot hide level");
        Tick(world, 6);
        Check(before == ReadPose(world, actor), "Hidden level kept moving");
        Check(world.SetLevelVisible(id, true, &error), "Cannot show level");
        Tick(world, 3);
        Check(world.UnloadStreamLevel(id, &error) && !world.GetSecondaryMotionDebug(actor), "Unload retained physics");
        Check(world.LoadStreamLevel(id, root, &error), "Reload failed");
        const auto reloaded = world.GetLevel(id)->GetEntities().front();
        Check(!f.Rig(reloaded).secondaryMotion.enabled && world.GetAnimationTime(reloaded) == 0.f, "Level carried stale state");
        report << "MotionStudy: tip delta " << moved * 1000.f
               << " mm, independent playback, preview, paused debug, long frame, seek, teleport,"
                  " 24 fps (12 x 4 steps), invalid preset, reload and streaming OK\n";
    }

    void TestAttachments(Fixture& f, const std::string& action, const std::vector<std::string>& followers,
                         const std::string& weapon = {}, const std::string& weaponAction = {})
    {
        auto& world = f.world;
        world.NewMap();
        auto& registry = world.GetEntityRegistry();
        const auto character = f.Add(f.LoadClip(action), true);
        auto& motion = f.Rig(character).secondaryMotion;
        motion.hair.mode = motion.chest.mode = motion.thigh.mode = MotionMode::Replace;
        std::vector<SceneEntity> layers;
        for (const auto& file : followers)
        {
            f.LoadMesh(file);
            const auto id = f.Add("", false);
            f.Rig(id).SetModel(file);
            f.Rig(id).followParentPose = true;
            Check(registry.SetParent(id, character) && world.GetPoseSource(id) == character, "Follower lost source");
            layers.push_back(id);
        }
        SceneEntity independent = NullSceneEntity;
        if (!weapon.empty())
        {
            f.LoadMesh(weapon);
            independent = f.Add(f.LoadClip(weaponAction), false);
            f.Rig(independent).SetModel(weapon);
            Check(registry.SetParent(independent, character), "Cannot attach weapon");
        }
        Tick(world, 15);
        const auto& debug = Debug(world, character);
        Check(debug.activeChains && debug.activeSprings, f.key + " missing hair or spring bindings");
        const auto& pose = ReadPose(world, character);
        for (const auto layer : layers)
        {
            Check(ReadPose(world, layer) == pose, "Attachment did not inherit secondary motion");
            Check(registry.SetParent(layer, NullSceneEntity) && world.GetPoseSource(layer) == layer, "Unable to detach");
            Check(ReadPose(world, layer) != pose, "Detached layer retained the parent pose");
        }
        if (independent != NullSceneEntity)
        {
            Check(world.GetPoseSource(independent) == independent && world.GetAnimationTime(independent) > .2f &&
                  !world.GetSecondaryMotionDebug(independent), "A separately animated weapon was overridden");
        }
        report << f.key << " active chains=" << debug.activeChains << " springs=" << debug.activeSprings
                  << " follower layers=" << layers.size() << '\n';
    }

    // Compare nearby points of adjoining surfaces, not unrelated material-wide weight averages.
    // Only Feisi is sampled here: it has four-weight linear skinning and no SDEF or facial morphs.
    using Pairs = std::vector<std::pair<size_t, size_t>>;
    Pairs NearbyVertices(const MeshAsset& mesh, const std::string& clothing, const std::string& prefix)
    {
        const auto& skin = *mesh.skin;
        const auto collect = [&](const std::string& slot) {
            std::map<std::array<float, 3>, size_t> unique;
            for (size_t s = 0; s < mesh.sections.size(); ++s)
            {
                if (mesh.info.slots[mesh.info.sectionSlots[s]].name != slot) { continue; }
                const auto& section = mesh.sections[s];
                for (size_t v = section.firstVertex; v < section.firstVertex + section.vertexCount; ++v)
                {
                    const auto& w = skin.influences[v];
                    for (int j = 0; j < 4; ++j)
                    {
                        if (w.weights[j] > 0.f && mesh.info.boneNames[w.joints[j]].find(prefix) == 0)
                        {
                            const auto& p = skin.bindVertices[v].position;
                            unique[{p.x, p.y, p.z}] = v;
                            break;
                        }
                    }
                }
            }
            return unique;
        };
        const auto cloth = collect(clothing);
        Pairs pairs;
        for (const auto& a : collect("Skin"))
        {
            float best = .003f;
            auto index = size_t(-1);
            for (const auto& b : cloth)
            {
                const float d = glm::distance(skin.bindVertices[a.second].position, skin.bindVertices[b.second].position);
                if (d < best) { best = d; index = b.second; }
            }
            if (index != size_t(-1)) { pairs.emplace_back(a.second, index); }
        }
        Check(!pairs.empty(), "No near-surface samples for " + clothing);
        return pairs;
    }

    float SeamDrift(const MeshSkinning& skin, const Pairs& pairs, const Pose& simulated, const Pose& base)
    {
        const auto delta = [&](size_t vertex) {
            const auto& w = skin.influences[vertex];
            const glm::vec4 p(skin.bindVertices[vertex].position, 1.f);
            glm::vec3 displacement(0.f);
            for (int k = 0; k < 4; ++k)
            {
                if (w.weights[k] == 0.f) { continue; }
                const auto bone = w.joints[k];
                const auto local = skin.skeleton.bones[bone].inverseBind * p;
                displacement += glm::vec3((simulated[bone] - base[bone]) * local) * w.weights[k];
            }
            return displacement;
        };
        float peak = 0.f;
        for (const auto& [a, b] : pairs) { peak = (std::max)(peak, glm::distance(delta(a), delta(b))); }
        return peak;
    }

    const std::string feisiDir = "Characters/Feisi/Animations/";

    void TestPresetOverrides(Fixture& f)
    {
        f.world.NewMap();
        const auto key = f.LoadClip(feisiDir + "Walk");
        const auto actor = f.Add(key, false);
        const auto* clip = f.world.GetBoundAnimation(actor);
        Check(clip, "Cannot bind Walk for overrides");
        MeshAsset mesh;
        mesh.info.skeletonAsset = f.Mesh().info.skeletonAsset;
        mesh.skin = std::make_unique<MeshSkinning>();
        mesh.skin->skeleton = f.Mesh().skin->skeleton;
        mesh.contentRoot = fs::canonical(fs::temp_directory_path()) /
            ("MikuMotion" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        Check(fs::create_directory(mesh.contentRoot), "Cannot create a temporary preset directory");
        struct Temporary
        {
            fs::path dir;
            ~Temporary()
            {
                std::error_code ec;
                fs::remove(dir / "test.secondarymotion", ec);
                fs::remove(dir, ec);
            }
        } cleanup{mesh.contentRoot};
        SecondaryMotionSettings settings;
        settings.enabled = true;
        settings.asset = "test.secondarymotion";
        std::ofstream file(mesh.contentRoot / settings.asset);
        file << R"({
            "version": 1, "skeleton": "Characters/Feisi/Client/Default/Feisi.skeleton",
            "clips": [{"clip":"Characters/Feisi/Animations/Walk.anim","hair":"Replace"}],
            "chains": [
                {"joints":["dyn_hair_back_d_01_l","dyn_hair_back_d_02_l"]},
                {"joints":["dyn_hair_back_d_01_l","dyn_hair_back_d_02_l"]},
                {"joints":["dyn_hair_back_d_01_r","dyn_hair_back_d_03_r"]},
                {"joints":["missing","root"]},
                {"joints":["dyn_hair_back_d_01_r","dyn_hair_back_d_02_r"],"weight":1.2}
            ]
        })";
        file.close();
        Check(bool(file), "Cannot write the temporary preset");
        SecondaryMotionBinding binding;
        SecondaryMotionDebug debug;
        binding.Load(mesh, settings, key, clip, debug);
        Check(debug.activeChains == 1 && binding.replaced.size() == 2 && debug.groups.size() == 5 &&
              debug.groups[1].find("duplicate") != std::string::npos && debug.groups[2].find("broken") != std::string::npos &&
              debug.groups[3].find("unknown") != std::string::npos && debug.groups[4].find("tuning") != std::string::npos,
              "Invalid groups affected the valid per-clip override");
        settings.hair.mode = MotionMode::Animation;
        binding.Load(mesh, settings, key, clip, debug);
        Check(!debug.activeChains && binding.replaced.empty(), "Clip override ignored the explicit animation mode");
        report << "Per-clip override, manual priority and invalid group isolation OK\n";
    }

    void TestModesAndClothing(Fixture& f)
    {
        auto& world = f.world;
        world.NewMap();
        const auto& mesh = f.Mesh();
        const auto dress = NearbyVertices(mesh, "Dress", "breast_");
        const auto socks = NearbyVertices(mesh, "Stockings", "dyn_body_thigh");
        const auto outfit = NearbyVertices(mesh, "SkirtShoes", "dyn_body_thigh");
        float dressPeak = 0.f, socksPeak = 0.f, outfitPeak = 0.f;
        const auto driven = f.Add("", true), control = f.Add("", false);
        auto& settings = f.Rig(driven).secondaryMotion;
        settings.debug = true;
        const auto chest = f.Index("breast_01_l"), thigh = f.Index("dyn_body_thigh01_l");
        const std::string prefix = "Library/Explore/Strafe/AN_Faessy_N_M_";
        const std::string move = "Library/Explore/Move/AN_Faessy_N_M_";
        for (const auto& action : std::vector<std::string>{"Idle", "Walk", "Idle", prefix + "ObserveSIP",
                                                           prefix + "CaptureSIP", "Run", "Attack", move + "RunStart_F",
                                                           move + "RunPivot_L", move + "RunStop_F_LU", move + "HeavyLand"})
        {
            const bool authored = action == "Walk" || action == "Run" || action == "Attack" ||
                                  (action.find(move) == 0 && action != move + "HeavyLand");
            f.Rig(control).animationClip = f.Rig(driven).animationClip = f.LoadClip(feisiDir + action);
            float deltaChest = 0.f, deltaThigh = 0.f;
            const auto* clip = world.GetBoundAnimation(driven);
            Check(clip, "Cannot bind " + action);
            const int frames = static_cast<int>(clip->Duration() * 60.f);
            for (int frame = 1; frame < frames; ++frame)
            {
                Tick(world, 1);
                if (frame % 6 != 0) { continue; }
                const auto& debug = Debug(world, driven);
                Check(debug.activeSprings == (authored ? 2 : 4), "Auto mask mismatch for " + action);
                for (const auto& p : debug.points)
                { Check(glm::distance(p.anchor, p.solved) <= p.limit + 1.e-5f, "Tissue limit exceeded"); }
                const auto& pose = ReadPose(world, driven);
                const auto& base = ReadPose(world, control);
                for (const std::string name : {"pelvis", "spine_03", "thigh_l", "thigh_r", "calf_l", "calf_r", "foot_l", "foot_r"})
                {
                    const size_t bone = f.Index(name);
                    Check(pose[bone] == base[bone], "Secondary motion moved " + name);
                }
                if (authored)
                {
                    for (const std::string name : {"breast_01_l", "breast_02_l", "breast_01_r", "breast_02_r"})
                    {
                        const size_t bone = f.Index(name);
                        Check(pose[bone] == base[bone], "Auto changed authored chest motion");
                    }
                }
                deltaChest = (std::max)(deltaChest, glm::distance(pose[chest][3], base[chest][3]));
                deltaThigh = (std::max)(deltaThigh, glm::distance(pose[thigh][3], base[thigh][3]));
                dressPeak = (std::max)(dressPeak, SeamDrift(*mesh.skin, dress, pose, base));
                socksPeak = (std::max)(socksPeak, SeamDrift(*mesh.skin, socks, pose, base));
                outfitPeak = (std::max)(outfitPeak, SeamDrift(*mesh.skin, outfit, pose, base));
            }
            Check(deltaChest <= .01001f && deltaThigh <= .00501f && deltaThigh > 0.f, "Soft tissue out of range for " + action);
            if (!authored) { Check(deltaChest > 0.f, "No chest response for " + action); }
            report << action << " Auto left chest/thigh peak delta (mm, 10 Hz samples) "
                      << deltaChest * 1000.f << " / " << deltaThigh * 1000.f << '\n';
        }
        report << "Skin near-point differential (mm), Dress=" << dressPeak * 1000.f << " (" << dress.size()
                  << "), Stockings=" << socksPeak * 1000.f << " (" << socks.size() << "), SkirtShoes="
                  << outfitPeak * 1000.f << " (" << outfit.size() << ")\n";
        Check(dressPeak < .001f && socksPeak < .001f && outfitPeak < .001f, "Excessive differential at near seams");

        f.Rig(control).animationClip = f.Rig(driven).animationClip = f.LoadClip(feisiDir + "Walk");
        settings.chest.mode = MotionMode::Replace;
        Tick(world, 20);
        Check(Debug(world, driven).activeSprings == 4 &&
              ReadPose(world, driven)[chest] != ReadPose(world, control)[chest], "Replace did not take over the chest");
        settings.chest.mode = MotionMode::Blend;
        settings.chest.weight = .5f;
        Tick(world, 14);
        Check(glm::distance(ReadPose(world, driven)[chest][3], ReadPose(world, control)[chest][3]) <= .00501f,
              "Blended spring exceeded its weighted limit");
        settings.hair.mode = settings.chest.mode = settings.thigh.mode = MotionMode::Animation;
        Tick(world, 4);
        Check(ReadPose(world, driven) == ReadPose(world, control), "Animation mode must preserve every bone");
    }

    void TestFrameRates(Fixture& f)
    {
        World& world = f.world;
        const auto clip = f.LoadClip(feisiDir + "Run");
        const auto chest = f.Index("breast_01_l"), thigh = f.Index("dyn_body_thigh01_l");
        std::vector<glm::vec3> reference;
        for (int fps : {120, 60, 30})
        {
            world.NewMap();
            const auto actor = f.Add(clip, true);
            auto& settings = f.Rig(actor).secondaryMotion;
            settings.hair.mode = settings.chest.mode = MotionMode::Replace;
            settings.debug = true;
            float peakChest = 0.f, peakThigh = 0.f;
            std::vector<glm::vec3> samples;
            // 18 identical sample times before the first loop of Run. Read actual published
            // poses, including any fade-in, not only the internal solver particles.
            for (int i = 0; i < 18; ++i)
            {
                Tick(world, fps / 30, fps);
                const auto& pose = ReadPose(world, actor);
                const auto& debug = Debug(world, actor);
                Check(debug.points.size() == 4 && debug.activeChains > 0, "Incomplete replacement rig");
                for (const auto index : {chest, thigh})
                {
                    const auto& joint = f.Mesh().skin->skeleton.bones[index];
                    const auto bind = pose[joint.parent] * joint.localBind;
                    const glm::vec3 delta = pose[index][3] - bind[3];
                    auto& peak = index == chest ? peakChest : peakThigh;
                    if (i >= 6) { peak = (std::max)(peak, glm::length(delta)); }
                    samples.push_back(glm::vec3(pose[index][3]));
                }
                for (const auto& segment : debug.segments)
                { if (segment.radius == 0.f) { samples.push_back(segment.b); } }
            }
            Check(peakChest > .0001f && peakChest < .0101f && peakThigh > .0001f && peakThigh < .0051f,
                  "Replace did not produce bounded chest and thigh movement");
            if (fps == 120) { reference = samples; }
            Check(reference.size() == samples.size(), "Hair samples varied with frame rate");
            float error = 0.f;
            for (size_t i = 0; i < reference.size(); ++i)
            { error = (std::max)(error, glm::distance(samples[i], reference[i])); }
            report << "Run " << fps << " fps, fixed steps=" << Debug(world, actor).steps
                      << " peak left chest/thigh (mm)=" << 1000.f * peakChest << '/' << 1000.f * peakThigh
                      << " max bone/chain difference from 120 fps (mm)=" << 1000.f * error << '\n';
            Check(error < .002f, "Same-time motion differs by over 2 mm from 120 fps");
        }
    }

    void TestSettling(Fixture& f)
    {
        // Move an unanimated rig at 1 m/s and stop. Gravity can shift the hair's equilibrium
        // away from the bind pose, so use its position after a two-second hold as the target.
        const std::array<size_t, 3> indices{ f.Index("breast_01_l"), f.Index("dyn_body_thigh01_l"),
                                            f.Index("dyn_hair_back_d_08_l_end") };
        using Sample = std::array<glm::vec3, 3>;
        World& world = f.world;
        std::array<float, 3> reference{};
        for (int fps : {120, 60, 30})
        {
            world.NewMap();
            const auto actor = f.Add("", true);
            auto& position = world.GetEntityRegistry().TryGet<TransformComponent>(actor)->position;
            const auto rest = ReadPose(world, actor);
            Tick(world, fps / 2, fps);
            for (int i = 1; i <= fps / 2; ++i)
            {
                position.x = float(i) / fps;
                Tick(world, 1, fps);
            }
            std::vector<Sample> afterStop(2 * fps);
            for (auto& sample : afterStop)
            {
                Tick(world, 1, fps);
                const auto& pose = ReadPose(world, actor);
                for (size_t i = 0; i < indices.size(); ++i) { sample[i] = glm::vec3(pose[indices[i]][3]); }
            }
            std::array<float, 3> settled{};
            for (size_t i = 0; i < indices.size(); ++i)
            {
                const glm::vec3 target = i == 2 ? afterStop.back()[i] : glm::vec3(rest[indices[i]][3]);
                // Use the first frame after the final excursion, not the first zero crossing.
                for (size_t j = 0; j < afterStop.size(); ++j)
                {
                    if (glm::distance(afterStop[j][i], target) > .0001f) { settled[i] = float(j + 2) / fps; }
                }
            }
            report << "Stop " << fps << " fps, time to stay within 0.1 mm (left chest/thigh/hair tip, ms)="
                   << 1000.f * settled[0] << '/' << 1000.f * settled[1] << '/' << 1000.f * settled[2] << '\n';
            if (fps == 120) { reference = settled; }
            for (size_t i = 0; i < indices.size(); ++i)
            {
                Check(settled[i] > 0.f && settled[i] < 1.6f, "Missing stop response or failed to settle");
                Check(std::abs(settled[i] - reference[i]) <= .067f, "Settling differed by over two 30 fps frames");
            }
        }
    }

    void TestQuality(Fixture& f)
    {
        auto& world = f.world;
        world.NewMap();
        const auto clip = f.LoadClip("Animations/WeightShift");
        const auto actor = f.Add(clip, true);
        const auto control = f.Add(clip, false);
        world.SetMotionView(glm::vec3(0, 0, 3));
        Tick(world, 15);
        const auto& debug = Debug(world, actor);
        Check(debug.quality == MotionQuality::Near && debug.simulatedChains == 10 &&
              debug.skirtIterations == 5, "Unexpected near quality");
        world.SetMotionView(glm::vec3(0, 0, 7));
        Tick(world, 2);
        Check(debug.nearBlend > 0 && debug.nearBlend < 1, "Skipped detail fade");
        Tick(world, 10);
        Check(debug.quality == MotionQuality::Medium && debug.simulatedChains == 5 &&
              debug.skirtIterations == 2, "Unexpected medium quality");
        world.SetMotionView(glm::vec3(0, 0, 4.8f));
        Tick(world, 1);
        Check(debug.quality == MotionQuality::Medium, "No quality hysteresis");
        world.SetMotionView(glm::vec3(0, 0, 14));
        Tick(world, 2);
        Check(debug.blend > 0 && debug.blend < 1, "Skipped motion fade");
        Tick(world, 9);
        const auto steps = debug.steps;
        Tick(world, 10);
        Check(!debug.simulatedChains && !debug.skirtIterations && steps == debug.steps &&
              ReadPose(world, actor) == ReadPose(world, control), "Far character did not return to animation");
        f.Rig(actor).secondaryMotion.quality = MotionQuality::Near;
        Tick(world, 15);
        Check(debug.steps > steps && debug.simulatedChains == 10 && debug.blend == 1.f &&
              ReadPose(world, actor) != ReadPose(world, control), "Forced near quality did not resume");
        world.SetMotionView(std::nullopt);
        report << "Auto quality: hair 10/5/0, skirt 5/2/0 iterations, hysteresis, fades and manual override OK\n";
    }

    // Retain the original skirt-joint and train proxy regression on the shipping
    // clip. TestGarment exercises the dense pipeline selected by the scene.
    void TestJumpStudy(Fixture& f, std::ostream* samples = nullptr, const MotionSolver* comparison = nullptr)
    {
        EntityRegistry map;
        std::string error;
        Check(LoadMap(f.content / "Scenes/JumpStudy.map", map, &error, f.content), "Read JumpStudy: " + error);
        const SkeletalMeshComponent* body = nullptr;
        for (auto id : map.GetEntities())
        {
            const auto* mesh = map.TryGet<SkeletalMeshComponent>(id);
            if (mesh && mesh->asset == f.key) { body = mesh; break; }
        }
        Check(body && body->animationClip == "Characters/Cinderella/Animations/JumpStudy.anim" &&
              body->secondaryMotion.enabled && body->secondaryMotion.train.enabled, "JumpStudy body or train missing");
        const auto clip = f.LoadClip("Characters/Cinderella/Animations/JumpStudy");
        const bool singleRate = comparison && samples;
        const auto inner = f.Index("chest_1_l"), tip = f.Index("chest_2_l"), thigh = f.Index("dyn_body_thigh02_bck_l");
        const auto front = f.Index("dyn_skirt2_01_f"), hem = f.Index("dyn_skirt2_02_f");
        const auto& bones = f.Mesh().skin->skeleton.bones;
        const auto bindPoint = [&](const Pose& pose, size_t bone) {
            return glm::vec3((pose[bones[bone].parent] * bones[bone].localBind)[3]);
        };
        auto& world = f.world;
        std::array<glm::vec3, 64> reference{};
        if (samples) { *samples << "frame,tip_y_mm,inner_y_mm,right_y_mm,thigh_mm,train_peak_mm,front_mm,swing_deg,tet_error,contacts,solve_ms\n"; }
        for (int fps : {120, 60, 30})
        {
            if (singleRate && fps != 60) { continue; }
            world.NewMap();
            const auto active = f.Add(clip, true), control = f.Add(clip, true);
            auto& settings = f.Rig(active).secondaryMotion;
            settings = body->secondaryMotion;
            settings.garment = GarmentMode::Proxy;
            // Replay the original helper cage with its original material.
            // The level now uses a different material for fitted volumes.
            // TestTissueLayers runs the actual level settings and render draws.
            settings.fittedTissue = settings.chainDynamics = false;
            settings.chest = {true, MotionMode::Auto, 1.f, 4.2f, .16f, .82f, {.024f, .010f, .014f}};
            settings.thigh = {true, MotionMode::Auto, 1.f, 5.2f, .36f, .95f, {.004f, .018f, .018f}};
            settings.solver = comparison ? *comparison : MotionSolver::XPBD;
            f.Rig(control).secondaryMotion = settings;
            settings.debug = true;
            f.Rig(control).secondaryMotion.train.enabled = false;
            float down = 0.f, up = 0.f, second = 0.f, rebound = 0.f, tail = 0.f;
            float layer = 0.f, train = 0.f, legPeak = 0.f, errorMm = 0.f;
            float frontPeak = 0.f, swingPeak = 0.f;
            float volumeError = 0.f;
            size_t contacts = 0;
            for (int frame = 1; frame <= 128; ++frame)
            {
                if (fps == 30 && (frame & 1)) { continue; }
                Tick(world, fps == 120 ? 2 : 1, fps);
                const auto& debug = Debug(world, active);
                Check(debug.tissueTets == (settings.solver == MotionSolver::Legacy ? 0u : 288u),
                      "Missing tissue elements or invalid cage");
                volumeError = (std::max)(volumeError, debug.tissueVolumeError);
                contacts += debug.tissueContacts;
                Check(debug.points.size() == 4 && debug.trainNodes && debug.simulatedChains && debug.skirtColumns == 9,
                      "JumpStudy missing active motion");
                const auto& pose = ReadPose(world, active);
                const glm::vec3 rootDelta = glm::vec3(pose[inner][3]) - bindPoint(pose, inner);
                const glm::mat4 restInner = pose[bones[inner].parent] * bones[inner].localBind;
                const glm::vec3 outerDelta = glm::vec3(pose[tip][3]) - glm::vec3((restInner * bones[tip].localBind)[3]);
                const glm::mat4 restFront = pose[bones[front].parent] * bones[front].localBind;
                const float flare = 1000.f * glm::distance(glm::vec3(pose[hem][3]),
                                                          glm::vec3((restFront * bones[hem].localBind)[3]));
                const auto swing = glm::inverse(glm::mat3(restInner)) * glm::mat3(pose[inner]);
                const float angle = glm::degrees(glm::angle(glm::normalize(glm::quat_cast(swing))));
                Check(std::isfinite(angle) && angle < 10.01f && std::isfinite(flare), "Invalid swing on jump");
                frontPeak = (std::max)(frontPeak, flare);
                swingPeak = (std::max)(swingPeak, angle);
                const glm::vec3 legDelta = glm::vec3(pose[thigh][3]) - bindPoint(pose, thigh);
                const auto& left = debug.points[0];
                const auto& right = debug.points[1];
                Check(!left.thigh && left.side == -1 && right.side == 1 && debug.points[2].thigh && debug.points[3].side == 1,
                      "Incorrect response plot channel");
                Check(glm::distance(outerDelta, (left.solved - left.anchor) * debug.blend) < .0001f,
                      "Child inherited the parent offset twice or debug position diverged");
                const float y = outerDelta.y * 1000.f;
                const float leg = glm::length(legDelta) * 1000.f;
                legPeak = (std::max)(legPeak, leg);
                layer = (std::max)(layer, glm::length(outerDelta - rootDelta) * 1000.f);
                if (frame >= 59 && frame < 80) { down = (std::min)(down, y); }
                if (frame >= 80 && frame < 101) { up = (std::max)(up, y); }
                if (frame >= 101) { second = (std::min)(second, y); }
                if (frame >= 109 && frame < 119) { rebound = (std::max)(rebound, y); }
                if (frame >= 119) { tail = (std::max)(tail, std::abs(y)); }
                if (!singleRate && frame % 2 == 0)
                {
                    const auto i = frame / 2 - 1;
                    const glm::vec3 point(y, rootDelta.y * 1000.f, leg);
                    if (fps == 120) { reference[i] = point; }
                    errorMm = (std::max)(errorMm, glm::distance(reference[i], point));
                }
                if (fps != 60) { continue; }
                const auto* simulated = world.GetSkeletonPose(active).vertices;
                const auto* baseline = world.GetSkeletonPose(control).vertices;
                Check(simulated && baseline && simulated->size() == baseline->size(), "Missing JumpStudy skin");
                float peak = 0.f;
                for (size_t j = 0; j < simulated->size(); ++j)
                {
                    const float displacement = glm::distance((*simulated)[j].position, (*baseline)[j].position);
                    Check(std::isfinite(displacement) && displacement <= settings.train.limits.x + .0001f,
                          "Invalid jump cloth vertex");
                    peak = (std::max)(peak, displacement * 1000.f);
                }
                train = (std::max)(train, peak);
                if (samples)
                {
                    *samples << frame << ',' << y << ',' << rootDelta.y * 1000.f << ','
                             << (right.solved.y - right.anchor.y) * debug.blend * 1000.f << ',' << leg << ',' << peak
                             << ',' << flare << ',' << angle << ',' << debug.tissueVolumeError
                             << ',' << debug.tissueContacts << ',' << debug.solveMs << '\n';
                }
            }
            report << "JumpStudy " << MotionSolverNames[static_cast<unsigned>(settings.solver)]
                   << " " << fps << " fps landing peaks mm " << down << '/' << up
                   << '/' << second << '/' << rebound << " tail " << tail << " layer differential " << layer << " thigh " << legPeak;
            if (!singleRate) { report << " frame-rate delta " << errorMm; }
            if (fps == 60) { report << " train peak " << train << " front mm " << frontPeak << " swing deg " << swingPeak; }
            report << " volume error " << volumeError << " contacts " << contacts << '\n';
            Check(volumeError < .15f, "Excessive volume change");
            if (singleRate) { continue; }
            Check(down < -5.f && up > 2.f && second < -2.f && -second < up && up < -down &&
                  rebound > .5f && rebound < -second && tail < rebound && tail < 1.f,
                  "Expected a diminishing signed rebound after landing");
            Check(layer > .5f && legPeak > .5f && errorMm < .5f, "Missing tissue response or unstable sampling");
            Check(swingPeak > 2.f && frontPeak > 3.f, "Expected angular motion and independent front panels");
            Check(fps != 60 || train > 3.f, "Jump did not move the train");
            Tick(world, fps / 3, fps);
            Check(Debug(world, active).activeSprings == 4 && Debug(world, active).blend == 1.f,
                  "JumpStudy lost its binding across the loop");
        }
    }

    // Inspect the final render positions separately from the solver's joint probes.
    void TestTissueSkin(Fixture& f, MotionSolver method)
    {
        auto& world = f.world;
        world.NewMap();
        const auto clip = f.LoadClip("Characters/Cinderella/Animations/JumpStudy");
        const auto active = f.Add(clip, true), control = f.Add(clip, false);
        auto& settings = f.Rig(active).secondaryMotion;
        settings.solver = method;
        settings.debug = true;
        settings.hair.enabled = settings.skirt.enabled = settings.train.enabled = false;
        Tick(world, 69);
        const auto& pose = ReadPose(world, active);
        const auto& base = ReadPose(world, control);
        for (const auto name : {"pelvis", "spine_03", "thigh_l", "calf_l"})
        {
            const auto i = f.Index(name);
            Check(pose[i] == base[i], "Tissue modified the animated skeleton");
        }
        const auto& mesh = f.Mesh();
        const auto& skin = *mesh.skin;
        const auto* actual = world.GetSkeletonPose(active).vertices;
        const auto* reference = world.GetSkeletonPose(control).vertices;
        Check(actual && reference && actual->size() == reference->size(), "Missing tissue mesh");
        float skinPeak = 0.f, dressPeak = 0.f;
        std::uint32_t dressSection = MeshComponent::AllSections;
        for (size_t s = 0; s < mesh.sections.size(); ++s)
        {
            const auto& slot = mesh.info.slots[mesh.info.sectionSlots[s]].name;
            if (slot != "Skin" && slot != "Dress") { continue; }
            if (slot == "Dress") { dressSection = static_cast<std::uint32_t>(s); }
            const auto& section = mesh.sections[s];
            for (size_t v = section.firstVertex; v < section.firstVertex + section.vertexCount; ++v)
            {
                const auto& w = skin.influences[v];
                glm::vec3 boneOnly(0.f);
                const glm::vec4 p(skin.bindVertices[v].position, 1.f);
                for (int k = 0; k < 4; ++k)
                {
                    if (w.weights[k] == 0.f) { continue; }
                    const auto j = w.joints[k];
                    boneOnly += w.weights[k] * glm::vec3((pose[j] - base[j]) * (skin.skeleton.bones[j].inverseBind * p));
                }
                const auto& vertex = (*actual)[v];
                const auto diff = vertex.position - (*reference)[v].position;
                const float extra = glm::distance(diff, boneOnly);
                Check(extra < .05f && glm::length(diff) < .05f &&
                      std::isfinite(glm::length(vertex.normal)) && std::isfinite(glm::length(vertex.tangent)),
                      "Invalid tissue skin deformation");
                auto& peak = slot == "Skin" ? skinPeak : dressPeak;
                peak = (std::max)(peak, extra);
            }
        }
        report << "Cage correction over bone skinning " << MotionSolverNames[static_cast<unsigned>(method)]
               << " Skin/Dress mm " << skinPeak * 1000.f << '/' << dressPeak * 1000.f << '\n';
        Check(skinPeak > .0001f && dressPeak > .0001f, "Volume did not deform both skin and clothing");
        CheckSectionOverride(f, active, control, dressSection);
        world.Tick(.3f);
        const auto& debug = Debug(world, active);
        Check(!debug.tissueTets && !debug.tissueContacts && !debug.tissueVolumeError, "Stale volume diagnostics after reset");
        settings.enabled = false;
        Tick(world, 1);
        actual = world.GetSkeletonPose(active).vertices;
        reference = world.GetSkeletonPose(control).vertices;
        Check(actual && reference && ReadPose(world, active) == ReadPose(world, control), "Tissue remained after disable");
        for (size_t v = 0; v < actual->size(); ++v)
        {
            Check(glm::distance((*actual)[v].position, (*reference)[v].position) < .000001f,
                  "Stale tissue vertices after disable");
        }
    }

    void TestGarment(Fixture& f, const std::wstring& action, const fs::path& file)
    {
        const bool showcase = action == L"ShowcaseLive" || action == L"ShowcaseBaked";
        const bool live = action == L"Realtime" || action == L"ShowcaseLive", bake = action == L"Bake";
        Check(live || bake || action == L"Baked" || showcase, "Unexpected garment test mode");
        EntityRegistry level;
        std::string error;
        Check(LoadMap(f.content / (showcase ? "Scenes/Cinderella.map" : "Scenes/JumpStudy.map"), level, &error, f.content), error);
        auto& world = f.world;
        const auto clip = f.LoadClip(showcase ? "Characters/Cinderella/Animations/Showcase" :
                                               "Characters/Cinderella/Animations/JumpStudy");
        auto id = f.Add(clip, true), control = f.Add(clip, true);
        auto& rig = f.Rig(id);
        for (auto entity : level.GetEntities())
        {
            const auto* c = level.TryGet<SkeletalMeshComponent>(entity);
            if (c && c->asset == f.key)
            {
                Check(c->animationClip == clip && c->animationAutoPlay && c->animationLoop, "Unexpected garment demo clip");
                rig.secondaryMotion = c->secondaryMotion;
                rig.animationLoop = c->animationLoop;
            }
        }
        auto& cfg = rig.secondaryMotion;
        Check(cfg.garment == GarmentMode::Realtime && cfg.skirt.enabled && cfg.train.enabled &&
              cfg.quality == MotionQuality::Near, "Both dense garment sections must be active on scene load");
        if (!live) { cfg.garment = GarmentMode::Baked; }
        f.Rig(control).secondaryMotion = cfg;
        auto& base = f.Rig(control).secondaryMotion;
        base.garment = GarmentMode::Proxy;
        base.skirt.enabled = base.train.enabled = false;
        std::ofstream stream(file);
        Check(bool(stream), "Cannot open garment trace");
        auto status = world.GetGarmentStatus(id);
        stream << "# nodes=" << status.vertices << " triangles=" << status.triangles << " body=" << status.bodyTriangles
               << " status=" << status.message << " path=" << status.cache.u8string() << std::endl;
        Check(status.vertices >= 10000 && status.triangles > 20000 && status.bodyTriangles > 1000, status.message);
        if (bake)
        {
            if (!world.BakeGarment(id, error)) { Check(false, error); }
            unsigned done = 0;
            do
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(80));
                status = world.GetGarmentStatus(id);
                if (status.completed >= done + 8) { done = status.completed; stream << "# completed " << done << std::endl; }
            } while (status.baking);
            stream << "# " << status.message << " avgStepMs=" << status.stepMs << " body=" << status.stats.bodyContacts
                   << " self=" << status.stats.selfContacts << " PCG=" << status.stats.iterations
                   << " residual=" << status.stats.residual << std::endl;
            Check(status.completed == status.frames && status.ready, status.message);
        }
        const auto& mesh = f.Mesh();
        stream << "frame,node_peak_mm,front_peak_mm,train_peak_mm,step_ms,body,self,iterations,solve_ms,skin_ms,"
                  "hem_negative_x_mm,hem_positive_x_mm,leaves_mm\n";
        float front = 0.f, train = 0.f;
        unsigned body = 0;
        float peak = 0.f;
        std::vector<float> ms;
        std::vector<glm::vec3> sample;
        const int frames = showcase ? 480 : 128;
        float minX[2]{}, maxX[2]{}, leaves = 0.f;
        for (int i = 1; i <= frames; ++i)
        {
            Tick(world, 1);
            const auto* current = world.GetSkeletonPose(id).vertices;
            const auto* reference = world.GetSkeletonPose(control).vertices;
            status = world.GetGarmentStatus(id);
            Check(status.ready && current && reference && current->size() == reference->size(), status.message);
            Check(ReadPose(world,id) == ReadPose(world,control), "Dense garment changed an animation joint");
            float peaks[3]{}, lateral[2]{};
            int hemCount[2]{};
            for (size_t s = 0; s < mesh.sections.size(); ++s)
            {
                const auto& slot = mesh.info.slots[mesh.info.sectionSlots[s]].name;
                const auto& section = mesh.sections[s];
                if (slot != "Dress" && slot != "DressTrain" && slot != "GoldLeaves") { continue; }
                auto& peak = peaks[slot == "Dress" ? 0 : slot == "DressTrain" ? 1 : 2];
                for (size_t v = section.firstVertex; v < section.firstVertex + section.vertexCount; ++v)
                {
                    const auto& a = (*current)[v];
                    const auto delta = glm::distance(a.position, (*reference)[v].position);
                    Check(delta < .5f && std::isfinite(glm::length(a.normal)) && std::isfinite(glm::length(a.tangent)),
                          "Invalid garment vertex, normal or tangent");
                    peak = (std::max)(peak, delta * 1000.f);
                    // Measure two distal bands, not the most active vertex anywhere in the dress.
                    const auto rest = mesh.skin->bindVertices[v].position;
                    if (slot == "DressTrain" && rest.y < .18f && std::abs(rest.x) > .16f)
                    {
                        const unsigned side = rest.x > 0.f;
                        lateral[side] += (a.position.x - (*reference)[v].position.x) * 1000.f;
                        ++hemCount[side];
                    }
                }
            }
            for (int j = 0; j < 2; ++j)
            {
                Check(hemCount[j] > 0, "Missing lower hem sample");
                lateral[j] /= float(hemCount[j]);
                minX[j] = i == 1 ? lateral[j] : (std::min)(minX[j], lateral[j]);
                maxX[j] = i == 1 ? lateral[j] : (std::max)(maxX[j], lateral[j]);
            }
            leaves = (std::max)(leaves, peaks[2]);
            front = (std::max)(front, peaks[0]); train = (std::max)(train, peaks[1]);
            peak = (std::max)(peak, status.peakMm);
            body += status.stats.bodyContacts;
            if (i == 69)
            {
                // Dress also contains the bodice. Isolate the cloth displacement
                // from independently integrated tissue that resets on scrub.
                for (size_t v = 0; v < current->size(); ++v)
                { sample.push_back((*current)[v].position - (*reference)[v].position); }
            }
            ms.push_back(float(status.stepMs));
            stream << i << ',' << status.peakMm << ',' << peaks[0] << ',' << peaks[1] << ',' << status.stepMs << ','
                   << status.stats.bodyContacts << ',' << status.stats.selfContacts << ',' << status.stats.iterations
                   << ',' << Debug(world,id).solveMs << ',' << world.GetPoseStats(id).skinMs
                   << ',' << lateral[0] << ',' << lateral[1] << ',' << peaks[2] << std::endl;
        }
        Check(front > 4.f && train > 10.f, "Garment did not affect both sections");
        Check(leaves > .5f, "Skirt ornaments did not follow the cloth");
        Check(peak < (live ? 219.8f : 299.8f), "Cloth reached its displacement limit");
        if (!showcase)
        {
            Check(status.peakMm < peak * .5f && status.peakMm < 40.f, "Jump cloth failed to settle");
            Check(maxX[0] - minX[0] > 20.f && maxX[1] - minX[1] > 20.f, "Outer hems barely moved laterally");
        }
        report << "Outer hem lateral range " << maxX[0] - minX[0] << '/' << maxX[1] - minX[1]
               << " mm, ornament peak " << leaves << " mm\n";
        Check(!live || body > 0, "No body contacts in the entire jump");
        std::sort(ms.begin(), ms.end());
        if (!live)
        {
            world.SetAnimationPlaying(id, false);
            world.SetAnimationTime(id, 1.8f);
            world.GetSkeletonPose(id);
            world.SetAnimationTime(id, 69.f/60.f);
            const auto& actual = *world.GetSkeletonPose(id).vertices;
            world.SetAnimationPlaying(control, false);
            world.SetAnimationTime(control, 69.f/60.f);
            const auto& paused = *world.GetSkeletonPose(control).vertices;
            float seekError = 0.f;
            for (size_t s=0; s<mesh.sections.size(); ++s)
            {
                const auto& slot = mesh.info.slots[mesh.info.sectionSlots[s]].name;
                if (slot != "DressTrain" && slot != "Dress") { continue; }
                const auto& section = mesh.sections[s];
                for (size_t v = section.firstVertex; v < section.firstVertex + section.vertexCount; ++v)
                { seekError = (std::max)(seekError,glm::distance(actual[v].position - paused[v].position,sample[v])); }
            }
            stream << "# seek_m=" << seekError << std::endl;
            Check(seekError < .0001f, "Baked playback diverges on seek");
            std::vector<glm::vec3> once;
            for (const auto& vertex : actual) { once.push_back(vertex.position); }
            world.SetAnimationTime(id, .25f);
            world.GetSkeletonPose(id);
            world.SetAnimationTime(id, 69.f/60.f);
            const auto& twice = *world.GetSkeletonPose(id).vertices;
            for (size_t v = 0; v < twice.size(); ++v)
            { Check(glm::distance(once[v], twice[v].position) < 1.e-6f, "Paused seek is not repeatable"); }
            cfg.fabric = GarmentFabric::Denim;
            const auto other = world.GetGarmentStatus(id);
            Check(other.cache != status.cache, "Cache key ignores fabric");
            cfg.fabric = GarmentFabric::Satin;
            Check(world.GetGarmentStatus(id).ready, "Failed to reload valid cloth cache");
            if (!world.BakeGarment(id, error)) { Check(false, error); }
            world.CancelGarmentBake(id);
            for (int i = 0; i < 500 && world.GetGarmentStatus(id).baking; ++i)
            { std::this_thread::sleep_for(std::chrono::milliseconds(10)); }
            const auto cancelled = world.GetGarmentStatus(id);
            Check(!cancelled.baking && cancelled.ready && cancelled.message == "Bake cancelled",
                  "Cancelling a rebake discarded the previously valid cache");
        }
        report << "Garment " << status.message << " front/train mm " << front << '/' << train << " step ms median/P95 "
               << ms[ms.size()/2-1] << '/' << ms[ms.size()*95/100] << " cache " << status.cache.u8string() << '\n';
    }

    #include "ClothPaintIntegration.inl"
    #include "HairPaintCases.h"
    #include "HairSolverCases.h"
    #include "ChainCases.h"
    #include "FittedJumpCases.h"
    #include "TissueContactCases.h"
    #include "TissueLayerCases.h"
    #include "ThighLayerCases.h"
    #include "RunContactCases.h"
    #include "HairContactCases.h"
    #include "HairDrapeCases.h"
    #include "HairIntersectionCases.h"
    #include "HairRotationCases.h"
    #include "HairMotionCases.h"
    #include "HairObjectCases.h"
    #include "HairWeightCases.h"
    #include "RunPhysicsCases.h"
    #include "GarmentDrapeCases.h"
    #include "GarmentAirCases.h"

    void TestRunGarmentReplace(Fixture& f, const fs::path& file)
    {
        auto& world = f.world;
        const auto clip = f.LoadClip("Characters/Cinderella/Animations/Run");
        const auto original = f.Add(clip, false), stripped = f.Add(clip, false);
        const auto garment = [&](GarmentMode mode, GarmentDrive drive) {
            const auto id = f.Add(clip, true);
            auto& settings = f.Rig(id).secondaryMotion;
            settings.garment = mode;
            settings.garmentDrive = drive;
            settings.quality = MotionQuality::Near;
            settings.hair.enabled = settings.chest.enabled = settings.thigh.enabled = false;
            settings.skirt.enabled = settings.train.enabled = drive == GarmentDrive::Groups;
            settings.skirt.mode = settings.train.mode = MotionMode::Blend;
            return id;
        };
        const auto liveBlend = garment(GarmentMode::Realtime, GarmentDrive::Groups);
        const auto liveReplace = garment(GarmentMode::Realtime, GarmentDrive::Replace);
        const auto bakeBlend = garment(GarmentMode::Baked, GarmentDrive::Groups);
        const auto bakeReplace = garment(GarmentMode::Baked, GarmentDrive::Replace);

        const auto& mesh = f.Mesh();
        const auto& bones = mesh.skin->skeleton.bones;
        const auto* compiled = world.GetBoundAnimation(original);
        Check(compiled != nullptr, "Cannot compile Run");
        std::vector<std::uint32_t> tracks;
        for (auto i : compiled->TargetBoneIndices())
        { if (bones[i].name.rfind("dyn_skirt", 0) == 0) { tracks.push_back(static_cast<std::uint32_t>(i)); } }
        std::sort(tracks.begin(), tracks.end());
        Check(tracks.size() == 57, "Run no longer has the expected 57 authored skirt tracks");
        SecondaryMotionBinding binding;
        SecondaryMotionDebug debug;
        for (auto id : {liveReplace, bakeReplace})
        {
            binding.Load(mesh, f.Rig(id).secondaryMotion, clip, compiled, debug);
            Check(binding.garment && binding.garmentReplaced == tracks && binding.replaced == tracks &&
                  binding.skirt.joints.empty() && !binding.train.Active(),
                  "Full Replace did not take exclusive ownership of all 57 tracks: " + binding.garmentError);
            Check(world.GetGarmentStatus(id).replacedClothTracks == 57, "Cloth status reports the wrong track count");
        }
        Check(world.GetGarmentStatus(liveBlend).replacedClothTracks == 0 &&
              world.GetGarmentStatus(bakeBlend).replacedClothTracks == 0, "Blend reports a replacement mask");

        // Independent reference: remove only the authored skirt tracks from
        // a preview copy, without editing the project's clip or using the mask.
        std::string error;
        AnimationClip preview;
        Check(preview.Load(f.content / clip, &error), error);
        preview.tracks.erase(std::remove_if(preview.tracks.begin(), preview.tracks.end(), [](const auto& track) {
            return track.bone.rfind("dyn_skirt", 0) == 0;
        }), preview.tracks.end());
        Check(world.PreviewAnimationClip(stripped, preview, &error), error);

        std::ofstream out(file);
        Check(bool(out), "Cannot open the Run garment comparison");
        const auto blendKey = world.GetGarmentStatus(bakeBlend).cache;
        const auto replaceKey = world.GetGarmentStatus(bakeReplace).cache;
        Check(!blendKey.empty() && !replaceKey.empty() && blendKey != replaceKey, "Blend and Replace shared their cache");
        const auto* profile = world.GetSectionPhysicsProfile(bakeReplace);
        Check(profile && profile->trainBound && profile->skirtBound && profile->error.empty(), "Missing garment profile");
        const auto skinPair = std::find_if(profile->sections.begin(), profile->sections.end(),
            [](const auto& pair) { return pair.role == ClothRole::Collider; });
        Check(skinPair != profile->sections.end() &&
              (profile->groups.at(skinPair->surface) & SectionPhysicsProfile::Chest) &&
              (profile->groups.at(skinPair->surface) & SectionPhysicsProfile::Thigh),
              "Body section did not expose preset groups when disabled");
        const auto bodyIndex = skinPair->surface;
        const auto trainPair = std::find_if(profile->sections.begin(), profile->sections.end(),
            [](const auto& pair) { return pair.role == ClothRole::Train; });
        Check(trainPair != profile->sections.end(), "Missing train mapping");
        const auto trainIndex = trainPair->surface;
        const auto trainOutline = trainPair->outline;
        Check(trainOutline < mesh.sections.size(), "Missing train outline");
        auto& modified = f.Rig(bakeReplace);
        modified.sectionMotionWeights[trainIndex] = .3f;
        Check(world.GetGarmentStatus(bakeReplace).cache == replaceKey, "Render weight invalidated the cloth cache");
        modified.sectionMotionWeights.clear();
        auto& controls = modified.secondaryMotion;
        controls.clothSections[trainIndex] = {.014f, .095f, .5f, .4f};
        const auto sectionKey = world.GetGarmentStatus(bakeReplace).cache;
        Check(!sectionKey.empty() && sectionKey != replaceKey, "Train tuning reused the original cloth cache");
        controls.clothOverrides["gravityScale"] = .5f;
        const auto materialKey = world.GetGarmentStatus(bakeReplace).cache;
        Check(!materialKey.empty() && materialKey != sectionKey, "Gravity did not affect the bake key");
        controls.clothOverrides["damping"] = 6.f;
        profile = world.GetSectionPhysicsProfile(bakeReplace);
        Check(profile && profile->material.damping == 6.f && profile->material.gravityScale == .5f &&
              profile->material.warp == profile->defaults.warp && world.GetGarmentStatus(bakeReplace).cache != materialKey,
              "Fabric overrides did not layer over the preset or invalidate the cache");
        controls.clothSections.clear();
        controls.clothOverrides.clear();
        Check(world.GetGarmentStatus(bakeReplace).cache == replaceKey, "Reset did not recover the original cache key");
        const auto tunedLive = garment(GarmentMode::Realtime, GarmentDrive::Replace);
        const auto tunedBake = garment(GarmentMode::Baked, GarmentDrive::Replace);
        for (const auto id : {tunedLive, tunedBake})
        {
            auto& setup = f.Rig(id).secondaryMotion;
            setup.clothOverrides = {{"limit", .04f}, {"bakedLimit", .04f}, {"gravityScale", .35f}};
            setup.clothSections[trainIndex] = {.014f, .095f, .6f, .4f};
        }
        for (auto id : {bakeBlend, bakeReplace, tunedBake})
        {
            auto status = world.GetGarmentStatus(id);
            if (!status.ready)
            {
                Check(ReadPose(world, id) == ReadPose(world, original), "A missing cache removed the authored skirt tracks");
                Check(world.BakeGarment(id, error), error);
                do
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(80));
                    status = world.GetGarmentStatus(id);
                } while (status.baking);
            }
            Check(status.ready && status.completed == status.frames, status.message);
            out << "# " << (id == bakeBlend ? "Blend" : id == tunedBake ? "Tuned" : "Replace") << ",samples=" << status.frames
                << ",step_ms=" << status.stepMs << ",cache=" << status.cache.filename().u8string() << std::endl;
        }

        std::array<std::vector<std::uint32_t>, 3> samples;
        const MeshSection* skinSection = nullptr;
        std::uint32_t dressSection = MeshComponent::AllSections;
        for (size_t s = 0; s < mesh.sections.size(); ++s)
        {
            const auto& section = mesh.sections[s];
            const auto& slot = mesh.info.slots[mesh.info.sectionSlots[s]].name;
            if (slot == "Skin") { skinSection = &section; }
            if (slot == "Dress") { dressSection = static_cast<std::uint32_t>(s); }
            if (slot != "Dress" && slot != "DressTrain") { continue; }
            for (std::uint32_t i = section.firstVertex; i < section.firstVertex + section.vertexCount; ++i)
            {
                const auto p = mesh.skin->bindVertices[i].position;
                if (slot == "Dress" && p.y < .95f)
                {
                    const auto& w = mesh.skin->influences[i];
                    for (int j = 0; j < 4; ++j)
                    {
                        if (w.weights[j] > 0.f && std::binary_search(tracks.begin(), tracks.end(), w.joints[j]))
                        { samples[0].push_back(i); break; }
                    }
                }
                if (slot == "DressTrain" && p.y < .18f && std::abs(p.x) > .16f)
                { samples[p.x < 0.f ? 1 : 2].push_back(i); }
            }
        }
        for (const auto& region : samples) { Check(!region.empty(), "Missing comparison region"); }
        Check(skinSection != nullptr, "Missing body comparison");
        // One character with no enabled global preset, two different solvers and
        // a paired outline. Compare each draw with an independent full-rig run.
        const auto split = f.Add(clip, false);
        auto& custom = f.Rig(split);
        custom.sectionPhysics[trainIndex] = {f.Rig(tunedBake).secondaryMotion, trainOutline};
        custom.sectionPhysics[dressSection] = {f.Rig(tunedLive).secondaryMotion};
        custom.sectionPhysics[bodyIndex] = {f.Rig(tunedLive).secondaryMotion};
        Check(!world.GetGarmentStatus(split, bodyIndex).vertices, "Body override allocated an unrelated cloth solver");
        Check(world.GetGarmentStatus(split, trainOutline).cache == world.GetGarmentStatus(tunedBake).cache &&
              world.GetGarmentStatus(split, trainIndex).ready && !world.GetGarmentStatus(split).vertices,
              "Local baked settings lost their cache or enabled the global garment");
        const auto matricesMatch = [](const Pose& a, const Pose& b) {
            for (size_t i = 0; i < a.size(); ++i)
            for (int j = 0; j < 4; ++j)
            { if (glm::length(a[i][j] - b[i][j]) > 3.e-5f) { return false; } }
            return true;
        };
        using Pair = std::pair<SceneEntity, SceneEntity>;
        const Pair pairs[] = {{liveBlend, liveReplace}, {bakeBlend, bakeReplace},
                              {liveReplace, stripped}, {bakeReplace, stripped}, {liveReplace, bakeReplace},
                              {liveReplace, tunedLive}, {bakeReplace, tunedBake}};
        const char* names[] = {"live_blend_vs_replace", "baked_blend_vs_replace", "live_replace_vs_stripped",
                               "baked_replace_vs_stripped", "live_vs_baked_replace", "live_vs_tuned", "baked_vs_tuned"};
        std::array<std::array<double, 3>, std::size(pairs)> averages{};
        unsigned frames = 0;
        out << "frame,comparison,front_mm,hem_negative_x_mm,hem_positive_x_mm\n";
        const auto surface = [&](SceneEntity id) -> const auto& {
            const auto* verts = world.GetSkeletonPose(id).vertices;
            Check(verts != nullptr, "Missing skinned render vertices");
            return *verts;
        };
        const auto initialWaist = ReadPose(world, original)[f.Index("skirt_main")];
        GarmentFrame initial;
        binding.garment->Sample(ReadPose(world, stripped), initial);
        for (int frame = 1; frame <= 40; ++frame)
        {
            Tick(world, 1);
            if (frame < 9) { continue; } // Let the realtime transition reach full weight.
            const auto& cleanPose = ReadPose(world, stripped);
            const auto& authoredPose = ReadPose(world, original);
            Check(!matricesMatch(cleanPose, authoredPose), "Comparison did not sample the authored skirt motion");
            for (auto id : {tunedLive, tunedBake})
            {
                const auto status = world.GetGarmentStatus(id);
                Check(status.ready && status.peakMm <= 40.1f && matricesMatch(ReadPose(world, id), cleanPose),
                      "Custom cloth lost its physical travel limit or changed the driving pose");
            }
            for (auto id : {liveBlend, bakeBlend})
            { Check(matricesMatch(ReadPose(world, id), authoredPose), "Blend removed animation keys"); }
            for (auto id : {liveReplace, bakeReplace})
            {
                const auto status = world.GetGarmentStatus(id);
                Check(status.ready, status.message);
                Check(matricesMatch(ReadPose(world, id), cleanPose), "Replace disagreed with the animation-only waist/body pose");
                const auto& skin = surface(id);
                const auto& base = surface(original);
                for (auto v = skinSection->firstVertex; v < skinSection->firstVertex + skinSection->vertexCount; ++v)
                { Check(glm::distance(skin[v].position, base[v].position) < 3.e-5f, "Cloth moved the collision body"); }
            }
            for (size_t c = 0; c < std::size(pairs); ++c)
            {
                const auto& a = surface(pairs[c].first);
                const auto& b = surface(pairs[c].second);
                out << frame << ',' << names[c];
                for (size_t region = 0; region < samples.size(); ++region)
                {
                    double sum = 0.;
                    for (const auto i : samples[region])
                    {
                        const float d = glm::distance(a[i].position, b[i].position);
                        Check(d < .65f, "Unbounded or non-finite Run garment vertices");
                        sum += 1000. * d;
                    }
                    const double mean = sum / samples[region].size();
                    averages[c][region] += mean;
                    out << ',' << mean;
                }
                out << '\n';
            }
            ++frames;
        }
        GarmentFrame end;
        binding.garment->Sample(ReadPose(world, stripped), end);
        bool movedPin = false;
        for (size_t i = 0; i < end.targets.size(); ++i)
        {
            if (binding.garment->Mesh().mobility[i] == 0.f &&
                glm::distance(initial.targets[i], end.targets[i]) > .01f) { movedPin = true; break; }
        }
        Check(movedPin && initial.body != end.body && ReadPose(world, original)[f.Index("skirt_main")] != initialWaist,
              "Replacing the cloth stopped the animated waist anchors or body targets");

        const auto compareDraw = [&](SceneEntity actor, std::uint32_t index, SceneEntity reference) {
            const auto& range = mesh.sections.at(index);
            const auto& a = surface(actor);
            const auto& b = surface(reference);
            for (auto i = range.firstVertex; i < range.firstVertex + range.vertexCount; ++i)
            {
                Check(glm::distance(a[i].position, b[i].position) < 3.e-5f,
                      "Wrong simulation for render section " + std::to_string(index));
            }
        };
        Check(!world.GetSecondaryMotionDebug(split) && world.GetGarmentStatus(split, dressSection).ready &&
              world.GetSecondaryMotionDebug(split, trainIndex) == world.GetSecondaryMotionDebug(split, trainOutline) &&
              world.GetSecondaryMotionDebug(split, trainIndex) != world.GetSecondaryMotionDebug(split, dressSection),
              "Local states were not isolated or the paired outline started a second solver");
        for (std::uint32_t i = 0; i < mesh.sections.size(); ++i)
        {
            compareDraw(split, i, i == trainIndex || i == trainOutline ? tunedBake :
                                  i == dressSection ? tunedLive : original);
        }
        custom.sectionPhysics.at(trainIndex).outline = MeshComponent::AllSections;
        custom.sectionPhysics[trainOutline].settings = f.Rig(bakeBlend).secondaryMotion;
        compareDraw(split, trainIndex, tunedBake);
        compareDraw(split, trainOutline, bakeBlend);
        compareDraw(split, dressSection, tunedLive);
        custom.sectionPhysics.at(trainIndex).settings.enabled = false;
        compareDraw(split, trainIndex, original);
        compareDraw(split, trainOutline, bakeBlend);
        world.ResetSecondaryMotion(split, trainOutline);
        compareDraw(split, dressSection, tunedLive);
        // Removing a disabled override must immediately recover the inherited
        // simulation, even if the animation clock has not advanced.
        auto& inherited = f.Rig(liveReplace).sectionPhysics;
        inherited[trainIndex] = {f.Rig(tunedBake).secondaryMotion, trainOutline};
        compareDraw(liveReplace, trainIndex, tunedBake);
        compareDraw(liveReplace, trainOutline, tunedBake);
        inherited.at(trainIndex).settings.enabled = false;
        compareDraw(liveReplace, trainIndex, original);
        compareDraw(liveReplace, trainOutline, original);
        inherited.clear();
        Check(!SameVertex(surface(liveReplace)[samples[2].front()], surface(original)[samples[2].front()]),
              "Removing the custom section did not restore the inherited motion");

        const auto seconds = world.GetAnimationTime(bakeReplace);
        const auto pos = surface(bakeReplace)[samples[2].front()].position;
        CheckSectionOverride(f, liveReplace, original, dressSection);
        CheckSectionOverride(f, bakeReplace, original, dressSection);
        world.SetAnimationPlaying(bakeReplace, false);
        world.SetAnimationPlaying(original, false);
        f.Rig(bakeReplace).animationOnlySections.insert(dressSection);
        world.SetAnimationTime(bakeReplace, 0.f);
        surface(bakeReplace);
        world.SetAnimationTime(bakeReplace, seconds);
        world.SetAnimationTime(original, seconds);
        const auto& dress = mesh.sections[dressSection];
        const auto& mixed = surface(bakeReplace);
        const auto& authored = surface(original);
        Check(std::equal(mixed.begin() + dress.firstVertex, mixed.begin() + dress.firstVertex + dress.vertexCount,
                         authored.begin() + dress.firstVertex, SameVertex),
              "Paused Baked Replace scrub did not retain the Animation section");
        Check(glm::distance(surface(bakeReplace)[samples[2].front()].position, pos) < 1.e-6f,
              "Paused Replace cache scrub changed the remaining physics section");
        for (size_t c = 0; c < std::size(pairs); ++c)
        {
            report << names[c] << " mean mm (front / hem -X / hem +X):";
            for (double mean : averages[c])
            {
                Check(mean / frames > 2., std::string("No visible deformation in ") + names[c]);
                report << ' ' << mean / frames;
            }
            report << '\n';
        }
        Check(bool(out), "Cannot write Run garment results");
    }

    void TestTrain(Fixture& f)
    {
        World& world = f.world;
        world.NewMap();
        const auto clip = f.LoadClip("Characters/Cinderella/Animations/Attack");
        const auto actor = f.Add(clip, true), control = f.Add(clip, false);
        auto& settings = f.Rig(actor).secondaryMotion;
        settings.hair.enabled = settings.chest.enabled = settings.thigh.enabled = false;
        settings.train.enabled = settings.debug = true;
        const auto& mesh = f.Mesh();
        const auto slot = [&](size_t s) { return mesh.info.slots[mesh.info.sectionSlots[s]].name; };
        size_t surface = mesh.sections.size(), outline = mesh.sections.size();
        for (size_t s = 0; s < mesh.sections.size(); ++s)
        {
            if (slot(s) == "DressTrain") { surface = s; }
            if (slot(s) == "DressTrainOutline") { outline = s; }
        }
        Check(surface < mesh.sections.size() && outline < mesh.sections.size() &&
              mesh.skin->sourceCorners.at(surface) && mesh.skin->sourceCorners.at(outline),
              "Missing train corner maps");
        const auto& section = mesh.sections[surface];
        const auto vertices = [&](SceneEntity entity) -> const std::vector<SceneVertex>&
        {
            const auto pose = world.GetSkeletonPose(entity);
            Check(pose.vertices && pose.vertices->size() == mesh.skin->bindVertices.size(), "Incomplete skin");
            return *pose.vertices;
        };
        const auto clean = [&]
        {
            const auto& actual = vertices(actor);
            const auto& baseline = vertices(control);
            for (const auto s : {surface, outline})
            {
                const auto& part = mesh.sections[s];
                for (size_t i = part.firstVertex; i < part.firstVertex + part.vertexCount; ++i)
                {
                    Check(glm::distance(actual[i].position, baseline[i].position) < 1.e-6f &&
                          glm::distance(actual[i].normal, baseline[i].normal) < 1.e-5f &&
                          glm::distance(actual[i].tangent, baseline[i].tangent) < 1.e-5f, "Residual train deformation");
                }
            }
        };
        Tick(world, 22);
        const auto& debug = Debug(world, actor);
        Check(debug.trainNodes > 0 && !debug.segments.empty(), "No proxy for the train");
        const auto& actual = vertices(actor);
        const auto& baseline = vertices(control);
        Check(ReadPose(world, actor) == ReadPose(world, control), "Train changed the skeleton");
        glm::vec3 low, high;
        Check(world.GetEntityMeshBounds(actor, low, high), "No bounds for the train");
        std::map<std::uint32_t, glm::vec3> bySource;
        float peak = 0.f, mismatch = 0.f;
        size_t peakIndex = 0, moved = 0;
        for (const auto s : {surface, outline})
        {
            const auto& part = mesh.sections[s];
            const auto& map = *mesh.skin->sourceCorners[s];
            for (size_t j = 0; j < part.vertexCount; ++j)
            {
                const auto i = part.firstVertex + j;
                const auto& v = actual[i];
                Check(glm::all(glm::greaterThanEqual(v.position, low - .00001f)) &&
                      glm::all(glm::lessThanEqual(v.position, high + .00001f)) &&
                      std::isfinite(glm::dot(v.normal, v.normal) + glm::dot(v.tangent, v.tangent)), "Bad bounds or surface basis");
                const auto delta = v.position - baseline[i].position;
                const float distance = glm::length(delta);
                if (s == surface && distance > peak) { peak = distance; peakIndex = i; }
                if (distance > .00001f) { ++moved; }
                const auto item = bySource.emplace(map.indices.at(j), delta);
                if (!item.second) { mismatch = (std::max)(mismatch, glm::distance(item.first->second, delta)); }
            }
        }
        Check(peak > .0001f && peak <= settings.train.limits.x + .00001f && mismatch < 1.e-5f, "Train split or motion exceeded limits");
        const auto steps = debug.steps;
        f.Rig(actor).sectionIndex = static_cast<std::uint32_t>(surface);
        world.GetEntityRegistry().TryGet<TransformComponent>(control)->position.x = 3;
        const size_t face = peakIndex - (peakIndex - section.firstVertex) % 3;
        const auto& a = actual[face].position;
        const auto& b = actual[face+1].position;
        const auto& c = actual[face+2].position;
        const auto normal = glm::normalize(glm::cross(b - a, c - a));
        const auto centre = (a + b + c) / 3.f;
        WorldRayHit hit;
        Check(world.RaycastMeshes(centre + normal * .001f, -normal, .002f, hit) &&
              hit.entity == actor && hit.slotName == "DressTrain" && glm::distance(hit.position, centre) < .0001f,
              "Picking missed a deformed train triangle");
        world.SyncScene();
        Check(world.GetPoseStats(actor).uploadBytes > 0 && debug.steps == steps, "Train upload or preview advanced time");
        CheckSectionOverride(f, actor, control, static_cast<std::uint32_t>(surface));
        report << "DressTrain: " << debug.trainNodes << " nodes, " << moved << " displaced corners, "
               << peak * 1000.f << " mm peak, " << mismatch * 1000.f << " mm seam error. Bounds/picking/upload OK\n";
        settings.quality = MotionQuality::Medium;
        Tick(world, 12);
        Check(Debug(world, actor).nearBlend == 0.f, "Train did not fade");
        const auto mediumSteps = Debug(world, actor).steps;
        Tick(world, 3);
        Check(Debug(world, actor).steps == mediumSteps, "A hidden train proxy still sampled the skeleton");
        clean();
        settings.quality = MotionQuality::Near;
        Tick(world, 9);
        settings.train.enabled = false;
        clean();
        settings.train.enabled = true;
        Tick(world, 8);
        world.SetAnimationTime(actor, .1f);
        world.SetAnimationTime(control, .1f);
        clean();
    }

    void Benchmark(Fixture& f, const std::string& action, bool cloth)
    {
        using Clock = std::chrono::steady_clock;
        World& world = f.world;
        auto* engine = MikuEngine::GetInstance();
        const auto clip = f.LoadClip(action);
        report << action << ", 60 Hz, 8 warmup + 60 measured frames. CPU wall time includes frame boundaries,"
                     " World::Tick, skinning and SyncScene uploads, no view drawing or presentation.\n"
                     "actors,quality,frame_p95_ms,mean_solve_ms,mean_skin_ms,mean_dirty_blocks,mean_upload_MiB\n";
        for (int count : {1, 2, 4})
        {
            for (auto quality : {MotionQuality::Auto, MotionQuality::Near, MotionQuality::Medium, MotionQuality::Far})
            {
                if (!cloth && quality > MotionQuality::Near) { continue; }
                const bool enabled = quality != MotionQuality::Auto;
                world.NewMap();
                std::vector<SceneEntity> actors;
                for (int i = 0; i < count; ++i)
                {
                    const auto actor = f.Add(clip, enabled);
                    auto& settings = f.Rig(actor).secondaryMotion;
                    settings.quality = quality;
                    settings.train.enabled = cloth;
                    settings.hair.mode = settings.chest.mode = MotionMode::Replace;
                    world.GetEntityRegistry().TryGet<TransformComponent>(actor)->position.x = i * 1.5f;
                    actors.push_back(actor);
                }
                double solve = 0, skin = 0, blocks = 0, bytes = 0;
                std::array<double, 60> frameMs{};
                for (int i = -8; i < static_cast<int>(frameMs.size()); ++i)
                {
                    const auto begin = Clock::now();
                    Check(engine->BeginFrame(), "Cannot begin benchmark frame");
                    world.Tick(1.f / 60.f);
                    world.SyncScene();
                    Check(engine->EndFrame(), "Cannot end benchmark frame");
                    if (i < 0) { continue; }
                    frameMs[i] = std::chrono::duration<double, std::milli>(Clock::now() - begin).count();
                    for (auto actor : actors)
                    {
                        const auto stats = world.GetPoseStats(actor);
                        if (enabled) { solve += Debug(world, actor).solveMs; }
                        skin += stats.skinMs;
                        blocks += stats.dirtyBlocks;
                        bytes += stats.uploadBytes;
                    }
                }
                const bool sleeping = !enabled || quality == MotionQuality::Far;
                Check(bytes > 0 && blocks > 0 && skin > 0 && (sleeping ? solve == 0 : solve > 0), "Missing benchmark samples");
                std::sort(frameMs.begin(), frameMs.end());
                const double n = static_cast<double>(frameMs.size());
                report << count << ',' << (enabled ? MotionQualityNames[static_cast<unsigned>(quality)] : "Off")
                          << ',' << frameMs[static_cast<size_t>(std::ceil(.95 * n)) - 1]
                          << ',' << solve / n << ',' << skin / n << ',' << blocks / n
                          << ',' << bytes / n / (1024.0 * 1024.0) << '\n';
            }
        }
    }
}

int wmain(int argc, wchar_t** argv)
{
    Log::Init();
    try
    {
        const std::wstring_view command = argc > 1 ? argv[1] : L"";
        if (command == L"--garment-cache" || command == L"--garment-cache-large")
        {
            Check(argc == 3, "Usage: SecondaryMotionTests --garment-cache|--garment-cache-large <scratch-dir>");
            TestGarmentCacheCases(argv[2], command == L"--garment-cache-large", report);
            MIKU_CORE_INFO("{}", report.str());
            return 0;
        }
        const bool jump = (argc == 4 || argc == 5) && std::wstring(argv[2]) == L"--jump-study";
        const bool garment = (argc == 5 || (argc == 6 && std::wstring(argv[3]) == L"HairMotion")) &&
                             std::wstring(argv[2]) == L"--garment";
        Check(garment || jump || argc == 2 || ((argc == 3 || argc == 4) && std::wstring(argv[2]) == L"--benchmark"),
              "Usage: SecondaryMotionTests <HatsuneMiku.project> [--benchmark [report.log] | --jump-study response.csv [Legacy|XPBD|VBD] | "
              "--garment HairMotion trace.csv [Run|Walk|Attack|Start180|Stop|Idle|JumpStudy] | "
              "--garment Realtime|Gpu|Bake|Baked|ShowcaseLive|ShowcaseBaked|RunCompare|RunContact|RunPhysics|RunDrape|Paint|Fitted|Layers|Thigh|ThighXPBD|Hair|HairSolvers|HairContacts|HairWeights|HairDrape|HairFlow|HairRotation|HairIntersections|HairObjects|Chain trace.csv]");
        std::string error;
        const auto project = ProjectDescriptor::Load(argv[1], &error);
        Check(project.has_value(), error);
        TestSparseSectionSkinning();
        Check(InitializeEngine(fs::absolute(argv[0]).parent_path() / "Shaders", false), "Cannot initialize renderer");
        struct Shutdown { ~Shutdown() { ShutdownEngine(); } } shutdown;
        const auto& root = project->contentDirectory;
        if (garment)
        {
            const std::wstring action = argv[3];
            Fixture f(root, "Cinderella/Cinderella-Skeletal", action == L"Paint" ?
                fs::absolute(argv[4]).parent_path() / "PaintCache" : project->rootDirectory / "Saved" / "DerivedDataCache" / "Animation");
            if (action == L"Gpu") { TestGarmentGpuCases(report); }
            else if (action == L"Paint") { TestClothPaint(f, argv[4]); }
            else if (action == L"Hair") { TestHairPaint(f, argv[4]); }
            else if (action == L"HairSolvers") { TestHairSolvers(f, argv[4]); }
            else if (action == L"HairContacts") { TestHairContacts(f, argv[4]); }
            else if (action == L"HairDrape") { TestHairDrape(f, argv[4]); }
            else if (action == L"HairRotation") { TestHairRotation(f,argv[4]); }
            else if (action == L"HairFlow") { TestHairFlow(f, argv[4]); }
            else if (action == L"HairIntersections") { TestHairIntersections(f, argv[4]); }
            else if (action == L"HairMotion") { TestHairMotion(f, argv[4], argc == 6 ? fs::path(argv[5]).u8string() : ""); }
            else if (action == L"HairObjects") { TestHairObjects(f, argv[4]); }
            else if (action == L"HairWeights") { TestHairWeights(f, argv[4]); }
            else if (action == L"Chain") { TestChainDynamics(f, argv[4]); }
            else if (action == L"Fitted") { TestFittedJump(f, argv[4]); }
            else if (action == L"Touch") { TestTissueContact(f, argv[4]); }
            else if (action == L"Layers") { TestTissueLayers(f, argv[4]); }
            else if (action == L"Thigh" || action == L"ThighXPBD") { TestThighLayers(f, argv[4], action == L"ThighXPBD"); }
            else if (action == L"RunCompare") { TestRunGarmentReplace(f, argv[4]); }
            else if (action == L"RunContact") { TestRunContact(f, argv[4]); }
            else if (action == L"RunPhysics") { TestRunPhysics(f, argv[4]); }
            else if (action == L"RunDrape") { TestGarmentAir(f); TestGarmentDrape(f, argv[4]); }
            else { TestGarment(f, action, argv[4]); }
            if (action == L"Realtime") { TestGarmentGpuCases(report); }
            MIKU_CORE_INFO("{}", report.str());
            return 0;
        }
        if (jump)
        {
            Fixture f(root, "Cinderella/Cinderella-Skeletal");
            std::ofstream output{fs::path(argv[3])};
            Check(bool(output), "Cannot open jump response file");
            MotionSolver method{};
            if (argc == 5)
            {
                const auto name = fs::path(argv[4]).u8string();
                if (name == "XPBD") { method = MotionSolver::XPBD; }
                else if (name == "VBD") { method = MotionSolver::VBD; }
                else { Check(name == "Legacy", "Unknown comparison solver"); }
            }
            TestJumpStudy(f, &output, argc == 5 ? &method : nullptr);
            output.close();
            Check(bool(output), "Cannot save jump response");
            MIKU_CORE_INFO("{}", report.str());
            return 0;
        }
        {
            Fixture f(root, "BreathYou/BreathYou-Skeletal");
            TestSkirtMotionCases(f.Mesh(), report);
            TestHairAndLevels(f);
            if (argc == 4)
            {
                std::ofstream output{fs::path(argv[3]).parent_path() / "MotionStudy.contacts"};
                output << contacts.str();
                output.close();
                Check(bool(output), "Cannot save the collision sample");
            }
            TestQuality(f);
        }
        {
            Fixture f(root, "Alf/AlfPortrait");
            TestAttachments(f, "Characters/Alf/Animations/Showcase", {},
                            "Characters/Alf/RiflePortrait.gltf", "Characters/Alf/Animations/ShowcaseRifle");
        }
        {
            Fixture f(root, "Cinderella/Cinderella-Skeletal");
            TestCinderellaSkirtCases(f.Mesh(), report);
            TestGarmentMeshCases(f.Mesh(), f.content, report);
            TestGarmentOfflineCases(report);
            TestTrainClothCases(f.Mesh(), report);
            TestTrain(f);
            for (const auto method : {MotionSolver::XPBD, MotionSolver::VBD}) { TestTissueSkin(f, method); }
            TestJumpStudy(f);
            const auto alternate = MotionSolver::VBD;
            TestJumpStudy(f, nullptr, &alternate);
            f.world.NewMap();
            TestTissueLayers(f, {});
            f.world.NewMap();
            TestThighLayers(f, {}, false);
            f.world.NewMap();
            TestAttachments(f, "Characters/Cinderella/Animations/Showcase",
                            {"Characters/Cinderella/CinderellaEffects-Skeletal.gltf", "Characters/Cinderella/CinderellaSwords-Skeletal.gltf"},
                            "Characters/Cinderella/CinderellaHandSword-Skeletal.gltf", "Characters/Cinderella/Animations/ShowcaseSword");
        }
        Fixture f(root, "Feisi/Feisi-Skeletal");
        TestAttachments(f, feisiDir + "Idle", {"Characters/Feisi/FeisiEffects-Skeletal.gltf"});
        TestPresetOverrides(f);
        TestModesAndClothing(f);
        TestFeisiSkirt(f, report);
        TestFrameRates(f);
        TestSettling(f);
        if (argc >= 3)
        {
            Benchmark(f, feisiDir + "Walk", false);
            Fixture skirt(root, "BreathYou/BreathYou-Skeletal");
            Benchmark(skirt, "Animations/WeightShift", true);
            Fixture train(root, "Cinderella/Cinderella-Skeletal");
            Benchmark(train, "Characters/Cinderella/Animations/Showcase", true);
        }
        report << "Secondary motion integration tests passed.\n";
        if (argc == 4)
        {
            std::ofstream output{fs::path(argv[3])};
            output << report.str();
            output.close();
            Check(bool(output), "Cannot write report file");
        }
        MIKU_CORE_INFO("{}", report.str());
        return 0;
    }
    catch (const std::exception& e)
    {
        MIKU_CORE_ERROR("{}Secondary motion test failed: {}", report.str(), e.what());
        return 1;
    }
}
