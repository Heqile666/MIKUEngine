#include "mikupch.h"
#include "MeshSkinning.h"
#include "Foundation/Log/Log.h"
#include "Foundation/Mathematics/MathUtility.h"
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>
#include <set>
#include <execution>
#include <numeric>

namespace MIKU
{
    namespace
    {
        using Rotations = std::map<std::string, glm::vec3>;

        using JointTransform = MeshSkinning::JointTransform;

        glm::mat4 PosedLocal(const MeshBone& bone, const BonePose& pose)
        {
            return glm::scale(glm::translate(bone.localBind, pose.translation) * glm::mat4_cast(pose.rotation), pose.scale);
        }

        glm::mat4 JointToModel(const MeshSkeleton& skeleton, const std::vector<BonePose>& pose, std::int32_t joint)
        {
            glm::mat4 result(1.f);
            while (joint >= 0)
            {
                const MeshBone& bone = skeleton.bones[joint];
                result = PosedLocal(bone, pose[joint]) * result;
                joint = bone.parent;
            }
            return result;
        }

        glm::vec3 TargetInJointSpace(const MeshSkeleton& skeleton, const std::vector<BonePose>& pose, const SingleLinkIK& link)
        {
            const glm::mat4 joint = JointToModel(skeleton, pose, link.joint);
            if (std::abs(glm::determinant(glm::mat3(joint))) < 1e-10f) { return glm::vec3(0.f); }
            return glm::inverse(joint) * JointToModel(skeleton, pose, link.target)[3];
        }

        void SolveSingleLinkIK(const MeshSkeleton& skeleton, std::vector<BonePose>& pose,
                               const std::vector<BonePose>* baked)
        {
            // Work in the current joint's space. Post-multiplication retains its existing twist.
            for (const SingleLinkIK& link : skeleton.singleLinkIK)
            {
                const glm::vec3 goal = TargetInJointSpace(skeleton, pose, link);
                // Layer a manual edit on the baked result, preserving IK switches and offsets from the source motion.
                const glm::vec3 from = baked ? TargetInJointSpace(skeleton, *baked, link) :
                    glm::vec3(PosedLocal(skeleton.bones[link.effector], pose[link.effector])[3]);
                if (glm::dot(goal, goal) < 1e-12f || glm::dot(from, from) < 1e-12f) { continue; }
                const glm::quat aim(from, goal);
                const glm::vec3 axis(aim.x, aim.y, aim.z);
                if (glm::dot(axis, axis) < 1e-12f) { continue; }
                BonePose& driver = pose[link.joint];
                driver.rotation = glm::normalize(driver.rotation * aim);
            }
        }

        struct BonePalette
        {
            std::vector<JointTransform> transforms;
            std::vector<std::uint8_t> changed;
        };

        BonePalette Evaluate(const MeshSkinning& skin, const std::vector<BonePose>* previous, const std::vector<BonePose>& next,
                             std::vector<glm::mat4>& globals)
        {
            const size_t count = skin.skeleton.bones.size();
            BonePalette palette;
            if (previous) { globals = skin.referenceGlobals; palette.transforms = skin.referenceTransforms; }
            else { globals.resize(count); palette.transforms.resize(count); }
            std::vector<std::uint8_t> posed(count);
            palette.changed.resize(count);
            const BonePose identity;
            for (std::uint32_t index : skin.evaluationOrder)
            {
                const MeshBone& bone = skin.skeleton.bones[index];
                const BonePose& pose = next.empty() ? identity : next[index];
                const bool edited = pose.translation != identity.translation || pose.rotation != identity.rotation || pose.scale != identity.scale;
                if (!previous || (bone.parent >= 0 && palette.changed[bone.parent])) { palette.changed[index] = 1; }
                else
                {
                    const BonePose& old = previous->empty() ? identity : (*previous)[index];
                    palette.changed[index] = old.translation != pose.translation || old.rotation != pose.rotation || old.scale != pose.scale;
                }
                // Unedited branches already have their component-space transform and normal matrix.
                posed[index] = edited || (bone.parent >= 0 && posed[bone.parent]);
                if (previous && !posed[index]) { continue; }
                glm::mat4 local = bone.localBind;
                if (edited) { local = PosedLocal(bone, pose); }
                globals[index] = bone.parent < 0 ? local : globals[bone.parent] * local;
                const glm::mat4 matrix = globals[index] * bone.inverseBind;
                const glm::mat3 linear(matrix);
                const glm::mat3 normal = std::abs(glm::determinant(linear)) > 1e-10f ? glm::transpose(glm::inverse(linear)) : linear;
                JointTransform& transform = palette.transforms[index];
                if (!skin.sphericalDeforms.empty()) { transform.rotation = glm::normalize(glm::quat_cast(linear)); }
                for (int row = 0; row < 3; ++row)
                {
                    for (int col = 0; col < 4; ++col) { transform.position[row][col] = matrix[col][row]; }
                    for (int col = 0; col < 3; ++col) { transform.normal[row][col] = normal[col][row]; }
                }
            }
            return palette;
        }

