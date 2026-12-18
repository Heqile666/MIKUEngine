# Shader 绑定与资源生命周期

在 [HairLayerBack.hlsl](../Projects/HatsuneMiku/Content/Characters/LaevateinLayers/Shaders/HairLayerBack.hlsl) 里，作者声明 `Texture2D HairControl`。[HairLayerBack.mat](../Projects/HatsuneMiku/Content/Characters/LaevateinLayers/Materials/HairLayerBack.mat) 使用同名参数指定贴图。编辑器可以为某个组件的槽单独替换贴图。最终 DXIL 通过 `ResourceDescriptorHeap` 访问当前帧的描述符。下面按这个过程介绍各层实际做的工作。

## 代码组织

本项目把跨模块共享的着色器约定放在 [Rendering/Shader](../Source/MikuEngine/Source/Rendering/Shader)。UE 的 `RenderCore` 还包含编译基础设施和 RDG 等职责。这里已有独立的 `ShaderCompiler` 和 `RenderGraph`，实际拥有设备资源的缓存属于 Renderer，单独增加 `RenderCore` 会使职责重叠。

| 需要改动的内容 | 代码位置 |
| --- | --- |
| 域、目标、参数、布局和程序缓存 | [Shader.h](../Source/MikuEngine/Source/Rendering/Shader/Shader.h)、[ShaderParameters.h](../Source/MikuEngine/Source/Rendering/Shader/ShaderParameters.h)、[ShaderLayout.h](../Source/MikuEngine/Source/Rendering/Shader/ShaderLayout.h)、[ShaderLibrary.h](../Source/MikuEngine/Source/Rendering/Shader/ShaderLibrary.h)、[BuiltinShaders.inc](../Source/MikuEngine/Source/Rendering/Shader/BuiltinShaders.inc) |
| 材质读取与重导入 | [Material.cpp](../Source/MikuEngine/Source/Engine/Materials/Material.cpp)、[MaterialLoader.cpp](../Source/MikuEngine/Source/Engine/AssetManagement/MaterialLoader.cpp) |
| 槽位覆盖与绑定 | [MeshSlot.h](../Source/MikuEngine/Source/Engine/AssetManagement/MeshSlot.h)、[MeshMaterialBindings.cpp](../Source/MikuEngine/Source/Engine/Materials/MeshMaterialBindings.cpp)、[MaterialBindings.cpp](../Source/MikuEngine/Source/Engine/Materials/MaterialBindings.cpp) |
| 参数声明、编译和反射 | [HlslSource.cpp](../Source/MikuEngine/Source/Rendering/ShaderCompiler/HlslSource.cpp)、[ShaderAssetCompiler.cpp](../Source/MikuEngine/Source/Engine/AssetManagement/ShaderAssetCompiler.cpp)、[SurfaceShaderReflection.cpp](../Source/MikuEngine/Source/Rendering/ShaderCompiler/DXC/SurfaceShaderReflection.cpp) |
| 设备资源和参数绑定 | [RenderResources.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Resources/RenderResources.cpp)、[ShaderBindings.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ShaderBindings.cpp)、[ShaderArguments.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ShaderArguments.cpp) |
| 阶段选择、绘制与资源依赖 | [MeshPassProcessor.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/MeshPassProcessor.cpp)、[MeshDrawCommand.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/MeshDrawCommand.cpp)、[RenderGraphParameters.h](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphParameters.h) |

[SceneRenderer](../Source/MikuEngine/Source/Rendering/Renderer/SceneRenderer.h) 持有一个视图的帧内数据。[Render](../Source/MikuEngine/Source/Rendering/Renderer/SceneRenderer.cpp) 按阶段向同一张渲染图添加 Pass。场景代理位于 `Scene/`，相机、灯光缓冲和视图状态位于 `View/`，通用网格批次位于 `Mesh/`，光栅绘制命令位于 `Raster/`，上传和缓存位于 `Resources/`。`Passes/` 实现场景绘制，`PostProcess/` 组织后处理链。

## 从模型槽位到绘制绑定

