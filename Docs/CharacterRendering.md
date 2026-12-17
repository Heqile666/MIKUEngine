# 角色场景与一帧渲染

## 打开莱万汀场景

场景位于现有初音项目的 `Content/Scenes/Laevatein.map`，没有更改项目的启动场景。在内容浏览器中双击该场景即可打开，也可直接运行：

研究模型、贴图和原始缓冲已随仓库归档，二进制文件使用 Git LFS。克隆后运行 `git lfs install` 和 `git lfs pull`，再打开场景；只需运行场景时，可用 `git lfs pull --include="Projects/HatsuneMiku/Content/**"` 跳过 RDC 下载。原始捕获及哈希清单位于 `Captures/Endfield/20261207/`。阶段状态与未完成项见 [开发收尾记录](History/DevelopmentHandoff-2026-12-09.md)。

```powershell
.\Build\Bin\Dist\MikuEditorLauncher.exe --project Projects/HatsuneMiku/HatsuneMiku.project --map Scenes/Laevatein.map
```

`Capture view` 对应捕获时的观察角度，`Full body` 可以查看完整模型。人物主体是一个静态网格实体，包含 Skin、Eyes、Eyelashes、Clothing、Face、Weapon、Hair 等材质槽。描边、头发和衣料的附加绘制属于其子实体，会随主体移动。可以选择人物、切换视角、替换槽位 Shader 和贴图，再保存、重开场景。视图矩阵、主光和局部灯光由当前相机及灯光组件提供，捕获坐标系的转换保留在项目适配代码中。

## 渲染职责

`World` 通过持久关卡访问组件，通过 `AssetManager` 查找当前世界的网格、纹理与 Shader。[World::SyncScene](../Source/MikuEngine/Source/Engine/World/World.cpp) 将组件和资产变化同步到渲染代理。`SceneRenderer` 根据代理和视图声明 RenderGraph 的资源与 Pass，RenderGraph 通过 RHI 记录命令，DX12 后端实现资源、管线及提交。

```mermaid
flowchart LR
    Level[Level / ECS] --> Sync["World::SyncScene"]
    Assets[AssetManager] --> Sync
    Sync --> Scene[Scene / PrimitiveSceneProxy]
    Editor[编辑器视口] --> View[SceneView]
    Scene --> Renderer[SceneRenderer]
    View --> Renderer
    Renderer --> Graph[RenderGraph]
    Graph --> RHI[RenderBackend / RHI]
    RHI --> DX12[Direct3D12RenderBackend]
```

一帧入口是 `Source/MikuEngine/Source/Rendering/Renderer/SceneRenderer.cpp`。它只负责组织阶段，Pass 的资源声明和绘制实现放在相邻的 `Passes/`。

| 阶段 | 实现与职责 |
| --- | --- |
| `InitView` | `SceneRenderer.cpp` 检查视图，准备场景纹理、阴影与网格绘制列表。视锥求交在 `View/ViewFrustum.cpp`。 |
| `RenderShadowDepths` | `ShadowDepthPass.cpp`：可选的方向光阴影深度，沿用反向 Z |
| `RenderPrePass` | `DepthPrepass.cpp`：准备深度和材质法线，供主体和描边使用；没有材质法线入口时回退到网格法线 |
| `RenderScreenSpaceLighting` | `ScreenSpaceLighting.cpp`：可选的实时光照累积，读取当前帧深度和法线，供表面及特效采样 |
| `RenderScreenSpaceShadows` | `ScreenSpaceShadows.cpp`：可选的屏幕空间阴影遮罩，读取当前深度、法线和实时阴影图 |
| `RenderBasePass` | `BasePass.cpp`：绘制不透明/遮罩网格，最后绘制标记为 `isSky` 的场景网格；背景资产沿实体、代理和批次路径提交 |
| `RenderEditorPrimitives` | `EditorPrimitivePass.cpp`：按视图请求绘制编辑辅助网格 |
| `RenderTranslucency` | `TranslucencyPass.cpp`：透明网格排序、深度测试和混合 |
| `RenderPostProcessing` | `Passes/PostProcess/PostProcessing.cpp` 编排 `DepthOfField.cpp`、`Outline.cpp`、`TemporalAA.cpp`、`Bloom.cpp`、`Tonemap.cpp` 和 `FXAA.cpp`。 |
| `ResolveSceneColor` | `SceneResolvePass.cpp`：将最终颜色写入调用方的显示纹理，输出 Alpha 固定为 1，避免时域历史中的深度被当作视口透明度 |