        // Apply the affine rows directly to each point/normal. This loop also runs in the interactive Debug editor.
        void SkinVertex(const SceneVertex& bind, const SkinInfluences& influence, const JointTransform* transforms,
                        SceneVertex& vertex)
        {
            const float* weights = glm::value_ptr(influence.weights);
            const std::uint32_t* joints = glm::value_ptr(influence.joints);
            float position[3]{}, normal[3]{}, tangent[3]{};
            bool weighted = false;
            for (int i = 0; i < 4; ++i)
            {
                const float weight = weights[i];
                if (weight == 0) { continue; }
                weighted = true;
                const JointTransform& joint = transforms[joints[i]];
                for (int axis = 0; axis < 3; ++axis)
                {
                    const float* p = joint.position[axis];
                    const float* n = joint.normal[axis];
                    position[axis] += weight * (p[0]*bind.position.x + p[1]*bind.position.y + p[2]*bind.position.z + p[3]);
                    tangent[axis] += weight * (p[0]*bind.tangent.x + p[1]*bind.tangent.y + p[2]*bind.tangent.z);
                    normal[axis] += weight * (n[0]*bind.normal.x + n[1]*bind.normal.y + n[2]*bind.normal.z);
                }
            }
            if (!weighted) { vertex = bind; return; }
            vertex.position = {position[0], position[1], position[2]};
            const float n2 = normal[0]*normal[0] + normal[1]*normal[1] + normal[2]*normal[2];
            if (n2 > 1e-16f)
            {
                const float scale = 1.f / std::sqrt(n2);
                vertex.normal = {normal[0]*scale, normal[1]*scale, normal[2]*scale};
            }
            else { vertex.normal = bind.normal; }
            vertex.uv = bind.uv;
            vertex.uv1 = bind.uv1;
            vertex.color = bind.color;
            const glm::vec3 axis = glm::make_vec3(tangent);
            vertex.tangent = glm::dot(axis, axis) > 1e-16f ? glm::vec4(glm::normalize(axis), bind.tangent.w) : bind.tangent;
        }

        glm::vec3 TransformPoint(const JointTransform& joint, const glm::vec3& point)
        {
            const glm::vec4 value(point, 1.f);
            return {glm::dot(glm::make_vec4(joint.position[0]), value), glm::dot(glm::make_vec4(joint.position[1]), value),
                    glm::dot(glm::make_vec4(joint.position[2]), value)};
        }

        void SkinSphericalVertex(const SceneVertex& bind, const SkinInfluences& influence, const SphericalDeform& pivots,
                                 const JointTransform* transforms, SceneVertex& vertex)
        {
            const JointTransform& first = transforms[influence.joints.x];
            const JointTransform& second = transforms[influence.joints.y];
            const glm::quat rotation = glm::slerp(first.rotation, second.rotation, influence.weights.y);
            vertex.position = rotation * (bind.position - pivots.center) +
                influence.weights.x * TransformPoint(first, pivots.anchor0) +
                influence.weights.y * TransformPoint(second, pivots.anchor1);
            vertex.normal = rotation * bind.normal;
            vertex.uv = bind.uv;
            vertex.uv1 = bind.uv1;
            vertex.color = bind.color;
            vertex.tangent = glm::vec4(rotation * glm::vec3(bind.tangent), bind.tangent.w);
        }

        void SkinCorner(const MeshSkinning& skin, std::size_t corner, const JointTransform* transforms,
                        const glm::vec3* offset, SceneVertex& vertex)
        {
            const SkinInfluences& influence = skin.influences[corner];
            const SceneVertex& source = skin.bindVertices[corner];
            SceneVertex adjusted;
            if (offset) { adjusted = source; adjusted.position += *offset; }
            const SceneVertex& bind = offset ? adjusted : source;
            if (influence.sphericalDeform == UINT32_MAX) { SkinVertex(bind, influence, transforms, vertex); }
            else { SkinSphericalVertex(bind, influence, skin.sphericalDeforms[influence.sphericalDeform], transforms, vertex); }
        }

