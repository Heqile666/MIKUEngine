# 莱万汀参考帧与工程对应关系

本页列出的选择表、配方、旧场景、灯光配置、生成的 HLSL 和历史对比只用于定位。以选定 RDC 的实际事件、绑定、模块指令、管线状态及附件为准。逐项核实法线编码、灯光数量、阴影采样、降采样比例与后处理顺序。旧实现与源帧有出入时按源帧修正，缺少证据时列为待取证，禁止借用另一帧的算法或参数填补。

## 选帧和检查

在 MIKUEngine 仓库根目录运行。下面用 uv 缓存的 Python 3.12，也可用已有的解释器代替。归档核验只用标准库。

```powershell
$skill = '.agents/skills/miku-frame-match'
$uv = (Get-Command uv -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1).Source
if (!$uv) { $uv = "$env:LOCALAPPDATA/Programs/uv/uv.exe" }
$archive = 'Captures/Endfield/20261207'
$manifest = Get-Content "$archive/manifest.json" -Raw -Encoding UTF8 | ConvertFrom-Json
$rdc = Join-Path $archive $manifest.primaryCapture
$ref = [IO.Path]::ChangeExtension($rdc, 'replayed.png')
& $uv run --offline --no-project --python 3.12 -- python -X utf8 "$skill/scripts/check_archive.py" "$archive/manifest.json"
```

- `frame6532` 为主帧，Vulkan，归档报告的 Present EID 为 1392。`frame6369` 为独立对照帧，Present EID 为 1386，姿势和构图不同。选择 6369 时重新指定 `$rdc`、`$ref` 和输出目录，重查该帧事件及相机。现有 8 组选择文件、`ImportRecipe.json`、`ImportRecord.json` 和 `LightingRig.json` 应与 6532 的 RDC 哈希一致。
- 归档脚本默认核对 6 个原文件、100 份项目资源和实际找到的选择文件绑定。用 `--scope files` 单查归档或 `--scope projectAssets` 单查项目资源。核对报告中的分组是否齐全。脚本不启动回放，也不检查项目格式或 Shader。`ReplayVerification.json` 是历史回放记录。
- 同名 `.png` 是 2048×1152 预览。`.replayed.png` 是 3840×2160 的 RGBA 呈现图，含顶部及两侧游戏界面。角色处可见 **Alpha 为零而 RGB 有效**，直接取 RGB，避免透明合成或按 Alpha 裁人。最终图与预览朝向一致。`SourceBridge/SceneInputs.hlsli` 对中间资源的翻转不适用于最终图。
- 若目标是三维效果，优先取同帧 UI 合成前、显示变换后的场景颜色。仅有 Present 时使用避开 UI 的区域，检查半透明渐变的影响。全屏指标应标为含 UI。要复刻 UI 时分开核对叠加前后输出。

## 选择目标事件并提取资产

