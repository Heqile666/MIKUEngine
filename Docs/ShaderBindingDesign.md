# Shader 绑定与资源生命周期

在 [HairLayerBack.hlsl](../Projects/HatsuneMiku/Content/Characters/LaevateinLayers/Shaders/HairLayerBack.hlsl) 里，作者声明 `Texture2D HairControl`。glTF 材质用同名字段指定贴图。编辑器可以为某个实例覆盖贴图。最终 DXIL 通过 `ResourceDescriptorHeap` 访问当前帧的描述符。下面按这个过程介绍各层实际做的工作。

## 代码组织

本项目把跨模块共享的着色器约定放在 [Rendering/Shader](../Source/MikuEngine/Source/Rendering/Shader)。UE 的 `RenderCore` 还包含编译基础设施和 RDG 等职责。这里已有独立的 `ShaderCompiler` 和 `RenderGraph`，实际拥有设备资源的缓存属于 Renderer，单独增加 `RenderCore` 会使职责重叠。

| 需要改动的内容 | 代码位置 |
| --- | --- |
| 域、目标、参数、布局和程序缓存 | [Shader.h](../Source/MikuEngine/Source/Rendering/Shader/Shader.h)、[ShaderParameters.h](../Source/MikuEngine/Source/Rendering/Shader/ShaderParameters.h)、[ShaderLayout.h](../Source/MikuEngine/Source/Rendering/Shader/ShaderLayout.h)、[ShaderLibrary.h](../Source/MikuEngine/Source/Rendering/Shader/ShaderLibrary.h)、[BuiltinShaders.inc](../Source/MikuEngine/Source/Rendering/Shader/BuiltinShaders.inc) |
| 模型默认值、槽位覆盖与绑定 | [MeshSlot.h](../Source/MikuEngine/Source/Engine/AssetManagement/MeshSlot.h)、[MeshMaterialBindings.cpp](../Source/MikuEngine/Source/Engine/Materials/MeshMaterialBindings.cpp)、[MaterialBindings.cpp](../Source/MikuEngine/Source/Engine/Materials/MaterialBindings.cpp) |
| 参数声明、编译和反射 | [HlslSource.cpp](../Source/MikuEngine/Source/Rendering/ShaderCompiler/HlslSource.cpp)、[ShaderAssetCompiler.cpp](../Source/MikuEngine/Source/Engine/AssetManagement/ShaderAssetCompiler.cpp)、[SurfaceShaderReflection.cpp](../Source/MikuEngine/Source/Rendering/ShaderCompiler/DXC/SurfaceShaderReflection.cpp) |
| 设备资源和参数绑定 | [RenderResources.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Resources/RenderResources.cpp)、[ShaderBindings.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ShaderBindings.cpp)、[ShaderArguments.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ShaderArguments.cpp) |
| 阶段选择、绘制与资源依赖 | [MeshPassProcessor.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/MeshPassProcessor.cpp)、[MeshDrawCommand.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/MeshDrawCommand.cpp)、[RenderGraphParameters.h](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphParameters.h) |

[SceneRenderer](../Source/MikuEngine/Source/Rendering/Renderer/SceneRenderer.h) 持有一个视图的帧内数据。[Render](../Source/MikuEngine/Source/Rendering/Renderer/SceneRenderer.cpp) 按阶段向同一张渲染图添加 Pass。场景代理位于 `Scene/`，相机、灯光缓冲和视图状态位于 `View/`，通用网格批次位于 `Mesh/`，光栅绘制命令位于 `Raster/`，上传和缓存位于 `Resources/`。`Passes/` 实现场景绘制，`PostProcess/` 组织后处理链。

## 从模型槽位到绘制绑定

| 对象 | 管理的数据 | 修改时的影响 |
|---|---|---|
| `ShaderLayout` | 材质参数、命名网格输入、灯光扩展字段与可选入口 | 重导入成功后按新布局打包，类型或来源不兼容时保留旧程序 |
| `MeshSlot` | 导入得到的槽名、默认 Shader、贴图、参数和绘制状态 | 模型重新导入时更新 |
| `MeshSlotOverrides` | 槽位上的 Shader、参数、底色、可见性等手动修改 | 只影响当前组件的该槽 |
| `MeshComponent` | 网格引用、整体颜色、按槽名保存的修改、物体数据和实例数据 | 修改数值时复用已编译的程序 |
| `SurfaceBinding` | 已解析的状态、参数字和资源引用，光栅阶段的入口由 `MeshPassProcessor` 选择 | 由渲染器按槽位及 Shader 版本共享，随使用它的帧释放 |