        glm::vec3 MixDirection(const glm::vec3& authored, const glm::vec3& solved, float weight)
        {
            const auto v = glm::mix(authored, solved, weight);
            // Opposing directions can cancel at half weight. Preserve a valid endpoint in that case.
            return glm::dot(v, v) > 1.e-12f ? glm::normalize(v) : (weight <= .5f ? authored : solved);
        }

        void DeformBlocks(const MeshSkinning& skin, const BonePalette& palette, const std::vector<std::uint32_t>& blocks,
                          std::vector<SceneVertex>& vertices, std::vector<MeshSkinning::Bounds>& bounds,
                          const std::vector<float>& weights = {})
        {
            const JointTransform* transforms = palette.transforms.data();
            SceneVertex* output = vertices.data();
            const auto deform = [&](std::uint32_t index)
            {
                const MeshSkinning::VertexBlock& block = skin.blocks[index];
                const size_t end = size_t(block.first) + block.count;
                MeshSkinning::Bounds box{};
                // Accumulate sparse position deltas in bind space before skinning.
                // Each parallel task owns only its block's scratch positions.
                glm::vec3 offsets[MeshSkinning::VerticesPerBlock];
                const bool morphed = skin.MorphOffsets(index, weights, offsets);
                for (size_t i = block.first; i < end; ++i)
                {
                    SceneVertex& vertex = output[i];
                    SkinCorner(skin, i, transforms, morphed ? &offsets[i - block.first] : nullptr, vertex);
                    if (i == block.first) { box = {vertex.position, vertex.position}; }
                    else { box.minimum = glm::min(box.minimum, vertex.position); box.maximum = glm::max(box.maximum, vertex.position); }
                }
                bounds[index] = box;
            };
            if (blocks.size() >= 32) { std::for_each(std::execution::par, blocks.begin(), blocks.end(), deform); }
            else { std::for_each(blocks.begin(), blocks.end(), deform); }
        }
    }

    bool MeshSkinning::MorphOffsets(std::size_t index, const std::vector<float>& weights,
                                   glm::vec3 (&offsets)[VerticesPerBlock]) const
    {
        if (weights.empty()) { return false; }
        const auto block = blocks[index];
        bool morphed = false;
        for (const auto& morph : morphsByBlock[index])
        {
            const float weight = weights[morph.target];
            if (!weight) { continue; }
            if (!morphed) { std::fill_n(offsets, block.count, glm::vec3(0.f)); morphed = true; }
            for (const auto& delta : morph.deltas) { offsets[delta.vertex - block.first] += weight * delta.position; }
        }
        return morphed;
    }

