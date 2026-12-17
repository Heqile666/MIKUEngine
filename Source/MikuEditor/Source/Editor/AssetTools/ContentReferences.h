#pragma once
#include <filesystem>
#include <set>
#include <string>
#include <vector>

namespace MIKU
{
    struct MeshSkeleton;

    // Reference edits are prepared in memory. ProjectContent owns staging, commit and rollback.
    namespace ContentReferences
    {
        namespace fs = std::filesystem;

        struct ReferenceEdit
        {
            fs::path fileAfterMove;
            std::string original;
            std::string updated;
        };

        bool Inside(const fs::path& path, const fs::path& folder);
        fs::path RemapPath(const fs::path& path, const fs::path& from, const fs::path& to);
        bool ReadOriginalBytes(const fs::path& file, std::string& text, std::string& error);
        bool CollectDependencies(const fs::path& file, const fs::path& content, const fs::path& shaderDirectory,
                                 std::vector<fs::path>& result, std::string& error, bool loose = false);

        bool RebaseLightLayout(ReferenceEdit& edit, const std::string& oldKey, const std::string& newKey, std::string& error);
        bool PrepareSkeletonEdit(const fs::path& file, const fs::path& link, MeshSkeleton& mesh,
                                 ReferenceEdit& edit, std::string& error);
        bool PrepareRelocation(const fs::path& root, const fs::path& shaderDirectory,
                               const fs::path& from, const fs::path& to, const std::vector<fs::path>& files,
                               std::set<fs::path> documents, std::vector<ReferenceEdit>& edits, std::string& error);
    }
}
