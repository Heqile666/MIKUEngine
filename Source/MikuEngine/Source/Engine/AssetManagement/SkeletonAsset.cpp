#include "mikupch.h"
#include "SkeletonAsset.h"
#include "SceneAsset.h"
#include "Foundation/IO/TextFile.h"
#include <nlohmann/json.hpp>
#include <cmath>
#include <fstream>
#include <set>

namespace MIKU
{
    namespace
    {
        using Json = nlohmann::json;

        bool Close(float a, float b)
        {
            // Account for glTF TRS composition and decimal serialization, in local bone space.
            return std::abs(a - b) <= 1e-5f * (1.f + (std::max)(std::abs(a), std::abs(b)));
        }

        bool ValidateHierarchy(const SkeletonAsset& skeleton, std::string* error)
        {
            if (skeleton.bones.empty()) { return Log::Error("A skeleton requires at least one bone", error); }
            std::set<std::string> completed;
            for (const std::pair<const std::string, SkeletonAsset::Bone>& bone : skeleton.bones)
            {
                const glm::mat4& matrix = bone.second.localBind;
                if (bone.first.empty() || bone.first.find('\0') != std::string::npos ||
                    matrix[0].w != 0.f || matrix[1].w != 0.f || matrix[2].w != 0.f || matrix[3].w != 1.f)
                { return Log::Error("Invalid name or affine reference transform on bone " + bone.first, error); }
                const std::string* name = &bone.first;
                std::set<std::string> chain;
                while (!name->empty() && !completed.count(*name))
                {
                    const std::map<std::string, SkeletonAsset::Bone>::const_iterator found = skeleton.bones.find(*name);
                    if (found == skeleton.bones.end()) { return Log::Error("Unknown skeleton parent: " + *name, error); }
                    if (!chain.insert(*name).second) { return Log::Error("Cycle in skeleton at " + *name, error); }
                    name = &found->second.parent;
                }
                completed.merge(chain);
            }
            return true;
        }
    }

    SkeletonAsset SkeletonAsset::FromMesh(const MeshSkeleton& mesh)
    {
        SkeletonAsset result;
        for (const MeshBone& bone : mesh.bones)
        {
            if (bone.parent < -1 || (bone.parent >= 0 && std::size_t(bone.parent) >= mesh.bones.size()) ||
                bone.name.empty() || result.bones.count(bone.name))
            { Log::Error("Invalid mesh bone name or parent: " + bone.name); return {}; }
            const std::string parent = bone.parent < 0 ? std::string() : mesh.bones[bone.parent].name;
            result.bones.emplace(bone.name, Bone{parent, bone.localBind});
        }
        return result;
    }

    std::string SkeletonAsset::CompatibilityError(const MeshSkeleton& mesh) const
    {
        return CompatibilityError(FromMesh(mesh));
    }

    std::string SkeletonAsset::CompatibilityError(const SkeletonAsset& target) const
    {
        for (const std::pair<const std::string, Bone>& source : bones)
        {
            const std::map<std::string, Bone>::const_iterator found = target.bones.find(source.first);
            if (found == target.bones.end()) { return "Missing skeleton bone: " + source.first; }
            // A mesh can subdivide a shared segment with unanimated,
            // translation-only intermediate joints. Their bind transforms
            // must compose back to exactly the original local frame. Never
            // skip another shared joint or reinterpret the root hierarchy.
            auto bind = found->second.localBind;
            const auto* parent = &found->second.parent;
            if (!source.second.parent.empty() && *parent != source.second.parent)
            {
                std::set<std::string> visited;
                while (!parent->empty() && !bones.count(*parent) && visited.insert(*parent).second)
                {
                    const auto extra = target.bones.find(*parent);
                    if (extra == target.bones.end()) { break; }
                    const auto& step = extra->second.localBind;
                    if (step[0] != glm::vec4(1,0,0,0) || step[1] != glm::vec4(0,1,0,0) ||
                        step[2] != glm::vec4(0,0,1,0) || step[3].w != 1.f) { break; }
                    bind = step * bind;
                    parent = &extra->second.parent;
                }
            }
            if (source.second.parent != *parent)
            {
                return "Different parent for bone " + source.first + " (expected " +
                    (source.second.parent.empty() ? "<root>" : source.second.parent) + ", got " +
                    (found->second.parent.empty() ? "<root>" : found->second.parent) + ")";
            }
            for (int column = 0; column < 4; ++column)
            {
                for (int row = 0; row < 4; ++row)
                {
                    if (!Close(source.second.localBind[column][row], bind[column][row]))
                    { return "Different local reference pose for bone " + source.first; }
                }
            }
        }
        return {};
    }

