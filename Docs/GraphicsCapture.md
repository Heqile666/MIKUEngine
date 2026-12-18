# GPU 截帧与角色资源导出

本文以莱万汀的 **Vulkan** 截帧为例，使用 `Tools/GraphicsCapture/` 离线处理已有 `.rdc`，无需启动游戏。抓取 MikuEditor 的 D3D12 画面、查某个像素或使用 Bread AI 时，先看 [RenderDocBread 截帧与 Skill 索引](RenderDocBread.md)。

## 当前结果

2026-12-07 保存的两帧是**莱万汀**人物界面，源图形 API 为 **Vulkan**。两份 `.rdc` 已核对复制前后的 SHA-256，并在游戏退出后完成 GPU 回放。最终呈现图为 3840 × 2160。

| 文件 | 帧号 | 绘制 / Dispatch | SHA-256 |
| --- | ---: | ---: | --- |
| `Endfield_2026.12.07_19.40_frame6369.rdc` | 6369 | 219 / 48 | `095bca69ee63a26082e8b814f068e0d5fff8a3b2f1bd3eedc27ef0a6ee65f908` |
| `Endfield_2026.12.07_19.40_frame6532.rdc` | 6532 | 220 / 48 | `ba4f8b272aab5d6a26b098feecd3e15b0be7f9b988fd50e74f96219ba3309b9e` |

资源提取以 **frame6532** 为准。frame6369 保留作对照，不混用两帧的姿势、常量或资源 ID。导出包含 10 个网格部分、77,040 个顶点、92,109 个三角形；保留 47 次相关绘制的绑定、68 张纹理和 68 个 Shader 编译模块。

## 目录

```text
Tools/GraphicsCapture/                       可复用的离线工具
Docs/GraphicsCapture.md                       本说明
Captures/Endfield/20261207/                    原始 RDC、回放图、校验结果（Git LFS）
  Selections/                                各组导出选择文件
  Conversion/                                离线 Shader 和网格转换规则、坐标变换
Build/Captures/Endfield/20261207/Diagnostics/  本机启动探测、图形层快照和恢复记录
Build/Evidence/Endfield/20261207/Frame6532/<批次>/  绘制盘点、Shader 语义分析
Build/Exports/Endfield/Laevatein/Frame6532/<批次>/  角色资源包
  index.html                                 本地资源索引
  Meshes/Character.glb                        贴图内嵌的完整静态角色
  Meshes/Character.gltf                       完整角色，外部贴图
  Meshes/EID_*/                              单个网格、原始流、规范化顶点数据
  Textures/Character/                        角色贴图
  Textures/Shared/                           共用 LUT、环境等输入
  Textures/Frame/                            阴影、深度等帧依赖
  Shaders/                                   SPIR-V、反汇编、反射信息
  Bindings/EID_*/                            每次绘制的资源、常量、采样器和管线状态
  Buffers/                                   Shader 结构化缓冲等输入的去重快照
  Reference/                                 原始回放参考图、纹理联系表
```

`Captures/` 是原始数据归档，RDC 和图片使用 Git LFS；`manifest.json` 保存它们及项目导入资源的 SHA-256。项目的角色、附加层和工作室运行资源也随仓库保存，二进制文件使用 LFS，来源说明与 glTF 清单保留为普通文本。`Build/` 继续被 Git 忽略，诊断日志及可重建的导出包不提交。捕获文件不加入引擎发行目录。

