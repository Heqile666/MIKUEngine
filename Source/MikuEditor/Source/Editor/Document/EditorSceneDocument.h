#pragma once
#include "Engine/World/EntityRegistry.h"
#include "Rendering/Shader/ShaderParameters.h"
#include "Rendering/Shader/Shader.h"
#include <filesystem>
#include <optional>
#include <string>

namespace MIKU
{
    class RuntimeAssetDatabase;
    struct AnimationClip;
    struct Material;
    class World;
    class AssetLoadProgress;

    class EditorSceneDocument
    {
    public:
        EditorSceneDocument(World& world, RuntimeAssetDatabase& database, std::filesystem::path contentRoot,
                            std::filesystem::path motionImporter = {},
                            std::filesystem::path projectRoot = {});

        bool NewWorld();
        bool AddLevel(const std::filesystem::path& file, bool alwaysLoaded = false);
        bool RemoveLevel(LevelId id);
        bool SetLevelLoaded(LevelId id, bool loaded);
        bool UpdateLevelStreaming(const glm::vec3& viewpoint);
        bool SetLevelVisible(LevelId id, bool visible);
        bool SetLevelAlwaysLoaded(LevelId id, bool alwaysLoaded);
        bool SetLevelVolumes(LevelId id, const std::vector<LevelStreamingVolume>& volumes);
        bool SetCurrentLevel(LevelId id);
        bool MoveEntitiesToLevel(const std::vector<SceneEntity>& entities, LevelId id);
        bool AssignModel(const std::filesystem::path& file, const std::vector<SceneEntity>& targets);
        bool AssignPostProcessMaterial(const std::filesystem::path& file, const std::vector<SceneEntity>& targets,
                                       std::optional<size_t> index, bool& changed);
        bool SavePostProcessMaterialAs(const std::filesystem::path& file, const std::vector<SceneEntity>& targets,
                                       size_t index, Material material);
        bool SetLightingModel(LightingModel model, const std::vector<SceneEntity>& targets, bool& changed);
        bool SaveSlotMaterialAs(const std::filesystem::path& file, SceneEntity entity, const std::string& slot);
        bool AssignSlotMaterial(const std::filesystem::path& file, const std::vector<SceneEntity>& targets,
                                const std::string& slot, bool* changed = nullptr);
        bool AssignShaderToAllSlots(const std::filesystem::path& file, const std::vector<SceneEntity>& targets, bool* changed = nullptr);
        bool AssignSlotShader(const std::filesystem::path& file, const std::vector<SceneEntity>& targets,
                                      const std::string& slot, bool* changed = nullptr);
        // Compare exact file bytes. A successful write survives compilation errors so it can be fixed and retried.
        bool SaveShaderSource(const std::filesystem::path& file, const std::string& expectedSource,
                              const std::string& source, bool& sourceSaved);
        bool SetShaderParameter(const std::vector<SceneEntity>& targets, const std::string& slot, const std::string& shader,
                                const std::string& name, std::optional<ShaderParameterValue> value, bool& changed,
                                ShaderTarget target = ShaderTarget::Surface);
        bool Reimport(const std::filesystem::path& model);
        bool ReloadSavedAnimation(const std::filesystem::path& model);
        bool ReimportResource(const std::filesystem::path& file);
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
        const std::string& GetLastError() const { return error; }
        static bool IsWorldFile(const std::filesystem::path& file);
        const std::filesystem::path& GetPath() const { return worldPath; }
        bool HasSavedFile() const { return saved; }

    private:
        struct NewlyRegisteredAssets
        {
            std::vector<std::string> models, materials, shaders, resources, animations;
        };
        std::filesystem::path ResolveScenePath(const std::filesystem::path& file);
        bool ReplaceFromFile(const std::filesystem::path& file, AssetLoadProgress* progress = nullptr, bool recovery = false);
        bool WriteScene(const std::filesystem::path& destination, bool recovery = false);
        std::filesystem::path ResolveContentFile(const std::filesystem::path& file);
        bool PrepareAssets(EntityRegistry& pending,
                       NewlyRegisteredAssets& newAssets, AssetLoadProgress* progress = nullptr);
        bool ApplySurface(bool material, const std::filesystem::path& file, const std::vector<SceneEntity>& targets,
                         const std::string& slot, bool* changed);
        bool RegisterShader(ShaderTarget target, std::string& key, std::vector<std::string>& newAssets, AssetLoadProgress* progress = nullptr);
        bool RegisterModel(const std::filesystem::path& file,
                           std::string& key, NewlyRegisteredAssets* newAssets = nullptr, AssetLoadProgress* progress = nullptr);
        void DiscardNewAssets(const NewlyRegisteredAssets& assets);
        std::string error;
        World& world;
        RuntimeAssetDatabase& database;
        std::filesystem::path root;
        std::filesystem::path motionImporter, projectRoot;
        std::filesystem::path worldPath;
        bool saved = false;
    };
}
