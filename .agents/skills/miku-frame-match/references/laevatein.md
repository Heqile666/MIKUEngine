# 莱万汀参考帧与工程对应关系

本页对应主线 `9603874`。归档选择、转换配方、项目资产与历史报告用于定位。**源帧事实以指定 RDC 的事件、绑定、程序指令和实际读写为准。** 分开记录源端证据与项目当前实现。已有近似、参数名称和画面相似均不能证明算法一致。

## 选帧和检查

在仓库根目录执行。示例使用本机 uv 缓存的 Python 3.12，归档核验和事件盘点只需标准库。

```powershell
$skill = '.agents/skills/miku-frame-match'
$uv = (Get-Command uv -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1).Source
if (!$uv) { $uv = "$env:LOCALAPPDATA/Programs/uv/uv.exe" }
$py = @('run','--offline','--no-project','--python','3.12','--','python','-X','utf8')
$archive = 'Captures/Endfield/20261207'
$rules = "$archive/Conversion"
$manifest = Get-Content "$archive/manifest.json" -Raw -Encoding UTF8 | ConvertFrom-Json
$rdc = Join-Path $archive $manifest.primaryCapture
$ref = [IO.Path]::ChangeExtension($rdc, 'replayed.png')
& $uv @py "$skill/scripts/check_archive.py" "$archive/manifest.json" --laevatein
```

- `frame6532` 为 Vulkan 主帧，归档报告的 Present EID 为 1392。独立对照帧 `frame6369` 的 Present EID 为 1386，姿势和构图不同。选 6369 时重新指定 `$rdc`、`$ref` 和证据目录，重新取证。下文事件、选择、转换配方与相机只适用于 6532。
- 此版本清单列出 6 个捕获与图片文件、104 份项目资源。脚本按清单比较字节数和 SHA‑256。`--laevatein` 还检查 8 组选择和 9 份 `*Port.json` 是否齐全，核对选择及 `sourceSpace` 的源帧哈希，读取配方引用的转换文件。转换规则本身、地图、HLSL 等未列入哈希清单，另核对内容。核验不执行 GPU 回放。差异要区分 LFS 指针、数据损坏与项目有意改动。
- 单查捕获可加 `--scope files`。仅检查运行资产改用 `--scope projectAssets`，不加 `--laevatein`。旧归档缺少 `Conversion/` 时省略 `--laevatein`。
- 同名 `.png` 是 2048×1152 预览。`.replayed.png` 是带游戏 UI 的 3840×2160 RGBA 呈现图，角色处可能 Alpha 为零而 RGB 有效。直接取 RGB，不做透明合成，不按 Alpha 裁人。三维效果优先比较同帧 UI 合成前的输出，详见末节。

## 选取绘制并追踪依赖

