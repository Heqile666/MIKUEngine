# 工程架构与 World 渲染路径

编辑器持有 `World`。持久关卡和已加载的子关卡共享一份 `EntityRegistry`，各自维护 Actor 列表。绘制前 `World::SyncScene()` 将变化同步给 `Scene`。渲染器从场景代理和 `SceneView` 读取绘制输入。

主地图引用独立的子地图。编辑器可以按视点预览可见性，运行时可以按流送体积装卸子关卡。操作和限制见 [World、Level 与地图](WorldAndLevels.md)。

## 从哪个头文件开始

Premake 分别生成 `MikuFoundation`、`MikuRendering`、`MikuEngine` 和 `MikuEditor` 静态库。`MikuEditorLauncher` 负责可执行文件的启动和资源部署。表中路径相对 `Source/MikuEngine/Source/`。

| 调用方要做的事 | 公开入口 | 该层负责什么 |
| --- | --- | --- |
| 接入运行时 | `Engine/MikuEngineModule.h` | 汇集世界、组件、地图、资产、动画和项目接口。`Miku.h` 同时引入渲染模块。 |
| 驱动一帧 | `Engine/Core/MikuEngine.h` | 注册 `AssetSystem` 与 `Renderer`，协调引擎生命周期和帧边界。 |
| 管理世界 | `Engine/World/WorldModule.h` | 管理持久关卡、子关卡流送、Actor 和世界设置。组件在 `Engine/Components/`，地图读写在 `Engine/Serialization/`。 |
| 注册与重载资产 | `Engine/AssetManagement/AssetManager.h` | 通过 `World::GetAssetManager()` 访问当前世界的网格、纹理、Shader 和参数资源。 |
| 预览模型 | `Engine/PreviewScene.h` | 借用选中模型的姿势与材质覆盖，在独立的 `Scene` 中使用预览灯光。 |
| 使用整个渲染栈 | `Rendering/RenderingModule.h` | 汇集下面四个渲染模块，适用于需要访问多个层次的宿主。 |
| 绘制视图 | `Rendering/Renderer/RendererModule.h` | `Renderer/Mesh/` 准备网格绘制，`Renderer/Passes/` 组织绘制与后处理，`Renderer/Thumbnails/` 提供离屏缩略图。 |
| 添加渲染 Pass | `Rendering/RenderGraph/RenderGraphModule.h` | 声明资源、读写依赖及执行回调。图节点和 Pass 执行对象分别定义在同目录的 `RenderGraphNode.h` 和 `RenderGraphPass.h` 中。 |
| 创建 GPU 资源或录制命令 | `Rendering/RenderBackend/RenderBackendModule.h` | RHI 提供资源句柄、队列和命令列表。DX12 实现在 `RenderBackend/Direct3D12RenderBackend/`。需要借用原生设备的适配器显式包含 `RenderBackend/Interop/D3D12GraphicsInterop.h`。 |
| 编译 HLSL | `Rendering/ShaderCompiler/ShaderCompiler.h` | 预处理、编译与反射校验。项目资产层决定入口、参数、依赖文件和缓存位置。 |

例如，编辑器绘制动画预览时，通过 `Renderer` 提交 `SceneView`。新增场景 Pass 时，从 `SceneRenderer` 和 `RenderGraphBuilder` 入手。调查 DX12 如何分配描述符时，再进入 `Direct3D12RenderBackend/`。运行时的渲染路径依次为 `World → Scene → SceneRenderer → RenderGraph → RenderBackend → DX12`。

## 与 UE 5.8 的对应关系

对照本地 UE 源码时，以下文件相对 `Engine/Source/Runtime/`。这里参考的是数据归属和提交顺序，保留本项目的 EnTT、单线程调用和现有 RHI。