    bool SkeletonAsset::Matches(const MeshSkeleton& mesh, std::string* error) const
    {
        const std::string reason = CompatibilityError(mesh);
        return reason.empty() || Log::Error(reason, error);
    }

    bool SkeletonAsset::Load(const std::filesystem::path& file, std::string* error)
    {
        std::ifstream input(file, std::ios::binary);
        if (!input) { return Log::Error("Cannot open skeleton: " + file.u8string(), error); }
        const Json data = Json::parse(input, nullptr, false);
        const Json::const_iterator entries = data.find("bones");
        if (!data.contains("version") || data["version"] != 1 || entries == data.end() || !entries->is_array() || entries->empty())
        { return Log::Error("Expected a version 1 skeleton with bones: " + file.u8string(), error); }
        SkeletonAsset pending;
        for (const Json& entry : *entries)
        {
            if (!entry.contains("name") || !entry["name"].is_string() || !entry.contains("parent") || !entry.contains("localBind"))
            { return Log::Error("Incomplete bone in skeleton: " + file.u8string(), error); }
            const std::string& name = entry["name"].get_ref<const std::string&>();
            if (name.empty() || name.find('\0') != std::string::npos || pending.bones.count(name))
            { return Log::Error("Invalid or duplicate skeleton bone: " + name, error); }
            Bone bone;
            const Json& parent = entry["parent"];
            if (parent.is_string()) { bone.parent = parent.get<std::string>(); }
            else if (!parent.is_null()) { return Log::Error("Invalid parent for bone " + name, error); }
            const Json& matrix = entry["localBind"];
            if (!matrix.is_array() || matrix.size() != 16) { return Log::Error("Expected a local bind matrix for " + name, error); }
            for (int i = 0; i < 16; ++i)
            {
                if (!matrix[i].is_number() || !std::isfinite(matrix[i].get<float>()))
                { return Log::Error("Invalid reference transform for " + name, error); }
                bone.localBind[i / 4][i % 4] = matrix[i].get<float>();
            }
            pending.bones.emplace(name, std::move(bone));
        }
        if (!ValidateHierarchy(pending, error)) { return false; }
        bones.swap(pending.bones);
        return true;
    }

    bool SkeletonAsset::Save(const std::filesystem::path& file, std::string* error) const
    {
        if (!ValidateHierarchy(*this, error)) { return false; }
        Json data = {{"version", 1}, {"bones", Json::array()}};
        for (const std::pair<const std::string, Bone>& bone : bones)
        {
            Json matrix = Json::array();
            for (int column = 0; column < 4; ++column)
            {
                for (int row = 0; row < 4; ++row)
                {
                    const float value = bone.second.localBind[column][row];
                    if (!std::isfinite(value)) { return Log::Error("Non-finite reference transform for " + bone.first, error); }
                    matrix.push_back(value);
                }
            }
            data["bones"].push_back({{"name", bone.first}, {"parent", bone.second.parent.empty() ? Json(nullptr) : Json(bone.second.parent)},
                                     {"localBind", std::move(matrix)}});
        }
        try { return WriteTextFileAtomically(file, data.dump(2) + "\n", error); }
        catch (const Json::exception& ex) { return Log::Error("Cannot encode skeleton: " + std::string(ex.what()), error); }
    }
}
