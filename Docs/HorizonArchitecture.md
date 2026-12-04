# 工程架构与 World 渲染路径

编辑器持有一个运行时 `World`。实体和组件保存在 `EntityRegistry` 中，绘制一个视图前调用 `World::UpdateScene()`，得到供渲染器读取的 `RenderScene`。场景文件、编辑器面板和渲染器分别使用适合自己的数据表示。

## 所有权与依赖

| 所有者 | 持有的数据 | 使用者和生命周期 |
| --- | --- | --- |
| `EntityRegistry` | EnTT registry、稳定的实体创建顺序、活动相机的实体句柄 | 编辑器通过 `TryGet`、`Add` 和 `Remove` 编辑组件。存档和 CPU 测试可独立创建实体集合。 |
| `SceneWorldFile` | 读写期间的 JSON 和待验证的临时世界 | 存档记录名称、层级、变换、可见性、网格与 Shader 的项目相对引用、材质颜色、相机和灯光。 |
| `RuntimeAssetDatabase` | 以规范化文件路径索引的 CPU `SceneAsset` | glTF、GLB 和 FBX 清单导入后，复用几何与材质。 |
| `World` | 一个实体集合、网格与表面 Shader 资源、每个网格实体的 `PrimitiveSceneInfo` 和一个 `RenderScene` | 同一资源键共享顶点和材质。每个实体拥有独立的变换、可见性和代理。 |
| `RenderScene` | 已登记代理的指针及方向光、点光源、聚光灯参数 | 视图和渲染器读取稳定地址的代理。世界在销毁代理前撤销登记。 |
| `RenderSystem` | Shader、RenderBackend、帧调度器、CPU arena 池和图资源池 | 初始化和关闭设备，选择当前帧槽，将图产生的命令列表提交给 RHI。 |
| 编辑器 | 当前运行时场景、编辑器相机、窗口、交换链及离屏视口纹理 | `MikuEditor` 接收输入，`ScenePanels` 编辑实体，`AssetBrowser` 从项目 Content 定位资源。 |

世界与存档代码位于 `Engine/Scene/`。EnTT 用带版本号的实体句柄识别已删除的实体。加载场景时按文件顺序创建新实体，再按该顺序恢复活动相机。编辑器停靠布局和资产浏览器选择属于编辑器会话。[World](../Source/MikuEngine/Source/Engine/Scene/World.h) · [EntityRegistry](../Source/MikuEngine/Source/Engine/Scene/EntityRegistry.h) · [场景读写](../Source/MikuEngine/Source/Engine/Scene/SceneWorldFile.cpp)

## 静态网格、骨骼网格与材质槽

一个放入世界的模型有一个实体和一份 Transform。刚体几何使用 StaticMeshComponent，带 skin 的 glTF 或 GLB 使用 SkeletalMeshComponent。两者共享 MeshComponent 的资产引用和实例材质设置。一个网格资产可以包含多个绘制 Section，每段引用一个导入材质槽，多个段可以共享同一槽。编辑器在 Details 中显示有几何使用的材质槽。旧存档中显式指定的单段实例沿用原索引。

源资产提供几何、材质默认值、骨骼层级与逆绑定矩阵。每个骨骼实例独立保存相对参考姿势的局部旋转。当前支持单个 glTF skin 和每顶点最多四个影响。拖动骨骼时，CPU 根据该骨骼和子骨骼影响的顶点块更新蒙皮及包围盒，拾取使用同一份变形几何。帧内的变更范围通过 RenderGraph 上传，暂存缓冲随帧槽回收。场景保存资产引用、材质覆盖和局部姿势。

