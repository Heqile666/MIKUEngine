# 工程架构与 World 渲染路径

当前宿主在同一线程上依次更新世界、构建视图和提交绘制，GPU 通过 D3D12 队列异步工作。游戏层决定关卡中有哪些对象、每台相机看到哪些效果。渲染层只消费代理、已解析的资源和逐视图参数。

## 从哪个头文件开始

[Premake](../Source/MikuEngine/premake5.lua) 把运行时分成三个静态库。`MikuFoundation` 提供通用类型、内存、日志、编码和子系统接口。`MikuRendering` 只依赖基础库及图形相关的外部依赖。`MikuEngine` 使用前两者，持有世界、资产、动画和宿主。编辑器单独编译成 `MikuEditor`。下表中的路径相对 `Source/MikuEngine/Source/`。

| 调用方要做的事 | 公开入口 | 该层负责什么 |
| --- | --- | --- |
| 接入游戏侧或完整运行时 | `Engine/MikuEngineModule.h`、`Miku.h` | 前者汇集 Core、Scene、AssetManagement、Animation 和 Project。后者另含完整渲染入口。 |
| 驱动一帧 | `Engine/Core/CoreModule.h`、`Rendering/Renderer.h` | 宿主管理生命周期并转发帧调用。渲染服务选择帧槽、执行渲染图和提交命令。 |
| 创建实体或加载内容 | `Engine/Scene/SceneModule.h`、`Engine/AssetManagement/AssetManagementModule.h`、`Engine/Animation/AnimationModule.h` | 分别维护世界与组件、CPU 资产、动画片段与采样。文件格式读取实现归入 `AssetManagement/Importers/`。 |
| 使用整个渲染栈 | `Rendering/RenderingModule.h` | 汇集渲染服务、场景渲染器、渲染图、图形后端和着色器编译器。 |
| 绘制一个视图 | `Rendering/Renderer/RendererModule.h` | 输入场景代理和相机视图，写入指定渲染目标。网格几何与批次在 `Renderer/Mesh/`，光栅绘制命令在 `Renderer/Raster/`，模型缩略图绘制在 `Renderer/Thumbnails/`。 |
| 添加渲染 Pass | `Rendering/RenderGraph/RenderGraphModule.h` | 声明资源、读写依赖及执行回调。图节点和 Pass 执行对象放在 `RenderGraph/Private/`。 |
| 创建 GPU 资源或录制命令 | `Rendering/RenderBackend/RenderBackendModule.h` | RHI 提供资源句柄、队列和命令列表。DX12 实现在 `RenderBackend/Direct3D12RenderBackend/`。需要借用原生设备的适配器显式包含 `RenderBackend/Interop/D3D12GraphicsInterop.h`。 |
| 编译 HLSL | `Rendering/ShaderCompiler/ShaderCompilerModule.h` | 编译器负责源码解析、预处理、编译与反射校验。项目资产层管理导入、依赖和缓存位置。 |

游戏侧头文件只包含跨模块的数据类型和服务声明。`MikuEngine.cpp` 负责接入 `Renderer`。需要渲染服务的编辑器代码显式包含 `Rendering/Renderer.h`。`Tests/CheckRenderingBoundaries.ps1` 还会沿项目头文件的包含链检查游戏侧能否间接引入 RHI、RenderGraph 或具体 Pass。

`Renderer` 和图形设备一起初始化，跨视图管理帧槽、资源与提交。`SceneRenderer` 只负责一个视图的绘制。`ImGuiRenderer` 负责编辑器界面。

主视口通过 `World::BuildViewFamily` 生成相机视图，动画工具通过 `PreviewScene::BuildView` 生成独立的预览视图。二者都交给 `Renderer::RenderViewFamily`。新增 Pass 时从 `SceneRenderer` 和 `RenderGraphBuilder` 入手。调查 DX12 如何分配描述符时再进入 `Direct3D12RenderBackend/`。

## 与 UE 5.8 的对应关系

对照本地 UE 源码时，以下文件相对 `Engine/Source/Runtime/`。这里参考的是数据归属和提交顺序，保留本项目的 EnTT、单线程调用和现有 RHI。