| UE 源码入口 | 本工程的对应职责 |
| --- | --- |
| `Engine/Private/Components/PrimitiveComponent.cpp`、`LightComponent.cpp` 和 `Renderer/Private/RendererScene.cpp` | `World::SyncScene` 汇总组件变化，`Scene::ApplyUpdates` 更新图元、灯光和环境代理。 |
| `Engine/Classes/Engine/Scene.h`、`Engine/Private/World.cpp`、`Engine/Private/SceneView.cpp` | 游戏侧保存可编辑字段及体积，按相机混合。每个 `SceneView` 持有自己的后处理数值和显示变换绑定。 |
| `Engine/Private/LocalPlayer.cpp`、`GameViewportClient.cpp` 和 `Renderer/Private/SceneRendering.cpp` | 游戏层构建视图族，渲染服务校验场景版本、组织绘制并提交。 |
| `Engine/Private/PreviewScene.cpp` | [PreviewScene](../Source/MikuEngine/Source/Engine/PreviewScene.cpp) 管理独立的预览灯光和场景版本，从世界取得选中网格的姿势。 |

## 编辑器的模块入口和实现

编辑器以 `MikuEditor` 为入口。`Editor/` 包含具体工具，`Framework/` 提供跨工具复用的界面与平台服务。

下表路径相对 `Source/MikuEditor/Source/`。

| 部分 | 职责与依赖 |
| --- | --- |
| `Editor/MikuEditorModule.h`、`Editor/MikuEditor.h` | 导出宿主的 Init、Run、Tick、Exit 及启动函数。公开头仅依赖标准库。 |
| `Editor/MikuEditorPrivate.h`、`Editor/EditorApplication.cpp` | 持有宿主的私有状态，协调引擎帧、项目、文档、工具和主视口。 |
| `Editor/ContentBrowser/`、`AssetTools/`、`Import/`、`Thumbnails/` | 浏览资产、分析引用、导入动作、准备缩略图。 |
| `Editor/Document/`、`Scene/`、`Details/` | 文档、恢复与撤销，场景层级树与选择，组件和资产属性编辑。 |
| `Editor/Animation/`、`Viewport/`、`Project/`、`Workspace/` | 动画编辑器、视口控件、项目流程和工作区。应用侧视口协调在 `EditorViewportHost.cpp`。 |
| `Framework/Platform/`、`Presentation/` | 封装原生窗口、文件对话框、交换链、图像上传、UI 合成和回读。 |
| `Framework/UI/`、`Viewport/`、`Diagnostics/` | 提供公共控件、图像接口、相机、骨架绘制和日志窗口。 |

依赖方向为 `Launcher → Editor → Framework → MikuEngine`，具体编辑工具也可直接使用运行时的 World、资产和渲染服务。Framework 接受数据与回调，它的头文件和实现均不引用 Editor。公开宿主通过一份私有实现持有面板和渲染目标，Launcher 编译时只需编辑器源码的包含目录。只有呈现适配器访问 RHI 和原生图形接口，面板通过 `EditorImages` 显示图片，通过 `Renderer` 请求场景绘制。[编辑器入口](../Source/MikuEditor/Source/Editor/MikuEditorModule.h) · [宿主接口](../Source/MikuEditor/Source/Editor/MikuEditor.h) · [私有状态](../Source/MikuEditor/Source/Editor/MikuEditorPrivate.h)

`Editor/Thumbnails/` 处理缩略图的[文件读取](../Source/MikuEditor/Source/Editor/Thumbnails/MeshThumbnailLoader.cpp)和参考姿势选择。[资源浏览器](../Source/MikuEditor/Source/Editor/ContentBrowser/AssetBrowser.cpp) 发起异步请求，管理缩略图缓存与淘汰。渲染器接收几何和边界，建立[离屏绘制 Pass](../Source/MikuEngine/Source/Rendering/Renderer/Thumbnails/MeshThumbnailRenderer.cpp) 并输出纹理。

## 所有权与依赖