按[离线提取](replay.md#定位目标并提取)先定位各部件、实例和绘制方式。下例为主体与附加层建立同帧索引。`$run` 供本轮 Inspect、Probe 和诊断共用。主体和附加层分目录导出，保留相同几何的每次绘制用途。

```powershell
$run = Join-Path ('Build/Evidence/Endfield/' + [IO.Path]::GetFileNameWithoutExtension($rdc)) (Get-Date -Format 'yyyyMMdd-HHmmss-fff')
New-Item -ItemType Directory -Path $run -ErrorAction Stop | Out-Null
$primary = "$archive/Selections/Laevatein/selection.json"
$layers = "$archive/Selections/CharacterLayers/selection.json"
$trace = "$skill/scripts/trace_target.py"
$raw = & $uv @py $trace $primary $layers
if ($LASTEXITCODE -ne 0) { throw 'Target inspection failed' }
$target = $raw | ConvertFrom-Json
$target.events.'626'.roles
$target.events.'746'.roles
```

主体选择表含 10 个网格事件、37 个支持事件。与附加层的 12 个网格事件合并后仍有 47 个不同 EID。例如 746 在主体组只保留绘制证据，在附加层组需导出网格。这 47 项只覆盖两张选择表，仍要追查共享 Pass、计算与合成。

有同帧 Inspect 结果后，在上面的 `$raw` 命令末尾加 `--inventory "$run/Inventory/inventory.json" --pass-event 626`，重新解析 JSON 并查 `$target.passCandidates`。按[双向追踪流程](replay.md#双向追踪-pass-依赖)核实脸颊、脸缘和发丝重叠处的上游与后续像素贡献。直接或间接提交、GPU 可见性与参数来源分别查证。选择表和汇总计数不能证明 GPU Driven。

| 检查入口 | 6532 的候选关联与核验重点 |
| --- | --- |
| 主体 `Laevatein` | `CharacterPort.json` 指定材质映射。先查 Post-VS 的 `_output1` 相机相对位置、`_output2` 世界法线、`_output0` UV 与回投误差。621 是衣料绘制，可核对相机常量。导入的是固定姿势，未恢复原始骨架。 |
| 预通道 `StudioDepthGeometry` | 在 `DepthNormalsPort.json` 核对皮肤 391→602、眼睛 380→607、睫毛 385→612、脸 405→626、头发 420→641。核对深度、模板、法线编码和分类通道。对应表本身不证明后续着色直接采样了法线。 |
| 附加层 `CharacterLayers` | 672 脸部轮廓、688 发丝轮廓、741 后发、746 前发、752/756 衣料、762 武器效果。`CharacterLayersPort.json` 将 741 的 `_output1` 与主体置于相同参考空间。核对 420、641、741 的裁剪坐标和索引，严格 `greater` 时反投影误差会影响覆盖。前层与轮廓保留各自外扩位置。 |
| 眼部和透明衣料 | 主体支持事件 727、730 另对应眼部的两次乘色绘制。默认主体导出不会为它们生成独立网格。重建时另查 Post-VS 与 `ClipToWorld.json`。核对衣料 768 的颜色混合和 342 的投影裁剪，分别查 `TranslucentClothing.hlsl` 的 `PSMain` 与 `ShadowDepthPSMain`。 |
| 光照与环境 | `CharacterLighting` 与 `StudioLighting` 只有支持事件。查 `ShadingMaskPort.json`、`StudioLightingPort.json` 及实际资源版本。`StudioBackdrop`、`StudioEffects`、`StudioFloor` 分别检查布景、氛围、地面。最后核对 `DisplayPort.json` 里的场景色 63978、Bloom 83354 和调色表 63981。 |

## 只读盘点地图、子网格与材质

`HatsuneMiku.project` 的 `editorStartupMap` 指向 `Scenes/BreathYou.map`，复测莱万汀需显式传 `--map Scenes/Laevatein.map`，无需改启动设置。当前莱万汀地图为 v6，实体在 `persistentLevel.entities[].components`，相机索引在 `persistentLevel.worldSettings.activeCamera`。格式见 `Source/MikuEngine/Source/Engine/Serialization/MapJson.h` 和同目录 `MapFile.cpp`。

```powershell
$project = 'Projects/HatsuneMiku/HatsuneMiku.project'
$content = 'Projects/HatsuneMiku/Content'
$sceneKey = 'Scenes/Laevatein.map'
$body = "$content/Characters/Laevatein"
$extra = "$content/Characters/LaevateinLayers"
$raw = & $uv @py $trace --map "$content/$sceneKey" --model "$body/Laevatein.gltf" --model "$extra/LaevateinLayers.gltf" --model "$extra/EyeShadows.gltf"
if ($LASTEXITCODE -ne 0) { throw 'Map or model inspection failed' }
$projectData = $raw | ConvertFrom-Json
$projectData.scene.declaredCounts
$projectData.models | Select-Object file,sectionCount,slotCount
$projectData.models[0].slots | Where-Object { $_.name -eq 'Face' }
```

当前地图共 22 个实体。6 个静态网格分为主体、附加层、眼影和 3 个布景网格。另有 2 台相机、2 盏方向光、7 盏点光、3 盏聚光灯、1 个世界环境与 1 个后处理体积。`Character key`、`Character surface layers` 和 `Eye shadows` 均挂在主体下。声明数和可见候选数不等于每个像素实际使用的数量。

以下分段和槽位均从 0 开始，按当前模型分别编号。逐个核对节点、primitive 和 `extras.mikuMaterial`，不能将 EID 或源材质索引直接当作运行时槽号。glTF 内材质 URI 相对模型，`.mat` 内 Shader 和贴图路径相对 Content。还要查地图中的实例覆盖。

| 模型 | 分段与实际材质 |
| --- | --- |
| `Laevatein.gltf` | 10 段。第 5 段 Face 对应 626，`Materials/Face.mat` 的 `BaseColorMap` 绑定 `SourceData/texture_77958.dds`。查 `Shaders/Face.hlsl::PSMain` 中的 UV、采样器、偏移与颜色因子。glTF 中的 PNG 只供预览。 |
| `LaevateinLayers.gltf` | 12 段。第 7、8 段分别是 `HairLayerBack` 与 `HairLayerFront`。前层材质的 `renderState.prepass.normalWrite=false`，仍写深度和模板。与颜色阶段的模板、排序、混合分别比对。 |
| `EyeShadows.gltf` | 2 段。`EyeShadow.mat`、`IrisShadow.mat` 共享 `EyeShadow.hlsl`，Mask 分别为 86545、86563，模板参考值 4、20，读取掩码均为 20。分开验证乘色、遮挡与覆盖，不能仅按 Shader 去重。 |

## 分清材质、光照与环境

以下是工程接入位置。先按[逐灯数据与环境输入](replay.md#核对逐灯数据与环境输入)反查源字段，再判断现有计算能否沿用。只开放原帧确有计算依据的参数，记录捕获值、作用和控制位置。编辑器已有的范围与默认值不能当作源帧证据。

- **脸部的两种阴影输入**。`Face.mat` 的 `FaceShadowMap` 是材质贴图 62398，`EvaluateFaceShadow` 按头部基向量和主光方向采样。按 `ShadingMaskPort.json` 查 83916 阴影深度、83441 场景深度、83459 屏幕法线与 83462 投影物遮罩，再查 `CharacterPort.json` 的 83444 屏幕遮罩。当前引擎 `Source/MikuEngine/Shaders/Lighting/Studio/CharacterShadows.hlsl` 写出可见度，项目 `Content/Shaders/Common/Character/CharacterDiffuse.hlsli::GetKeyShadow` 读遮罩 G 通道。核对源事件的直接输入与上游生产者，避免把动态 Shadow Map 固化为贴图。
- **逐灯响应**。`StudioLights.hlsli` 用 `directionalRole` 区分角色主光 1 与环境方向光 2。核对主光父级变换、`shadowProjection.localToClip`、图集区域和偏移。追踪 `Engine/SceneManagement.cpp::CollectLighting` → `Rendering/Renderer/View/ViewUniforms.cpp::BuildViewLights` → 同索引的 `GetSceneLight` 与 `GetLightStyle`。例如 `Portrait point 02` 的 `sourceLength=1`、`sourceRadius≈0.8`，`CharacterLighting.hlsli::GetCharacterLight` 按旋转后的局部 +Z 方向和长度计算线光衰减。逐灯比较量化前的 HDR 增量，独立验证半径在哪些分支起效。
- **环境与显示**。`worldEnvironment` 选用 `Studio`，`lightingDownsample=2`。核对 `worldToReference`、网格遮挡胶囊和 `VisibilityLUT`。曝光、景深和 Bloom 归 `postProcessVolume.settings`，`Materials/PostProcess/DisplayTransform.mat` 在 `ReplacingTonemapper` 阶段执行。`Docs/CharacterRendering.md` 记录 63981 只见 921、937 读取，生成过程未知。现有 `ColorGradingPSMain` 使用拟合系数，不能据此声称还原了原始算法。单独记录该差异，保留源表及采样证据。

## 展示流程后按项接入

向用户展示完整流程图和[编号实施清单](engine.md#物件渲染流程清单)后，再按依赖修改工程。用 `Rendering/Renderer/SceneRenderer.cpp` 与 `Passes/PostProcess/PostProcessing.cpp` 核对实际启用的 Pass。只复测现有地图时无需重新导入、下载 RDC 或启动回放。

- 补证用 `Tools/GraphicsCapture/PortSurfaceShader.py` 和 `PortDepthNormals.py`。前者输出 `*.port.json`，后者输出 `NormalPasses.json`，均为分析工具。对照源模块移植 HLSL，复用现有 Shader 前核实算法、绑定和状态。
- 重建几何时，先核对同帧导出和打包结果。`InstallCapturedMesh.py` 的主体配方为 `$rules/CharacterPort.json`，附加层用独立的 CharacterLayers 导出和 `$rules/CharacterLayersPort.json`。省略 `--reports` 时按已有槽名保留材质引用，更新 glTF、网格缓冲与预览资源。首次导入需用 `--reports` 传入按源绘制核实过的命名材质映射，不能传反射报告。
- 配方相对引用以 `Conversion/` 为基准，工作文件留在项目外的 `Build/` 下。写入前核对目标和已有改动。实际命令见 `Docs/CharacterRendering.md` 的“来源和可复现导入”。用 `Tests/GraphicsCaptureConversionTests.py` 检查工具行为，另做实渲验证。

## 固定视角与比较

当前地图 `Capture view` 索引为 3，垂直视场角约 20°，投影偏移为零。`Full body` 仅用于检视。当前场景使用 FXAA，未启用 TAA。远景景深有独立历史。记录分辨率、帧数、相机、曝光和历史状态。沿用历史对比的第 32 帧作为可复跑示例，另取其他帧检查稳定性。每轮用新目录，`--capture` 输出场景图，`--capture-ui` 会带编辑器界面。

```powershell
$actual = Join-Path $run 'scene.png'
& .\Build\Bin\Dist\MikuEditorLauncher.exe --project $project --map $sceneKey --width 3840 --height 2160 --frames 32 --capture $actual
if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $actual)) { throw 'Scene capture failed' }
$pyImg = @('run','--offline','--no-project','--python','3.12','--with','numpy','--with','pillow','--','python','-X','utf8')
```

**优先比较 UI 前同阶段图像**。旧记录使用 6532 的 EID 937 之后、资源 64011 的 4K 颜色输出。先核对附件、阶段、尺寸与方向，将本轮导出的参考图路径赋给 `$preUi`。分区脚本要求等尺寸的 RGB 或 RGBA 8 位 PNG，忽略 Alpha。只有确认参考图上下颠倒时才加 `--flip-reference-y`，方向一致时两个命令都去掉该选项。自定义 `--roi` 使用翻转后的屏幕坐标，右、下界不计入。

```powershell
& $uv @pyImg Tools/GraphicsCapture/CompareFrames.py $preUi $actual --flip-reference-y --output "$run/pre-ui"
& $uv @pyImg "$skill/scripts/compare_regions.py" $preUi $actual --flip-reference-y --roi 'eyes=1740,590,1980,650' --roi 'head=1590,256,2150,846' --roi 'hem=1415,1820,2151,2160' --roi 'legs=1570,1960,2060,2160' --output "$run/pre-ui-regions.json"
```

**只有归档 Present 时**。`$ref` 指向 `.replayed.png`，无需翻转。两张归档回放图分别按 SHA‑256 选择 9 个矩形区域。确保实际输出与参考帧姿势、机位一致，只比较避开 UI 的区域，标注整图含 UI。区域含局部背景且可重叠，不能汇总成人物总分。若 `actual` 或 `before` 出现归档图警告，不得视为实渲成绩。

```powershell
& $uv @pyImg Tools/GraphicsCapture/CompareFrames.py $ref $actual --output "$run/present"
& $uv @pyImg "$skill/scripts/compare_regions.py" $ref $actual --output "$run/present-regions.json"
```

查看 `comparison.json`、`difference-times-four.png`、`comparison.jpg` 与分区报告。用 `--before $before` 指定同条件改动前实渲图。`maeDelta` 为改后减改前，`biasRGB` 为渲染减参考的通道均值，`p95MaxChannelError` 为每像素最大通道绝对误差的第 95 百分位。单查两侧发梢可用 `--roi 'leftTips=1570,590,1750,865' --roi 'rightTips=1985,590,2140,865'` 替换预设。

脸部仍有差异时，从 626 的脸颊内点依次对照底色、法线、主光、局部光累加和显示变换前的 HDR。若存在 `Build/Evidence/Endfield/FaceDiagnostics/SourceOriginalPrimaryTrace.json` 等旧记录，先核对源哈希与取样条件，缺失时重新采样。历史 RTX 4080 结果及旧版 `92c8025` 的 `--scene` 对比单独列出，不作本轮成绩或验收线。