| 对象 | 管理的数据 | 修改时的影响 |
|---|---|---|
| `ShaderLayout` | 材质参数、命名网格输入、灯光扩展字段与可选入口 | 重导入成功后按新布局打包，类型或来源不兼容时保留旧程序 |
| `Material` | 资产键、表面程序、含贴图的参数集、染色和渲染状态 | 独立材质可以被多个模型或组件引用。重导入后统一发布新版本。 |
| `MeshSlot` | 槽名、默认材质与描边标记 | 模型重新导入时更新 |
| `MeshSlotOverrides` | 替换材质、Shader、参数、染色、可见性等局部修改 | 只影响当前组件中引用该槽的分段 |
| `MeshComponent` | 网格引用、整体颜色、按槽名保存的修改、物体数据和实例数据 | 修改数值时复用已编译的程序 |
| `SurfaceBinding` | 已解析的状态、参数字和资源引用，光栅阶段的入口由 `MeshPassProcessor` 选择 | 按材质资源版本和绑定内容共享，随使用它的帧释放 |

[glTF 导入器](../Source/MikuEngine/Source/Engine/AssetManagement/Importers/GltfSceneImporter.cpp) 将 `extras.mikuMaterial` 解析为模型目录下的相对引用，再转换为 Content 相对键。未引用 `.mat` 的标准 glTF 从 PBR 数据构建内嵌材质，将底色图绑定到内置 Lit 的 `BaseColorMap`。两种来源都写入 `MeshSlot::material`，之后走相同的参数解析与绘制路径。

在视口中拖入材质或表面程序时，拾取得到组件和槽名。**Details → Mesh Sections** 以分段作为查看入口，以对应的材质槽作为编辑目标。右键表面 Shader 的 **Apply to all slots** 会先校验选中的组件和程序用途，再对各组件实际使用的槽逐个赋值。多个分段共用一个槽时只写一次。

| 改动 | 组件操作 | 保存到 `.map` 的内容 |
| --- | --- | --- |
| 替换或恢复材质 | `MeshComponent::SetSlotMaterial` 替换整套着色配置，保留可见性 | `slotOverrides[槽名].materialAsset`，恢复默认材质时移除该引用 |
| 切换或恢复 Shader | `MeshComponent::SetSlotShader` 修改程序引用，清除原程序的具名参数，保留材质引用、染色与可见性 | `shaderAsset`，恢复默认程序时移除该引用 |
| 单独调整参数或可见性 | 编辑该槽对应的局部值 | `shaderParameters`、`tint` 和 `visible`，只记录实际覆盖 |

组件整体染色保存在 `meshTint`。恢复材质或程序时，从当前默认值重新解析有效绑定。底色图和其他纹理都使用 Shader 声明的参数名。以初音头发为例，材质值存放在 `parameters.BaseColorMap`，当前组件的覆盖值存放在 `slotOverrides.Hair.shaderParameters.BaseColorMap`。

1. `AssetManager::ResolveMaterial` 优先解析组件指定的材质，否则使用模型的默认材质。`ResolveSurfaceShader` 选择组件指定的程序或材质的程序。空程序使用引擎内置 Lit。
2. `PrepareShaderResources` 根据实际资源确定纹理维度和 sRGB 视图。`Material::ParametersFor` 仅在有效程序与材质指定的程序一致时提供材质的具名默认值。
3. `ResolveShaderParameterValue` 按槽位编辑值、材质参数、Shader 默认值的顺序，选择名称、类型和纹理视图兼容的值。切换到其他程序后，即使声明了同名同类型的字段，也会使用新程序的默认值，直到为该程序显式赋值。

