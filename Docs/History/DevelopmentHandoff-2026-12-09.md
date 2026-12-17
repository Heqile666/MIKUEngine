# 开发收尾记录

> 这是 2026-12-09 的归档。本文保留当时的命令和目录，当前版本请参阅[项目说明](../../README.md)和[工程架构](../Architecture.md)。

日期：2026-12-09。

后续补充：按用户要求，将两份原始 RDC、参考图及校验记录归档到 `Captures/Endfield/20261207/`，并补充项目所需的 100 份研究运行资源。二进制通过 Git LFS 保存；可重建的导出包、测试和诊断中间文件仍不提交。此更新没有恢复暂停的角色复刻工作。

本次整理当前引擎、编辑器、渲染和离线导入工具的代码，完成目录检查及构建验证后提交。角色复刻工作按用户要求暂停；本记录是阶段交接，不表示角色已经逐像素还原，也不表示全部编辑器功能已经完成。

## 当前架构和入口

| 层 | 职责 | 主要入口 |
| --- | --- | --- |
| Editor | 项目、内容浏览器、Details、动画编辑、视口交互、加载提示；不创建原生 DX12 资源 | `Source/MikuEditor/Source/Editor/`、`Framework/` |
| Engine | 持有 World、实体组件、资产和场景文件；发布当前变换、网格、姿势、灯光及设置 | `Source/MikuEngine/Source/Engine/Scene/WorldScene.cpp` |
| Renderer | 根据 RenderScene 和 SceneView 组织一帧；准备绘制批次、场景纹理和各个 Pass | `Source/MikuEngine/Source/Rendering/Renderer/SceneRenderer.cpp` |
| RenderGraph | 声明资源依赖、管理附件及资源状态，安排 Pass 执行 | `Source/MikuEngine/Source/Rendering/RenderGraph/` |
| RHI / RenderBackend | 统一资源、管线、命令列表和提交接口 | `Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendInterface.h` |
| DX12 后端 | 实现描述符、根签名、PSO、资源上传及命令提交 | `Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/` |

依赖方向为 Editor / Engine → Renderer → RenderGraph / RenderBackend → DX12。编辑器的资产预览通过既有呈现接口使用渲染服务；项目中的角色坐标和源资源格式适配留在项目 Shader 与离线工具中，不由通用 Renderer 识别人物名或捕获资源 ID。

### 一帧渲染

`SceneRenderer::Render` 只组织阶段，具体实现位于 `Renderer/Passes/`：

1. `InitViews`：检查视图，准备批次、灯光和场景纹理。
2. `RenderShadowDepths`：生成方向光阴影深度。
3. `RenderPrePass`：生成场景深度和材质法线。
4. `RenderScreenSpaceLighting`、`RenderScreenSpaceShadows`：生成当前帧光照和阴影遮罩。
5. `RenderBasePass`：绘制不透明、遮罩及天空网格。
6. `RenderEditorPrimitives`、`RenderTranslucency`：编辑辅助和透明绘制。
7. `RenderPostProcessing`：组织景深、描边、Bloom、显示变换及抗锯齿。
8. `ResolveSceneColor`：输出调用方需要的显示纹理。

角色场景的背景、地面和气氛都是普通实体，经代理和网格批次绘制；没有背景专用 Shader ID 或独立的 `RenderBackground` 阶段。资产预览使用的环境辅助绘制仍单独保留。

## 已接入的功能