| UE 源码入口 | 本工程的对应职责 |
| --- | --- |
| `Engine/Private/Components/PrimitiveComponent.cpp`、`LightComponent.cpp` 和 `Renderer/Private/RendererScene.cpp` | `World::SyncScene` 汇总组件变化，`Scene::ApplyUpdates` 更新图元、灯光和环境代理。 |
| `Engine/Classes/Engine/Scene.h`、`Engine/Private/World.cpp`、`Engine/Private/SceneView.cpp` | 游戏侧保存可编辑字段及体积，按相机混合。每个 `SceneView` 持有自己的后处理数值和显示变换绑定。 |
| `Engine/Private/LocalPlayer.cpp`、`GameViewportClient.cpp` 和 `Renderer/Private/SceneRendering.cpp` | 游戏层构建视图族，渲染服务校验场景版本、组织绘制并提交。 |
| `Engine/Private/PreviewScene.cpp` | [PreviewScene](../Source/MikuEngine/Source/Engine/Scene/PreviewScene.cpp) 管理独立的预览灯光和场景版本，从世界取得选中网格的姿势。 |

## 编辑器的模块入口和实现

Horizon 的 `Editor/HorizonEditorModule.h` 汇总运行时入口和 `Framework/HorizonEditor.h`。其 Framework 包含宿主、场景管理、各类窗口和主交换链操作，MaterialGraph 则单独组织。入口集中便于接入，功能增加后需要进一步区分公共支撑和具体工具。

本项目采用按职责分层的编辑器结构。下面的路径相对 `Source/MikuEditor/Source/`，两层共用一个 `MikuEditor` 静态库。

| 部分 | 职责与依赖 |
| --- | --- |
| `Editor/MikuEditorModule.h`、`Editor/MikuEditor.h` | 导出宿主的 Init、Run、Tick、Exit 及启动函数。公开头仅依赖标准库。 |
| `Editor/Private/` | 持有宿主的私有状态，协调引擎帧、项目、文档、工具和主视口。 |
| `Editor/Content/` | 管理导入、移动和删除文件时的依赖分析、引用改写与回滚。 |
| `Editor/Document/` | 载入和保存地图，管理资源替换、Shader 赋值和撤销记录。 |
| `Editor/ContentBrowser/`、`Scene/`、`Animation/`、`Viewport/` | 提供内容浏览与预览、场景面板、动画编辑和视口工具。 |
| `Editor/Project/`、`Workspace/` | 管理项目流程和工作区。 |
| `Framework/Platform/`、`Presentation/` | 封装原生窗口、文件对话框、交换链、图像上传、UI 合成和回读。 |
| `Framework/UI/`、`Viewport/`、`Diagnostics/` | 提供公共控件、文件图标、拖拽、图像接口、相机、骨架绘制和日志窗口。内容操作和文档层不依赖界面。 |

Launcher 只包含编辑器入口。Editor 使用 Framework、游戏侧 World 和渲染服务。Framework 接受数据与回调，它的头文件和实现均不引用 Editor。公开宿主通过一份私有实现持有面板和渲染目标，Launcher 编译时只需编辑器源码的包含目录。只有呈现适配器访问 RHI 和原生图形接口，面板通过 `EditorImages` 显示图片，通过 `Renderer` 请求场景绘制。[编辑器入口](../Source/MikuEditor/Source/Editor/MikuEditorModule.h) · [宿主接口](../Source/MikuEditor/Source/Editor/MikuEditor.h) · [私有状态](../Source/MikuEditor/Source/Editor/Private/MikuEditorPrivate.h)

模型缩略图的文件读取、参考姿势选择、异步任务和缓存由 `Editor/ContentBrowser/` 管理。`Rendering/Renderer/Thumbnails/MeshThumbnailRenderer.*` 接收三角形与边界，建立离屏渲染 Pass 并输出纹理。参考的 Horizon 版本在 `Framework/AssetBrowserWindow.cpp` 加载文件、文件夹 PNG 图标并显示，尚无对应的模型三维缩略图 Pass。[CPU 几何读取](../Source/MikuEditor/Source/Editor/ContentBrowser/MeshThumbnailLoader.cpp) · [GPU 绘制](../Source/MikuEngine/Source/Rendering/Renderer/Thumbnails/MeshThumbnailRenderer.cpp)