`SceneRendering.h` 是这些实现共用的私有帧上下文。延后执行的绘制回调持有绘制列表，不引用已离开作用域的局部对象。它不导出原生 DX12 对象，也不依赖编辑器类型。

`WorldEnvironmentComponent` 提供场景颜色格式、清屏颜色和环境 Shader，灯光组件保存各自的阴影设置。[后处理体积](../Source/MikuEngine/Source/Engine/World/WorldPostProcess.cpp) 根据相机位置混合曝光、描边、Bloom、抗锯齿和后处理 Shader 等选项。网格和后处理共用 [ShaderBindings](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ShaderBindings.h)，资源索引由渲染器填入。组件设置随场景保存，也会进入撤销快照。

背景由 `Environments/StudioBackdrop`、`StudioEffects` 和 `StudioFloor` 中的场景实体组成，使用原背景网格、立方体贴图及 HLSL 资产。网格沿 ECS、代理、批次路径提交，背景没有独立的 `RenderBackground` 阶段。`isSky` 网格使用远深度，跳过阴影图，也不扩大编辑器的整场景取景范围。BasePass 不声明背景专用 Shader 句柄。编辑器资产预览的环境绘制仍由独立的预览环境服务提供。

## 角色 Shader 与数据

项目内的 `Shaders/Characters/Laevatein` 和 `LaevateinLayers` 保存各材质槽的 HLSL 入口，源着色计算位于相邻的 `Generated/` 中。参数沿已有 Shader 导入、反射、Details 控件及 Bindless 路径绑定；Renderer 不认识角色名称、捕获资源 ID 或特定材质槽。