- 独立 HLSL 的导入、编译、反射、参数编辑及 Bindless 绑定。模型实例和材质槽可以覆盖 Shader 与参数；仍兼容已有 `.shader` 资产。
- DDS 原始纹理格式、mip、立方体面和体积切片加载，使用 tinyddsloader；编译器固定为 DXC 1.9.2609。
- 可选 `DepthNormalsPSMain` 材质入口，与表面入口复用参数和纹理。预通道可独立控制法线写入、深度比较 / 写入和模板状态。没有自定义入口的旧资产使用默认网格法线。
- 材质法线贴图按模型 UV 采样、变换为世界法线，再写入 RGBA16F 场景法线缓冲，供屏幕空间计算读取；这张缓冲每帧生成。
- 灯光的颜色、强度、位置 / 方向、范围、光源尺寸、衰减和着色响应由组件动态发布。角色覆盖光与环境方向光分别绑定，局部灯光不使用捕获帧的固定灯光数组或聚类列表。
- 多级 Bloom、远景景深及其历史、时域抗锯齿、实时阴影遮罩与降采样光照。最终显示输出不再误用历史缓冲中的深度 Alpha。
- 项目 DXIL 缓存与设备 / 驱动相关的 PSO 磁盘缓存，支持失效和损坏后的重建。
- 场景加载阶段 / 资源 / 耗时提示、可选性能日志，以及显式开启的 RenderDocBread 捕获模式。普通启动不加载捕获 DLL。
- 可复用的捕获回放、资源盘点、导出、Shader 转换、灯光 / 视图适配、法线入口导入及图像比较工具。

既有的初音项目、骨架 / 骨骼网格 / 动作资产、动画预览、轨道骨骼对应和场景保存机制继续保留；本次没有另建动画系统。更详细的使用方式见 [README](../../README.md)，渲染实现见 [角色场景与一帧渲染](../CharacterRendering.md)。

## 目录和提交范围

| 路径 | 用途 | 本次处理 |
| --- | --- | --- |
| `Source/` | 引擎、编辑器、启动器及内置 HLSL 源码 | 提交 |
| `Tools/` | Premake 构建支持、依赖准备和可复用离线工具 | 提交；不含 Python 字节码 |
| `ThirdParty/` | 固定版本源码 / 子模块及许可 | 提交必要改动，新增 tinyddsloader 源码及许可 |
| `Docs/` | 架构、构建、捕获流程和本收尾记录 | 提交 |
| `Projects/HatsuneMiku/Content/Shaders/` | 项目 HLSL 入口和生成的可编译 helper | 提交；临时探针移出 |
| `Projects/HatsuneMiku/SourceAssets/Laevatein/` | 导入配方、矩阵和资源映射 | 提交文本配置 |
| `Projects/HatsuneMiku/Content/Scenes/Laevatein.scene` | 研究场景的实体、灯光和设置 | 场景描述与运行资源均提交 |
| `Captures/Endfield/20261207/` | 原始 RDC、参考图、哈希、回放记录和导出选择 | 后续追加；二进制使用 Git LFS |
| `Tests/` | 已有测试及本地新增回归 | 本次新增和修改不提交，保留本地；不删除仓库历史中的测试 |
| `Build/` | 生成工程、EXE、库、中间文件、依赖下载、捕获与验证产物 | Git 忽略 |
| `Saved/`、`Projects/**/Saved/` | PSO、DXIL、动画派生缓存、自动保存和布局 | Git 忽略 |
| `Content/Characters/Laevatein*`、`Content/Environments/Studio*` | 捕获导入的研究网格、贴图和原始缓冲 | 后续追加；二进制使用 Git LFS，清单和来源说明使用普通 Git |

构建目录继续由 Premake 统一管理：`Build/VS` 为生成工程，`Build/Bin/<配置>` 为运行文件，`Build/Lib/<配置>` 为库，`Build/Intermediate/<配置>/<项目>` 为编译中间文件。不要手工维护生成的 `.vcxproj`。

目录检查发现三份遗留诊断文件、一个旧 `.mikuscene` 文件，以及一个不被当前场景引用的根目录动作文件。它们已移到 `Build/Intermediate/TaskScratch/WrapUp-20261209/`，附带清单；旧动作与正式动作内容不同，保留归档，没有当成重复文件删除。正式场景仍使用 `Animations/WeightShift.anim`。捕获文件、缓存和证据不做全盘删除。

忽略规则阻止临时 `__*` 探针、未归档 RDC、转储、临时文件和编译后的 DXIL 混入源码。`Captures/` 中的正式归档 RDC 明确例外，通过 Git LFS 维护。引擎启动器所需图标、资源脚本和许可说明属于正式运行资源，保留提交。

### 克隆后的内容边界