以下选择表与事件只对应 6532。先选定 `$rdc` 并核对 `$ref`，再建立本次证据目录。按[离线提取](replay.md#定位目标并提取)用同一个 `$run` 保存 Inspect 清单和 Probe 结果。主体与附加层分别选择和导出，已有同帧导出可直接复核。

```powershell
$run = Join-Path ('Build/Evidence/Endfield/' + [IO.Path]::GetFileNameWithoutExtension($rdc)) (Get-Date -Format 'yyyyMMdd-HHmmss-fff')
New-Item -ItemType Directory -Path $run -ErrorAction Stop | Out-Null
$primary = "$archive/Selections/Laevatein/selection.json"
$layers = "$archive/Selections/CharacterLayers/selection.json"
$raw = & $uv run --offline --no-project --python 3.12 -- python -X utf8 "$skill/scripts/trace_target.py" $primary $layers
if ($LASTEXITCODE -ne 0) { throw 'Target inspection failed' }
$target = $raw | ConvertFrom-Json
$target.events.'626'.roles
$target.events.'746'.roles
```

- 主体选择表里有 10 个网格事件和 37 个支持事件。与附加层选择合并后仍为 47 个不同 EID。746 在主体中提供支持证据，在附加层中需要导出网格。按部件用途处理，避免漏掉头发层或重复拼接。
- 以脸部 626 为例，选表的底色资源为 `77958`，`Laevatein.gltf` 的 Face 槽指向 `Textures/texture_77958.png`。再核对 `ImportRecipe.json` 的 `TextureBinding1_7` 和实际 Shader 采样，不以预览贴图替代全部材质输入。
- `DisplayPort.json` 将 `63981` 列为可保留的调色 LUT，`63978`、`83354` 为当前场景色与 Bloom。`ExactPort.json` 中 `83916`、`83441`、`83444` 分别接实时阴影深度、场景深度和屏幕阴影遮罩。`StudioLightingPort.json` 中 `83459` 是屏幕法线。区分美术贴图、可复用 LUT 和每帧生成的渲染目标。
- 归档的选择文件和回放汇总不能证明源端的提交方式。缺少同帧 `inventory.json` 时将其标为待查。获得 Inspect 输出后在上述 `$raw` 命令末尾追加 `--inventory "$run/Inventory/inventory.json"`，再查原始命令和参数来源。
- 分析 6532 的脸部时，同时传入 `--inventory "$run/Inventory/inventory.json" --pass-event 626`，查看 `$target.passCandidates`。按[双向追踪流程](replay.md#双向追踪-pass-依赖)检查预通道 405 的深度与法线如何参与脸部着色。分别在脸颊、脸缘和发丝重叠处检查轮廓 672 与头发附加层 741、746 的影响，再沿场景色追到显示处理。这些 EID 是检查起点，具体依赖以该像素的回放结果为准。

## 按部件定位渲染技术

按 [离线回放与导出](replay.md) 使用 `$archive/Selections/<组名>/selection.json` 查证源帧，再与 `SourceAssets/Laevatein/` 下的 `ImportRecord.json`、`ImportRecipe.json`、`DepthNormalsPort.json` 与各组 `*Port.json` 对照。下表事件仅属于 6532。

| 目标与选择组 | 事件、状态及检查位置 |
| --- | --- |
| 主体 `Laevatein` | 10 个网格绘制，另有 37 个支持事件。相机来自 621。皮肤 602、眼睛 607、睫毛 612、脸 626、头发 641 分别对预通道 391、380、385、405、420。主体 Post-VS 的 `_output1` 为相机相对位置、`_output2` 为世界法线、`_output0` 为 UV。静态姿势未还原完整骨架或动画。 |
| 轮廓和透明层 `CharacterLayers` | 脸部轮廓 672、发丝轮廓 688、头发前后层 746/741、衣料附加层 752/756，主体透明衣料 768。核对 `CharacterLayersPort.json` 排序和模板。746 的预通道保留深度与模板，`normalWrite=false`。通用 `outlineWidth=0` 时仍有几何描边。 |
| 材质法线 `StudioDepthGeometry` | 核对 `DepthNormalsPSMain`、`SourcePrepassStates.json`、源八面体法线编码与 Alpha 分类。查 `SceneInputs.hlsli` 的四点编码和插值顺序，区分法线贴图与实时屏幕法线。 |
| 局部光与阴影 `CharacterLighting`、`StudioLighting` | 两组只有支持事件。核对 `LightingRig.json`、`SceneLights.hlsli`、`StudioLightingPort.json` 和 `ShadingMaskPort.json`。区分角色主光与环境方向光，核对十盏局部灯、半分辨率光照及实时阴影。 |
| 布景与显示 `StudioBackdrop`、`StudioEffects`、`StudioFloor` | 对照对应 Port 配方和 `DisplayPort.json`。查 `Rendering/Renderer/SceneRenderer.cpp` 及 `PostProcess/PostProcessing.cpp` 实际顺序，分开看景深、TAA、Bloom、显示 LUT 和输出色彩空间。 |

## 当前分支能加载哪种场景

项目位于 `Projects/HatsuneMiku/`。旧资料 `Docs/CharacterRendering.md`、`Docs/DevelopmentHandoff-2026-12-09.md` 用于了解设计和遗留问题。启动和编译以所用版本源码为准。

| 核对位置 | 存档工程与旧入口 | 新入口（提交 `e776445`） |
| --- | --- | --- |
| `HatsuneMiku.project` 与 `Engine/Project/ProjectDescriptor.cpp` | `startupScene` | `editorStartupMap` 必须存在且指向 Content 内实际文件，即使指定了命令行地图 |
| `Source/MikuEditor/Source/Editor/Private/EditorApplication.cpp` | `--scene Scenes/Laevatein.scene` | `--map` 加 Content 相对的 `.map` 路径 |
| `Engine/Scene/MapJson.h`、`MapFile.cpp` | v2 顶层 `entities`、`activeCamera`、`renderSettings` | v4 的 `persistentLevel.actors[].components` 和 `persistentLevel.worldSettings.activeCamera` |

表中 `Engine/` 相对 `Source/MikuEngine/Source/`。先查当前工作区是否已有兼容地图，再列出需要适配的工程入口、场景结构与 Shader 字段。

## 盘点已有组件

存档 v2 场景共有 19 个实体。5 个网格组件中 2 个负责主体和附加层，3 个负责布景、氛围与地面。2 台相机分别用于匹配和检视。灯光为 2 盏方向光、7 盏点光、3 盏聚光灯。它们是旧场景的声明数量，不等于每个部件都受 12 盏灯影响。依照目标范围在 v4 Map 中重新核对组件数量。

使用上文同帧选择与实际地图路径。旧场景示例如下，检查 v4 时将 `$scene` 换成目标地图。

```powershell
$scene = 'Projects/HatsuneMiku/Content/Scenes/Laevatein.scene'
$sceneReport = & $uv run --offline --no-project --python 3.12 -- python -X utf8 "$skill/scripts/trace_target.py" $primary $layers --map $scene
if ($LASTEXITCODE -ne 0) { throw 'Component inspection failed' }
($sceneReport | ConvertFrom-Json).scene.declaredCounts
```

## 展示流程后按项接入

按[物件渲染流程清单](engine.md#物件渲染流程清单)向用户展示源帧流程和实施顺序。对照当前编号选用以下适配方法，不把历史场景的设置直接当作目标截帧的实测结果。

- **当前引擎复刻**。在保留原项目和用户改动的前提下适配。旧 `meshRenderer` 对应静态主体的 `staticMesh`，保持父子关系和活动相机。依 `MapFile.cpp`、`SceneSettingsJson.h` 拆分 `worldEnvironment`、`postProcessVolume.settings` 与灯光阴影设置。检查世界空间 `worldToClip` 转为灯光局部 `localToClip` 时的矩阵布局和变换。只改扩展名会丢失结构。`PrepareCharacterScene.py` 当前仍写 v2。
- **检查 Shader 兼容性**。用 `Source/MikuEngine/Shaders/Shared/SceneDrawData.h`、`Public/MeshSurface.hlsli` 对照项目的 `Content/Shaders/Characters/SourceBridge/` 和生成文件。新接口的场景纹理索引及 `lightCount` 在 `scenePass`，旧实现从 `draw` 取值。`GetDrawTransform(input)` 需要顶点插值输入。检查灯光扩展字段和生成器，编译并加载涉及的槽位，防止下次生成还原旧接口。
- **只复测历史基线**。本仓库 `92c8025` 仍读取 `startupScene` 和 `--scene`。需要时在独立目录验证对应源码、资源和二进制，不切换用户工作区。历史基线与当前版本结果分别报告。

旧场景的 `renderSettings` 迁移到现有环境、后处理和灯光组件。`Portrait point 02` 的长度、半径和轴向能由现有点光表达。逐灯响应按当前逐灯参数接口接入。若需要额外独立的场景行为，按 [新增组件](engine.md#新增组件) 实现并在 Map 中验证。

## 固定视角与比较

用 `Capture view`，存档中索引为 3，垂直视场角约 20°。`Full body` 仅用于检视。记录版本、分辨率、预热、抖动、曝光与历史开关。旧场景 TAA 周期为 8，下面以第 32 帧举例。可再看相隔整周期的输出判断历史是否稳定。对比前后固定帧号。捕获路径须不存在。

确认已构建匹配版本且存在有效项目与场景后，设置 `$project` 为描述文件路径，`$entry` 为匹配的选项，`$sceneKey` 为实际的 Content 相对场景路径。使用 `--capture` 输出场景，`--capture-ui` 会引入编辑器界面。

```powershell
$actual = Join-Path $run 'scene.png'
& .\Build\Bin\Dist\MikuEditorLauncher.exe --project $project $entry $sceneKey --width 3840 --height 2160 --frames 32 --capture $actual
if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $actual)) { throw 'Scene capture failed' }
```

```powershell
$pyArgs = @('run','--offline','--no-project','--python','3.12','--with','numpy','--with','pillow','--','python','-X','utf8')
& $uv @pyArgs Tools/GraphicsCapture/CompareFrames.py $ref $actual --output "$run/full"
& $uv @pyArgs "$skill/scripts/compare_regions.py" $ref $actual --output "$run/regions.json"
```

- 查看 `full/comparison.json`、`full/difference-times-four.png` 和 `full/comparison.jpg`。整图比较器忽略 Alpha，默认不翻转。分区脚本只接受等尺寸 RGB/RGBA 8 位 PNG。若有改动前的同条件实渲图，在分区命令加 `--before $before`。`maeDelta` 是改后减改前，负数代表平均绝对误差下降。`biasRGB` 是渲染减参考的逐通道有符号均值，`p95MaxChannelError` 是每像素最大通道绝对误差的第 95 百分位。
- 两张 4K 回放图各有独立预设，按参考文件 SHA-256 选择。分别测量脸部、脸颊、眼睛、头发、角、画面左侧衣领、服装、裙边发光和背景 9 个矩形区域。它们含局部背景且可重叠，不能当作分割蒙版或汇总成人物总分。如果 `actual` 或 `before` 出现 `warning`，该输入是归档回放图，不能作为引擎实渲成绩。
- 其他参考或单独测量时传一个或多个 `--roi` 替换预设。坐标从左上角起，右、下界不计入。先看目标帧再选框。例如测 6532 两侧发梢可加 `--roi 'leftTips=1570,590,1750,865' --roi 'rightTips=1985,590,2140,865'`。

脸部有残差时，在脸颊内点沿 EID 626 检查法线、底色、主光和逐灯 HDR 增量。留意 `Portrait point 02` 的 `sourceLength`、`sourceRadius` 与旋转后的局部 +Z 方向。核对 `WorldScene.cpp` → `ViewUniforms.cpp` → `SourceLightRecord`。历史记录将局部光列为线索，需重新验证。先查 `Build/Evidence/Endfield/FaceDiagnostics/SourceOriginalPrimaryTrace.json`、HDR、法线等本机证据，缺失时按需重新采样。旧报告的整帧均值不能作为本轮成绩或验收线。