    bool MeshSkinning::Initialize(const SceneAsset& asset, std::string* error)
    {
        if (!asset.skeleton || asset.skeleton->bones.empty() || asset.vertices.size() != asset.skinWeights.size())
        { return Log::Error("A skinned mesh requires bones and weights for every vertex", error); }
        const std::vector<MeshBone>& bones = asset.skeleton->bones;
        std::set<std::string> names;
        std::vector<std::vector<std::uint32_t>> children(bones.size());
        evaluationOrder.clear();
        for (size_t i = 0; i < bones.size(); ++i)
        {
            const MeshBone& bone = bones[i];
            if (bone.name.empty() || !names.insert(bone.name).second || bone.parent < -1 ||
                (bone.parent >= 0 && static_cast<size_t>(bone.parent) >= bones.size()))
            { return Log::Error("Invalid skeleton bone name or parent", error); }
            for (int c = 0; c < 4; ++c)
            {
                for (int r = 0; r < 4; ++r)
                {
                    if (!std::isfinite(bone.localBind[c][r]) || !std::isfinite(bone.inverseBind[c][r]))
                    { return Log::Error("Non-finite bind transform on " + bone.name, error); }
                }
            }
            if (bone.parent < 0) { evaluationOrder.push_back(static_cast<std::uint32_t>(i)); }
            else { children[bone.parent].push_back(static_cast<std::uint32_t>(i)); }
        }
        for (size_t i = 0; i < evaluationOrder.size(); ++i)
        {
            const std::vector<std::uint32_t>& level = children[evaluationOrder[i]];
            evaluationOrder.insert(evaluationOrder.end(), level.begin(), level.end());
        }
        if (evaluationOrder.size() != bones.size()) { return Log::Error("Cycle in skeleton hierarchy", error); }
        for (const SingleLinkIK& link : asset.skeleton->singleLinkIK)
        {
            if (link.joint >= bones.size() || link.effector >= bones.size() || link.target >= bones.size() ||
                bones[link.effector].parent != static_cast<std::int32_t>(link.joint))
            { return Log::Error("A single-link IK effector must be a child of its joint", error); }
            for (std::int32_t i = static_cast<std::int32_t>(link.target); i >= 0; i = bones[i].parent)
            {
                if (static_cast<std::uint32_t>(i) == link.joint)
                { return Log::Error("A single-link IK target cannot depend on its joint", error); }
            }
        }
        sphericalDeforms = asset.sphericalDeforms;
        for (const SphericalDeform& deform : sphericalDeforms)
        {
            if (!glm::all(glm::isfinite(deform.center)) || !glm::all(glm::isfinite(deform.anchor0)) ||
                !glm::all(glm::isfinite(deform.anchor1))) { return Log::Error("Invalid spherical skin pivots", error); }
        }
        influences = asset.skinWeights;
        sourceCorners.clear();
        sourceCorners.reserve(asset.sections.size());
        for (const auto& section : asset.sections) { sourceCorners.push_back(section.sourceCorners); }
        for (SkinInfluences& vertex : influences)
        {
            float total = 0;
            for (int i = 0; i < 4; ++i)
            {
                const float weight = vertex.weights[i];
                if (!std::isfinite(weight) || weight < 0 || (weight > 0 && vertex.joints[i] >= bones.size()))
                { return Log::Error("Invalid skin weight or bone index", error); }
                total += weight;
            }
            if (!std::isfinite(total)) { return Log::Error("Invalid skin weight sum", error); }
            if (vertex.sphericalDeform != UINT32_MAX && (vertex.sphericalDeform >= sphericalDeforms.size() ||
                vertex.joints.x >= bones.size() || vertex.joints.y >= bones.size() ||
                vertex.weights.z != 0.f || vertex.weights.w != 0.f || total <= 0.f))
            { return Log::Error("Spherical skinning requires two valid joint slots and a positive weight sum", error); }
            if (total > 0) { vertex.weights /= total; }
        }
        skeleton = *asset.skeleton;
        bindVertices = asset.vertices;
        blocks.clear();
        blocksByJoint.assign(bones.size(), {});
        std::vector<size_t> lastBlock(bones.size(), SIZE_MAX);
        std::vector<std::uint32_t> allBlocks;
        for (size_t first = 0; first < bindVertices.size(); first += VerticesPerBlock)
        {
            const std::uint32_t count = static_cast<std::uint32_t>((std::min)(size_t(VerticesPerBlock), bindVertices.size() - first));
            const std::uint32_t index = static_cast<std::uint32_t>(blocks.size());
            blocks.push_back({static_cast<std::uint32_t>(first), count});
            allBlocks.push_back(index);
            for (size_t i = first; i < first + count; ++i)
            {
                for (int j = 0; j < 4; ++j)
                {
                    if (influences[i].weights[j] == 0) { continue; }
                    const std::uint32_t joint = influences[i].joints[j];
                    if (lastBlock[joint] == index) { continue; }
                    lastBlock[joint] = index;
                    blocksByJoint[joint].push_back(index);
                }
            }
        }
        morphNames.clear();
        morphsByBlock.assign(blocks.size(), {});
        names.clear();
        for (const MorphTarget& target : asset.morphTargets)
        {
            if (target.name.empty() || !names.insert(target.name).second)
            { return Log::Error("Invalid morph target name", error); }
            const size_t index = morphNames.size();
            morphNames.push_back(target.name);
            for (const MorphDelta& delta : target.deltas)
            {
                if (delta.vertex >= bindVertices.size() || !std::isfinite(delta.position.x) ||
                    !std::isfinite(delta.position.y) || !std::isfinite(delta.position.z))
                { return Log::Error("Invalid morph target position or vertex", error); }
                auto& block = morphsByBlock[delta.vertex / VerticesPerBlock];
                if (block.empty() || block.back().target != index) { block.push_back({index, {}}); }
                block.back().deltas.push_back(delta);
            }
        }
        referenceVertices.resize(bindVertices.size());
        referenceBounds.resize(blocks.size());
        BonePalette reference = Evaluate(*this, nullptr, {}, referenceGlobals);
        DeformBlocks(*this, reference, allBlocks, referenceVertices, referenceBounds);
        referenceTransforms = std::move(reference.transforms);
        return true;
    }