| 所有者 | 持有的数据 | 使用者和生命周期 |
| --- | --- | --- |
| `EntityRegistry` | 持久关卡、子关卡引用、当前关卡 ID 和全世界的 EnTT 组件 | `Membership` 记录每个 Actor 所属的关卡。编辑器和渲染同步使用同一组实体编号。 |
| `Level` | 本关卡的 Actor 列表、`WorldSettings`、元数据和已保存版本摘要 | 加载子地图时重映射父级和相机编号。跨关卡移动保留运行时实体编号。 |
| `LevelStreaming` | 地图路径、常驻标记、加载和显示状态、流送体积 | 卸载后保留引用。`GetLoadedLevel()` 仅在已加载时返回关卡。 |
| 地图读写 | 读写期间的 JSON 和待验证的注册表 | `LoadMap` 读取独立候选数据，`SaveMap` 保存独立关卡，`SaveWorldMap` 处理主地图及子地图。 |
| `AssetSystem` 和 `RuntimeAssetDatabase` | 可复用的 CPU 资源 | 导入器将几何与材质存入 `SceneAsset`。网格和纹理类型在 `AssetManagement/MeshAsset.h`、`TextureAsset.h`。 |
| `World` | `EntityRegistry`、`AssetManager`、动画播放器、实例姿势与组件快照 | 每个世界持有独立的渲染场景 `Scene`。`World` 比对组件快照，将图元、灯光和环境的变化提交给 `Scene`。 |
| `AssetManager` | 已注册的网格、纹理、Shader、参数资源和变更记录 | 资产重载只影响当前实例。`World::SyncScene()` 根据变更记录更新受影响的代理。 |
| `RenderResources` | 渲染设备上的资源缓存 | 缓存通过弱引用复用几何、纹理、缓冲与材质。资产、代理和在途帧持有实际使用的资源版本。 |
| `Scene` | 图元与光源代理、环境信息 | 每个视图基于这些代理生成绘制命令。`View/SceneTextures.h` 记录当前视图的图资源句柄。 |
| `Renderer` | Shader、RenderBackend、帧调度器、CPU arena 池和图资源池 | 初始化和关闭设备，选择当前帧槽，将图产生的命令列表提交给 RHI。 |
| 编辑器宿主 | 当前运行时场景、编辑器相机、窗口、主视口的 `RenderTarget` | `MikuEditor` 编排输入、运行时帧和各工具。动画与资产预览分别持有自己的视图目标。 |
| `EditorPresentation` | 主交换链和可选的 ImGui 绘制器 | 项目选择、加载页、主编辑器共用窗口缩放、合成、截图、Present 和关闭流程。无 UI 输出通过同一交换链显示场景。 |

主视口、动画预览和资产预览通过 `Renderer::ResizeSceneTarget` 请求输出尺寸，用 `SceneViewDescription::SetRenderTarget` 指定绘制目标。内容浏览器读取参考姿势后，把几何和尺寸传给 `EditorImages::CreateMeshThumbnail`。图像适配器向同一渲染设备请求缩略图，并返回面板可以绘制的图像引用。窗口绘制完成后，适配器才回收已释放的图片。[面板图像接口](../Source/MikuEditor/Source/Framework/UI/EditorImages.h) · [交换链与呈现](../Source/MikuEditor/Source/Framework/Presentation/EditorPresentation.cpp)

场景渲染器和缩略图向 RenderGraph 登记 Pass，在回调中使用 RHI 命令列表。Renderer 执行图并提交命令，DX12 后端翻译为原生命令。World 将网格顶点和变更范围交给渲染服务，上传与资源绑定留在渲染侧。编辑器合成 UI 时，`ImGuiRenderer.cpp` 显式通过 `D3D12GraphicsInterop` 借用同一个设备和队列。Premake 分别生成引擎和编辑器静态库，`Build.bat -WithTests` 会检查这几层的源代码依赖。[缩略图 Pass](../Source/MikuEngine/Source/Rendering/Renderer/Thumbnails/MeshThumbnailRenderer.cpp) · [依赖检查](../Tests/CheckRenderingBoundaries.ps1)