## 所有权与依赖

| 所有者 | 持有的数据 | 使用者和生命周期 |
| --- | --- | --- |
| `EntityRegistry` | EnTT registry、稳定的实体创建顺序、活动相机的实体句柄 | 编辑器通过 `TryGet`、`Add` 和 `Remove` 编辑组件。存档和 CPU 测试可独立创建实体集合。 |
| `MapFile` | 读写期间的 JSON 和待验证的临时世界 | 存档记录名称、层级、变换、可见性、网格与 Shader 的项目相对引用、材质颜色、相机和灯光。 |
| `RuntimeAssetDatabase` | 以规范化文件路径索引的 CPU `SceneAsset` | glTF、GLB 和 FBX 清单导入后，复用几何与材质。 |
| `World` | 常驻 `Level`、资产、动画、上次提交的组件状态与一个 `Scene` | 同一资源键共享顶点和材质。每个 Actor 可以独立修改变换与可见性。 |
| `Scene` | `PrimitiveSceneInfo` 与 `PrimitiveSceneProxy`、可见索引、灯光和渲染设置 | 一批增删、替换或可见性变化完成后，按注册顺序重建一次可见列表。仅变换时直接更新代理。 |
| `Renderer` | `RenderResources`、Shader 库、RenderBackend、帧调度器、CPU arena 池和图资源池 | 初始化和关闭设备，选择当前帧槽，将图产生的命令列表提交给 RHI。 |
| 编辑器宿主 | 当前运行时场景、编辑器相机、窗口、主视口的 `RenderTarget` | `MikuEditor` 编排输入、运行时帧和各工具。动画与资产预览分别持有自己的视图目标。 |
| `EditorPresentation` | 主交换链和可选的 ImGui 绘制器 | 项目选择、加载页、主编辑器共用窗口缩放、合成、截图、Present 和关闭流程。无 UI 输出通过同一交换链显示场景。 |

主视口、动画预览和资产预览通过 `Renderer::ResizeSceneTarget` 请求输出尺寸，用 `SceneViewDescription::SetRenderTarget` 指定绘制目标。内容浏览器读取参考姿势后，把几何和尺寸传给 `EditorImages::CreateMeshThumbnail`。图像适配器向同一渲染设备请求缩略图，并返回面板可以绘制的图像引用。窗口绘制完成后，适配器才回收已释放的图片。[面板图像接口](../Source/MikuEditor/Source/Framework/UI/EditorImages.h) · [交换链与呈现](../Source/MikuEditor/Source/Framework/Presentation/EditorPresentation.cpp)

场景渲染器和缩略图向 RenderGraph 登记 Pass，在回调中使用 RHI 命令列表。Renderer 执行图并提交命令，DX12 后端翻译为原生命令。World 将网格顶点和变更范围交给渲染服务，上传与资源绑定留在渲染侧。编辑器合成 UI 时，`ImGuiRenderer.cpp` 显式通过 `D3D12GraphicsInterop` 借用同一个设备和队列。`Build.bat -WithTests` 会检查这几层的源代码依赖。[缩略图 Pass](../Source/MikuEngine/Source/Rendering/Renderer/Thumbnails/MeshThumbnailRenderer.cpp) · [依赖检查](../Tests/CheckRenderingBoundaries.ps1)

世界与存档代码位于 `Engine/Scene/`。EnTT 用带版本号的实体句柄识别已删除的实体。加载场景时按文件顺序创建新实体，再按该顺序恢复活动相机。编辑器停靠布局和资产浏览器选择属于编辑器会话。[World](../Source/MikuEngine/Source/Engine/Scene/World.h) · [EntityRegistry](../Source/MikuEngine/Source/Engine/Scene/EntityRegistry.h) · [场景读写](../Source/MikuEngine/Source/Engine/Scene/MapFile.cpp)

### 资源归属和加载顺序

