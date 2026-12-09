#pragma once
#include "Engine/Scene/EntityRegistry.h"
#include "Rendering/Material/ShaderParameters.h"
#include <filesystem>
#include <optional>
#include <string>

namespace MIKU
{
    class RuntimeAssetDatabase;
    struct AnimationClip;
    class World;
    class AssetLoadProgress;

    class EditorSceneDocument
    {
    public:
        EditorSceneDocument(World& world, RuntimeAssetDatabase& database, std::filesystem::path contentRoot,
                            std::filesystem::path projectStartupMesh, std::filesystem::path motionImporter = {},
                            std::filesystem::path projectRoot = {});

        bool NewWorld();
        bool AssignModel(const std::filesystem::path& file, const std::vector<SceneEntity>& targets);
        bool AssignShader(const std::filesystem::path& file, const std::vector<SceneEntity>& targets, bool* changed = nullptr);
        bool AssignMaterialSlotShader(const std::filesystem::path& file, const std::vector<SceneEntity>& targets,
                                      const std::string& slot, bool* changed = nullptr);
        bool SetMaterialSlotTexture(const std::vector<SceneEntity>& targets, const std::string& slot,
                                    MeshTextureChannel channel, std::optional<std::string> texture, bool& changed);
        bool SetShaderParameter(const std::vector<SceneEntity>& targets, const std::string& slot, const std::string& shader,
                                const std::string& name, std::optional<ShaderParameterValue> value, bool& changed);
        bool Reimport(const std::filesystem::path& model);
        bool ReloadSavedAnimation(const std::filesystem::path& model);
        bool ReimportTexture(const std::filesystem::path& file);
        bool SaveBakedMotion(const std::filesystem::path& destination, const std::filesystem::path& targetModel,
                             AnimationClip& clip, const std::string& previousSkeleton);
        std::vector<std::filesystem::path> ReferencedFiles() const;
        bool OpenModel(const std::filesystem::path& file, AssetLoadProgress* progress = nullptr);
        bool OpenWorld(const std::filesystem::path& file, AssetLoadProgress* progress = nullptr);
        SceneEntity AddModel(const std::filesystem::path& file, glm::vec3 position = glm::vec3(0.0f));
        bool Save();
        bool WriteRecoveryCopy(const std::filesystem::path& backup);
        bool RestoreRecoveryCopy(const std::filesystem::path& backup, const std::filesystem::path& original);
        bool SaveAs(const std::filesystem::path& file);
        const std::filesystem::path& GetContentRoot() const { return root; }
        const std::filesystem::path& GetProjectRoot() const { return projectRoot; }
        const std::filesystem::path& GetMotionImporter() const { return motionImporter; }
        const std::filesystem::path& GetPrimaryMesh() const { return primaryMesh; }
        const std::string& GetLastError() const { return error; }
        static bool IsWorldFile(const std::filesystem::path& file);
        const std::filesystem::path& GetPath() const { return worldPath; }
        bool HasSavedFile() const { return saved; }

    private:
        struct NewlyRegisteredAssets
        {
            std::vector<std::string> models, shaders, textures, modelTextures, animations;
        };
        std::filesystem::path ResolveScenePath(const std::filesystem::path& file);
        bool ReplaceFromFile(const std::filesystem::path& file, AssetLoadProgress* progress = nullptr);
        bool WriteScene(const std::filesystem::path& destination);
        std::filesystem::path ResolveContentFile(const std::filesystem::path& file);
        std::filesystem::path FindLegacyMesh(const std::filesystem::path& worldFile, const std::filesystem::path& primary);
        bool ReadWorld(const std::filesystem::path& path, EntityRegistry& pending, const std::filesystem::path& primary,
                       NewlyRegisteredAssets& newAssets, AssetLoadProgress* progress = nullptr);
        bool ApplyShader(const std::filesystem::path& file, const std::vector<SceneEntity>& targets,
                         const std::string& slot, bool* changed);
        bool RegisterShader(std::string& key, std::vector<std::string>& newAssets, AssetLoadProgress* progress = nullptr);
        bool RegisterParameterTextures(const ShaderParameterValues& values, std::vector<std::string>& newTextures,
                                       AssetLoadProgress* progress = nullptr);
        bool RegisterModel(const std::filesystem::path& file, const std::filesystem::path& primary,
                           std::string& key, NewlyRegisteredAssets* newAssets = nullptr, AssetLoadProgress* progress = nullptr);
        void DiscardNewAssets(const NewlyRegisteredAssets& assets);
        std::string error;
        World& world;
        RuntimeAssetDatabase& database;
        std::filesystem::path root;
        std::filesystem::path projectStartupMesh;
        std::filesystem::path motionImporter, projectRoot;
        std::filesystem::path primaryMesh;
        std::filesystem::path worldPath;
        bool saved = false;
    };
}
