#include "TargetSkeleton.h"
#include "Engine/AssetManagement/GltfFileUri.h"
#include <Saba/Model/MMD/MMDModel.h>
#define CGLTF_IMPLEMENTATION
#include <cgltf/cgltf.h>
#include <glm/gtc/type_ptr.hpp>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <set>

namespace mmdtool
{
    namespace
    {
        glm::mat4 GlobalBind(const cgltf_node& node)
        {
            glm::mat4 matrix(1.f);
            cgltf_node_transform_world(&node, glm::value_ptr(matrix));
            return matrix;
        }

        bool IsRigid(const glm::mat4& matrix)
        {
            const glm::mat3 basis(matrix);
            const glm::mat3 gram = glm::transpose(basis) * basis;
            for (int i = 0; i < 3; ++i)
            {
                if (!std::isfinite(matrix[3][i])) { return false; }
                for (int j = 0; j < 3; ++j)
                {
                    if (!(std::abs(gram[i][j] - (i == j ? 1.f : 0.f)) < .001f)) { return false; }
                }
            }
            return glm::determinant(basis) > 0.f;
        }
    }

    bool LoadTargetSkeleton(const std::filesystem::path& file, saba::MMDModel& source, TargetSkeleton& target)
    {
        std::ifstream input(file, std::ios::binary | std::ios::ate);
        if (!input) { std::cerr << "Cannot open the target glTF.\n"; return false; }
        const std::streamoff size = input.tellg();
        if (size <= 0) { std::cerr << "Empty target glTF.\n"; return false; }
        std::vector<char> bytes(static_cast<std::size_t>(size));
        input.seekg(0);
        if (!input.read(bytes.data(), size)) { std::cerr << "Cannot read the target glTF.\n"; return false; }
        cgltf_options options{};
        cgltf_data* raw = nullptr;
        if (cgltf_parse(&options, bytes.data(), bytes.size(), &raw) != cgltf_result_success)
        { std::cerr << "Invalid target glTF.\n"; return false; }
        const std::unique_ptr<cgltf_data, decltype(&cgltf_free)> data(raw, cgltf_free);
        if (cgltf_validate(data.get()) != cgltf_result_success || data->skins_count != 1 || !data->skins[0].joints_count)
        { std::cerr << "The target must be a valid glTF with one skin.\n"; return false; }

        const cgltf_skin& skin = data->skins[0];
        if (skin.extras.data)
        {
            const nlohmann::json extras = nlohmann::json::parse(skin.extras.data, nullptr, false);
            const nlohmann::json::const_iterator reference = extras.find("mikuSkeleton");
            if (reference != extras.end())
            {
                if (!reference->is_string()) { std::cerr << "Invalid mikuSkeleton reference.\n"; return false; }
                std::filesystem::path path;
                if (!MIKU::DecodeGltfFileUri(reference->get_ref<const std::string&>(), path) ||
                    _wcsicmp(path.extension().c_str(), L".skeleton") != 0)
                { std::cerr << "Expected a mesh-relative .skeleton path.\n"; return false; }
                target.skeletonFile = file.parent_path() / path;
            }
        }
        const std::set<const cgltf_node*> joints(skin.joints, skin.joints + skin.joints_count);
        saba::MMDNodeManager& nodes = *source.GetNodeManager();
        std::map<const cgltf_node*, saba::MMDNode*> mapping;
        std::set<saba::MMDNode*> used;
        for (const cgltf_node* joint : joints)
        {
            saba::MMDNode* node = joint->name ? nodes.GetMMDNode(joint->name) : nullptr;
            if (!node || !used.insert(node).second)
            {
                std::cerr << "Target joint is missing or ambiguous in the original PMX: "
                          << (joint->name ? joint->name : "(unnamed)") << '\n';
                return false;
            }
            mapping.emplace(joint, node);
        }

        std::vector<float> scaleRatios;
        for (std::size_t index = 0; index < skin.joints_count; ++index)
        {
            const cgltf_node* joint = skin.joints[index];
            const cgltf_node* parent = joint->parent;
            while (parent && !joints.count(parent)) { parent = parent->parent; }
            saba::MMDNode* node = mapping.at(joint);
            saba::MMDNode* ancestor = node->GetParent();
            while (ancestor && !used.count(ancestor)) { ancestor = ancestor->GetParent(); }
            if (ancestor != (parent ? mapping.at(parent) : nullptr))
            { std::cerr << "PMX and target parent chains differ at " << joint->name << '\n'; return false; }

            const glm::mat4 bind = parent ? glm::inverse(GlobalBind(*parent)) * GlobalBind(*joint) : GlobalBind(*joint);
            if (!IsRigid(bind))
            { std::cerr << "A non-rigid target bind is unsupported at " << joint->name << '\n'; return false; }
            if (parent)
            {
                const glm::mat4 sourceBind = ancestor->GetInverseInitTransform() * glm::inverse(node->GetInverseInitTransform());
                const float sourceLength = glm::length(glm::vec3(sourceBind[3]));
                const float targetLength = glm::length(glm::vec3(bind[3]));
                if (sourceLength > 1e-5f && targetLength > 1e-6f)
                { scaleRatios.push_back(targetLength / sourceLength); }
            }
            target.bones.push_back({joint->name, node, ancestor, glm::inverse(bind)});
        }
        if (scaleRatios.empty()) { std::cerr << "Cannot infer the PMX to glTF unit scale from this rig.\n"; return false; }
        std::sort(scaleRatios.begin(), scaleRatios.end());
        target.unitScale = scaleRatios[scaleRatios.size() / 2];
        for (const TargetBone& joint : target.bones)
        {
            glm::mat4 sourceBind = glm::inverse(joint.source->GetInverseInitTransform());
            if (joint.sourceParent) { sourceBind = joint.sourceParent->GetInverseInitTransform() * sourceBind; }
            const glm::vec3 expected = glm::vec3(sourceBind[3]) * target.unitScale;
            const glm::vec3 actual = glm::vec3(glm::inverse(joint.inverseLocalBind)[3]);
            if (glm::length(actual - expected) > 1e-4f + .02f * glm::length(expected))
            { std::cerr << "Incompatible glTF bind offsets or axes at " << joint.name << "; use this PMX's exported rig.\n"; return false; }
        }
        return true;
    }
}
