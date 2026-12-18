#pragma once
#include "Rendering/Renderer/View/ViewPostProcess.h"
#include <filesystem>
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace MIKU
{
    std::filesystem::path ResolveContentPath(const std::filesystem::path& root, const std::filesystem::path& input, std::string& error);
    struct Material;
    enum class ContentChange { Copy, Move, Delete };

    class ProjectContent
    {
    public:
        explicit ProjectContent(std::filesystem::path root, std::filesystem::path shaderDirectory = {});
        bool Dependencies(const std::filesystem::path& file, std::vector<std::filesystem::path>& result, std::string& error) const;
        bool Referencers(const std::filesystem::path& item, std::vector<std::filesystem::path>& result, std::string& error) const;
        bool Import(const std::filesystem::path& source, const std::filesystem::path& folder,
                    std::filesystem::path& imported, std::string& error) const;
        bool Create(const std::filesystem::path& file, bool directory, std::string& error,
                    const std::filesystem::path& materialShader = {},
                    PostProcessStage materialStage = PostProcessStage::AfterTonemapping) const;
        bool CreateMaterial(const std::filesystem::path& file, const Material& material, std::string& error) const;
        // An existing skeleton is validated and shared; a new destination receives the model's reference pose.
        bool AssignSkeleton(const std::filesystem::path& model, const std::filesystem::path& skeleton,
                            std::string& error, const std::function<bool()>& reload = {}) const;
        std::filesystem::path SuggestDuplicate(const std::filesystem::path& source, std::string& error) const;
        bool Change(ContentChange operation, const std::filesystem::path& source, const std::filesystem::path& destination,
                    const std::vector<std::filesystem::path>& inUse, std::string& error) const;
    private:
        std::filesystem::path root;
        std::filesystem::path shaderDirectory;
    };
}