这一拆分参考 UE 的组件材质覆盖与渲染 Section。UE 的骨骼渲染还提供 GPU skin、Skin Cache 等路径。[UE 组件材质覆盖](https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/Components/UMeshComponent/OverrideMaterials?application_version=5.5) · [UE 骨骼网格渲染路径](https://dev.epicgames.com/documentation/en-us/unreal-engine/skeletal-mesh-rendering-paths-in-unreal-engine)

## 项目资产与多模型场景

`.project` 相对自身解析 `contentDirectory`，相对内容目录解析 `startupScene`。直接打开模型时，`World::Load` 为整个模型创建一个实体，并创建默认方向光。打开独立场景时，编辑器先注册引用的资产，再用 `ReplaceWorld` 安装已经验证过的实体集合。[项目描述](../Source/MikuEngine/Source/Engine/Project/ProjectDescriptor.cpp) · [运行时场景](../Source/MikuEngine/Source/Engine/Scene/World.cpp)

`MeshComponent::asset` 保存相对 Content 的资源键。多个实体可以引用同一网格，各自编辑变换、材质槽和可见性。整网格绘制会跳过专用于轮廓的几何；读取旧版按段摆放的实例时，保留其 `sectionIndex`。取景和拾取使用当前姿势及可见材质槽对应的几何。

例如，下面的 v2 网格组件为一个实体选择了整个模型。同一世界里的另一个实体可以使用相同键和不同变换，也可以引用另一份模型。

```json
"meshRenderer": {
  "asset": "Characters/BreathYou/BreathYou.gltf",
  "sectionIndex": "all"
}
```

v1 中省略 `asset` 的组件继续引用启动网格。保存 v2 时，调用方可将启动网格的 Content 相对键传给 `SaveSceneWorld`，把它写成可独立解析的引用。`LoadSceneWorld` 先解析 CPU 数据并拒绝向上跳出目录的资源键。调用方在 Content 内解析实际路径并注册资源。`ReplaceWorld` 验证每个键和 section，整体验证通过后才解除旧世界的渲染登记。写盘通过同目录独占临时文件完成，成功关闭后替换目标文件。[存档实现及兼容性检查](../Source/MikuEngine/Source/Engine/Scene/SceneWorldFile.cpp)

### 场景格式的选择

示例项目直接打开 `Content/Scenes/BreathYou.scene`。一个场景对应一份可读的 JSON。它记录实体和组件，共用模型的实体引用同一条 Content 相对路径。相机通过本文件内的实体序号恢复。整个项目可跨目录搬迁，单独移动被引用的模型时需要更新场景里的路径。

这个设计参考 Godot 文本场景区分场景描述与外部资源的做法。在当前 EnTT 工程中，已有的 nlohmann/json 足以解析这些字段，每个组件的读写与验证都集中在场景文件模块。Unity 用 GUID 和文件内 ID 维护跨资产引用，UE 将关卡作为独立资产保存，并提供按 Actor 拆分以便多人协作。当前工程的单文件工作流只需要项目相对路径和文件内引用。[Godot 文本场景](https://docs.godotengine.org/en/4.5/engine_details/file_formats/tscn.html) · [Unity 资产引用](https://docs.unity3d.com/6000.0/Documentation/ScriptReference/AssetDatabase.TryGetGUIDAndLocalFileIdentifier.html) · [UE 关卡资产](https://dev.epicgames.com/documentation/unreal-engine/working-with-levels-in-unreal-engine) · [UE 单 Actor 文件](https://dev.epicgames.com/documentation/en-us/unreal-engine/one-file-per-actor-in-unreal-engine)

打开文件时依次检查版本、组件类型与数值、相机和资源引用。任何一步失败都会返回失败状态和诊断，正在编辑的实体集合继续生效。按 Ctrl+S 时校验当前数据、生成 v2 JSON、独占创建同目录临时文件，写入并关闭成功后才替换目标。

## 从实体到绘制命令

1. `World::UpdateScene()` 读取 EnTT 组件，查找实体引用的网格资源，更新其 `PrimitiveSceneProxy`，并选择场景中第一个可见且方向有效的方向光。
2. 变换编辑只更新代理的世界矩阵。切换模型或分段时，重新选择该代理的 `MeshBatch`。每个批次描述一个使用相同材质和顶点缓冲的分段。隐藏实体会撤销其绘制登记，再次显示会复用代理。
3. `SceneView` 提供相机和显示目标。`SceneRenderer` 建立该视图的 RenderGraph，`MeshDrawList` 从代理生成 `MeshDrawCommand`，并按视图深度对透明批次排序。
4. Pass 执行时向 `RenderBackendCommandList` 录入绘制，`RenderSystem` 将命令列表提交到 Direct3D 12 队列。ImGui 在编辑器视口显示离屏纹理。

场景使用 D32 浮点反向深度，近裁面映射到 1，远裁面映射到 0，缓解距离很近的表面交替穿出的现象。相机的 `nearClip` 和 `farClip` 仍使用场景单位。编辑器给拾取与 ImGuizmo 提供近端为 0 的等价投影。[场景投影](../Source/MikuEngine/Source/Rendering/Renderer/SceneView.cpp)

命名参考 UE 的 `UWorld`、`FScene`、`FPrimitiveSceneProxy`、`FMeshBatch` 和 `FSceneRenderer`。本项目遵循已有的 C++ 类型命名习惯，渲染场景称为 `RenderScene`。代理由世界在视图调用线程上更新，组件管理继续使用 EnTT。[代理更新实现](../Source/MikuEngine/Source/Engine/Scene/WorldScene.cpp) · [Epic 渲染体系概览](https://dev.epicgames.com/documentation/unreal-engine/graphics-programming-overview-for-unreal-engine) · [Epic 网格绘制管线](https://dev.epicgames.com/documentation/unreal-engine/mesh-drawing-pipeline-in-unreal-engine)

项目自有 C++ 代码显式写出组件、代理、资源句柄、数学类型和容器元素类型。`auto` 用于匿名闭包、模板推导的回调以及少数结构化绑定等能提高可读性的场合。

## 帧槽与资源回收

`MikuEngine::Tick` 经 `RenderSystem` 取得下一帧槽。只有该槽的上一个 Direct 队列 fence 完成后，才重置它的 CPU arena 并归还 staging 和 CPU 可见缓冲。Present 后，`EndFrame` 记录当前槽的完成值。在途帧数由初始化参数决定，交换链后缓冲索引独立维护。[帧调度](../Source/MikuEngine/Source/Engine/Core/RenderSystem.cpp) · [Microsoft 关于 fence 与资源复用的说明](https://learn.microsoft.com/en-us/windows/win32/direct3d12/fence-based-resource-management)

RenderGraph 内临时 GPU 资源依托同一 Direct 队列的提交顺序复用，资源池保存上一次使用后的状态。已导出的顶点缓冲和纹理由场景资源所有者持有，销毁前等待提交完成。更细的 pass、barrier、资源导出与回收时序见[RenderGraph 说明](RenderGraphMigration.md)。

## 在仓库根目录验证

新增 C++ 编译单元后先重新生成 VS 工程。在 VS Developer PowerShell 使用已准备好的依赖构建 Debug，再分开运行 CPU、图资源和 GPU 验证。

```powershell
.\ThirdParty\premake\premake5.exe vs2022
msbuild MIKUEngine.sln /t:Build /p:Configuration=Debug /p:Platform=x64 /m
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

`SceneAssetTests` 包含旧版存档、多个资源键、实际组件增删和变换检查。`RenderGraphTests` 覆盖不同帧槽数、完成信号与暂存资源复用。`RenderSmokeTests` 在真实设备上绘制程序化多 section 资源和项目模型，检查代理生命周期，并比较实例切换、删除前后的像素，并收集 D3D12 调试层消息。[资产与 World 测试](../Tests/SceneAssetTests.cpp) · [帧槽与图资源测试](../Tests/RenderGraphTests.cpp) · [GPU 冒烟测试](../Tests/RenderSmokeTests.cpp)

`EditorSceneDocumentTests` 在指定项目的副本内生成一个含两个分段的 glTF 网格，将它的两个实例添加到 v1 场景并保存为 v2。测试会分别重新打开场景和搬动后的项目，比较 RGBA 像素。主模型参数后也可传入项目内自选的第二份模型。[编辑器文档回归](../Tests/EditorSceneDocumentTests.cpp)