仓库保留原有初音示例，同时归档莱万汀的 Shader、场景描述、配方和运行资源。克隆后先执行 `git lfs install` 和 `git lfs pull`，再打开 `Laevatein.scene`；仅运行场景可用 `git lfs pull --include="Projects/HatsuneMiku/Content/**"`，无需下载原始 RDC。重新导出和导入见 [捕获与导入说明](../GraphicsCapture.md)。

## 构建和启动

Windows x64，Visual Studio 2022 / Build Tools 的 C++ 桌面工作负载、v143 和 Windows SDK。普通构建使用 Premake，不以 CMake 替代主工程。

```powershell
# 生成工程并构建 Dist 编辑器。
.\Build.bat

# 构建后打开项目浏览器。
.\Build.bat -Run

# 只重新生成 Visual Studio 工程。
.\Build.bat -GenerateOnly

# 打开随仓库提供的初音项目。
.\Build\Bin\Dist\MikuEditorLauncher.exe --project .\Projects\HatsuneMiku\HatsuneMiku.project
```

下载项目 LFS 资源后，可另加 `--scene Scenes/Laevatein.scene --profile`。普通编辑和 Shader 编译不依赖原 RDC；只有重新导出资源才需要匹配版本的回放工具与捕获文件。

## 本次验证

本次重新运行并核对了以下检查：

| 检查 | 结果和范围 |
| --- | --- |
| `Tools/BuildEditor.ps1 -Configuration Dist` | 成功，Premake 生成工程并完成引擎、编辑器和启动器构建；选中完整的 MSVC 14.38.33130 工具链 |
| `Tests/CheckRenderingBoundaries.ps1` | 通过，检查 Editor、Renderer、RenderGraph、DX12 的依赖方向 |
| `py -3.12 Tests/GraphicsCaptureToolsTests.py` | 16 项通过，含常量折叠、灯光 / 视图适配、线形点光朝向导入和法线入口处理 |
| 初音场景启动与绘制 | Dist 启动器加载 `BreathYou.scene`，1280 × 720 渲染 3 帧并成功输出 PNG；已目视核对人物和背景 |
| `git diff --check` | 通过；已有 Windows 换行转换提示不属于空白错误 |

日志留在本机 `Build/Evidence/WrapUp-20261209-*`。本次未重新运行完整 GPU 回归、完整编辑器文档回归或逐视角画面验证；不能用以上构建和工具检查代替这些验证。

暂停前的记录还包含：4K 固定视图约 16.7 ms / 帧、全部 86 条 PSO 热缓存命中，以及 19 实体 / 五资产场景保存重开后的逐字节图像一致。它们是此前特定版本和视角的结果，不是本次重新测得的数据，也不证明任意视角一致。

## 未完成项和继续位置

1. **角色仍未达到一比一。** 上次完整固定视图比较平均 RGB 差异约 1.306 / 255，但整帧含大量背景；透明附加层、边缘覆盖和时域历史仍需分别核对。
2. **脸部局部灯光差异需继续验证。** 已读回底色采样和主光中间值，与原帧吻合；偏差定位到局部灯光叠加。最新导入修正保留了线形点光的长度方向，以实体旋转表达。本次工具回归通过，但完整 GPU / HDR 对比未完成；不把该改动描述为已消除脸部差异。
3. **复刻对象是固定姿势的静态网格。** 捕获没有恢复原角色完整骨架、动画或工程；已有 MMD 动画系统与此研究场景是独立资产路径。
4. **加载和编辑器体验仍需实机覆盖。** 新的加载提示、停靠窗口、多显示器与不同 DPI 场景不能仅凭编译成功认定全部完善。
5. **Shader 功能边界需保持明确。** 法线入口的识别以顶层函数为前提；当前只有一张主方向光阴影图。不要把尚未验证的专用阴影裁剪、多光源阴影或任意 HLSL 接口当成已支持。

恢复角色工作时，先读取本机 `Build/Evidence/Endfield/FaceDiagnostics/SourceOriginalPrimaryTrace.json`、已有 HDR / 法线比较及 `CapsuleLightAxis01` 备份，再验证当前场景与 `LightingRig.json`。中断留下的探针不属于项目资产；需要时重新生成到本地诊断目录。后续修改仍沿现有 World、Renderer、RenderGraph 和 RHI 边界推进。