[Actor](../Source/MikuEngine/Source/Engine/World/Actor.h) 通过弱引用和 EnTT 实体版本识别失效的句柄。整图替换时 [World](../Source/MikuEngine/Source/Engine/World/World.cpp) 保留注册表地址并重建 `ActorContext`，旧句柄全部失效。仅卸载子关卡时，其他关卡的 Actor 仍然有效。运行时 ID 不用于跨文件引用。

## 从资产到渲染场景

1. [LevelAssets.cpp](../Source/MikuEngine/Source/Engine/World/LevelAssets.cpp) 检查关卡内的网格实例及其引用。[AssetManager](../Source/MikuEngine/Source/Engine/AssetManagement/AssetManager.h) 加载网格和纹理，按项目 Shader 描述编译程序、校验参数资源。替换网格时，只有新数据和所有受影响的实例都通过校验后，才会发布新版本。
2. [World::SyncScene()](../Source/MikuEngine/Source/Engine/World/World.cpp) 调用 [SceneManagement.cpp](../Source/MikuEngine/Source/Engine/SceneManagement.cpp) 中的组件收集逻辑，向渲染场景提交更新。`World::BuildViewFamily()` 为各视图组装最终的后处理参数。[MeshMaterialBindings.cpp](../Source/MikuEngine/Source/Engine/Materials/MeshMaterialBindings.cpp) 合并材质槽默认值与实例覆盖，[MaterialBindings.cpp](../Source/MikuEngine/Source/Engine/Materials/MaterialBindings.cpp) 解析环境和后处理引用。
3. 渲染器的 [ShaderBindings](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ShaderBindings.cpp) 按 Shader 布局填入数值、纹理和缓冲引用。[RenderResources](../Source/MikuEngine/Source/Rendering/Renderer/Resources/RenderResources.h) 负责上传数据和复用资源。渲染器只需读取代理与视图，无须访问组件注册表。

### 添加一种资产格式

