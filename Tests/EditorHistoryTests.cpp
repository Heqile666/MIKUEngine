#include "Editor/Document/EditorSceneHistory.h"
#include "Editor/ContentBrowser/ContentDirectoryHistory.h"
#include "Engine/World/World.h"
#include <cstdlib>
#include <iostream>
#include <set>

namespace
{
    void ExpectHistory(bool condition, const char* message)
    {
        if (!condition) { std::cerr << message << '\n'; std::exit(EXIT_FAILURE); }
    }

    void CheckContentNavigationHistory()
    {
        using History = MIKU::ContentDirectoryHistory;
        using Direction = History::Direction;
        namespace fs = std::filesystem;
        History history;
        std::set<fs::path> available{"Content", "Models", "Shaders", "Textures", "Scenes"};
        const auto exists = [&available](const fs::path& path) { return available.count(path) != 0; };
        history.Visit("Content"); // Content -> Models -> Shaders -> Textures
        history.Visit("Models");
        history.Visit("Shaders");
        ExpectHistory(history.Move(Direction::Back, "Textures", exists) == "Shaders" &&
                      history.Move(Direction::Forward, "Shaders", exists) == "Textures", "Back/forward lost the previous folder");
        available.erase("Shaders");
        ExpectHistory(history.Move(Direction::Back, "Textures", exists) == "Models", "Back stopped at a removed folder");
        history.Visit("Models"); // Open Scenes from the middle of the history.
        ExpectHistory(!history.CanMove(Direction::Forward) && history.Move(Direction::Back, "Scenes", exists) == "Models",
                      "Visiting another directory kept the abandoned forward branch");
        ExpectHistory(history.Move(Direction::Back, "Models", exists) == "Content" && !history.CanMove(Direction::Back),
                      "Back passed the first directory");
        available.erase("Models");
        ExpectHistory(history.Move(Direction::Forward, "Content", exists) == "Scenes" && !history.CanMove(Direction::Forward),
                      "Forward stopped at a missing directory");
    }
}

