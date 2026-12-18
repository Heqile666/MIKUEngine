# World、Level 与地图

打开一张 `.map` 时，`World` 始终保留它的 **Persistent Level（持久关卡）**。主地图还可以引用其他 `.map` 作为子关卡。比如，主关卡放天空和默认相机，`Scenes/Room.map` 放房间里的模型和灯。离开房间可以卸载子关卡，天空和相机继续工作。切换主地图会替换这组关卡。这里的“持久”指加载时长，改动仍需保存。

## 在编辑器中操作

1. 在 **Content Browser** 双击地图或选中后按 `Enter` 打开主地图。在 `Scenes` 目录选 **Add → New file...**，输入 `Room.map`，即可创建空地图。
2. 在 **Outliner → Levels** 的 **Add Existing Level** 列表中选 `Scenes/Room.map`。新加入的子关卡默认已加载、可见，流送方式为 **Dynamic**。窄面板中 **Levels** 只显示图层图标。
3. 双击子关卡名称或右键选 **Make Current**。带 `(current)` 的关卡接收新建的实体和从内容浏览器拖入的模型。切换当前关卡本身不会修改地图。选中可见对象后按 `F` 聚焦，按住 `Alt` 拖动鼠标左键环绕。
4. 要移动已有对象，选中子树的根节点，右键目标关卡选 **Move Selected Entities to Level**，也可以拖到目标关卡行。目标必须已加载且可见。挂接关系只能存在于同一个关卡内。
5. 选择 **File → Save scene** 保存主地图和改动过的子地图。**Save scene as...** 只更改主地图路径，新旧主地图仍会共用子地图。需要独立副本时，把主地图和子地图放在同一文件夹，用内容浏览器复制整个文件夹。

右键子关卡可管理以下状态。

| 操作 | 结果 |
| --- | --- |
| **Hide Level / Show Level** | 保留实体和未保存编辑。隐藏时暂停该关卡的动画，关闭渲染和拾取。 |
| **Unload Level / Load Level** | 卸载释放实体、播放器和姿态，保留地图引用。再次加载时从磁盘读取。 |
| **Remove Level** | 从当前世界移除引用，磁盘上的地图文件保留。 |
| **Always Loaded / Dynamic** | 常驻子关卡忽略流送体积，仍可手动隐藏。要卸载，先切回动态模式。 |

当前编辑关卡被隐藏、卸载或移除后，编辑目标回到持久关卡。卸载或移除前，先保存该子关卡及相关动画的修改。

## 用相机测试流送

右键动态子关卡，选 **Streaming Volumes → Add Volume**。每个体积是一个世界坐标轴对齐的盒子。`Center` 是中心，`Half Extent` 是三个方向上的半尺寸，必须都大于零。**Center on Camera** 把盒子中心移到当前视点。相机落在任一盒子内或边界上就算进入。

- **编辑器预览**　先加载子关卡，再打开 **Outliner → Levels → Preview Streaming**。移动视口相机只改变已加载动态关卡的显示效果，离开盒子时保留实体。关闭预览会恢复手动可见状态。预览结果不会写入地图。
- **运行时**　[无 UI 模式](../Source/MikuEditor/Source/Editor/EditorApplication.cpp)在每帧更新动画前，按相机位置调用 [World::UpdateLevelStreaming](../Source/MikuEngine/Source/Engine/World/WorldStreaming.cpp)。先同步加载进入范围的关卡，成功后再卸载离开所有盒子的关卡。没有体积的动态关卡由程序调用 `LoadStreamLevel` 和 `UnloadStreamLevel` 管理。资源仍可由世界缓存，卸载实体不保证立即释放全部显存。

## 地图格式与保存

每个关卡持有按保存顺序排列的实体列表、世界设置和保存状态。通过 `World::GetPersistentLevel()` 或 `World::GetLevel(id)` 访问关卡，通过 `Level::GetEntities()` 遍历本关卡。实体由同一个世界的 `EntityRegistry` 管理，`CreateEntityInLevel` 可指定目标关卡，`SetParent` 负责挂接并拒绝成环或跨关卡连接。

独立地图使用 v6，引用子关卡的主地图使用 v7。旧 v4、v5 地图请用 [ConvertEntityMap.py](../Tools/Import/ConvertEntityMap.py) 分别转换主地图和子地图。工具只写新文件，不覆盖源文件。请保留各子地图相对 Content 的路径。

```powershell
python Tools/Import/ConvertEntityMap.py Old/Scenes/Room.map Content/Scenes/Room.map
```