[Godot 的 ResourceLoader](https://github.com/godotengine/godot/blob/master/core/io/resource_loader.cpp#L126-L148) 从格式加载器收集支持的扩展名。本项目格式数量较少，由 [AssetFileExtensions](../Source/MikuEngine/Source/Engine/AssetManagement/AssetFileExtensions.h) 集中定义后缀和识别规则，供导入器、内容浏览器、文件对话框和引用扫描复用。

1. 先定义格式及识别规则。glTF 和 GLB 可直接放入场景。只有符合 FBX 场景清单结构的 JSON 才能作为模型，原始 FBX 仅支持预览。
2. 实现 CPU 读取和校验。需要 GPU 数据时由 [ShaderResourceLoader.cpp](../Source/MikuEngine/Source/Engine/AssetManagement/ShaderResourceLoader.cpp) 或对应的网格加载路径请求资源。上传成功后才替换旧版本。
3. 如果格式含有外部路径，在 [ContentReferences.cpp](../Source/MikuEditor/Source/Editor/AssetTools/ContentReferences.cpp) 中处理依赖收集和路径改写。[ProjectContent.cpp](../Source/MikuEditor/Source/Editor/AssetTools/ProjectContent.cpp) 负责暂存、检查占用、提交与回滚。
4. 在内容浏览器声明显示类别和允许的操作。对可拖拽的格式，同时验证正确类型能赋值，错误类型会被拒绝，保存重开后绑定仍有效。

地图中的直接光来自关卡的灯光组件。单模型和动画预览自行设置预览光。空场景按空灯光列表提交，是否投影由各灯光决定。

## 静态网格、骨骼网格与材质槽

一个放入世界的模型有一个实体和一份 Transform。刚体几何使用 StaticMeshComponent，带 skin 的 glTF 或 GLB 使用 SkeletalMeshComponent。两者共享 MeshComponent 的资产引用和实例材质设置。一个网格资产可以包含多个绘制 Section，每段引用一个导入材质槽，多个段可以共享同一槽。旧存档中显式指定的单段实例沿用原索引。

在 Details 的网格组件下，**Mesh Batches** 列出当前渲染代理的绘制批次。每个批次可单独预览。同一组件中引用同一材质槽的批次共享可见性、Shader、参数和贴图。

源资产提供几何、材质默认值、骨骼层级与逆绑定矩阵。每个骨骼实例独立保存相对参考姿势的局部旋转。当前支持单个 glTF skin 和每顶点最多四个影响。场景保存资产引用、材质覆盖和局部姿势。

[AnimationBinding.cpp](../Source/MikuEngine/Source/Engine/Animation/AnimationBinding.cpp) 校验骨架并绑定轨道。[AnimationPlayback.cpp](../Source/MikuEngine/Source/Engine/Animation/AnimationPlayback.cpp) 管理每个实体的播放时间和预览状态。绘制或[射线拾取](../Source/MikuEngine/Source/Engine/World/WorldCollision.cpp) 请求姿势时，[SkeletalMeshPose.cpp](../Source/MikuEngine/Source/Engine/Animation/SkeletalMeshPose.cpp) 将动画采样与骨骼编辑合并，复用已计算的姿势。CPU 蒙皮只更新受影响的顶点块和包围盒。首次绘制上传完整的变形网格，后续通过 `RenderResources::UpdateDynamicGeometry` 上传变化范围。

这一拆分参考 UE 的组件材质覆盖与渲染 Section。UE 的骨骼渲染还提供 GPU skin、Skin Cache 等路径。[UE 组件材质覆盖](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/Components/UMeshComponent/OverrideMaterials?application_version=5.5) · [UE 骨骼网格渲染路径](https://dev.epicgames.com/documentation/en-us/unreal-engine/skeletal-mesh-rendering-paths-in-unreal-engine)

## 项目资产与多模型场景

[ProjectDescriptor](../Source/MikuEngine/Source/Engine/Project/ProjectDescriptor.cpp) 相对工程文件解析 `contentDirectory`，相对内容目录解析 `editorStartupMap`。直接打开地图或使用 `--map` 时只需读取项目元数据。按项目默认设置启动时才检查默认地图是否存在。

[World::OpenMap](../Source/MikuEngine/Source/Engine/World/WorldStreaming.cpp) 先读入主地图和初始加载的子地图，通过回调准备资源，验证成功后调用 `ReplacePersistentLevel` 替换整个世界的关卡内容。打开失败时保留原世界，[编辑器文档](../Source/MikuEditor/Source/Editor/Document/EditorSceneDocument.cpp) 撤回本次新增的资源。自定义宿主需要提前注册资产或传入资源准备回调。

`MeshComponent::asset` 保存相对 Content 的资产键。多个 Actor 可以引用同一网格，各自编辑变换、材质槽和可见性。`MeshComponent` 根据当前选中的网格分段确定有效材质槽与可见范围。

示例地图中，一个 Actor 的 `components` 对象可以包含下面的骨骼网格组件。

```json
{
  "skeletalMesh": {
    "asset": "Characters/BreathYou/BreathYou-Skeletal.gltf"
  }
}
```

引用的路径必须能在项目的 Content 目录内解析。各组件会检查数据类型、取值范围和资源键。

### 场景格式的选择

示例项目默认打开 `Content/Scenes/BreathYou.map`。独立地图使用 v4。主地图含子关卡时使用 v5，在根部增加 `streamingLevels` 数组。两个版本都用 `persistentLevel.actors` 保存本关卡的 Actor，`persistentLevel.worldSettings.activeCamera` 通过本文件的 Actor 序号恢复。子地图路径相对 Content。`MapJson.h` 为加载器和引用扫描提供一致的版本检查。

本项目参考 [UE 关卡资产](https://dev.epicgames.com/documentation/unreal-engine/working-with-levels-in-unreal-engine) 和[关卡流送](https://dev.epicgames.com/documentation/en-us/unreal-engine/level-streaming-overview-in-unreal-engine)，每个关卡保存在独立的 JSON 文件中。资产路径由[内容浏览器](../Source/MikuEditor/Source/Editor/AssetTools/MapAssetReferences.h)在移动、改名和复制时更新。相关设计还可参考 [Godot 文本场景](https://docs.godotengine.org/en/4.5/engine_details/file_formats/tscn.html)、[Unity 资产引用](https://docs.unity3d.com/6000.0/Documentation/ScriptReference/AssetDatabase.TryGetGUIDAndLocalFileIdentifier.html) 和 [UE 单 Actor 文件](https://dev.epicgames.com/documentation/en-us/unreal-engine/one-file-per-actor-in-unreal-engine)。

[SaveWorldMap](../Source/MikuEngine/Source/Engine/Serialization/MapFile.cpp) 先检查待写子地图的版本摘要，再逐个写入改动过的子地图，最后写主地图。单个文件采用原子替换，中途失败会尝试回滚。自动保存则把已加载子关卡的快照写进恢复副本。

## 从实体到绘制命令

1. `World::SyncScene()` 遍历已加载关卡，结合关卡和 Actor 的可见性，通过 `Scene::ApplyUpdates` 同步图元、灯光和环境。`World::GetScene()` 只读取上一次同步的结果。
2. 变换编辑只更新代理的世界矩阵。切换模型或分段时，重新选择该代理的 `MeshBatch`。每个批次描述一个使用相同材质和顶点缓冲的分段。隐藏实体会撤销其绘制登记，再次显示会复用代理。
3. `SceneView` 提供相机和显示目标。`MeshViewData` 收集数据，`MeshDrawList` 组织可见批次，`MeshPassProcessor` 生成 `MeshDrawCommand`。`SceneRenderer` 为该视图构建 RenderGraph。
4. Pass 执行时向 `RenderBackendCommandList` 录入绘制，`Renderer` 将命令列表提交到 Direct3D 12 队列。ImGui 在编辑器视口显示离屏纹理。

场景使用 D32 浮点反向深度，近裁面映射到 1，远裁面映射到 0，缓解距离很近的表面交替穿出的现象。相机的 `nearClip` 和 `farClip` 仍使用场景单位。编辑器给拾取与 ImGuizmo 提供近端为 0 的等价投影。[场景投影](../Source/MikuEngine/Source/Rendering/Renderer/View/SceneView.cpp)

命名参考 UE 的 `UWorld`、`FScene`、`FPrimitiveSceneProxy`、`FMeshBatch` 和 `FSceneRenderer`。本项目延续现有 C++ 命名与 EnTT 组件模型，渲染场景称为 `Scene`。[代理更新实现](../Source/MikuEngine/Source/Engine/SceneManagement.cpp) · [按相机位置混合后处理体积](../Source/MikuEngine/Source/Engine/World/WorldPostProcess.cpp) · [模型预览](../Source/MikuEngine/Source/Engine/PreviewScene.cpp)

`Renderer/View/` 管理相机、视锥和历史状态。阴影配置与图集数据位于 `Renderer/Shadows/`。`Passes/PostProcess/` 的 `PostProcessing.cpp` 决定效果顺序，`Shaders/PostProcess/` 中的文件与各效果同名。着色器入口由 `Rendering/Shader/BuiltinShaders.inc` 统一登记。

### GPU 粒子

发射器复用网格组件、材质系统和绘制命令。每个源实例提供局部变换与自定义属性。没有源实例时，以组件原点作为唯一发射点。一个组件最多生成 16,384 个粒子。

1. [SceneManagement.cpp](../Source/MikuEngine/Source/Engine/SceneManagement.cpp) 解析可见网格槽和混合状态。GPU 路径只向场景代理提交运动配置与源实例，播放时只更新周期时间。按种子、发射点、粒子序号和代次计算随机数。拖动播放时间、切换相机、恢复隐藏实体都能直接采样目标时刻。
2. [ParticlePass.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Passes/ParticlePass.cpp) 按连续且绕序一致的发射点分组，同一网格的各段共享模拟与可见性。每个视图在 RenderGraph 中申请临时缓冲。CPU 将双精度时间拆为整数代次和小数相位，减少长时间播放的精度损失。
3. [Particles.hlsl](../Source/MikuEngine/Shaders/Particles/Particles.hlsl) 的 `ParticleSimulate` 阶段每组处理 128 个粒子，求解局部运动、朝向与寿命，使用当前视锥和网格包围盒生成可见位图。`ParticleBuildDraws` 阶段按位图前缀计数保持粒子顺序，写出变换、实例属性及各段的间接绘制参数。
4. 光栅阶段沿用已有的顶点着色器和表面材质，通过 `DrawIndirect` 消费可见实例。图中显式声明写入、着色器读取和间接参数读取依赖，CPU 无需回读可见数量。没有 GPU 发射器时跳过两个计算阶段。

默认 GPU 路径支持不投射阴影的不透明、遮罩与可交换的加法混合表面。面向相机的发射器自动关闭投影。需要投影或逐粒排序时使用 CPU 采样。相同绘制阶段和优先级内若需穿插排序，受影响的加法粒子随之切换。启用 `preserveParticleOrder` 后，整个发射器以实体原点决定排序深度。GPU 前缀计数保留源顺序，稳定排序使镜像分组维持相对次序。不同透明阶段的同一优先级相互独立。

分离模拟和视图数据准备的设计参考 [Godot 粒子存储与视图处理](https://github.com/godotengine/godot/blob/master/servers/rendering/renderer_rd/storage_rd/particles_storage.cpp#L1100-L1230)。计算着色器与间接绘制的衔接参考 [Wicked Engine 粒子渲染](https://github.com/turanszkij/WickedEngine/blob/master/WickedEngine/wiEmittedParticle.cpp#L696-L831)。当前循环发射器采用固定容量的解析运动，适合在编辑器中反复定位时间。历史轨迹和碰撞响应需要跨帧状态，当前尚未实现。

### 透明表面效果

[MeshDrawList](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/MeshDrawList.cpp) 从可见网格的材质状态收集需要反射或接触信息的表面、透明颜色命令和独立的扰动命令。渲染器仅为有对应需求的视图创建临时纹理和 Pass。[材质接入与参数](CharacterRendering.md#透明表面渲染)

1. 不透明颜色和深度就绪后，`TranslucentSurfaceData` 使用材质的深度法线入口，只读测试场景深度，将世界空间法线与表面自身的反向深度写入 RGBA16F。透明表面共享一层数据，同一像素无法表达多个重叠的反射面。
2. 当接收材质请求 `reflectTranslucency` 时，渲染器对不透明颜色副本执行可用的 `ReflectionFog` 和 `ReflectionTranslucency`，后者只读场景深度与模板。普通透明和景深后透明分别保留原排序，跳过依赖活动颜色、反射、接触或写深度模板的绘制。`ScreenSpaceReflections` 在不透明深度上确定交点，从该副本或默认不透明颜色中取样，输出颜色和置信度。分层模式使用三级深度金字塔。`SurfaceContact` 独立控制，在半分辨率视图沿八个方向查找相邻的不透明几何。
3. [TranslucencyPass](../Source/MikuEngine/Source/Rendering/Renderer/Passes/TranslucencyPass.cpp) 在请求场景颜色的优先级组开始前插入 `TranslucencySceneColor`。复制目标由各组顺序复用，绘制时只采样已完成的副本。未请求快照的相邻组可合并绘制。
4. `DistortionVectors` 只读测试深度，累加加权位移和深度。`DistortionApply` 重采样普通透明层合成后的场景，遇到更近的前景时保留原像素。
5. HDR 视图执行远景景深。`AfterFocusTranslucency` 在此之后处理带 `afterDepthOfField` 的材质，按本阶段的优先级分组和复制场景色。没有此类绘制时跳过该 Pass。后续泛光与调色读取合成结果。

[Pass 实现](../Source/MikuEngine/Source/Rendering/Renderer/Passes/SurfaceEffects.cpp) · [屏幕空间 Shader](../Source/MikuEngine/Shaders/ScreenPass/SurfaceEffects.hlsl) · [覆盖分层采样、反射、接触距离与前景遮挡的测试](../Tests/EditorSceneDocumentTests.cpp)

## 帧槽与资源回收

`MikuEngine::BeginFrame` 经 `Renderer` 取得下一帧槽。只有该槽的上一个 Direct 队列 fence 完成后，才重置它的 CPU arena 并归还 staging 和 CPU 可见缓冲。Present 后，`EndFrame` 记录当前槽的完成值。在途帧数由初始化参数决定，交换链后缓冲索引独立维护。[帧调度](../Source/MikuEngine/Source/Rendering/Renderer/FrameScheduler.cpp) · [Microsoft 关于 fence 与资源复用的说明](https://learn.microsoft.com/en-us/windows/win32/direct3d12/fence-based-resource-management)

RenderGraph 内临时 GPU 资源依托同一 Direct 队列的提交顺序复用，资源池保存上一次使用后的状态。已导出的顶点缓冲和纹理由场景资源所有者持有，销毁前等待提交完成。更细的 pass、barrier、资源导出与回收时序见[RenderGraph 说明](RenderGraph.md)。

## 在仓库根目录验证

在普通 PowerShell 构建 Debug 编辑器和测试程序，再分开运行 CPU、图资源和 GPU 验证。构建入口会重新生成 VS 工程。生成目录和运行依赖见 [README 构建目录](../README.md#构建目录)。

```powershell
.\Build.bat -Configuration Debug -WithTests
$bin = ".\Build\Bin\Debug"
$project = ".\Projects\HatsuneMiku\HatsuneMiku.project"
$run = Join-Path "Build\Evidence" ([Guid]::NewGuid().ToString("N"))
& "$bin\SceneAssetTests.exe" $project
& "$bin\RenderGraphTests.exe"
& "$bin\EditorScenePanelsTests.exe"
& "$bin\RenderSmokeTests.exe" "$run\smoke" .
& "$bin\EditorSceneDocumentTests.exe" $project "Characters/BreathYou/BreathYou.gltf" "$run\document" ".\Build\Shaders"
& "$bin\MikuEditorLauncher.exe" --project $project --frames 6 --frames-in-flight 2 --capture "$run\scene.png"
```

`SceneAssetTests` 包含地图读写与格式校验、多个资源键、实际组件增删和变换检查。`RenderGraphTests` 覆盖不同帧槽数、完成信号与暂存资源复用。`RenderSmokeTests` 在真实设备上绘制程序化多 section 资源和项目模型，检查代理生命周期，并比较实例切换、删除前后的像素，并收集 D3D12 调试层消息。[资产与 World 测试](../Tests/SceneAssetTests.cpp) · [帧槽与图资源测试](../Tests/RenderGraphTests.cpp) · [GPU 冒烟测试](../Tests/RenderSmokeTests.cpp)

[关卡流送回归](../Tests/SceneAssetTests.cpp) 覆盖手动装卸、按视点装卸、层级移动和换图后的句柄失效。[面板回归](../Tests/EditorScenePanelsTests.cpp) 检查双击地图、Outliner 关卡操作和流送预览。[编辑器文档回归](../Tests/EditorSceneDocumentTests.cpp) 检查地图的保存、重新打开、项目搬动、子地图引用保护和渲染结果。
