# 将绘制依赖接入 MIKUEngine

以下路径对应 `e776445`。`Engine/` 和 `Rendering/` 相对 `Source/MikuEngine/Source/`，`Renderer/` 相对其中的 `Rendering/`。先核对目标分支的同名实现。

先根据源帧记录核对提交方式、Pass 和组件，形成拟接入方案。向用户展示流程和清单后，再按当前编号查阅下文相应的实现方法。

## 对齐源帧与引擎的渲染 Pass

从[已查明的源提交方式](replay.md#对每组事件判断提交方式)出发，查找能保留实例选择、可见性、绘制顺序及同步关系的入口。目标引擎的 `Rendering/Renderer/Raster/MeshDrawList.cpp` 组织常规批次，`MeshDrawCommand.cpp` 经 `commands.Draw` 到 DX12 `DrawInstanced`。`RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp` 的间接绘制调用 `ExecuteIndirect`，当前传固定 `drawCount` 和空计数缓冲。若确需 GPU 生成可变绘制数，把计算、缓冲状态和计数消费的差异列入实施清单。引擎侧实现不能证明源帧使用了同样的命令。

- `SceneRenderer.cpp::Render` 依次调用阴影深度、预通道、屏幕空间光照、屏幕空间阴影、基础绘制、编辑器图元、透明、后处理和场景色解析。结合 Map、开关和引擎截帧核实实际执行的阶段。区分调用顺序和真实数据依赖。
- `PostProcess/PostProcessing.cpp` 的 HDR 路径依次处理远景景深、屏幕描边和 TAA。TAA 结果既可直接输入显示处理，也可用于生成 Bloom。检查自定义后处理或内置色调映射如何合成二者，区分几何描边和屏幕描边。
- 对齐每条依赖的资源版本、尺寸、格式、采样数、加载与清除、深度模板、混合、读写顺序及历史有效性。记录源帧与现有实现的差异，注明计划接入的引擎 Pass 和入口。

## 逐项判断 Shader 和渲染功能

先核对[每个阶段的算法与 Shader 来源](replay.md#记录算法与-shader-来源)。下表只列引擎接入位置，逐项按截帧确定哪些阶段实际存在。已有 Pass 可提供资源管理、调度和绑定，着色逻辑须来自目标截帧。引擎内置计算与源帧不同，须接入原算法的移植版本。缺少证据的阶段保留待取证状态。

| 需求 | 优先接入点 | 核对内容 |
| --- | --- | --- |
| 独立材质、Ramp、遮罩、边缘光、自发光 | 项目 `Content/Shaders/` 下的 Surface HLSL，`PSMain` | 现有几何、插值和输入是否足够。额外的几何描边可使用单独材质槽或子网格 |
| 裁剪、深度、法线、投影 | `Passes/DepthPrepass.cpp`、`ShadowDepthPass.cpp` | 同一个 Surface 可提供 `GetMaterialCoverage`、`DepthNormalsPSMain`、`ShadowDepthPSMain`。分别核对各阶段裁剪逻辑与阈值，源帧一致时才共用 |
| 屏幕空间光照 | `Passes/ScreenSpaceLighting.cpp` | `// @domain ScreenPass` 与 `// @pass SceneLighting` 分行置于 HLSL 文件头。`worldEnvironment.sceneLighting` 绑定 `shader`、`parameters`、`downsample`，读取深度、法线及阴影，输出 RGBA16F，降采样因子 1–8 |
| 屏幕空间阴影或遮罩 | `Passes/ScreenSpaceShadows.cpp` | 同一 ScreenPass 域，`// @pass ShadingMask`。绑定 `worldEnvironment.shadingMask`，可读前一步光照，输出全分辨率 RG8。需要额外通道时先核对精度和容量 |
| 不透明、透明、附加层 | `Passes/BasePass.cpp`、`TranslucencyPass.cpp` | 核对深度比较与写入、模板、剔除、混合、排序和实例变换。附加绘制不一定需要新增 Pass |
| 屏幕描边、景深、TAA、Bloom、显示变换 | `PostProcess/PostProcessing.cpp` 及 `Passes/OutlinePass.cpp` | 按源帧逐项核对顺序、滤波核、历史采样和色彩变换。`// @domain PostProcess` 可用 `postProcessShader` 和 `postProcessParameters` 接收 TAA 后场景色与独立 Bloom。仅在源帧确有相应输入时使用，避免重复变换 |

表内 `Passes/` 和 `PostProcess/` 均在 `Renderer/` 下。用 `SceneRenderer.cpp::Render` 核对生产与消费顺序，`Scene/SceneTextures.cpp` 查格式和尺寸，`Resources/ShaderArguments.cpp` 查实际绑定。避免读取尚未生成或正在写入的附件。

## 盘点工程组件

将[同帧事件清单](replay.md#整理同帧事件证据)与目标地图对照。`trace_target.py` 的 `--map` 选项接受 v4 Map 和旧 v2 场景。`scene.declaredCounts` 统计显式声明的业务组件，包含隐藏对象和新组件，不含通用 Transform。缺少地图时保留未知数。可见标记只代表 Actor 自身，还要查父级、组件开关及作用范围。

按 `类型 / 对应源记录 / 对目标的作用 / 共享、专属或仅检查 / 已有 / 新增 / 最终 / Actor 名` 盘点。同一盏灯在多个槽位、分簇或 Pass 中只计一次。区分已声明、已启用和实际影响目标的数量。分别判断是否缺少组件类型、实例或配套 Pass，标明每项输入的首次使用位置。

根据源帧的输入溯源表填写引擎提供方。以下为绑定示例，逐项核实后使用。

| 待核实的读取与用途 | 直接输入及上游来源 | MIKUEngine 接入点 |
| --- | --- | --- |
| 按灯索引取位置、颜色、强度，计算衰减和光照 | 逐灯缓冲中的对应字段，由场景灯光驱动 | Map 灯光组件 → `World::CollectLighting` → `BuildViewLights` → `GetSceneLight(i)` |
| 按灯光投影坐标读取深度，用于遮挡比较 | 阴影 Pass 写入的 Shadow Map | `ShadowDepthPass` 输出 `shadows.depth`，通过 `shadowTextureIndex` 读取 |
| 按屏幕坐标读取遮罩，调制光照 | 生成遮罩的 Pass 直接供图，Shadow Map 是它的上游输入 | `ScreenSpaceShadows` 读取 `shadows.depth`，输出 `textures.shadingMask`，通过 `sceneShadingMaskTextureIndex` 读取 |

## 物件渲染流程清单

先标明目标物件、源帧文件与哈希、相机、分辨率和最终对比位置。给[源帧依赖图](replay.md#双向追踪-pass-依赖)的各阶段编号，每个可独立验证的阶段在清单中占一行。用同一行记录源 Pass、引擎接入点和核验结果，作为 Pass 对照表。输入或模块较多时按编号链接到详细的溯源记录。

| 编号与前置项 | 部件、用途与源事件 | 输入与计算依据 | 输出及消费者 | 工程接入 | 验证与状态 |
| --- | --- | --- | --- | --- | --- |
| 阶段号、依赖编号 | 物件或共享场景、源 Pass、EID | 资源版本、组件字段、Shader 阶段与入口或固定功能状态 | 附件、缓冲、覆盖区域及下游编号 | 资产路径、Map 组件、参数、HLSL、引擎 Pass 及复用或新增方案 | 源帧参照、预期结果、当前状态、实测差异与证据路径 |

- **展示前**，逐一核实部件、材质槽、Draw、Dispatch 和影响结果的拷贝、清除、Resolve、合成事件。记录算法出处和计划接入点。没有独立 EID 的准备工作关联首次消费事件，历史数据分开标记上帧输入和本帧输出。
- **排序时**，按数据依赖排列清单。若源帧证明遮罩依赖阴影深度和预通道法线，先完成并验证两个生产阶段，再实现遮罩及读取遮罩的材质。共享阶段只实现一次，列全消费者。
- **实施后**，按原编号回填实际文件、函数、引擎事件、验证结果和证据路径。源帧和引擎 EID 分栏记录，按功能和数据流对应。

## 组件如何落到 Map

按清单先复用已有实例，数量不足时添加。类型缺失时先按[新增组件](#新增组件)接通引擎接口，再在目标地图创建实例。

- 在编辑器 `Add` 菜单创建或复用相机、Directional light、Point light、Spot light、World Environment、Post Process Volume。将网格放入地图，选中灯光用变换工具拖动或旋转，在 Details 调颜色、强度、半径、长度、衰减、锥角和阴影。方向光用旋转验证，平移通常不会改变照射方向。入口见 `Source/MikuEditor/Source/Editor/Workspace/EditorWorkspace.cpp::DrawAddMenu` 和 `Scene/SceneRenderDetails.cpp`。
- 直接编辑地图时按 `Engine/Scene/MapJson.h`、`MapFile.cpp`、`SceneSettingsJson.h` 读写 v4 的 `persistentLevel.actors[].components`，使用 `staticMesh` 或 `skeletalMesh`、`camera`、`directionalLight`、`pointLight`、`spotLight`、`worldEnvironment` 和 `postProcessVolume`。检查父子索引与 `worldSettings.activeCamera`。固定姿势导入沿用静态网格。

## 按源帧布光并配置环境

根据[逐灯数据与环境输入](replay.md#核对逐灯数据与环境输入)建立 `源帧灯光记录 → Map Actor 与组件 → 当前帧 GPU 槽位 → 使用该灯的绘制与阴影` 的对应关系。材质保留源 Shader 的表面响应和逐灯运算，灯光与环境值从实时输入取得。

- **还原灯光**。先统一坐标系、长度单位、方向符号和角度单位，再按源记录设置位置、朝向、形状、光色、强度、衰减、范围与投影。`LightComponents.h` 中方向光 `direction` 指向光源，聚光灯 `direction` 沿出射方向，线形点光轴为旋转后的局部 +Z。已乘强度的光色避免再次相乘。
- **接入逐灯参数**。源帧已确认的逐灯扩展标量按 `LightComponentJson.h` 放入该灯的 `parameters`。有 SceneLighting 时，可在该程序文件头加入 `// @lightParameters Shaders/Light.hlsli`，对应 Content 相对文件中的 `LightParameters` 只声明与源字段对应的 `float` 或 `uint`。按相同灯序和布局读取 `scenePass.lightParametersIndex`，验证绑定和实际取值。旧 `shading` 对象会被拒绝，确认存在的 `diffuseScale`、`specularScale` 用灯光组件直属字段。
- **核对绑定**。`Scene::ApplyUpdates` 将方向光排到前面，`ShadowDepthPass.cpp` 根据优先级选择主要投影方向光。沿 `WorldScene.cpp`、`View/ViewUniforms.cpp` 和 `GetSceneLight(i)` 核实灯光与阴影的对应关系。灯光增删、显隐或排序变化后重新检查槽位。
- **配置环境**。`EntityRegistry::GetActiveEnvironment` 按关卡顺序选取首个可见的世界环境组件。核对 `worldEnvironment.sceneLighting` 与 `worldEnvironment.shadingMask` 的实际绑定。`World::ResolvePostProcess` 按相机位置、优先级和权重混合后处理体积，核对最终生效的曝光和显示变换。

## 新增组件

当复刻依赖一种当前引擎无法表达的组件时，直接实现并在目标 Map 中使用。先找最接近的同类组件，沿用该分支的组织方式。判断组件和 Pass 是两个独立问题。例如新组件可以只给已有光照 Pass 提供数据，已有组件也可以驱动新增 Pass。

下表中的场景路径相对 `Source/MikuEngine/Source/Engine/Scene/`，`Editor/` 相对 `Source/MikuEditor/Source/`。

| 接入点 | 实现要点 |
| --- | --- |
| 类型、注册和历史 | 在 `Components.h` 或同类组件头文件定义可默认构造、复制、比较的值类型。明确初值、单位、有效范围，`operator==` 覆盖影响持久化及更新的字段。加入 `EntityRegistry.h::VisitComponentTypes`，供复制、`CloneTo` 与 `Editor/Document/EditorSceneHistory.cpp::Revision::Diff` 使用。沿用 `Add/TryAdd/Remove`。若有实体引用，处理复制时的 ID 重映射和移除、销毁时的清理。 |
| Map 读写 | 在 `MapFile.cpp` 的 `ReadActor` 与 `WriteActor` 对称处理 `components.<key>`。验证类型、范围及缺省行为，旧地图缺少该组件时维持原效果。有实体引用时用文件索引保存，加载时在实体创建后解析。 |
| 编辑器 | 在 `Editor/Scene/ScenePanels.h` 的 `propertyClipboard` 注册类型，`ScenePanels.cpp` 接入 `props.AddItem`、`props.Inspect<T>` 和对应分类。复用 `InspectorGroup<T>`，传回编辑状态，让添加、拖动、复制、重置、移除和撤销重做走现有机制。需要单独放置 Actor 时再接 `Editor/Workspace/EditorWorkspace.cpp::DrawAddMenu`。 |
| 运行时 | 对参与渲染的组件参考 `World.h` 的 `SceneNode` 和 `WorldScene.cpp` 的 `UpdateComponent`、`UpdateSceneNodes`。覆盖参数修改、父级变换、显隐、移除及 Actor 销毁。经 `CollectSceneUpdates` → `SceneUpdateBatch` → `Scene::ApplyUpdates` 更新渲染代理或参数，由目标 Pass 或 Shader 消费。清理失效状态，避免切换地图后残留。 |
| 资源引用 | 含 Shader 或纹理时核对 `Assets/SceneShaderReferences.h::VisitActorShaders`、`World::ValidateLevelAssets`、资产加载和变更后的重新绑定。含持久化资产路径时让 `Editor/Content/MapAssetReferences.h::VisitMapAssets` 同步处理收集、移动、重命名与复制。 |

在目标 Map 中创建真实实例，使用现有变换和可视化工具验证。至少核对添加后生效、修改后更新、删除后恢复、撤销重做及保存重开。涉及可复用组件时再验证复制后能独立调节，旧地图仍可打开。只写结构体、手填 Map 字段或在 Shader 中模拟固定值都不能完成组件接入。

## 纯 Shader 的移植路径

1. 用 `Bindings/EID_*/bindings.json`、反射及反汇编把插值、资源、常量和采样器对应起来。对本仓库的 Vulkan 片元路径可从 `Tools/GraphicsCapture/PortSurfaceShader.py` 入手。它使用 SPIRV-Cross、DXC 和配方中的 `sceneInputs` 与 `staticResources`，直接写项目 Content。先在临时项目核对，最终保留可维护的 HLSL 及可重复生成的修改。只需要材质计算时无需改 Renderer。不要把捕获模块当原始源码，也不要把希望开放的常量折叠掉。
2. 使用 `Source/MikuEngine/Shaders/Public/MeshSurface.hlsli` 与 `Shared/SceneDrawData.h` 的当前接口。`draw` 取物体数据，`scenePass` 取场景纹理索引和灯光数量，`GetViewUniforms()` 取相机，`GetDrawTransform(input)` 取当前实例变换。共享采样器见 `Public/SceneSamplers.hlsli`。区分引擎内置顶点工厂提供的数据与需补充的源 VS 变换。额外输入按 `HlslSource.cpp` 和 `ShaderTranslation.cpp` 使用 `@vertexAttribute`、`@primitiveData`、`@instanceData`，核对属性名、宽度和实例索引。
3. 按 `Engine/AssetManagement/Importers/GltfSceneImporter.cpp::ReadMaterialExtras` 在 glTF 的材质 `extras` 中绑定 `mikuShader`、`mikuSurface.parameters` 与 `mikuRenderState`。材质引用相对模型文件，Map 引用相对 Content。核对 `@blend`、`@twoSided` 与渲染状态的最终组合。若 HLSL 已归属于 `.shader` 描述文件，引用拥有它的资产。

## 新增 Pass 的最小路径

仅在源帧已确认该阶段、既有入口无法承载源算法或满足执行时机、读写依赖、输出及历史要求时走此路径。先写出对应 EID、缺口、上游输入、下游使用者、尺寸、格式和生命期。关闭时验证旁路行为，禁止用另一套算法填补缺失的阶段。

- 参考 `Renderer/SceneRenderer.h` 声明函数，在生产者之后、第一位消费者之前接入。屏幕绘制可仿照 `OutlinePass.cpp` 使用 `CreateScreenPassTarget` 和 `AddScreenPass`，双目标参照 `AddScreenPassMrt`。若引入内置 Shader，再核对 `Rendering/Shader/BuiltinShaders.inc` 与编译链。
- 几何 Pass 参照 `DepthPrepass.cpp`。`graph.AddPass` 的 `RenderGraphBuilder` 显式声明读取、写入、附件、视口、Load/Store 与深度模板访问。延迟回调按值持有可存活的数据，通过 `RenderGraphResourceRegistry` 解析资源，由 `RenderBackendCommandList` 提交。计算 Pass 按对应的计算管线声明缓冲、UAV 及后续读取或间接使用，遵循现有 RHI 边界。
- 将输出接入实际消费位置，时域数据参照 `PostProcess/TemporalAntiAliasing.cpp` 和 `SceneViewState` 按视图保存。检查开关、尺寸变化、相机变化和历史失效。通用层不引用角色名、截帧 EID 或资源号。按改动检查 `Tests/CheckRenderingBoundaries.ps1`、RenderGraph 和渲染冒烟测试及实渲结果。

## 参数声明与持久化

先定位源帧的绑定、字段偏移及实际使用该值的指令。材质参数归对应槽位，逐灯响应归灯光，屏幕效果归环境或后处理。保留原计算中的固定常数，不把中间量或新乘数变成调节项。若源帧只提供已合并的光色，保留可证实的量，不能凭单帧猜测原始颜色与强度的分解。

独立 HLSL 在主文件顶层、条件编译之外声明已确认的参数，接回源运算的同一位置。按捕获值初始化复刻场景。单帧取值无法证明原作者的默认值和允许范围，范围未确认时省略 `@range`。

- 入口识别见 `Rendering/ShaderCompiler/HlslSource.cpp`。可用 `float` 到 `float4`、`Texture2D`、`TextureCube`、`Texture3D`、`ByteAddressBuffer`。`@color` 用于 float3/4，`@srgb` 只用于合适的 Texture2D 颜色输入。法线和数据遮罩保留线性读取。条件块、普通 include 或 static 常量不会自动成为可调参数。检查 `ShaderParameterDetails.cpp` 的 `usedByEntry`，优化掉的未用值可能不会显示。
- 在 `staticMesh.slotOverrides.<槽名>.shaderParameters` 存入已确认的参数和捕获值，槽名必须匹配实际资产。优先级为 Map 槽位覆盖、模型默认值、Shader 默认值。同槽的 `shaderAsset` 指向已核实来源的移植程序。

## 逐项验证与回填

1. 固定视角和帧条件。按同一阶段的输入、计算和输出顺序核对。几何检查覆盖、姿态及深度，计算检查缓冲范围和写入值，着色与合成检查对应附件及代表像素。若输出还有下游消费者，接通后核实实际读取的资源版本。
2. 固定相机，逐次只改一个输入。改材质槽时查目标实例及其他实例。改一盏灯时固定材质、环境和曝光，检查逐灯数据、阴影和显示变换前的线性颜色变化。改环境时固定材质与灯光，检查实际生效的环境输入及合成结果。每次恢复捕获值，确认其他两类参数未被改写。
3. 移动物件或投影物，检查实时照明、遮挡与投影是否随之更新。重置并保存重开，复核材质、逐灯和环境设置及原始画面。
4. 记录最早的偏差和受影响的后续阶段。修复后按依赖顺序复测。只完成编译或静态检查时明确注明，源帧证据不足时保留待取证状态，实测通过后才标为已验证。
