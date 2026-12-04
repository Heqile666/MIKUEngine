#include "mikupch.h"
#include "GltfSkinImporter.h"
#include "Foundation/Mathematics/MathUtility.h"
#include <cgltf/cgltf.h>
#include <nlohmann/json.hpp>
#include <limits>
#include <unordered_map>
#include <unordered_set>

namespace MIKU
{
    namespace
    {
        bool IsAffine(const glm::mat4& matrix)
        {
            for (int column = 0; column < 4; ++column)
            { if (!glm::all(glm::isfinite(matrix[column]))) { return false; } }
            return matrix[0].w == 0 && matrix[1].w == 0 && matrix[2].w == 0 && matrix[3].w == 1;
        }
        struct JointBranch
        {
            const cgltf_node* node;
            std::int32_t parent;
            glm::mat4 intermediate;
        };

        bool ReadSingleLinkIK(const cgltf_skin& skin, MeshSkeleton& skeleton, std::string& error)
        {
            if (!skin.extras.data) { return true; }
            const nlohmann::json extras = nlohmann::json::parse(skin.extras.data, nullptr, false);
            const nlohmann::json::const_iterator chains = extras.find("mikuSingleLinkIK");
            if (chains == extras.end()) { return true; }
            if (!chains->is_array()) { error = "Expected an array of single-link IK constraints on the skin"; return false; }
            std::unordered_map<std::string, std::uint32_t> indices;
            for (std::size_t i = 0; i < skeleton.bones.size(); ++i)
            { indices.emplace(skeleton.bones[i].name, static_cast<std::uint32_t>(i)); }
            for (const nlohmann::json& chain : *chains)
            {
                const auto readBone = [&](const char* field, std::uint32_t& index)
                {
                    const nlohmann::json::const_iterator it = chain.find(field);
                    const std::string* name = it != chain.end() ? it->get_ptr<const std::string*>() : nullptr;
                    if (!name) { return false; }
                    const std::unordered_map<std::string, std::uint32_t>::const_iterator joint = indices.find(*name);
                    if (joint == indices.end()) { return false; }
                    index = joint->second;
                    return true;
                };
                SingleLinkIK link{};
                if (!readBone("joint", link.joint) || !readBone("effector", link.effector) || !readBone("target", link.target))
                { error = "Unknown or missing bone in a single-link IK constraint"; return false; }
                skeleton.singleLinkIK.push_back(link);
            }
            return true;
        }
    }

    bool ImportGltfSkeleton(const cgltf_data& data, const cgltf_skin& skin, MeshSkeleton& skeleton,
                            std::vector<std::uint32_t>& jointToBone, std::string& error)
    {
        if (!skin.joints_count || skin.joints_count > std::size_t((std::numeric_limits<std::int32_t>::max)()))
        { error = "Invalid glTF joint count"; return false; }
        std::unordered_map<const cgltf_node*, std::size_t> jointIndices;
        std::unordered_set<const cgltf_node*> ancestors;
        for (std::size_t index = 0; index < skin.joints_count; ++index)
        {
            const cgltf_node* joint = skin.joints[index];
            if (!joint || !jointIndices.emplace(joint, index).second)
            { error = "glTF skin contains an invalid or duplicate joint"; return false; }
            for (const cgltf_node* node = joint; node && ancestors.insert(node).second; node = node->parent) {}
        }
        std::vector<float> inverseBind;
        if (const cgltf_accessor* matrices = skin.inverse_bind_matrices)
        {
            if (matrices->type != cgltf_type_mat4 || matrices->component_type != cgltf_component_type_r_32f ||
                matrices->count < skin.joints_count || (matrices->buffer_view && matrices->buffer_view->stride))
            { error = "Expected one glTF float MAT4 inverse bind per joint"; return false; }
            inverseBind.resize(matrices->count * 16);
            if (cgltf_accessor_unpack_floats(matrices, inverseBind.data(), inverseBind.size()) != inverseBind.size())
            { error = "Cannot read glTF inverse bind matrices"; return false; }
        }
        jointToBone.resize(skin.joints_count);
        skeleton.bones.reserve(skin.joints_count);
        std::unordered_set<std::string> names;
        std::vector<JointBranch> pending;
        for (std::size_t i = data.nodes_count; i > 0; --i)
        {
            const cgltf_node* node = &data.nodes[i-1];
            if (!node->parent && ancestors.count(node)) { pending.push_back({node, -1, glm::mat4(1.f)}); }
        }
        while (!pending.empty())
        {
            JointBranch branch = pending.back();
            pending.pop_back();
            glm::mat4 local;
            cgltf_node_transform_local(branch.node, glm::value_ptr(local));
            branch.intermediate *= local;
            if (!IsAffine(branch.intermediate)) { error = "Invalid glTF joint transform"; return false; }
            const std::unordered_map<const cgltf_node*, std::size_t>::const_iterator joint = jointIndices.find(branch.node);
            if (joint != jointIndices.end())
            {
                MeshBone bone;
                bone.name = branch.node->name && *branch.node->name ? branch.node->name : "Joint " + std::to_string(joint->second);
                if (!names.insert(bone.name).second) { error = "Ambiguous glTF bone name: " + bone.name; return false; }
                bone.parent = branch.parent;
                bone.localBind = branch.intermediate;
                if (!inverseBind.empty()) { bone.inverseBind = glm::make_mat4(inverseBind.data() + joint->second * 16); }
                if (!IsAffine(bone.inverseBind)) { error = "Invalid inverse bind matrix on " + bone.name; return false; }
                branch.parent = static_cast<std::int32_t>(skeleton.bones.size());
                branch.intermediate = glm::mat4(1.f);
                jointToBone[joint->second] = static_cast<std::uint32_t>(branch.parent);
                skeleton.bones.push_back(std::move(bone));
            }
            for (std::size_t i = branch.node->children_count; i > 0; --i)
            {
                const cgltf_node* child = branch.node->children[i-1];
                if (ancestors.count(child)) { pending.push_back({child, branch.parent, branch.intermediate}); }
            }
        }
        if (skeleton.bones.size() != skin.joints_count) { error = "Disconnected glTF joint hierarchy"; return false; }
        return ReadSingleLinkIK(skin, skeleton, error);
    }
}