导出、打包、生成资源索引时请将输出放到内容项目之外。离线转换读取 `Conversion/`，工作文件留在 `Build/`。把运行所需的网格、材质与着色器安装到项目的步骤见[角色渲染说明](CharacterRendering.md#来源和可复现导入)。场景设置由编辑器通过 `.map` 保存。

使用 Python 3.12 和 NumPy 执行 `py -3.12 Tests/GraphicsCaptureConversionTests.py -v` 可检查重导入、目录隔离、坐标变换和帧资源过滤。转换测试使用临时项目，资源校验还会读取仓库中的模型、材质和 Shader，无需 GPU 回放。

克隆后先运行 `git lfs install`、`git lfs pull`，再用 `git lfs fsck` 检查本地对象。只需要运行场景时，可用 `git lfs pull --include="Projects/HatsuneMiku/Content/**"` 下载项目资源，暂不下载两份 RDC。

## 捕获阶段的已验证流程

以下是 2026-12-07 这两帧的采集记录。复查归档可直接跳到[离线工具用法](#离线工具用法)。

使用随工程固定的 **RenderDocBread v1.46.145**。先确认其 Vulkan 捕获层的实际注册状态，再启动**新的官方启动器进程**，通过启动器进入人物界面，按 F12 保存捕获。现有启动器单例不会继承随后设置的进程环境；本次成功文件来自 Vulkan 路径，没有使用 DX11 回退模式。

本机安装的 RenderDoc v1.45 和便携包 v1.46.145 曾同时被 Vulkan Loader 发现，导致旧 `renderdoc.dll` 参与加载并崩溃。本次准备时备份了相关捕获层条目，只临时启用便携包提供的 `system_load.json` 层；其启用变量 `ENABLE_VULKAN_SYSTEM_LOAD_CAPTURE=1` 仅传给新启动器及子进程。没有修改全局环境变量、游戏目录或反作弊服务。

官方启动入口为 `J:\Hypergryph Launcher\Launcher.exe`。直接运行游戏 `Endfield.exe` 缺少官方启动上下文，会提示“请通过官方启动器打开游戏”；直接运行版本子目录里的 `Games.exe` 也不是正确入口。此前的晚附加注入没有成功，不作为可复用方案。

捕获后从 `%TEMP%\RenderDoc\` 复制 `.rdc`，比较源文件和目标文件的 SHA-256，退出游戏，再离线回放。结束时按该次快照恢复捕获层注册，恢复启动器原来的 Vulkan 模式。本次已验证：原 RenderDoc 条目恢复为 DWORD `0`，临时层条目已移除，全局捕获环境变量为空。完整快照与恢复记录保存在本机 `Build/Captures/Endfield/20261207/Diagnostics/`；其中恢复脚本只适用于这次会话，不作为通用安装脚本使用。

不要用重命名游戏 DLL、复用其他版本的 Python 绑定等方式处理版本冲突。捕获层、回放 DLL、Python 绑定和源码转换器使用同一固定版本。

## 离线工具用法

在仓库根目录执行。运行前关闭占用同一捕获的回放窗口以释放显存；同时打开多个 4K 捕获可能增加显存占用。

| [Run.ps1](../Tools/GraphicsCapture/Run.ps1) 操作 | 运行环境 | 主要输出 |
| --- | --- | --- |
| `Verify`、`Inspect`、`Probe`、`Export` | Python 3.6 x64 与同版 `renderdoc.pyd`、`renderdoc.dll`。默认 `py -3.6` 和 Dist 便携包，可传 `-PythonPath`、`-Configuration` 或 `-ToolRoot` | 最后一次 Present 的 PNG 和回放报告、`inventory.json`、`Probe/EID_*/` 和 `Shaders/`、导出包 |
| `Package` | `py -3.12` 和已初始化的 RenderDocBread 源码子模块 | glTF、GLB 和 `MeshPackage.json` |
| `Catalog` | `py -3.12`、NumPy、Pillow，运行前需完成 `Package` | `index.html`、`ExportVerification.json` 和文件哈希 |

后两项直接调用 `py -3.12`，忽略 `-PythonPath` 和 `-ToolRoot`。没有 `py` 启动器时，前四项指定解释器路径，后两项参考[直接运行 Python 脚本](../.agents/skills/miku-frame-match/references/replay.md#定位目标并提取)。`Verify` 报告的 `sha256` 对应原始 RDC。需要无 UI 画面或 HDR 时应另取目标 EID 的附件。

以下示例每次使用新目录，避免上次的 Shader 文件混入结果。`Probe` 会自行追加 `Probe/EID_*/`。`Package` 依赖 Vulkan 光栅化状态和首个颜色附件的混合状态，其他捕获请先确认[导出路径和适用范围](RenderDocBread.md#两条导出路径)。

```powershell
$captureFile = '.\Captures\Endfield\20261207\Endfield_2026.12.07_19.40_frame6532.rdc'
$selectionFile = '.\Captures\Endfield\20261207\Selections\Laevatein\selection.json'
$run = Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$evidence = ".\Build\Evidence\Endfield\20261207\Frame6532\$run"
$exportDirectory = ".\Build\Exports\Endfield\Laevatein\Frame6532\$run"

# 重新回放，保存最终呈现图与文件哈希。
.\Tools\GraphicsCapture\Run.ps1 -Action Verify -Capture $captureFile `
    -OutputDirectory "$evidence\ReplayVerification"
if ($LASTEXITCODE) { throw 'Verify failed' }

# 盘点全部绘制、顶点布局、Shader 和实际资源绑定。
.\Tools\GraphicsCapture\Run.ps1 -Action Inspect -Capture $captureFile `
    -OutputDirectory "$evidence\Inventory"
if ($LASTEXITCODE) { throw 'Inspect failed' }

# 检查指定绘制的顶点 Shader 输出和常量，核对属性含义。
.\Tools\GraphicsCapture\Run.ps1 -Action Probe -Capture $captureFile `
    -Events '621,631' -OutputDirectory $evidence
if ($LASTEXITCODE) { throw 'Probe failed' }

# 按已核对的选择文件导出当前帧的资源。
.\Tools\GraphicsCapture\Run.ps1 -Action Export -Capture $captureFile `
    -SelectionFile $selectionFile -OutputDirectory $exportDirectory
if ($LASTEXITCODE) { throw 'Export failed' }

# 使用固定子模块中的 Bread 转换器生成 glTF 和自包含 GLB。
.\Tools\GraphicsCapture\Run.ps1 -Action Package -OutputDirectory $exportDirectory
if ($LASTEXITCODE) { throw 'Package failed' }

# 核对资源数据，生成 HTML、CSV、联系表和完整文件哈希清单。
.\Tools\GraphicsCapture\Run.ps1 -Action Catalog -OutputDirectory $exportDirectory
if ($LASTEXITCODE) { throw 'Catalog failed' }
```

`selection.json` 必须带源 RDC 的 SHA-256、绘制事件和明确的输出语义映射。可复制 [选择文件模板](../Tools/GraphicsCapture/selection.example.json)，按 `Inspect` 和 `Probe` 的实际结果填写；占位内容不能直接运行。换捕获后应重新盘点，不能直接复用这些事件编号。此工具导出 Vertex/Pixel 绘制路径，并要求网格事件只有一个实例；实例化特效保留在支持绘制的证据中，不自动拼成角色。

当前网格选择为 EID `602, 607, 612, 617, 621, 626, 631, 636, 641, 768`。另有 37 次深度、GBuffer、描边、透明及特效绘制保留为支持证据，避免重复拼接同一网格。

## 导出数据的含义

**网格**读取 Vertex Shader 执行后的输出。经反汇编核对，`_output1` 是蒙皮、物体变换后减去相机原点的位置，`_output2` 是世界法线，`_output0` 是材质 UV。内置 `_Position` 是裁剪坐标，不能直接当模型顶点。工具遵循 RenderDoc 的 Vulkan 对齐规则解码，并把导出的位置重新乘回本次绘制的矩阵，与捕获的裁剪坐标比较。

所有网格保持同一帧、同一坐标空间，组合成一个带多个 primitive 的完整网格。没有按部位另外平移，也没有猜测骨骼层级。原始输入顶点流中的权重、骨骼索引、实际使用的矩阵和 Post-VS 缓冲仍可在证据里查到。

**纹理**的 DDS 保存原格式、mip 和数组切片。额外输出 mip 0 / slice 0 的 PNG 或 EXR 方便查看；大尺寸帧附件使用 PNG 查看副本，完整精度保留在 DDS。资源包会将 DDS 的首个 mip 与回放 API 读出的原始字节比较；不能逐字节匹配时另存原始 mip，而不是静默丢失。`Textures.csv` 可查格式、色彩空间和使用事件。

**Shader**保存捕获里的 SPIR-V 编译模块和反汇编，不声称恢复原始 HLSL。绑定记录包含 set、binding、数组元素、资源 ID、视图格式、采样器、常量缓冲的字节范围与解码值，以及光栅化、深度和混合状态。结构化 / 存储缓冲按绘制时刻读取，保存在 `Buffers/`，相同内容按哈希去重；每次绘制仍有独立的引用记录。完整源管线仍以原 `.rdc` 为准；这些 Vulkan Shader 不能直接当作本引擎的 DX12 Shader 拖入使用。

**glTF/GLB**是便于打开的静态姿势资产，用基础颜色贴图做 PBR 预览。它没有重建游戏的完整卡通光照、描边、后处理、骨骼层级或动画。采样器的完整源状态保留在绑定记录中；glTF 的查看材质只使用通用线性采样。

## 验证

`ExportVerification.json` 记录顶点有限性、索引范围、法线长度、坐标投影误差、DDS 数据核对与 Shader 文件检查。`Files.sha256.json` 给出资源包各文件的哈希。GLB 内嵌全部预览贴图，可以单独复制；外部 glTF 应连同目录一起保留。

另用 [Khronos 官方 glTF-Validator](https://github.com/KhronosGroup/glTF-Validator/blob/main/node/README.md) 对完整模型检查。工具依赖放入生成目录，不增加引擎依赖：

```powershell
npm install --prefix Build/Tools/GraphicsCapture --no-save --no-package-lock gltf-validator@2.0.0-dev.3.10
node Tools/GraphicsCapture/ValidateGltf.cjs Build/Tools/GraphicsCapture/node_modules/gltf-validator `
    "$exportDirectory/Meshes/Character.gltf" "$exportDirectory/Meshes/Character.glb"
```

本次两种格式均为 **0 error / 0 warning**。提示信息是预览材质没有绑定法线贴图，因而未使用保留的切线，不影响导出数据。

实现复用了 [Bread 资源导出转换器](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/replaylab/mcp_host/src/resource_export.py)。`BuildMeshPackage.py` 直接读取固定版本的源码子模块，无需启动 Bread AI。捕获方式参考用户提供的[工具使用文章](https://zhuanlan.zhihu.com/p/2098534987763131428)和[Vulkan 捕获层文章](https://zhuanlan.zhihu.com/p/2106474078102201578)，图形层注册规则可对照 [Vulkan Loader 文档](https://github.com/KhronosGroup/Vulkan-Loader/blob/main/docs/LoaderLayerInterface.md)。
