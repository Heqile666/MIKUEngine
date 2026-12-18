# 将绘制依赖接入 MIKUEngine

本文按 `9603874` 核对。`Engine/`、`Rendering/` 相对 `Source/MikuEngine/Source/`，`Renderer/` 相对 `Rendering/`，`Passes/` 相对 `Renderer/`。`Shaders/` 相对 `Source/MikuEngine/`，`Editor/` 相对 `Source/MikuEditor/Source/`。

第 1、2 步离线提取并还原源帧数据流。第 3 步用下列入口核对工程能力，第 4 步展示源帧流程图和实施清单。第 5 步才按编号写入项目并验证，第 6 步恢复基线做整体回归。**所有计算、状态和效果取自目标截帧**。以下路径只说明引擎能承载什么，不能据此补算法、补光或启用源帧没有的效果。

## 对齐源帧与引擎的渲染 Pass

根据[源端提交证据](replay.md#对每组事件判断提交方式)分别核对实例选择、可见性、排序、参数生产者及同步。

- `Renderer/Mesh/MeshDrawList.cpp::Collect` 筛选批次，`MeshPassProcessor.cpp::Add` 生成命令。`MeshDrawCommand.cpp::SubmitMeshDrawCommands` 由 `argumentIndex` 区分 `Draw` 和 `DrawIndirect`。常规路径最终调用 DX12 `DrawInstanced`。引擎提交方式不能证明源帧如何绘制。
- 对 GPU 生成实例和参数，可查 `Renderer/Scene/Scene.cpp` 中 `PrimitiveSceneProxy::SupportsGpuParticles` 的适用条件，以及 `Passes/ParticlePass.cpp::Build` 中的 `Particles::Simulate`、`Particles::BuildDrawCommands`。追到 `MeshDrawList::DeclareInstances` 声明的 `IndirectArgument` 和实际消费位置。此路径每次提交一条间接记录。核对 `Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp` 的 `ExecuteIndirect`，区分 GPU 改写实例数量和 GPU 决定命令条数。源帧若使用计数缓冲，单列接口缺口。

按 `Renderer/SceneRenderer.cpp::Render` 查实际分支。用源帧和引擎各自的 EID 标明生产者、消费者、附件版本、格式、尺寸、采样数、Load/Store、深度模板、混合及历史条件。以下是引擎调度顺序，空批次和功能开关会跳过部分阶段。

1. 预通道、速度、可选透明深度 → BasePass → 屏幕空间光照 → 阴影深度 → 自定义深度 → 延迟光照。`Passes/DeferredLighting.cpp` 在可选局部光之后调用 `RenderShadowProjection`，随后才处理延迟直接光。即使没有 GBuffer，前向材质仍可消费阴影遮罩。
2. 等深前向 → 卡通层。普通不透明前向在无 GBuffer 时位于卡通层之前，有 GBuffer 时排在卡通层和延迟反射、天空光之后。编辑器图元另行识别。
3. 按需要处理透明深度、反射、接触效果。早期透明后更新深度，再查雾、标准透明、扭曲、远景景深、光包裹和独立透明合成。`AfterDOF` 批次可提前绘制，核对实际合成点。
4. `Passes/PostProcess/PostProcessing.cpp::RenderPostProcessing` 的 HDR 路径先做屏幕描边、时域处理，再按阶段插入后处理材质和 Bloom、色调映射，最后核对 FXAA 与 `ResolveSceneColor`。区分 `renderWidth/Height` 与 `displayWidth/Height`，不要把升采样前后坐标直接对比。

## 逐项判断 Shader 和渲染功能

先核对[每个阶段的算法与 Shader 来源](replay.md#记录算法与-shader-来源)。当前绘制的输入和时机足够时走[纯 Shader 移植](#纯-shader-的移植路径)。需要其他生产者时优先复用已有 Pass 的调度、附件和绑定。复用已有着色逻辑前，核实同源模块、计算、状态和精度。缺少合适入口时按[新增 Pass](#新增-pass-的最小路径)补齐。证据不足时标为待取证。

| 源帧需求 | 工程入口与选择条件 |
| --- | --- |
| 表面响应、法线、裁剪、投影 | Surface `PSMain`，按证据增加 `DepthNormalsPSMain`、`CustomDepthPSMain`、`ShadowDepthPSMain`。`GetMaterialCoverage` 的共用裁剪不覆盖自定义深度，核对 `Rendering/ShaderCompiler/HlslSource.cpp` 与 `Passes/DepthPrepass.cpp`、`ShadowDepthPass.cpp`。 |
| 延迟、前向和独立卡通层 | `MeshDrawList::Collect` 按预通道、混合、深度状态、`GBufferPSMain` 等条件分流。`renderState.isolatedLayer` 进入 `Passes/CartoonBasePass.cpp`，以 `layerStencilMask` 分组并按 `layerPriority` 排序。需同时写 GBuffer 时核对 `// @gbuffer Layer` 和对应入口。几何轮廓另查 `// @pass CartoonOutline`，与屏幕描边分开。 |
| 屏幕光照、遮罩 | `Passes/ScreenSpaceLighting.cpp` 读取深度和法线，可先用 `AmbientOcclusionPSMain` 写遮罩。此时本帧阴影深度尚未生成。`Passes/ScreenSpaceShadows.cpp::RenderShadowProjection` 再读阴影深度、场景深度、法线、光照及可选表面掩码。区分同一附件的先后内容。 |
| 透明、折射和附加层 | 查 `Passes/TranslucencyPass.cpp`、`SurfaceEffects.cpp` 与 `Engine/AssetManagement/Importers/MaterialRenderState.h`。分别核对 `beforeFog`、`afterDepthOfField`、`distortion`、`sampleSceneColor`、排序和覆盖。能用已有层表达时保留同一几何的多次绘制。 |
| 景深、时域、泛光和显示变换 | 查 `Passes/PostProcess/` 中 `DepthOfField.cpp`、`Outline.cpp`、`TemporalAA.cpp`、`Bloom.cpp`、`PostProcessing.cpp`。按源帧核对历史、滤波核、曝光、LUT 和显示阶段，避免重复变换。 |

`Renderer/View/SceneTextures.cpp` 决定尺寸与格式。`SceneLighting` 为 RGBA16F，可按 1–8 倍降采样，`ScreenShadingMask` 为渲染分辨率 RG8，`SurfaceMask` 是独立的可选预通道 MRT。按 `Renderer/Resources/ShaderArguments.cpp` 检查绑定，避免采样正在写入的附件。

## 盘点工程组件

把[同帧证据](replay.md#整理同帧事件证据)与实际地图和模型对照。`$skill` 指向本技能目录，`$python` 为 Python 3.12 解释器，`$map`、`$model` 是文件路径。可重复传 `--model`，也可在选择文件盘点命令中加相同选项。

```powershell
& $python "$skill/scripts/trace_target.py" --map $map --model $model
```

- 查 `scene.entityCount`、`declaredCounts`、`visibleCandidateCounts`、`actorsByComponent` 及 `streamingLevels`。分开统计已声明、可见候选和实际有贡献的组件。检查父级、子关卡加载与显隐、组件开关和作用范围。缺少地图时保留未知数。
- 单独传 `--model` 时用 `models[].sections`、`slots` 核对模型默认绑定。配合 v6/v7 的 `--map` 时再查 `models[].instances[].bindings`，按 Section 与槽名列出 Map 请求的材质、Shader 及默认和覆盖参数名。此结果未经运行时加载、轮廓筛选和剔除，须另查实际绘制。
- 按 `类型 / 源记录 / 作用 / 共享、专属或仅检查 / 已有 / 需新增 / 预计最终 / 关卡与实体名` 盘点。按实际来源去重，单盏灯跨槽、分簇、多次采样只记一次。分开判断缺少类型、实例或配套 Pass。
- 对每个实际输入标明直接提供方。例如逐灯字段来自灯光缓冲，阴影深度来自 `shadows.depth`。若只读 `sceneShadingMaskTextureIndex`，直接来源为对应时刻的遮罩写入，再回查是否依赖 Shadow Map。

## 物件渲染流程清单

标明物件、源帧文件与哈希、相机、分辨率和最终对比位置。给[源帧依赖图](replay.md#双向追踪-pass-依赖)中的阶段编号。保持图上源执行顺序，清单按实现依赖排序，每个可独立验证的阶段占一行。此表同时记录 Pass 对照，复杂输入或模块按编号链接到溯源记录。

| 编号与前置项 | 部件、用途与源事件 | 输入与计算依据 | 输出与消费者 | 工程接入 | 验证与状态 |
| --- | --- | --- | --- | --- | --- |
| 阶段号、依赖编号 | 物件或共享场景、源 Pass、EID | 资源版本、组件字段、Shader 阶段与入口或固定功能状态 | 附件、缓冲、覆盖区域、下游编号 | 资产、组件、参数、HLSL、引擎 Pass、复用或新增方案 | 源参照、预期、引擎 EID、实测差异、证据路径 |

- 展示前逐一核实部件、槽位、有效 Draw、Dispatch 及拷贝、清除、Resolve、合成事件。无独立 EID 的准备工作关联首次消费事件。分开列上帧历史输入和本帧更新。
- 先实现生产者，再实现消费者。共享阶段只实现一次，列全消费者。分支汇合时确认各输入版本。实现后按原编号回填实际文件、函数、引擎事件和结果。


## 组件如何落到 Map

按 `Engine/Serialization/MapJson.h`、`MapFile.cpp` 核对 `persistentLevel.entities[]`。实体有 `name`、`visible` 和 `components`，`parent` 使用本关卡实体索引。检查 `components.transform` 及整条父级变换。`persistentLevel.worldSettings.activeCamera` 为实体索引或 `null`，增删重排时维护引用。

- v6 为单关卡。v7 还需读取顶层 `streamingLevels[]` 的 `map`、`loaded`、`visible`、`alwaysLoaded`，逐个盘点其引用的独立 v6 地图。按 `Engine/World/WorldStreaming.cpp` 和 `LevelStreaming.cpp` 查运行时状态。禁止跨关卡引用父实体或嵌套流式关卡。
- 先在 Map 找已有实体。缺实例时通过 `Editor/Workspace/EditorWorkspace.cpp::DrawAddMenu` 对应的 Add 菜单添加相机、方向光、点光、聚光、世界环境或后处理体积，选中后移动、旋转，在 `Editor/Details/SceneRenderDetails.cpp` 对应的 Details 中设置。复用已有组件类型，按证据决定实例数。`particleEmitter` 需在同一实体上有网格，且实例数通过 `IsValid` 校验。

**从部件找到最终材质**

1. 选 `components.staticMesh` 或 `skeletalMesh`，同一实体二者互斥。`asset` 相对 Content。按 `Engine/AssetManagement/MeshAssetLoader.cpp` 核对实际导入顺序、使用中的槽和重名处理。将 `models[].sections` 中的节点、Mesh、primitive 和 Section 与[源几何范围](replay.md#建立子网格与绘制对应表)配对。模型原始材质索引、运行时槽号与绘制序号分开记。
2. `sectionIndex` 从 0 起，指定时仅选该 Section。省略或 `"all"` 时需留意 `outlineOnly` 的排除逻辑。按 `Engine/Components/MeshComponent.cpp` 的 `FindSectionOverride`、`IsVisibleSection` 追踪 `sectionSlots[section] → slots[slot].name → slotOverrides.<槽名>`。在 `Editor/Details/MeshSectionDetails.cpp` 核对显隐与覆盖。隐藏后批次会压缩，勿拿批次号反推 Section。
3. `slotOverrides.<槽名>` 可设置 `visible`、`materialAsset`、`shaderAsset`、`shaderParameters` 和 `tint`。多个 Section 共享槽时覆盖一起生效。确需独立控制时拆成不同槽，或用互不重叠的 Section 实体，保持原有变换和绘制次数。参数优先级见[参数声明与持久化](#参数声明与持久化)。

**核对骨架和附加层**

`Engine/Animation/SkeletalMeshPose.cpp::World::GetPoseSource` 沿直接骨骼网格父级检查 `followParentPose`。每一跳须为同一网格资产，或有相同的非空 `skeletonAsset` 且 `boneNames` 顺序一致。遇到不兼容或中断的父链即停止。跟随姿势的子件仍核对自身材质和图元输入，按证据绑定 `boneRotationInputs`、`bonePositionInputs`。只有 Post-VS 几何时保留固定姿势，不能据此声称已还原骨骼动画。

## 按源帧布光并配置环境

**材质、光照、环境分别可调，严格按目标截帧原样布光。** 先对照[逐灯数据与环境输入](replay.md#核对逐灯数据与环境输入)，建立 `源灯记录 → Map 实体 → GPU 灯索引 → 阴影区域与消费者` 的对应关系。逐盏复用或添加，禁止自行补灯、增加增益、把环境或光照烘进材质。只有颜色与强度乘积时保留该乘积并注明拆分未知。

1. **灯光与阴影**。查 `Engine/Components/LightComponents.h` 和 `Engine/SceneManagement.cpp::World::CollectLighting`。方向光向量指向光源，聚光向量沿出射方向。逐灯换算世界位置、方向、范围、锥角、衰减、`sourceRadius`、`softSourceRadius`、`sourceLength`。线状光源另查 `Renderer/Scene/LightSceneProxy.h::GetSourceTangent` 和 Shader 实际用到的轴。核对父级变换、方向光投影的 `localToClip` 与世界逆变换。沿 `Renderer/Scene/Scene.cpp::ApplyUpdates`、`Renderer/View/ViewUniforms.cpp::BuildViewLights` 查 `GetSceneLight(i)`，方向光优先，勿直接使用实体序号。再核对 `Passes/ShadowDepthPass.cpp` 的主光、图集区域及投影。
2. **逐灯参数**。按 `Engine/Serialization/LightComponentJson.h` 写灯光组件的 `diffuseScale`、`specularScale` 和具名标量 `parameters`。不写旧 `shading`。扩展参数可查 `Shaders/Lighting/Studio/StudioLighting.hlsl` 的 `// @lightParameters Lighting/Studio/LightParameters.hlsli`。按 Shader 根目录解析，验证 `struct LightParameters` 的 `float`、`uint` 字段、布局和灯序，读取前检查 `scenePass.lightParametersIndex` 有效。
3. **世界环境**。`Engine/World/EntityRegistry.cpp::GetActiveEnvironment` 取首个可见的 `worldEnvironment`。按 `Engine/Serialization/SceneSettingsJson.h` 选 `lightingModel`，可用 `Default`、`ContactShadows`、`Studio`、`Silhouette`。另查 `sceneColor`、`clearColor`、`worldToReference`、`separateTranslucency` 和 `additiveDistortion`。非默认模型才配置 `lightingDownsample`（1–8）、`lightingParameters`、`shadowParameters`。不要在 Map 写 `sceneLighting` 或 `shadingMask`。查 `Engine/AssetManagement/ShaderAssetLoader.cpp` 的 `GetLightingShader`、`GetShadowShader` 及 `Engine/Materials/MaterialBindings.cpp::ResolveEnvironment`。屏幕 Shader 分行声明 `// @domain ScreenPass` 和 `// @pass SceneLighting` 或 `// @pass ShadingMask`。标签仅指定用途，须由实际模型绑定。已有模型无法承载源算法时同步扩展模型映射、序列化和编辑器。
4. **后处理**。`Engine/World/WorldPostProcess.cpp::ResolvePostProcess` 按相机位置、优先级和权重解析体积。`postProcessVolume.settings.postProcessMaterials[]` 每项用 `material`、`enabled`、`blendWeight`（0–1），再叠加体积权重。对应 v1 `.mat` 设 `domain` 为 `PostProcess`，填 `shader`、`parameters`，`stage` 在材质上选择 `BeforeBloom`、`BeforeTonemapping`、`ReplacingTonemapper` 或默认 `AfterTonemapping`。按 `Renderer/View/SceneView.cpp` 检查最后一个有效的替换色调映射材质及关联的屏幕雾、光包裹、卷积泛光。按 `PostProcessing.cpp` 核对执行顺序和实际曝光。

## 新增组件

仅当已有类型、字段或绑定无法表达已证实的输入时扩展。先查能否增加字段或引用资源。确需新类型时按以下路径接入。

1. 在 `Engine/Components/` 定义默认值、复制和比较，接入 `Components.h` 和 `Engine/World/EntityRegistry.h::VisitComponentTypes`，核对添加、移除、`CloneTo`、引用重映射和销毁。检查 `Editor/Document/EditorSceneHistory.cpp` 的 `Revision::Diff`。
2. 在 `Engine/Serialization/MapFile.cpp` 同步更新 `DecodeLevel` 的 `CheckFields` 白名单、`ReadEntity`、`WriteEntity`。引用资产时核对 `Engine/Components/SceneShaderReferences.h::VisitEntityShaders`、`Engine/World/LevelAssets.cpp::ValidateLevelAssets` 和 `Editor/AssetTools/MapAssetReferences.h::VisitMapAssets`。
3. 更新 `Editor/Scene/ScenePanels.h` 的 `propertyClipboard`、`Editor/Details/SceneDetails.cpp` 的 `props.AddItem`、`props.Inspect<T>` 和 `InspectorGroup<T>`，独立实体再接入 `DrawAddMenu`。
4. 渲染数据沿 `Engine/World/World.h` 的 `SceneNode`、`Engine/SceneManagement.cpp` 的 `UpdateComponent`、`UpdateSceneNodes`、`CollectSceneUpdates` 进入 `SceneUpdateBatch`，再查 `Scene::ApplyUpdates`。在真实 Map 验证新增、编辑、复制、撤销重做、删除及保存重开，确认渲染同步更新。

## 纯 Shader 的移植路径

1. 按[离线转换与安装](replay.md#把离线结果接入项目)保留原模块和绑定。`Tools/GraphicsCapture/PortSurfaceShader.py` 仅输出标为 `analysisOnly` 的 `*.port.json`。`SpecializeShader.py` 生成 HLSL 和 `.constants.json` 时核对被折叠的常量与平坦输入，恢复动态字段和可调参数。转换配方、分析报告和临时生成物留在项目外。
2. 将已核对的源计算等价移植至具名 `.hlsl`，声明 `// @domain Surface` 和所需入口。参照 `Shaders/MeshSurface.hlsli`、`Shaders/Shared/SceneDrawData.h`、`Shaders/SceneSamplers.hlsli` 核对 `draw`、`scenePass`、`GetViewUniforms`、`GetDrawTransform(input)`。按 `Rendering/ShaderCompiler/HlslSource.cpp`、`ShaderTranslation.cpp` 处理 `// @vertexModifier ModifySurfaceVertex`、`@vertexAttribute("name")`、`@primitiveData` 和 `@instanceData`。逐项对照顶点空间、精度、插值、通道、采样器及分支。
3. `InstallCapturedMesh.py` 需要已完成的 Surface HLSL 和具名参数，排除分析结果、`generated/` 路径及 `DataBindingX_Y`、`TextureBindingX_Y` 通用绑定名。按 `Engine/AssetManagement/Importers/GltfSceneImporter.cpp::ReadMaterialReference`，`materials[].extras.mikuMaterial` 使用相对模型文件的 URI 指向 Content 内 `.mat`。移除旧 `mikuShader`、`mikuSurface`、`mikuRenderState` 写法。
4. 查 `Engine/Materials/Material.cpp::Load`。v1 `.mat` 的 `domain` 默认 `Surface`，`shader` 使用相对 Content 的路径，材质参数放 `parameters`。核对 `baseColorFactor`、`alphaMode`、`alphaCutoff`、`doubleSided`、`renderState` 与 Shader 的 `@blend`、`@twoSided` 等声明，最终以实际管线状态和进入的 Pass 验证。

## 新增 Pass 的最小路径

1. 先写清缺失的生产者、首次消费处、输入输出和启用条件。按 `Renderer/SceneRenderer.h` 与 `SceneRenderer.cpp::Render` 或 `Passes/PostProcess/PostProcessing.cpp` 接入调度，内部 Shader 按需注册到 `Rendering/Shader/BuiltinShaders.inc`。
2. 全屏处理参考 `Passes/PostProcess/Outline.cpp::AddScreenSpaceOutlinePass` 和 `Passes/ScreenPass.cpp` 的 `CreateScreenPassTarget`、`AddScreenPass`、`AddScreenPassMrt`。几何处理参考 `Passes/DepthPrepass.cpp` 的 `graph.AddPass`，声明附件、Load/Store、`SetRenderArea`，执行回调按值捕获所需句柄，经资源注册表取得 RHI 资源并设置视口。计算处理参考 `Passes/ParticlePass.cpp` 或 `AddLocalExposurePasses`，显式声明 SRV、UAV、间接参数及调度范围。
3. 把结果传给真实消费者，按源帧保留旧版本、拷贝或分离读写。跨帧资源参考 `Passes/PostProcess/TemporalAA.cpp` 和 `Renderer/View/SceneViewState.cpp` 的逐视图历史管理及 `ExportTextureDeferred`，检查首次使用、切镜和尺寸变化时的有效性。禁用路径须能正常传递已有输入。
4. 核对 `Tests/CheckRenderingBoundaries.ps1`、`Tests/RenderGraphTests.cpp`、`Tests/RenderSmokeTests.cpp` 的边界与覆盖。运行相关检查后再用同一视图截帧验证调度、绑定和数值。

## 参数声明与持久化

- 记录 `源模块、字段与读取指令 / 类型与单位 / 捕获值 / 原默认值与范围 / 所属组件或材质 / 持久化位置 / 影响范围`。捕获值用作复刻初值，缺证据的默认值或范围记为未知。仅开放原有控制项，内部矩阵、描述符和中间量保持动态。
- 按 `Rendering/ShaderCompiler/HlslSource.cpp` 在条件编译块外声明具名顶层参数，核对相关入口是否实际读取。数值可用 `float` 至 `float4`，`@color` 适用 `float3/float4`，`@srgb` 仅用于符合源色彩空间的 `Texture2D`。有范围证据才用 `@range`。在 `Editor/Details/ShaderParameterDetails.cpp` 查 `usedByEntry` 过滤。
- 按 `Engine/AssetManagement/MaterialLoader.cpp::ResolveMaterial` 和 `Engine/AssetManagement/MeshSlot.h::ResolveSurfaceShader`，先以槽的 `materialAsset` 覆盖模型默认材质，再应用可选的 `shaderAsset`。`Engine/Materials/MeshMaterialBindings.cpp::BindSurface` 结合 `Material::ParametersFor` 解析，优先级为槽 `shaderParameters`、同 Shader 的材质参数、HLSL 默认值。`MeshComponent::SetSlotMaterial` 会重置显隐之外的槽覆盖，切换后重新核对。
- 公用材质值保存到 `.mat`，单实体差异保存到对应槽。图元数据和实例数据分别核对 `primitiveData` 及实例的 `customData`。逐灯参数、环境和体积配置按各自组件保存。重开地图后逐项对比 UI、序列化值和实际 GPU 输入。

## 逐项验证与回填

每项先查输入，再查事件范围、覆盖、状态和输出。逐 Section 或实例对比代表像素与附件，定位首个分歧后再检查下游。分别改动一个材质参数、一盏灯、一项环境设置，确认共享槽影响范围和另外两类输入不变。必要时移动相机或骨骼验证跟随、遮罩和历史更新。每次恢复捕获基线。

按流程编号回填 `已验证 / 仅静态核验 / 存在偏差 / 待验证 / 待取证`。注明无法回放、构建或实测的环节及影响。最后恢复相机、分辨率、曝光、抖动和历史条件，复测各分支、合成点、目标区域和全帧，记录对比结果和证据路径。