    std::vector<BonePose> MeshSkinning::ComposePose(const std::vector<BonePose>& sampled, const Rotations& adjustments,
                                                    bool constraintsBaked) const
    {
        if (!sampled.empty() && sampled.size() != skeleton.bones.size())
        {
            Log::Error("Animation pose size does not match the target skeleton");
            return {};
        }
        std::vector<BonePose> local = sampled;
        if (!adjustments.empty())
        {
            if (local.empty()) { local.resize(skeleton.bones.size()); }
            for (std::size_t i = 0; i < skeleton.bones.size(); ++i)
            {
                const Rotations::const_iterator adjustment = adjustments.find(skeleton.bones[i].name);
                if (adjustment != adjustments.end())
                { local[i].rotation *= glm::quat(glm::radians(adjustment->second)); }
            }
        }
        if (!local.empty() && (!constraintsBaked || !adjustments.empty()))
        { SolveSingleLinkIK(skeleton, local, constraintsBaked && !sampled.empty() ? &sampled : nullptr); }
        return local;
    }

    void MeshSkinning::ComputeGlobals(const std::vector<BonePose>& local, std::vector<glm::mat4>& globals) const
    {
        if (local.empty()) { globals = referenceGlobals; return; }
        if (local.size() != skeleton.bones.size()) { globals.clear(); return; }
        globals.resize(local.size());
        for (const auto index : evaluationOrder)
        {
            const auto& bone = skeleton.bones[index];
            const auto transform = PosedLocal(bone, local[index]);
            globals[index] = bone.parent < 0 ? transform : globals[bone.parent] * transform;
        }
    }

    void MeshSkinning::UpdatePose(const Rotations& previous, const Rotations& next, std::vector<SceneVertex>& output,
                                  std::vector<Bounds>& bounds, std::vector<std::uint32_t>& changedBlocks) const
    {
        UpdateLocalPose(ComposePose({}, previous), ComposePose({}, next), output, bounds, changedBlocks);
    }

    void MeshSkinning::UpdateLocalPose(const std::vector<BonePose>& previous, const std::vector<BonePose>& next,
                                       std::vector<SceneVertex>& output, std::vector<Bounds>& bounds,
                                       std::vector<std::uint32_t>& changedBlocks, std::vector<glm::mat4>* modelTransforms,
                                       const std::vector<float>& previousMorphs, const std::vector<float>& nextMorphs,
                                       const std::vector<std::uint32_t>* restoreBlocks) const
    {
        changedBlocks.clear();
        const std::size_t count = skeleton.bones.size();
        if ((!previous.empty() && previous.size() != count) || (!next.empty() && next.size() != count))
        {
            Log::Error("Cannot deform a mesh with a pose for a different skeleton");
            return;
        }
        if ((!previousMorphs.empty() && previousMorphs.size() != morphNames.size()) ||
            (!nextMorphs.empty() && nextMorphs.size() != morphNames.size()))
        { Log::Error("Morph weights do not match the mesh"); return; }
        if (output.empty()) { output = referenceVertices; bounds = referenceBounds; }
        std::vector<glm::mat4> globals;
        const BonePalette palette = Evaluate(*this, &previous, next, modelTransforms ? *modelTransforms : globals);
        std::vector<std::uint8_t> dirty(blocks.size());
        // Last frame's cloth offsets must be removed even when its bone palette
        // is unchanged, or when simulation was turned off between frames.
        if (restoreBlocks)
        {
            for (const auto block : *restoreBlocks) { if (block < dirty.size()) { dirty[block] = 1; } }
        }
        for (size_t joint = 0; joint < palette.changed.size(); ++joint)
        {
            if (!palette.changed[joint]) { continue; }
            for (std::uint32_t block : blocksByJoint[joint]) { dirty[block] = 1; }
        }
        for (size_t i = 0; i < dirty.size(); ++i)
        {
            if (!dirty[i] && (!previousMorphs.empty() || !nextMorphs.empty()))
            {
                for (const auto& morph : morphsByBlock[i])
                {
                    const float oldWeight = previousMorphs.empty() ? 0.f : previousMorphs[morph.target];
                    const float weight = nextMorphs.empty() ? 0.f : nextMorphs[morph.target];
                    if (weight != oldWeight) { dirty[i] = 1; break; }
                }
            }
            if (dirty[i]) { changedBlocks.push_back(static_cast<std::uint32_t>(i)); }
        }
        DeformBlocks(*this, palette, changedBlocks, output, bounds, nextMorphs);
    }