在视口中拖入 Shader 时，拾取得到组件和槽名。详情面板也按槽位编辑。内容浏览器的 **Apply to all slots** 会枚举选中组件实际使用的槽位，先校验全部目标和 Shader Domain，再逐槽调用 `MeshComponent::SetSlotShader`。多个 Section 共用同一槽时只写一次。之后新增的槽使用自己的默认值。

地图在 `slotOverrides[槽名]` 下保存 `shaderAsset` 和 `shaderParameters`，组件的整体颜色保存在 `meshTint`。重置 Shader 时保留该槽的参数和贴图。默认值和描述符由引擎重建。

`ResolveSurfaceShader` 优先采用槽位指定的程序，未指定时使用模型的默认程序。`PrepareShaderResources` 在加载时根据实际资源确定纹理维度和 sRGB 视图。`ResolveShaderParameterValue` 按槽位编辑值、模型导入值、Shader 默认值的顺序，选取名字和类型都匹配的值。同名不同类型的旧值暂停生效。每个作用域下每个名字只存一条编辑，给同名参数写新值会替换原值。

[SurfaceState.h](../Source/MikuEngine/Source/Rendering/SurfaceState.h) 定义混合、深度、模板和剔除设置。检查器、拾取和绘制共用 `ResolveSurfaceState`。未声明时使用导入值，`@blend` 选择标准管线，`@twoSided` 控制面剔除。常规裁剪规则只需写一次，见[共享裁剪](CharacterRendering.md#共享裁剪)。

### 纹理与原始缓冲

`ShaderParameterValue::resourceKey` 保存内置键或 Content 相对路径。场景仍序列化为字符串。内置键的类型来自 [ShaderResourceDefaults](../Source/MikuEngine/Source/Rendering/Shader/ShaderParameters.h)。加载器能从 `.buffer` 后缀识别原始缓冲，图片解码后再确定二维、立方体或三维纹理以及可用的 sRGB 视图。

[ShaderResourceLoader.cpp](../Source/MikuEngine/Source/Engine/AssetManagement/ShaderResourceLoader.cpp) 管理登记、实际类型校验和重载。[TextureAssetLoader.cpp](../Source/MikuEngine/Source/Engine/AssetManagement/TextureAssetLoader.cpp) 负责图片解码与纹理视图。[MaterialBindings.cpp](../Source/MikuEngine/Source/Engine/Materials/MaterialBindings.cpp) 根据声明为每个参数选择纹理或缓冲引用。RenderGraph 使用这些引用登记依赖，执行时填入当前帧的描述符索引。磁盘文件和场景均不保存描述符索引。

## 从 HLSL 到绘制命令

1. 在 `.hlsl` 顶部指定用途并声明参数。`.hlsli` 是同一门语言的文本头文件，用 `#include` 引入函数和类型。入口文件持有可编辑声明。项目中的 `PSMain`、`DepthNormalsPSMain`、`ShadowDepthPSMain`、`ColorGradingPSMain` 沿用本引擎的编译约定。
2. 游戏侧导入器选择项目文件并管理缓存。渲染侧 `ShaderCompiler/HlslSource.cpp` 解析参数名、类型、偏移、默认值和编辑提示。一次资产导入用一个 `ShaderAssetCompiler`。同一源文件的像素入口共享 DXC 实例和预处理结果。缓存未命中时才展开用于反射的作者源码，分别反射各入口使用的参数，编译采用 Bindless 访问的版本。深度入口可以只用法线图，无需为它登记主颜色入口的所有贴图。
3. 编译签名、目标、预处理结果和作者声明共同生成 SHA-256 缓存键。`Saved/ShaderCache` 下的 DXIL 和 `.bindings` 共用键。读取时让 DXC 检查容器和 DXIL 分块，再检查参数掩码长度及字符。缺失、截断或掩码格式错误只触发受影响入口的重建。该检查不验证每条指令。槽位的颜色和贴图选择不进入缓存键。显式使用访问器的 `.shader` v3 描述保留所有声明的资源。
4. `BindSurface` 将有效槽位和 Shader 布局合成不可变的绘制绑定。编译失败、重载接口冲突或目标错误时，编辑器保留上一次可用的程序和参数。
5. 移除或切换光照程序时，灯光组件保留未激活的扩展值。只有当前布局声明的字段进入 GPU 缓冲。
6. 纹理的实际尺寸、格式、mip 和内容来自资产。反射能说明某个入口需要哪种资源。新建渲染目标还需要阶段提供尺寸、格式和读写用途。

| 用途声明 | 使用位置 | 示例 |
| --- | --- | --- |
| `// @domain Surface` | 网格槽 | [EyeShadow.hlsl](../Projects/HatsuneMiku/Content/Characters/LaevateinLayers/Shaders/EyeShadow.hlsl) |
| `// @domain ScreenPass` 与 `// @pass SceneLighting` | World Environment 的 Scene lighting | [StudioLighting.hlsl](../Projects/HatsuneMiku/Content/Shaders/Lighting/StudioLighting/StudioLighting.hlsl) |
| `// @domain ScreenPass` 与 `// @pass ShadingMask` | World Environment 的 Shadow mask | [CharacterShadows.hlsl](../Projects/HatsuneMiku/Content/Shaders/Lighting/CharacterShadows/CharacterShadows.hlsl) |
| `// @domain PostProcess` | 后处理体积 | [DisplayTransform.hlsl](../Projects/HatsuneMiku/Content/Shaders/PostProcess/DisplayTransform/DisplayTransform.hlsl) |

[眼影模型](../Projects/HatsuneMiku/Content/Characters/LaevateinLayers/EyeShadows.gltf) 的两个槽共用一个程序，分别持有 Mask、ShadowTint 和模板参考值 4、20。动态模板参考值随绘制命令提交。每盏灯的 `castsShadow`、强度和偏移由灯光组件提供。当前一个世界共用一份 `@lightParameters` 扩展布局，支持标量 `float` 和 `uint`。莱万汀使用 [LightParameters.hlsli](../Projects/HatsuneMiku/Content/Shaders/Common/Studio/LightParameters.hlsli) 定义额外的分段光照参数，与通用灯光缓冲按相同次序排列。

## 场景参数和后处理

- [Godot 的 WorldEnvironment](https://github.com/godotengine/godot/blob/master/scene/3d/world_environment.cpp) 由场景节点向 World 注册环境和合成器。本项目用 `WorldEnvironmentComponent` 管理场景颜色及表面着色之前的两道屏幕空间处理。世界设置只选默认相机，显示变换仍由后处理体积控制。
- [Wicked Engine 的胶囊阴影收集](https://github.com/turanszkij/WickedEngine/blob/master/WickedEngine/wiRenderer.cpp#L3726-L3740) 从角色和碰撞体取得遮蔽数据。本项目把局部形状放在网格组件上，经 `PrimitiveSceneProxy` 送往渲染器。每个网格实例独立变换，每个形状只提交一次，与 Section 数量无关。
- 场景光照阶段通过 `GetOcclusionCapsuleCount()` 和 `GetOcclusionCapsule(i)` 读取本帧的结构化缓冲。没有形状时计数为零，RenderGraph 不创建空缓冲。该阶段的输出供后续表面着色读取。

[SceneRenderDetails.cpp](../Source/MikuEditor/Source/Editor/Details/SceneRenderDetails.cpp) 管理灯光、世界和后处理体积的属性。[ShaderParameterDetails.cpp](../Source/MikuEditor/Source/Editor/Details/ShaderParameterDetails.cpp) 提供通用程序选择、数值和资源控件。选择器按用途筛选，文档层再次验证目标、资源类型和现有灯光布局。更换程序时清空旧程序的参数覆盖，撤销能恢复原绑定。

- `@lightParameters` 指向 Content 相对的灯光结构定义。即使没有 `#include`，依赖扫描也会登记这个头文件。跨项目导入时会重写指向新位置的路径。移除场景光照程序后，灯光上的扩展值仍可保存，渲染时暂不打包。
- [PostProcessSettings.h](../Source/MikuEngine/Source/Engine/Components/PostProcessSettings.h) 定义游戏侧可编辑的字段。地图中存在的字段参与混合。缺省字段继承，显式的 `false`、`0` 和可选效果的 `null` 也能覆盖。C++ 赋非默认值会自动参与覆盖。需要明确写入默认值时使用 `PostProcessSettings::FieldBit`。体积按优先级稳定排序，连续量按权重插值，开关、枚举和资源在权重达到一半时切换。
- 相同程序按参数名叠加，未指定的参数沿用下层结果。切换到其他程序时整组切换，避免把一个程序的字节偏移交给另一个程序。见 [WorldPostProcess.cpp](../Source/MikuEngine/Source/Engine/World/WorldPostProcess.cpp)。
- `ColorGradingPSMain` 默认逐帧生成 LUT。只有完全由格点与静态数据决定的入口才能声明 `// @colorGrading static`。编译时拒绝引用已反射材质参数的静态入口。作者还需保证入口不依赖相机、时间和场景纹理。缓存按视图和程序版本隔离，提交失败、停用或视图重置时释放。无持久视图状态的捕获逐次计算。
- 地图扫描、移动和复制共用 [MapAssetReferences.h](../Source/MikuEditor/Source/Editor/AssetTools/MapAssetReferences.h) 遍历网格槽、模型、动画、环境组件与后处理体积。撤销历史保存一份当前基准，普通编辑仅记录变化的组件与世界设置。实体集合、代际或组件组成变化时保存可交换的完整注册表。

## 从世界到 GPU

`World::SyncScene` 将可见对象、变换、资源引用和灯光同步到渲染场景。[SceneManagement.cpp](../Source/MikuEngine/Source/Engine/SceneManagement.cpp) 负责把场景改动交给代理。`World::BuildViewFamily` 为每个相机求值，把最终数值和显示变换的资源绑定存入 `SceneView`。`Renderer::RenderViewFamily` 校验版本后提交。当前在同一线程顺序执行。

- 祖先与子节点按父级优先的顺序解析。即使直接写组件，也会在同步点发现变化。未变化的层级复用世界变换，灯光与体积各自按变化重建列表。体积留在 World。只改体积时，旧视图保留原值，新建视图采用新值。
- [MeshViewData.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/MeshViewData.cpp) 每个视图收集一次实例、分段包围盒、绘制记录和网格输入。[ViewFrustum.cpp](../Source/MikuEngine/Source/Rendering/Renderer/View/ViewFrustum.cpp) 提供视锥测试。[MeshDrawList.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/MeshDrawList.cpp) 分别筛选相机和阴影面，保留天空和无有效范围的批次，按可见性和绕序分段。`firstInstance` 指向原始实例数据。[ViewUniforms.cpp](../Source/MikuEngine/Source/Rendering/Renderer/View/ViewUniforms.cpp) 上传视图、阴影和灯光数据。
- `AssetManager` 收集本次同步前变动的模型、程序和资源路径。同步时只有引用受影响路径的网格才因这次资源变更重建绘制批次。一个分段受影响时会更新整个组件。场景仍会遍历 Actor，未建立额外的全局依赖索引。
- [RenderResources](../Source/MikuEngine/Source/Rendering/Renderer/Resources/RenderResources.cpp) 接收编译结果和解码后的图像，创建渲染程序与纹理，并在设备范围内共享几何、纹理、缓冲和表面绑定。缓存保留弱引用，代理和已提交的帧保留所需的强引用。重新导入或删除实体后，旧资源要等使用它的帧槽完成才可释放。
- 外部贴图交给 RenderGraph 资源池，下一次进入帧槽后等待该槽的栅栏完成，再用 `DestroyCompletedTexture` 回收。后端对原始缓冲与程序销毁仍有内部同步，停机时也保留设备等待。
- 各 Mesh Pass 根据入口选择程序、深度、模板、混合和排序规则。网格与全屏效果共用 [ShaderBindings](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ShaderBindings.h)。游戏侧按布局提供参数值和资源引用。渲染侧的 `ShaderBindings::Set` 根据类型和偏移写入参数字，资源字段记录字节偏移与纹理或缓冲的强引用。
- [ShaderArguments.h](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ShaderArguments.h) 描述图内句柄和绘制参数。`AppendShaderParameters` 检查布局和偏移，按入口用到的参数导入资源，调用 `Bind` 登记图句柄。帧槽分别保留场景资源和每个视图的显示变换资源，直到该槽的 GPU 栅栏完成。
- RenderGraph 按资源版本分析读写、附件保留、导出和读回。对存活阶段分配资源后，注册表解析视图，填回描述符下标，上传参数，再记录绘制。资源和视图仍通过现有 RHI 创建。
- [ShaderRoot.h](../Source/MikuEngine/Shaders/Shared/ShaderRoot.h) 复用 `b999` 的前 8 个 DWORD。视图、阶段和绘制分别用缓冲下标与元素下标定位。材质用缓冲下标与字节偏移定位。C++ 和 HLSL 共用布局，后端仍提供 128 字节的根常量空间。
- [MeshSurface.hlsli](../Source/MikuEngine/Shaders/MeshSurface.hlsli) 中的 `GetDrawData`、`GetScenePassData` 和 `LoadSurfaceWord` 展示了对应的 GPU 读取过程。描述符下标不写入 glTF 或地图。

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