[SurfaceState.h](../Source/MikuEngine/Source/Rendering/SurfaceState.h) 定义混合、深度、模板和剔除设置。检查器、拾取和绘制共用 `ResolveSurfaceState`。未声明时使用当前材质的设置，`@blend` 选择标准管线，`@twoSided` 控制面剔除。常规裁剪规则只需写一次，见[共享裁剪](CharacterRendering.md#共享裁剪)。

### 纹理与原始缓冲

`ShaderParameterValue::resourceKey` 保存内置键或 Content 相对路径。场景仍序列化为字符串。内置键的类型来自 [ShaderResourceDefaults](../Source/MikuEngine/Source/Rendering/Shader/ShaderParameters.h)。加载器能从 `.buffer` 后缀识别原始缓冲，图片解码后再确定二维、立方体或三维纹理以及可用的 sRGB 视图。

[ShaderResourceLoader.cpp](../Source/MikuEngine/Source/Engine/AssetManagement/ShaderResourceLoader.cpp) 管理登记、实际类型校验和重载。[TextureAssetLoader.cpp](../Source/MikuEngine/Source/Engine/AssetManagement/TextureAssetLoader.cpp) 负责图片解码与纹理视图。[ShaderBindings.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ShaderBindings.cpp) 根据声明为每个参数选择纹理或缓冲引用。RenderGraph 使用这些引用登记依赖，执行时填入当前帧的描述符索引。磁盘文件和场景均不保存描述符索引。

## 从 HLSL 到绘制命令

1. 在 `.hlsl` 顶部指定用途并声明参数。`.hlsli` 是同一门语言的文本头文件，用 `#include` 引入函数和类型。入口文件可直接声明参数，或在 `#include` 行末添加 `// @parameters` 引入共享声明。项目中的 `PSMain`、`DepthNormalsPSMain`、`ShadowDepthPSMain`、`ColorGradingPSMain` 沿用本引擎的编译约定。
2. 游戏侧导入器选择项目文件并管理缓存。渲染侧 `ShaderCompiler/HlslSource.cpp` 解析参数名、类型、偏移、默认值和编辑提示。一次资产导入用一个 `ShaderAssetCompiler`。同一源文件的像素入口共享 DXC 实例和预处理结果。缓存未命中时才展开用于反射的作者源码，分别反射各入口使用的参数，编译采用 Bindless 访问的版本。深度入口可以只用法线图，无需为它登记主颜色入口的所有贴图。
3. 编译签名、目标、预处理结果和作者声明共同生成 SHA-256 缓存键。`Saved/ShaderCache` 下的 DXIL 和 `.bindings` 共用键。读取时让 DXC 检查容器和 DXIL 分块，再检查参数掩码长度及字符。缺失、截断或掩码格式错误只触发受影响入口的重建。该检查不验证每条指令。槽位的颜色和贴图选择不进入缓存键。
4. `BindSurface` 将材质、组件的槽位覆盖和 Shader 布局合成不可变的绘制绑定。编译失败、重载接口冲突或目标错误时，编辑器保留上一次可用的程序和参数。
5. 切换光照模型时，环境重置两道程序的参数和降采样比例。灯光组件保留未激活的扩展值，只有当前布局声明的字段进入 GPU 缓冲。
6. 纹理的实际尺寸、格式、mip 和内容来自资产。反射能说明某个入口需要哪种资源。新建渲染目标还需要阶段提供尺寸、格式和读写用途。

| 用途声明 | 使用位置 | 示例 |
| --- | --- | --- |
| `// @domain Surface` | 网格槽 | [EyeShadow.hlsl](../Projects/HatsuneMiku/Content/Characters/LaevateinLayers/Shaders/EyeShadow.hlsl) |
| `// @domain Surface` 与 `// @pass CartoonOutline` | 标明网格描边事件 | [FaceOutline.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/FaceOutline.hlsl) |
| `// @domain Surface` 与 `// @pass SingleLayerWater` | 标明水面深度、反射与合成事件 | [Water.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/Water.hlsl) |
| `// @domain ScreenPass` 与 `// @pass SceneLighting` | 引擎内置场景光照 | [StudioLighting.hlsl](../Source/MikuEngine/Shaders/Lighting/Studio/StudioLighting.hlsl) |
| `// @domain ScreenPass` 与 `// @pass ShadingMask` | 引擎内置阴影遮罩 | [CharacterShadows.hlsl](../Source/MikuEngine/Shaders/Lighting/Studio/CharacterShadows.hlsl) |
| `// @domain PostProcess` | 后处理材质引用的程序 | [DisplayTransform.mat](../Projects/HatsuneMiku/Content/Materials/PostProcess/DisplayTransform.mat) → [DisplayTransform.hlsl](../Projects/HatsuneMiku/Content/Shaders/PostProcess/DisplayTransform/DisplayTransform.hlsl) |

表面程序的 `@pass` 是可选标记，仅用于识别整批绘制的用途。深度测试、混合、排序与绘制时机由材质和视图决定，详见[混合渲染管线](Architecture.md#混合渲染管线)。

[眼影模型](../Projects/HatsuneMiku/Content/Characters/LaevateinLayers/EyeShadows.gltf) 的两个槽引用 [EyeShadow.mat](../Projects/HatsuneMiku/Content/Characters/LaevateinLayers/Materials/EyeShadow.mat) 和 [IrisShadow.mat](../Projects/HatsuneMiku/Content/Characters/LaevateinLayers/Materials/IrisShadow.mat)。它们共用一个程序，各自保存 Mask、ShadowTint，模板参考值分别为 4 和 20。动态模板参考值随绘制命令提交。每盏灯的 `castsShadow`、强度和偏移由灯光组件提供。当前一个世界共用一份 `@lightParameters` 扩展布局，支持标量 `float` 和 `uint`。莱万汀使用 [LightParameters.hlsli](../Source/MikuEngine/Shaders/Lighting/Studio/LightParameters.hlsli) 定义额外的分段光照参数，与通用灯光缓冲按相同次序排列。

## 场景参数和后处理

- [Godot 的 WorldEnvironment](https://github.com/godotengine/godot/blob/master/scene/3d/world_environment.cpp) 由场景节点向 World 注册环境和合成器。本项目用 `WorldEnvironmentComponent` 管理场景颜色及表面着色之前的两道屏幕空间处理。世界设置只选默认相机，显示变换仍由后处理体积控制。
- [Wicked Engine 的胶囊阴影收集](https://github.com/turanszkij/WickedEngine/blob/master/WickedEngine/wiRenderer.cpp#L3726-L3740) 从角色和碰撞体取得遮蔽数据。本项目把局部形状放在网格组件上，经 `PrimitiveSceneProxy` 送往渲染器。每个网格实例独立变换，每个形状只提交一次，与 Section 数量无关。
- 场景光照阶段通过 `GetOcclusionCapsuleCount()` 和 `GetOcclusionCapsule(i)` 读取本帧的结构化缓冲。没有形状时计数为零，RenderGraph 不创建空缓冲。该阶段的输出供后续表面着色读取。

[环境属性面板](../Source/MikuEditor/Source/Editor/Details/SceneRenderDetails.cpp) 显示 `Lighting model`，以及当前模型反射出的数值与资源。[PrepareEnvironment](../Source/MikuEngine/Source/Engine/AssetManagement/ShaderAssetLoader.cpp) 根据 [LightingModel](../Source/MikuEngine/Source/Engine/AssetManagement/LightingSettings.h) 选择固定的程序组合。`Default` 跳过两道处理。`ContactShadows` 与 `Silhouette` 共用 [ContactShadows.hlsl](../Source/MikuEngine/Shaders/Lighting/ContactShadows/ContactShadows.hlsl)，分别配合接触阴影和轮廓光程序。`Studio` 使用上表的两道程序。

构建时将 `Shaders/Lighting/` 部署到 `Shaders/Include/Lighting/`。引擎用 `@lightParameters` 相对此 Include 根目录定位逐灯参数布局。场景只保存模型名、分辨率和参数覆盖。程序使用保留的 `/Engine/` 键，项目资产列表和文件操作仅处理项目内的资源。

### 后处理材质的执行顺序

[PostProcessSettings.h](../Source/MikuEngine/Source/Engine/Components/PostProcessSettings.h) 管理曝光、景深等内置设置。未覆盖的字段继承下层值。连续量按权重插值，开关和枚举在权重达到一半时切换。要明确覆盖为默认值，可用 `PostProcessSettings::FieldBit`。

每个体积的 `postProcessMaterials` 按顺序保存 `material`、`enabled` 和 `blendWeight`。材质的 `domain` 必须是 `PostProcess`，`shader` 指向项目中的后处理 HLSL，`stage` 决定插入位置。[WorldPostProcess.cpp](../Source/MikuEngine/Source/Engine/World/WorldPostProcess.cpp) 按体积优先级从低到高收集启用的条目。有效权重等于相机位置处的体积权重乘以条目权重。零权重条目跳过。

| `stage` | [渲染顺序和混合方式](../Source/MikuEngine/Source/Rendering/Renderer/Passes/PostProcess/PostProcessing.cpp) |
| --- | --- |
| `BeforeBloom` | 时域抗锯齿之后处理 HDR 场景色，结果参与 Bloom 提取。 |
| `BeforeTonemapping` | Bloom 提取之后处理 HDR 场景色，可读取已生成的 Bloom。 |
| `ReplacingTonemapper` | 取最后一个生效的替换材质进行显示变换。权重不足 1 时，与内置色调映射的显示结果混合。 |
| `AfterTonemapping` | 默认阶段。在色调映射之后、FXAA 之前处理显示颜色。 |

项目中的 `Materials/PostProcess` 提供三个可选效果。`HighlightBoost.mat` 在 Bloom 前增强高光，`WarmTint.mat` 在色调映射前调节色温和饱和度，`Vignette.mat` 在显示变换后压暗边缘。将材质拖到后处理体积的材质列表即可启用。使用 `Edit copy` 和 `Save As` 为当前条目保存独立的参数值。

除替换阶段外，同阶段的材质按收集顺序逐项执行，每项读取上一项的输出，并按有效权重混合处理前后的颜色。带屏幕雾、光晕包裹或卷积 Bloom 的程序必须使用 `ReplacingTonemapper`。

- `ColorGradingPSMain` 默认逐帧生成 LUT。只有完全由格点与静态数据决定的入口才能声明 `// @colorGrading static`。编译时拒绝引用已反射材质参数的静态入口。作者还需保证入口不依赖相机、时间和场景纹理。只有替换色调映射阶段可跨帧复用静态 LUT。缓存按视图和程序版本隔离，提交失败、停用或视图重置时释放。无持久视图状态的捕获逐次计算。
- 地图扫描、移动和复制共用 [MapAssetReferences.h](../Source/MikuEditor/Source/Editor/AssetTools/MapAssetReferences.h) 遍历网格槽、模型、动画、环境组件与后处理体积。撤销历史保存一份当前基准，普通编辑仅记录变化的组件与世界设置。实体集合、代际或组件组成变化时保存可交换的完整注册表。

## 从世界到 GPU

`World::SyncScene` 将可见对象、变换、资源引用和灯光同步到渲染场景。[SceneManagement.cpp](../Source/MikuEngine/Source/Engine/SceneManagement.cpp) 负责把场景改动交给代理。`World::BuildViewFamily` 为每个相机求值，把最终数值和各后处理材质的资源绑定存入 `SceneView`。`Renderer::RenderViewFamily` 校验版本后提交。当前在同一线程顺序执行。

- 祖先与子节点按父级优先的顺序解析。即使直接写组件，也会在同步点发现变化。未变化的层级复用世界变换，灯光与体积各自按变化重建列表。体积留在 World。只改体积时，旧视图保留原值，新建视图采用新值。
- [MeshViewData.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/MeshViewData.cpp) 每个视图收集一次实例、分段包围盒、绘制记录和网格输入。[ViewFrustum.cpp](../Source/MikuEngine/Source/Rendering/Renderer/View/ViewFrustum.cpp) 提供视锥测试。[MeshDrawList.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/MeshDrawList.cpp) 分别筛选相机和阴影面，保留天空和无有效范围的批次，按可见性和绕序分段。`firstInstance` 指向原始实例数据。[ViewUniforms.cpp](../Source/MikuEngine/Source/Rendering/Renderer/View/ViewUniforms.cpp) 上传视图、阴影和灯光数据。
- `AssetManager` 收集本次同步前变动的模型、材质、程序和资源路径。同步时只有引用受影响路径的网格才因这次资源变更重建绘制批次。一个分段受影响时会更新整个组件。场景仍会遍历实体，未建立额外的全局依赖索引。
- [RenderResources](../Source/MikuEngine/Source/Rendering/Renderer/Resources/RenderResources.cpp) 接收编译结果和解码后的图像，创建渲染程序与纹理，并在设备范围内共享几何、纹理、缓冲和表面绑定。缓存保留弱引用，代理和已提交的帧保留所需的强引用。重新导入或删除实体后，旧资源要等使用它的帧槽完成才可释放。
- 外部贴图交给 RenderGraph 资源池，下一次进入帧槽后等待该槽的栅栏完成，再用 `DestroyCompletedTexture` 回收。后端对原始缓冲与程序销毁仍有内部同步，停机时也保留设备等待。
- 各 Mesh Pass 根据入口选择程序、深度、模板、混合和排序规则。网格与全屏效果共用 [ShaderBindings](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ShaderBindings.h)。游戏侧按布局提供参数值和资源引用。渲染侧的 `ShaderBindings::Set` 根据类型和偏移写入参数字，资源字段记录字节偏移与纹理或缓冲的强引用。
- [ShaderArguments.h](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ShaderArguments.h) 描述图内句柄和绘制参数。`AppendShaderParameters` 检查布局和偏移，按入口用到的参数导入资源，调用 `Bind` 登记图句柄。帧槽分别保留场景资源和每个视图的显示变换资源，直到该槽的 GPU 栅栏完成。
- RenderGraph 按资源版本分析读写、附件保留、导出和读回。对存活阶段分配资源后，注册表解析视图，填回描述符下标，上传参数，再记录绘制。资源和视图仍通过现有 RHI 创建。
- [ShaderRoot.h](../Source/MikuEngine/Shaders/Shared/ShaderRoot.h) 复用 `b999` 的前 9 个 DWORD。视图、阶段和绘制分别用缓冲下标与元素下标定位。材质使用一个缓冲下标，像素和顶点入口分别使用 `materialOffset` 和 `vertexMaterialOffset` 两个字节偏移。内置像素入口可直接读取当前材质的 `BaseColorMap`，顶点修改程序仍从完整参数块的起点读取。C++ 和 HLSL 共用布局，后端仍提供 128 字节的根常量空间。
- [MeshSurface.hlsli](../Source/MikuEngine/Shaders/MeshSurface.hlsli) 中的 `GetDrawData`、`GetScenePassData` 和 `LoadSurfaceWord` 展示了对应的 GPU 读取过程。描述符下标只在运行时有效，glTF、材质和地图保存资源引用。

## UE 源码对照

以下路径相对本机 `D:/UE5.8/Engine/Source`。行号对应 5.8.4。

| UE 实现 | 查阅位置 | 项目取舍 |
|---|---|---|
| 场景维护代理及变更 | `Runtime/Renderer/Private/RendererScene.cpp:1341,1572,2305` | 注册、移除、改变换走独立更新。保留 EnTT 与单线程执行，提交时复制不可变数据。 |
| 批次描述几何及材质 | `Runtime/Engine/Public/MeshBatch.h:364–400` | 用几何资源、区段和材质描述绘制。静态与 CPU 蒙皮共用顶点读取接口。 |
| 材质渲染代理缓存实例 | `Runtime/Engine/Public/Materials/MaterialRenderProxy.h:103–176` 和 `Runtime/Renderer/Private/ShaderBaseClasses.cpp:339–360` | 渲染端持有按版本更新的实例记录。 |
| Pass 将批次转换成命令 | `Runtime/Renderer/Public/MeshPassProcessor.h:2256–2307`、`Private/BasePassRendering.cpp:1932`、`Private/DepthRendering.cpp:1036`、`Private/ShadowDepthRendering.cpp:2336` | 每类 Mesh Pass 独立选择程序、深度模板、混合和排序策略。 |
| 通用灯光属性 | `Runtime/Engine/Public/LightSceneProxy.h:87,184,213–220` | UE 也有阴影偏移、DiffuseScale 和 SpecularScale。将其保留为直接灯光属性。 |
| 材质用途和注入位置分开 | `Runtime/Engine/Public/MaterialDomain.h:12`、`Runtime/Renderer/Private/PostProcess/PostProcessMaterial.cpp:244–270` | Domain 限制输入输出接口。Pass 位置、输出规格、执行顺序由渲染功能决定。 |
| 反射与参数绑定 | `Runtime/RenderCore/Private/ShaderParameterParser.cpp:971`、`Developer/Windows/ShaderFormatD3D/Private/D3DShaderCompilerDXC.cpp:1065`、`Runtime/RenderCore/Private/ShaderParameterStruct.cpp:167–220` | 参数名匹配只在编译和布局变更时做。记录源字段、访问类型和目标偏移。 |
| RDG 分析实际资源 | `Runtime/Renderer/Private/PostProcess/PostProcessDownsample.cpp:109–149`、`Runtime/RenderCore/Private/RenderGraphBuilder.cpp:2384,3128,3315` | Pass 指定资源来源、尺寸与格式，图负责执行前分配、读写验证和状态转换。 |
| 视图持有描述符 | `Runtime/D3D12RHI/Private/D3D12View.cpp:231–279`、`D3D12Commands.cpp:490,631–678` | 参考其所有权。MIKU 只使用当前 RHI 已公开的操作。 |