    std::vector<std::uint32_t> MeshSkinning::OverwriteVertices(const std::vector<BonePose>& local, const std::vector<float>& morphs,
                                                               std::vector<SectionRange> ranges, std::vector<SceneVertex>& vertices,
                                                               std::vector<glm::mat4>& globals) const
    {
        if (ranges.empty()) { return {}; }
        std::sort(ranges.begin(), ranges.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        // Adjacent sections may share a dirty block, but have different weights.
        struct Work { std::uint32_t index; bool dirty = false; };
        std::vector<Work> work;
        for (const auto range : ranges)
        {
            if (!range.count) { continue; }
            const auto first = (std::max)(range.first / VerticesPerBlock, work.empty() ? 0u : work.back().index + 1u);
            const auto last = (range.first + range.count - 1) / VerticesPerBlock;
            for (auto block = first; block <= last; ++block) { work.push_back({block}); }
        }

        const std::vector<BonePose> reference;
        const auto palette = Evaluate(*this, &reference, local, globals);
        const auto apply = [&](Work& item)
        {
            const auto block = blocks[item.index];
            const auto end = block.first + block.count;
            glm::vec3 offsets[VerticesPerBlock];
            const bool morphed = MorphOffsets(item.index, morphs, offsets);
            for (auto range = std::partition_point(ranges.begin(), ranges.end(), [&](const auto& r) {
                    return r.first + r.count <= block.first;
                 }); range != ranges.end() && range->first < end; ++range)
            {
                const float weight = range->physicsWeight;
                if (weight >= 1.f) { continue; }
                const auto until = (std::min)(range->first + range->count, end);
                for (auto i = (std::max)(range->first, block.first); i < until; ++i)
                {
                    SceneVertex source;
                    SkinCorner(*this, i, palette.transforms.data(), morphed ? &offsets[i - block.first] : nullptr, source);
                    auto& vertex = vertices[i];
                    if (source.position == vertex.position && source.normal == vertex.normal && source.tangent == vertex.tangent)
                    { continue; }
                    if (weight > 0.f)
                    {
                        source.position = glm::mix(source.position, vertex.position, weight);
                        source.normal = MixDirection(source.normal, vertex.normal, weight);
                        source.tangent = glm::vec4(MixDirection(glm::vec3(source.tangent), glm::vec3(vertex.tangent), weight),
                                                   source.tangent.w);
                    }
                    vertex = source;
                    item.dirty = true;
                }
            }
        };
        if (work.size() >= 32) { std::for_each(std::execution::par, work.begin(), work.end(), apply); }
        else { std::for_each(work.begin(), work.end(), apply); }
        std::vector<std::uint32_t> dirty;
        for (const auto& item : work) { if (item.dirty) { dirty.push_back(item.index); } }
        return dirty;
    }

    void MeshSkinning::Deform(const Rotations& rotations, std::vector<SceneVertex>& output) const
    {
        output = referenceVertices;
        std::vector<Bounds> bounds = referenceBounds;
        std::vector<std::uint32_t> changed;
        UpdatePose({}, rotations, output, bounds, changed);
    }

    MeshSkinning::Bounds MeshSkinning::GetBounds(std::uint32_t first, std::uint32_t count, const std::vector<SceneVertex>& vertices,
                                                 const std::vector<Bounds>& blockBounds) const
    {
        Bounds box{vertices[first].position, vertices[first].position};
        const size_t end = size_t(first) + count;
        for (size_t i = first; i < end;)
        {
            const size_t block = i / VerticesPerBlock;
            if (i == blocks[block].first && i + blocks[block].count <= end)
            {
                box.minimum = glm::min(box.minimum, blockBounds[block].minimum);
                box.maximum = glm::max(box.maximum, blockBounds[block].maximum);
                i += blocks[block].count;
            }
            else
            {
                box.minimum = glm::min(box.minimum, vertices[i].position);
                box.maximum = glm::max(box.maximum, vertices[i].position);
                ++i;
            }
        }
        return box;
    }
}