创建世界时决定是否接入 GPU。地图工具和 CPU 测试用 `World world("Document")`。主视口和资产预览用 `World world("Viewport", renderer.GetResources())`。渲染宿主先初始化，最后销毁。两个世界可共享设备缓存，实体和资源键的登记表仍归各自的 `SceneAssets` 所有。CPU 世界请求上传会返回错误，启动另一个有设备的世界不会改变该行为。

[Bevy 的 RenderAsset](https://github.com/bevyengine/bevy/blob/main/crates/bevy_render/src/render_asset.rs#L39-L79) 让资源准备步骤声明所需依赖。本项目只把 [RenderResources](../Source/MikuEngine/Source/Rendering/Renderer/Resources/RenderResources.h) 传给 [World](../Source/MikuEngine/Source/Engine/Scene/World.h)。宿主在帧开始时借出当前分配器，帧结束时解除关联。帧外导入使用局部临时分配器。几何、贴图和原始缓冲区在设备级分别缓存，用 `GeometryRef`、`TextureRef` 和 `BufferRef` 保持本次上传的版本存活。

`Engine/AssetManagement` 负责导入和 CPU 缓存。[SceneAssets](../Source/MikuEngine/Source/Engine/Scene/Assets/SceneAssets.h) 负责登记当前世界的模型和 Shader。编辑器先解析地图引用，再注册模型并由 `World::ValidateLevelAssets` 检查组件和分段。替换模型时先检查所有使用它的组件，成功后沿用注册位置。[Shader 引用遍历](../Source/MikuEngine/Source/Engine/Scene/Assets/SceneShaderReferences.h) 同时覆盖隐藏对象、槽位覆盖和未启用的效果，供加载与释放资源时判断引用关系。

### 添加一种资产格式

[Godot 的 ResourceLoader](https://github.com/godotengine/godot/blob/master/core/io/resource_loader.cpp#L126-L148) 从格式加载器收集支持的扩展名。本项目格式数量较少，由 [AssetFileExtensions](../Source/MikuEngine/Source/Engine/AssetManagement/AssetFileExtensions.h) 集中定义后缀和识别规则，供导入器、内容浏览器、文件对话框和引用扫描复用。

1. 先定义格式及识别规则。glTF 和 GLB 可直接放入场景。只有符合 FBX 场景清单结构的 JSON 才能作为模型，原始 FBX 仅支持预览。
2. 实现 CPU 读取和校验。需要 GPU 数据时由 [ShaderResources.cpp](../Source/MikuEngine/Source/Engine/Scene/Assets/ShaderResources.cpp) 或对应的网格加载路径请求资源。上传成功后才替换旧版本。
3. 如果格式含有外部路径，在 [ContentReferences.cpp](../Source/MikuEditor/Source/Editor/Content/ContentReferences.cpp) 中处理依赖收集和路径改写。[ProjectContent.cpp](../Source/MikuEditor/Source/Editor/Content/ProjectContent.cpp) 负责暂存、检查占用、提交与回滚。
4. 在内容浏览器声明显示类别和允许的操作。对可拖拽的格式，同时验证正确类型能赋值，错误类型会被拒绝，保存重开后绑定仍有效。

地图中的直接光来自关卡的灯光组件。单模型和动画预览自行设置预览光。空场景按空灯光列表提交，是否投影由各灯光决定。

## 静态网格、骨骼网格与网格槽

一个放入世界的模型有一个实体和一份 Transform。刚体几何使用 StaticMeshComponent，带 skin 的 glTF 或 GLB 使用 SkeletalMeshComponent。两者都在 MeshComponent 中保存网格资产引用，并按槽名记录 Shader 和参数修改。一个网格资产可以包含多个绘制 Section，每段引用一个导入网格槽，多个段可以共享同一槽。编辑器在 Details 中显示有几何使用的网格槽。旧存档中显式指定的单段实例沿用原索引。

源资产提供几何、材质默认值、骨骼层级与逆绑定矩阵。每个骨骼实例独立保存相对参考姿势的局部旋转。当前支持单个 glTF skin 和每顶点最多四个影响。拖动骨骼时，CPU 根据该骨骼和子骨骼影响的顶点块更新蒙皮及包围盒，拾取使用同一份变形几何。帧内的变更范围通过 RenderGraph 上传，暂存缓冲随帧槽回收。场景保存资产引用、槽位修改和局部姿势。

这一拆分参考 UE 的组件材质覆盖与渲染 Section。UE 的骨骼渲染还提供 GPU skin、Skin Cache 等路径。[UE 组件材质覆盖](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/Components/UMeshComponent/OverrideMaterials?application_version=5.5) · [UE 骨骼网格渲染路径](https://dev.epicgames.com/documentation/en-us/unreal-engine/skeletal-mesh-rendering-paths-in-unreal-engine)

## 常驻关卡与 Actor

`World` 持有一个 `Level`。关卡里的 `EntityRegistry` 保存 EnTT 组件、顺序和 `WorldSettings`，可以整体用于撤销和恢复。`Actor` 只是实体的访问句柄，关联关卡的生命周期、代次和带版本的实体 ID。删除实体、替换关卡或销毁世界后，旧句柄失效。编辑器批量编辑和渲染同步仍可直接遍历注册表。

`TransformComponent` 是每个 Actor 的根变换。`HierarchyComponent` 保存挂接关系，父子矩阵组成世界变换。静态网格和骨骼网格互斥，相机及各类灯光复用 Actor 的变换。[Level 与 Actor](../Source/MikuEngine/Source/Engine/Scene/Level.h) · [组件](../Source/MikuEngine/Source/Engine/Scene/Components.h)

```cpp
MIKU::World world("Studio");
MIKU::Actor rig = world.SpawnActor("Rig");
MIKU::Actor camera = world.SpawnActor("Camera");
camera.AddComponent<MIKU::CameraComponent>();
camera.AttachToActor(rig);
camera.GetRootComponent()->position = {0.f, 1.6f, -3.f};
world.GetEntityRegistry().SetActiveCamera(camera.GetId());
```

## 地图格式

`.project` 中的 `contentDirectory` 相对项目文件解析，`editorStartupMap` 相对 Content 解析。示例项目默认打开 [BreathYou.map](../Projects/HatsuneMiku/Content/Scenes/BreathYou.map)。引擎采用 JSON 编码的地图版本 4，单个常驻关卡。地图的组织参考 UE 的 World、Persistent Level、World Settings 和 Actor 关系。文件由本项目的 [MapFile](../Source/MikuEngine/Source/Engine/Scene/MapFile.cpp) 读写，与 UE 的二进制包格式不兼容。

```json
{
  "version": 4,
  "persistentLevel": {
    "worldSettings": {
      "activeCamera": null
    },
    "actors": [
      {
        "name": "Breath You",
        "visible": true,
        "components": {
          "transform": {
            "position": [0, 0, 0],
            "rotationDegrees": [0, 0, 0],
            "scale": [1, 1, 1]
          },
          "staticMesh": {
            "asset": "Characters/BreathYou/BreathYou.gltf",
            "sectionIndex": "all"
          }
        }
      }
    ]
  }
}
```

- `parent` 和 `activeCamera` 使用文件内从零开始的 Actor 序号，允许父节点稍后出现。`activeCamera` 为空时由视口提供相机。
- `components` 保存局部变换、`staticMesh` 或 `skeletalMesh`，以及 `camera`、`directionalLight`、`pointLight`、`spotLight`。网格组件的 `asset` 必须是非空的 Content 相对路径。多个组件可以引用同一模型并各自选择分段、覆盖网格槽。
- `worldSettings` 保存默认相机。`components.worldEnvironment` 保存场景颜色格式、清屏颜色、项目参考坐标变换，以及 `shadingMask` 和 `sceneLighting` 两个阶段的 Shader 引用和参数。World 按关卡顺序选择第一个可见的环境。运行时代理、GPU 句柄、视图历史、编辑器布局和离线转换配置均不写入地图。
- `components.postProcessVolume` 持有 `enabled`、`unbound`、`halfExtent`、`priority`、`blendRadius`、`blendWeight` 和 `settings`。后处理选项和自定义显示着色器都在 `settings` 里。选中局部体积时，视口绘制它的边界。盒子使用 Actor 的世界变换，半尺寸使用局部单位，混合半径使用世界单位。
- `World::ResolvePostProcess` 按相机位置求值。体积按优先级从低到高叠加，同一优先级按 Actor 顺序叠加。盒外的权重在混合半径内线性衰减。连续量插值，开关和不同的着色器在权重达到 0.5 时切换。同一程序的参数按字段叠加。
- 每盏灯的 `castsShadow` 控制该灯是否生成阴影。网格另有 `castsShadow` 控制自身是否进入阴影绘制。方向光的 `shadowProjection` 可包含多个互不重叠的分区。渲染器按材质槽的投射层和当前实例变换生成分区投影，按接收掩码采样同一灯光的图集。点光的六个面和聚光的锥形投影由渲染器根据灯光变换与范围生成。 聚光组件的 `shadowBorderTexels` 只收缩阴影投影范围在纹理中的占比。静态与骨骼网格可用 `shadowOnly` 仅参与阴影绘制，投射资格仍由可见性、组件和材质槽共同决定。
- 带 `customDepth` 状态的可见网格槽启用独立的 `CustomDepth` 阶段。在普通深度预处理之后、主体着色之前生成 D32S8，RenderGraph 分别声明深度与模板读取，D3D12 为同一资源的两个平面创建 SRV。未使用该功能的视图不分配附件。
- `LoadMap` 先读取并校验临时注册表，编辑器解析 Content 引用并注册资源，`ReplacePersistentLevel` 在验证通过后替换关卡。`SaveMap` 用同目录临时文件原子替换目标。资源浏览器移动文件时也更新环境组件和各个后处理体积引用的 Shader 与纹理路径。

## 从组件到绘制命令

1. `MikuEngine::BeginFrame` 转发给 `Renderer`，由它取得可用帧槽。`World::Tick` 推进动画，编辑器应用输入、面板编辑和预览请求。
2. `World::SyncScene` 比较组件和父链变换。`SceneUpdateBatch` 只携带图元增删、变换、显隐、动态蒙皮、灯光和环境更新。体积的边界与排序留在 World 中。直接修改 EnTT 组件也会在同步时被发现。
3. `Scene::ApplyUpdates` 更新常驻代理。移动 Actor 或相机时复用静态批次，替换模型或其绑定时重建相关批次。空更新保持版本不变。更换关卡会增加场景代次，视图历史在下一次使用时失效。
4. `EditorViewport::Draw` 用地图相机或编辑器相机填写 `SceneViewDescription`。同步后调用 `World::BuildViewFamily`，为每个相机混合体积并解析显示变换，生成 `FinalPostProcessSettings`。只改体积会影响新建的视图，已构建视图保留原值。图元或灯光等更改了场景版本时，旧视图族会被拒绝，需要重新构建。
5. `Renderer::RenderViewFamily` 为每个视图创建独立的 `SceneRenderer` 和 `RenderGraph`。渲染器组织阴影、深度、屏幕空间光照与阴影、主着色、编辑器辅助图元、透明和后处理。提交后更新 `SceneViewState`。帧槽保留场景资源和该视图的显示变换程序、纹理与缓冲，直至 GPU 完成。图内句柄只在本次绘制有效。

[场景同步](../Source/MikuEngine/Source/Engine/Scene/WorldScene.cpp) · [体积求值与视图构建](../Source/MikuEngine/Source/Engine/Scene/WorldPostProcess.cpp) · [常驻代理](../Source/MikuEngine/Source/Rendering/Renderer/Scene/Scene.h) · [视图族](../Source/MikuEngine/Source/Rendering/Renderer/View/SceneView.h) · [渲染调度](../Source/MikuEngine/Source/Rendering/Renderer.cpp)

场景使用 D32 浮点反向深度，近裁面映射到 1，远裁面映射到 0，缓解距离很近的表面交替穿出的现象。相机的 `nearClip` 和 `farClip` 仍使用场景单位。编辑器给拾取与 ImGuizmo 提供近端为 0 的等价投影。[场景投影](../Source/MikuEngine/Source/Rendering/Renderer/View/SceneView.cpp)

`World`、`Scene` 和 `SceneRenderer` 分别对应 UE 的 `UWorld`、`FScene` 和 `FSceneRenderer`。`World` 持有可编辑的关卡和组件。`Scene` 持有可供多个视图复用的图元代理、灯光与环境。`SceneRenderer` 为一个视图组织绘制。调用 `World::SyncScene()` 提交变化，调用 `World::GetScene()` 只读取上一次同步的结果。[代理更新实现](../Source/MikuEngine/Source/Engine/Scene/WorldScene.cpp) · [Epic 渲染体系概览](https://dev.epicgames.com/documentation/unreal-engine/graphics-programming-overview-for-unreal-engine) · [Epic 网格绘制管线](https://dev.epicgames.com/documentation/unreal-engine/mesh-drawing-pipeline-in-unreal-engine)

项目自有 C++ 代码显式写出组件、代理、资源句柄、数学类型和容器元素类型。`auto` 用于匿名闭包、模板推导的回调以及少数结构化绑定等能提高可读性的场合。

### GPU 粒子

发射器复用网格组件、材质系统和绘制命令。每个源实例提供局部变换与自定义属性。没有源实例时，以组件原点作为唯一发射点。一个组件最多生成 16,384 个粒子。

1. [WorldScene.cpp](../Source/MikuEngine/Source/Engine/Scene/WorldScene.cpp) 解析可见网格槽和混合状态。GPU 路径只向场景代理提交运动配置与源实例，播放时只更新周期时间。按种子、发射点、粒子序号和代次计算随机数。拖动播放时间、切换相机、恢复隐藏实体都能直接采样目标时刻。
2. [ParticlePass.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Passes/ParticlePass.cpp) 按连续且绕序一致的发射点分组，同一网格的各段共享模拟与可见性。每个视图在 RenderGraph 中申请临时缓冲。CPU 将双精度时间拆为整数代次和小数相位，减少长时间播放的精度损失。
3. [Particles.hlsl](../Source/MikuEngine/Shaders/Private/Particles/Particles.hlsl) 的 `ParticleSimulate` 阶段每组处理 128 个粒子，求解局部运动、朝向与寿命，使用当前视锥和网格包围盒生成可见位图。`ParticleBuildDraws` 阶段按位图前缀计数保持粒子顺序，写出变换、实例属性及各段的间接绘制参数。
4. 光栅阶段沿用已有的顶点着色器和表面材质，通过 `DrawIndirect` 消费可见实例。图中显式声明写入、着色器读取和间接参数读取依赖，CPU 无需回读可见数量。没有 GPU 发射器时跳过两个计算阶段。

默认 GPU 路径支持不投射阴影的不透明、遮罩与可交换的加法混合表面。面向相机的发射器自动关闭投影。需要投影或逐粒排序时使用 CPU 采样。相同绘制阶段和优先级内若需穿插排序，受影响的加法粒子随之切换。启用 `preserveParticleOrder` 后，整个发射器以实体原点决定排序深度。GPU 前缀计数保留源顺序，稳定排序使镜像分组维持相对次序。不同透明阶段的同一优先级相互独立。

分离模拟和视图数据准备的设计参考 [Godot 粒子存储与视图处理](https://github.com/godotengine/godot/blob/master/servers/rendering/renderer_rd/storage_rd/particles_storage.cpp#L1100-L1230)。计算着色器与间接绘制的衔接参考 [Wicked Engine 粒子渲染](https://github.com/turanszkij/WickedEngine/blob/master/WickedEngine/wiEmittedParticle.cpp#L696-L831)。当前循环发射器采用固定容量的解析运动，适合在编辑器中反复定位时间。历史轨迹和碰撞响应需要跨帧状态，当前尚未实现。

### 透明表面效果

[MeshDrawList](../Source/MikuEngine/Source/Rendering/Renderer/Raster/MeshDrawList.cpp) 从可见网格的材质状态收集需要反射或接触信息的表面、透明颜色命令和独立的扰动命令。渲染器仅为有对应需求的视图创建临时纹理和 Pass。[材质接入与参数](CharacterRendering.md#透明表面渲染)

1. 不透明颜色和深度就绪后，`TranslucentSurfaceData` 使用材质的深度法线入口，只读测试场景深度，将世界空间法线与表面自身的反向深度写入 RGBA16F。透明表面共享一层数据，同一像素无法表达多个重叠的反射面。
2. 当接收材质请求 `reflectTranslucency` 时，渲染器对不透明颜色副本执行可用的 `ReflectionFog` 和 `ReflectionTranslucency`，后者只读场景深度与模板。普通透明和景深后透明分别保留原排序，跳过依赖活动颜色、反射、接触或写深度模板的绘制。`ScreenSpaceReflections` 在不透明深度上确定交点，从该副本或默认不透明颜色中取样，输出颜色和置信度。分层模式使用三级深度金字塔。`SurfaceContact` 独立控制，在半分辨率视图沿八个方向查找相邻的不透明几何。
3. [TranslucencyPass](../Source/MikuEngine/Source/Rendering/Renderer/Passes/TranslucencyPass.cpp) 在请求场景颜色的优先级组开始前插入 `TranslucencySceneColor`。复制目标由各组顺序复用，绘制时只采样已完成的副本。未请求快照的相邻组可合并绘制。
4. `DistortionVectors` 只读测试深度，累加加权位移和深度。`DistortionApply` 重采样普通透明层合成后的场景，遇到更近的前景时保留原像素。
5. HDR 视图执行远景景深。`AfterFocusTranslucency` 在此之后处理带 `afterDepthOfField` 的材质，按本阶段的优先级分组和复制场景色。没有此类绘制时跳过该 Pass。后续泛光与调色读取合成结果。

[Pass 实现](../Source/MikuEngine/Source/Rendering/Renderer/Passes/SurfaceEffects.cpp) · [屏幕空间 Shader](../Source/MikuEngine/Shaders/Private/ScreenPass/SurfaceEffects.hlsl) · [覆盖分层采样、反射、接触距离与前景遮挡的测试](../Tests/EditorSceneDocumentTests.cpp)

## 帧槽与资源回收

`MikuEngine::BeginFrame` 经 `Renderer` 取得下一帧槽。只有该槽的上一个 Direct 队列 fence 完成后，才重置它的 CPU arena 并归还 staging 和 CPU 可见缓冲。Present 后，`EndFrame` 记录当前槽的完成值。在途帧数由初始化参数决定，交换链后缓冲索引独立维护。[帧调度](../Source/MikuEngine/Source/Rendering/Renderer.cpp) · [Microsoft 关于 fence 与资源复用的说明](https://learn.microsoft.com/en-us/windows/win32/direct3d12/fence-based-resource-management)

RenderGraph 内临时 GPU 资源依托同一 Direct 队列的提交顺序复用，资源池保存上一次使用后的状态。已导出的顶点缓冲和纹理由场景资源所有者持有，销毁前等待提交完成。更细的 pass、barrier、资源导出与回收时序见[RenderGraph 说明](RenderGraphMigration.md)。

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

`SceneAssetTests` 验证空模型路径被拒绝、多模型引用、组件增删和变换。`RenderGraphTests` 覆盖不同帧槽数、完成信号与暂存资源复用。`RenderSmokeTests` 在真实设备上绘制程序化多 section 资源和项目模型，检查代理生命周期，并比较实例切换、删除前后的像素，并收集 D3D12 调试层消息。[资产与 World 测试](../Tests/SceneAssetTests.cpp) · [帧槽与图资源测试](../Tests/RenderGraphTests.cpp) · [GPU 冒烟测试](../Tests/RenderSmokeTests.cpp)

`EditorSceneDocumentTests` 在指定项目的副本内生成一个含两个分段的 glTF 网格，把两个实例添加到地图，保存后检查常驻关卡、组件和世界设置。测试会分别重新打开场景和搬动后的项目，比较 RGBA 像素。主模型参数后也可传入项目内自选的第二份模型。[编辑器文档回归](../Tests/EditorSceneDocumentTests.cpp)