下面的主地图要求项目中已有 `Content/Scenes/Room.map`。

```json
{
  "version": 7,
  "persistentLevel": { "entities": [], "worldSettings": { "activeCamera": null } },
  "streamingLevels": [
    {
      "map": "Scenes/Room.map",
      "alwaysLoaded": false,
      "loaded": true,
      "visible": true,
      "volumes": [{ "center": [0, 0, 0], "halfExtent": [5, 3, 5] }]
    }
  ]
}
```

- 每个文件只保存本关卡的实体。父级和默认相机使用文件内的实体序号。主地图的默认相机来自持久关卡。环境采用关卡顺序中第一个可见的环境组件。
- `map` 相对项目 Content 目录。引用目标必须存在，即使初始状态为未加载。子地图须独立，禁止嵌套、重复引用和自引用。`loaded` 为 `false` 时，`visible` 和 `alwaysLoaded` 也必须为 `false`。
- [SaveWorldMap](../Source/MikuEngine/Source/Engine/Serialization/MapFile.cpp) 写入前检查修改过的子地图是否被外部改动。冲突时拒绝覆盖。每个文件单独原子替换，先写子地图再写主地图，失败时尝试回滚已写入的子地图。自动保存副本包含已加载子关卡的快照和版本摘要，恢复供检查，手动保存才写回原件。
- [内容浏览器](../Source/MikuEditor/Source/Editor/AssetTools/MapAssetReferences.h) 会检查未加载的子关卡引用，阻止删除被引用的地图。移动或改名之前先关闭使用该资产的地图。通过内容浏览器移动文件会更新可改写的引用，复制文件夹只重定向副本内部的引用。

## 加载与编辑保护

| 场景 | 处理方式 |
| --- | --- |
| 项目默认地图缺失 | 直接指定另一张有效的 `.map`，或使用 `--project <项目路径> --map Scenes/Room.map`。打开后在 **File → Project settings** 修改默认地图。只指定项目时仍会检查默认地图。 |
| 打开失败或换图后实体编号重复 | [World::OpenMap](../Source/MikuEngine/Source/Engine/World/WorldStreaming.cpp) 先读入独立注册表。[编辑器文档](../Source/MikuEditor/Source/Editor/Document/EditorSceneDocument.cpp) 准备依赖，失败时撤回新增资源，保留原世界。成功换图后重新获取实体 ID。底层 `LoadMap` 拒绝覆盖活动注册表。 |
| 自定义字段 | 根部 `userData` 可保存扩展数据。地图、关卡、实体和组件列表中的未知字段会触发错误，例如 `sublevels` 和 `components.custom`。 |
| 挂接、脱离或删除 | 在 Outliner 拖动挂接或脱离时保留世界变换。非均匀缩放产生的剪切可能无法用平移、旋转、缩放完整表示。删除节点会删除整棵子树，要保留的子项请先拖到关卡根或其他父级。 |
| 撤销与重做 | [场景历史](../Source/MikuEditor/Source/Editor/Document/EditorSceneHistory.cpp) 为关卡结构变化保留注册表快照，普通属性变化按组件恢复。 |

## 与 UE 对照

本项目采用 UE 传统的[多关卡管理](https://dev.epicgames.com/documentation/en-us/unreal-engine/managing-multiple-levels-in-unreal-engine)和[关卡流送](https://dev.epicgames.com/documentation/en-us/unreal-engine/level-streaming-overview-in-unreal-engine)模型。UE 使用 [`.umap`](https://dev.epicgames.com/documentation/en-us/unreal-engine/levels-in-unreal-engine) 保存关卡。[UWorld](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/UWorld) 管理持久关卡和子关卡，[ULevel](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/ULevel) 管理关卡内的 Actor。UE 5.8 源码可从 `Runtime/Engine/Private/UnrealEngine.cpp` 的 `UEngine::LoadMap` 和 `Private/World.cpp` 的 `AddToWorld`、`RemoveFromWorld` 开始看。

本引擎同一世界的关卡共享一份 EnTT 注册表，各自保存实体列表和世界设置。[流送体积](https://dev.epicgames.com/documentation/en-us/unreal-engine/level-streaming-volumes-reference-in-unreal-engine)在这里直接存为主地图中的盒子数据。当前只处理单视点和一层子关卡，尚无异步流送、[World Partition](https://dev.epicgames.com/documentation/en-us/unreal-engine/world-partition-in-unreal-engine)、独立的编辑与运行[世界上下文](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/FWorldContext)或完整的 [Actor 生命周期](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-actor-lifecycle)。