void CheckEditorHistory()
{
    CheckContentNavigationHistory();
    using namespace MIKU;
    World world("History test");
    EntityRegistry& entities = world.GetEntityRegistry();
    const SceneEntity subject = entities.CreateEntity("Camera");
    entities.Add<CameraComponent>(subject);
    entities.Add<WorldEnvironmentComponent>(subject);
    entities.SetActiveCamera(subject);
    std::vector<SceneEntity> selection{subject};
    EditorSceneHistory history(4);
    ExpectHistory(history.Reset(entities, selection, true) && !history.IsDirty(), "Failed to establish a saved revision");
    for (int step = 1; step <= 8; ++step)
    {
        entities.TryGet<TransformComponent>(subject)->position.x = float(step);
        history.NotifyEdit();
    }
    ExpectHistory(history.Commit(entities, selection) && history.IsDirty(), "Continuous edit was not committed");
    ExpectHistory(history.GetSnapshotCount() == 1, "A transform edit copied the entire scene");
    ExpectHistory(history.Undo(world, selection) && !history.IsDirty() && selection.front() == subject &&
                  entities.TryGet<TransformComponent>(subject)->position.x == 0 && !history.CanUndo(), "Drag did not undo as one edit");
    ExpectHistory(history.Redo(world, selection) && entities.TryGet<TransformComponent>(subject)->position.x == 8, "Redo lost transform");
    history.MarkSaved();
    entities.DestroyEntity(subject);
    selection.clear();
    history.NotifyEdit();
    ExpectHistory(history.Undo(world, selection) && !history.IsDirty() && entities.GetActiveCamera() == subject &&
                  entities.TryGet<CameraComponent>(subject) && selection.size() == 1, "Undo delete lost identity, camera or selection");
    entities.TryGet<NameComponent>(subject)->name = "Branch";
    history.NotifyEdit();
    ExpectHistory(history.Commit(entities, selection) && !history.CanRedo() && history.IsDirty(), "An alternate edit resurrected discarded redo");

    const auto before = world.GetScene().GetGeneration();
    for (int i = 1; i <= 6; ++i)
    {
        entities.TryGet<WorldEnvironmentComponent>(subject)->settings.lightingDownsample = static_cast<std::uint32_t>(i);
        entities.TryGet<TransformComponent>(subject)->position.y = float(i);
        history.NotifyEdit();
        ExpectHistory(history.Commit(entities, selection), "Failed to commit a bounded history delta");
    }
    ExpectHistory(history.GetSnapshotCount() == 1 && history.Undo(world, selection) && history.Undo(world, selection) &&
                  history.Undo(world, selection) && !history.CanUndo() && entities.GetRenderSettings().lightingDownsample == 3 &&
                  entities.TryGet<TransformComponent>(subject)->position.y == 3 &&
                  world.GetScene().GetGeneration() == before && history.Redo(world, selection) &&
                  entities.GetRenderSettings().lightingDownsample == 4, "Delta eviction or world settings replay failed");

    EntityRegistry sparse;
    const SceneEntity first = sparse.CreateEntity("Expired");
    const SceneEntity parent = sparse.CreateEntity("Folder");
    sparse.Add<FolderComponent>(parent);
    const SceneEntity child = sparse.CreateEntity("Child");
    StaticMeshComponent& material = sparse.Add<StaticMeshComponent>(child);
    material.meshTint = {0.1f, 0.2f, 0.3f, 0.4f};
    material.SetSlotMaterial("Body", "Materials/Cloth.mat");
    material.SetSlotShader("Body", "Shaders/Blue.hlsl");
    sparse.SetParent(child, parent);
    sparse.Add<PostProcessVolumeComponent>(child).settings.exposure = 2.5f;
    sparse.Add<WorldEnvironmentComponent>(parent).settings.sceneColor = SceneColorFormat::RGBA16Float;
    sparse.DestroyEntity(first);
    const SceneEntity second = sparse.CreateEntity("Expired again");
    sparse.DestroyEntity(second);
    EntityRegistry clone;
    ExpectHistory(sparse.CloneTo(clone) && clone.GetEntities() == sparse.GetEntities() &&
                  clone.GetParent(child) == parent && clone.TryGet<FolderComponent>(parent) &&
                  clone.GetRenderSettings().UsesHdr() && clone.TryGet<PostProcessVolumeComponent>(child)->settings.exposure == 2.5f &&
                  clone.TryGet<StaticMeshComponent>(child)->meshTint == glm::vec4(0.1f, 0.2f, 0.3f, 0.4f) &&
                  clone.TryGet<StaticMeshComponent>(child)->slotOverrides == material.slotOverrides,
                  "Snapshot changed sparse handles, hierarchy or material properties");
    const SceneEntity reused = clone.CreateEntity("New");
    ExpectHistory(reused == sparse.CreateEntity("New") && !clone.IsValid(first) && !clone.IsValid(second),
                  "Creating an entity after restoring recycled an expired generation");

    EntityRegistry clipboard, pasted;
    const std::vector<SceneEntity> cut = sparse.CopyEntitiesTo({child, parent}, clipboard);
    const std::vector<SceneEntity> result = clipboard.CopyEntitiesTo(cut, pasted);
    ExpectHistory(cut.size() == 2 && result.size() == 2 && pasted.GetParent(result[0]) == result[1] &&
                  pasted.GetParent(result[1]) == NullSceneEntity && pasted.TryGet<FolderComponent>(result[1]) &&
                  pasted.TryGet<StaticMeshComponent>(result[0])->meshTint == material.meshTint &&
                  pasted.TryGet<StaticMeshComponent>(result[0])->slotOverrides == material.slotOverrides,
                  "Clipboard paste did not remap a child listed before its parent");
}