- 基础颜色纹理使用原有 sRGB 上传路径；法线、材质遮罩等参数纹理按数据读取，颜色 Ramp、LUT、自发光及噪声按其源色彩空间解码。
- 复用源颜色 LUT、光照 Ramp、法线、遮罩、BRDF 查找表、自发光和边缘纹理。DDS 保留压缩格式、立方体面、体积纹理及所有 mip。
- 第二 UV 沿 `TEXCOORD_1` 保留；其余源浮点插值沿可选的自定义顶点流传入，缺少该流的旧网格无需额外分配。
- 源采样器按寄存器号和空间匹配，保留 point、linear、mip-point、wrap、clamp 和比较采样差异，不能按反射列表顺序推断绑定关系。
- `mikuRenderState` 保存源深度比较、写入、模板操作和透明顺序。需要写入深度时，表面采样的是预通道深度快照，避免读写同一深度附件。
- 第 6532 帧的头发预通道、主体和透明层（EID 420、641、741）在裁剪空间的 11,564 个顶点逐位相同。主体写入深度后，透明层依靠严格的反向 Z 比较 `Greater` 跳过等深像素。单独从裁剪空间反投影透明层会引入舍入误差，近景移动时部分像素会交替通过深度测试。
- `CharacterLayersPort.json` 的 `positionSources` 指定 741 从原始顶点着色器输出 `_output1` 取位置，沿用主体 `ImportRecord.json` 的变换和索引顺序。`InstallCapturedMesh.py` 按连续的变换分组写出 glTF 节点，保持材质槽顺序。描边和另一侧发层（688、746）保留各自捕获的外扩位置。
- 阴影深度、PCSS 遮罩和光照累积由当前网格实时生成。绑定值是当前帧的 Bindless 索引，场景文件只保存资产路径和参数。
- 方向光、点光和聚光灯由场景组件每帧发布到 Renderer 的灯光缓冲。颜色、强度、范围、衰减、光源尺寸、聚光锥及 Toon / Rim 等响应参数均可保存、编辑；项目的 `SourceBridge/SceneLights.hlsli` 将这个通用缓冲适配成原着色计算使用的记录格式。不再上传捕获帧的灯光数组或空间聚类列表。
- `Character key` 和 `Environment sun` 分别提供人物覆盖光与环境方向光。原缓冲中的已乘强度颜色、归一化颜色 / 强度和漫反射强度分别生成，不能都替换成同一个 `float4`。角色光槽位保存在 `LightingRig.json` 的 `directionalLightSlots`；组件保存光线发射方向，项目适配按原接口需要转换成朝向光源的向量。十盏局部灯的光源半径也由原记录导入，而非回落到零。
- 当前相机的矩阵、尺寸、深度重建和抖动通过 `SourceBridge/SceneView.hlsli` 提供。主方向光的实时阴影投影、图尺寸和采样偏移来自 Renderer；灯光组件可覆盖场景的阴影偏移。导入的阴影视锥保存参考方向，旋转主光时会随之转动。当前只接入一张主方向光阴影图。
- HDR 中累积表面和发光，经过 Bloom 和项目的显示变换 HLSL 输出。多级 Bloom 的阈值、软拐点、层数和合成系数随场景保存；颜色缓冲可选择 RGBA16F 或 R11G11B10F。普通场景仍可使用原有 Bloom、内置色调映射和 FXAA。
- 可选 `farDepthOfField` 保存远景模糊的起止距离、半分辨率像素半径和 `temporalWeight`（设为 0 可关闭历史）。景深读取透明绘制结束后的实际深度，依次计算 CoC、预过滤、横向与纵向复数散景卷积、全分辨率合成。预过滤用当前邻域约束历史颜色，依据前后帧 CoC 调整混合权重。MRT 提交沿现有 RenderGraph/RHI 实现。卷积原理参考 [Olli Niemitalo](https://yehar.com/blog/?p=1495) 和 [Bart Wronski 的说明](https://bartwronski.com/2017/08/06/separable-bokeh/)。

`RenderTarget` 拥有独立的 `SceneViewState`，保存该视口自己生成的景深颜色、CoC 和时域抗锯齿历史。RenderGraph 在执行结束时导出历史资源，Renderer 在提交成功后确认其有效；提交失败、关闭效果、调整焦点、切换场景或调整目标尺寸时重置。当前没有运动矢量输入，因此相机变化也会重置历史，避免把旧屏幕坐标的颜色拖到新位置。历史颜色的 Alpha 可存放深度等内部数据，只有最后的显示输出保证不透明。资源通过既有资源池按帧回收，World 和编辑器不持有历史贴图或 DX12 对象。

## 材质法线预通道

模型法线贴图按 UV 保存表面凹凸方向。预通道读取它，按材质的解码与切线基变换得到世界法线，再把结果写到当前视图的 `SceneNormals`。描边和屏幕空间光照按屏幕像素读取后者；它不是额外下载的模型贴图。`SceneNormals` 使用 RGBA16F，避免先量化到 8 位再转换到源八面体编码造成误差。

独立表面 HLSL 可在同一个文件顶层提供可选入口 `float4 DepthNormalsPSMain(VertexOutput input, bool frontFace : SV_IsFrontFace) : SV_Target0`，通常返回 `float4(worldNormal * 0.5 + 0.5, 1)`。入口复用 `PSMain` 的参数布局、实例覆盖和 Bindless 纹理；不需要新增描述文件或为每个 Shader 修改 C++。没有该入口的旧 Shader 继续使用默认的网格法线。此入口应只读取材质资源、顶点和视图数据，不能采样正在写入的 `SceneNormals` 或深度附件。Alpha 的 0 表示未覆盖，正常表面返回 1；项目适配代码可在大于等于 1 的范围保存附加数据，内置描边只按覆盖标记判断轮廓。

角色主体的九个不透明 / 遮罩槽已按各自的源预通道生成法线入口，保留各材质的采样、法线解码、强度和正反面处理。`DepthNormalsPort.json` 记录表面绘制与源预通道的对应关系。导入工具只反射选定的法线输出，裁掉速度等其他输出所需的资源与插值，并按源属性名重新映射到主体的自定义顶点流；相同贴图复用原有参数，新增贴图保存到该模型的 `Textures`。

头发背面的预通道保留源裁剪计算，更新深度和模板，但禁止法线写入；地面也保留自己的预通道计算。`mikuRenderState.prepass` 可单独指定 `normalWrite`、`depthCompare`、`depthWrite` 和模板状态，旧资产不必填写。这个状态只作用于场景预通道，不覆盖主颜色绘制或阴影图的状态。

项目的源适配将原法线缓冲的两位分类标记存成 Alpha 的 1～4，读取时恢复到原来的 0、1/3、2/3、1；衣料附加效果会读取这个标记。对于光照累积使用的线性采样，先分别编码四个 texel，再进行插值，与原来的量化八面体法线图一致。原截帧中供描边读取的另一个法线资源只是完整复制，逐字节核对相同，因此这里直接复用当前法线数据。

## 来源和可复现导入

原始捕获、导出步骤及资源意义见 [截帧资源说明](GraphicsCapture.md)。项目中的资产来源见 `Content/Characters/Laevatein/MODEL-NOTICE.md`。导入配方及结果映射保存在 `Projects/HatsuneMiku/SourceAssets/Import/Laevatein/`，资源 ID 和角色参数均属于配方数据。

在已完成离线导出的机器上重新生成项目资产：

```powershell
py -3.12 Tools/GraphicsCapture/PrepareCharacterScene.py `
  Build/Exports/Endfield/Laevatein/Frame6532 `
  Projects/HatsuneMiku/HatsuneMiku.project `
  --recipe Projects/HatsuneMiku/SourceAssets/Import/Laevatein/ImportRecipe.json
```

该命令需要 NumPy，会重新生成配方指定的模型和场景。普通构建、打开和渲染不需要 NumPy、RenderDoc 或原始捕获。它读取同一帧的几何、第二 UV、贴图和常量，以捕获矩阵恢复朝向并将脚底放到地面；不凭空生成骨骼。

Shader 重新生成使用 `PortSurfaceShader.py` 和对应的 `*Port.json`。配方中的 `lightingRig` 引用 `LightingRig.json`，导入时校验捕获 SHA-256，生成当前灯光缓冲的适配代码，删除失效的聚类缓冲参数，再折叠只按常量索引访问的实例记录。`PrepareCharacterScene.py` 使用同一份灯光配置生成可编辑组件，并保持摄像机及父实体索引稳定。不要把未经此步骤处理的中间 HLSL 直接覆盖到项目。

重新生成表面 HLSL 或模型后，再运行法线入口导入。它可重复执行，替换自己生成的入口和私有 helper，更新资源默认值与预通道状态，并在发布前保留备份；不会在项目中创建第二套可拖拽的 Shader 资产。

```powershell
py -3.12 Tools/GraphicsCapture/PortDepthNormals.py `
  Build/Exports/Endfield/StudioDepthGeometry/Frame6532 `
  Projects/HatsuneMiku/HatsuneMiku.project `
  --recipe Projects/HatsuneMiku/SourceAssets/Import/Laevatein/Characters/DepthNormalsPort.json `
  --matrix Projects/HatsuneMiku/SourceAssets/Import/Laevatein/ImportRecord.json `
  --tools Build/Bin/Dist/Tools/RenderDocBread/replaylab/tools `
  --output Build/Evidence/Endfield/NormalImport `
  --backup Build/Evidence/Endfield/NormalImportBackup
```

本场景是原始捕获姿势的实时静态网格重建。已接入多级 Bloom、景深历史、时域抗锯齿和主体材质法线，主光及局部灯光改由组件提供。透明附加层、部分边缘覆盖和原时域历史仍存在差异；当前不能称为任意视角下逐像素一致。帧内深度、遮罩、光照、历史和颜色输入均由实时场景提供，不将原截帧贴回人物或背景。本帧回放没有 RayDispatch 绘制，角色主体与预通道的片元程序也未检出光线查询；当前复刻使用光栅化和实时阴影图。

## 加载和性能

项目 HLSL 的 DXIL 缓存在项目 `Saved/ShaderCache/`，驱动图形管线缓存在引擎 `Saved/PipelineCache/`。前者按源码及编译设置失效，后者还按显卡、驱动、根签名和图形管线状态隔离。PSO 缓存损坏或被驱动拒绝时自动重建。加载页显示实际导入、编译 / 缓存读取、管线创建、资源上传等阶段、资源数量及耗时。

移植的着色计算中，原实例 ID 已是绘制常量，但大数组的 HLSL 静态初始化仍被编译为每像素初始化。导入工具按常量索引裁掉无关记录，保留仍需动态索引的数据以及实时资源读取。相同的 2560×1440 测试由约 265 ms 降至约 16.7 ms / 帧。主体法线及预通道状态修正后的 4K 固定视图平均 RGB 误差为 1.306 / 255，角部裁剪区由约 7.56 降到 3.72 / 255；完整图像包括大量背景，不能只凭整帧均值判断人物一致。最新热启动命中全部 86 条 PSO，资源加载约 2 秒。数据来自 RTX 2080 SUPER 本机测试，PNG 读回与编码不计入帧率统计。脸部的中间 HDR 颜色仍存在约 0.9% 的相对差异，不能将剩余误差全部归因于时域历史。

## 验证

`SceneAssetTests` 覆盖第二 UV、深度/模板/混合状态、阴影投影、灯光形状 / 衰减 / 着色响应和 Bloom 参数保存 / 加载、撤销快照和无 GPU 世界发布。`RenderSmokeTests` 覆盖两种 HDR 颜色格式、多级 Bloom、后处理抗锯齿、最终输出 Alpha、实时阴影遮罩与降采样光照的参数更新、调整尺寸、返回 LDR 后的像素一致性，以及 PSO 磁盘缓存命中、状态区分和损坏重建，并检查 DX12 调试层。`Tests/CheckRenderingBoundaries.ps1` 检查编辑器、Renderer、RenderGraph 和 DX12 RHI 的依赖方向。

在装有 NumPy 的 Python 3.12 环境运行 `py -3.12 Tests/GraphicsCaptureToolsTests.py`。它使用仓库内的导入配方、灯光与基础相机数据重建地图层，检查灯光来源、模型路径和归档清单中每个项目文件的大小及 SHA-256。开始前请拉取项目的 Git LFS 资产，无需下载原始 RDC。

`EditorSceneDocumentTests` 可在基础文档测试后验证多模型地图。`Laevatein.map` 包含 21 个 Actor 和 5 组网格。测试分别检查各模型的像素贡献，并比较保存前和重开后的 RGBA 结果。以下命令在仓库根目录运行，输出目录须为新目录。

```powershell
$project = "Projects/HatsuneMiku/HatsuneMiku.project"
$run = Join-Path "Build/Evidence" ([guid]::NewGuid().ToString("N"))
& "Build/Bin/Dist/EditorSceneDocumentTests.exe" $project `
  Characters/BreathYou/BreathYou.gltf Characters/BreathYou/BreathYou-Skeletal.gltf `
  $run Build/Shaders Scenes/Laevatein.map
```
