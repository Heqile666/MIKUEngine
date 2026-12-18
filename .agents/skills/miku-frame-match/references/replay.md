# 目标选择、资源提取和绘制分析

从仓库根目录操作。给定 RDC 和目标后先建立目标事件集。用户指定的帧优先，其次看归档 `manifest.json` 的 `primaryCapture`。用 [check_archive.py](../scripts/check_archive.py) 核对归档、LFS 指针、选择文件和转换配方的来源。不同帧的 EID、资源 ID、姿态和常量分开管理。以下命令沿用同一组变量。导出、打包、临时报告和备份都放在含 `.project` 文件的项目目录外。

## 定位目标并提取

需要连接编辑器、查看当前回放或选择 Bread 内置导出时，查[工具与 Skill 索引](../../../../Docs/RenderDocBread.md)。下文使用 Miku 的离线脚本。`Package` 读取 `rasterizer` 和 `colorBlend[0]`，当前只在 Vulkan 路径写出这些状态。D3D12 或无颜色附件的绘制须另查对应状态，`Catalog` 对 `.spv` 的检查也不覆盖 DXIL 和 DXBC。

`Tools/GraphicsCapture/Run.ps1` 的 `Inspect`、`Probe`、`Export`、`Verify` 使用仓库配套的 RenderDocBread v1.46.145、同版 DLL 和 `pymodules/renderdoc.pyd`。该绑定需要 Python 3.6 x64。脚本默认查 `py -3.6` 和 `Build/Bin/Dist/Tools/RenderDocBread`，也可传 `-PythonPath`、`-ToolRoot`。分析既有截帧无需启动游戏。

```powershell
# $rdc 是目标捕获。$run 和 $export 分别指向本次新建的证据与导出目录
$tool = '.\Tools\GraphicsCapture\Run.ps1'
& $tool -Action Inspect -Capture $rdc -OutputDirectory "$run/Inventory"
if ($LASTEXITCODE -ne 0) { throw 'Inspect failed' }
```

1. 从主体内点、轮廓边缘和特效覆盖区分别取样。若 Present 混入 UI，退到合成前。借助像素历史（可用时）、分事件回放、Mesh Viewer 与 `inventory.json` 定位真正改变目标像素的绘制。全屏合成仅是入口。由输出附件反查上游，核对顶点位置、变换、材质、实例 ID 和可见区域。一个实例批次里可有多个物体。
2. 区分生成主体几何的事件、对同一几何重复绘制的预通道与阴影、另有几何的透明附加层、仅被取样的场景资源。分别记录它们对目标的贡献。批次共享材质或 VB 时不可据此将整个批次都导入。
3. **导出前检查实例和几何来源**。`draws` 只支持单实例 VS/PS 网格。`ExportResources.py::save_posed_mesh` 读取 Post-VS 实例 0，`save_inputs` 按顶点范围读流。遇到多实例、逐实例流或 GPU 生成几何时，用回放 API 按实例、起始偏移、步进、索引范围和对应事件另取数据，必要时扩展离线导出器。不要强改实例数。`supportEvents` 仅保留绘制证据，Dispatch 和间接参数需另查。

对适用的绘制先用 `Probe` 核对常量、VS 输出语义和坐标系。`$events` 是逗号分隔的候选绘制 EID。

```powershell
& $tool -Action Probe -Capture $rdc -Events $events -OutputDirectory $run
if ($LASTEXITCODE -ne 0) { throw 'Probe failed' }
```

据此从 `Tools/GraphicsCapture/selection.example.json` 准备 `selection.json`，填写真实 `captureSha256`、`draws`、属性映射和 `supportEvents`。已有同帧选择文件先复核覆盖范围。将 `$selection` 设为已核对的文件路径，再导出。

```powershell
& $tool -Action Export -Capture $rdc -SelectionFile $selection -OutputDirectory $export
if ($LASTEXITCODE -ne 0) { throw 'Export failed' }
```

- 对照导出 `manifest.json` 的 `status`、源哈希、帧号和错误。检查 `Meshes/EID_*`、`Bindings/EID_*/bindings.json` 中原始索引、各顶点流、实例变换与实际采样范围。Post-VS 的裁剪坐标需正确逆投影，避免重复蒙皮、重复应用世界变换或将同一部件重复装配。
- 对齐 `Shaders/`、`Buffers/`、`Textures/` 和绑定记录中的 stage、set、binding、数组下标、格式、mip、slice、偏移、长度、采样器。查看 DDS 保留的格式和各级数据。对首级字节不符的资源核对另存的原始 mip。
- 有模型时按需在同一 `$export` 运行 `-Action Package` 和 `-Action Catalog`，检查 `MeshPackage.json`、`ExportVerification.json`。两者直接调用 `py -3.12`，忽略 `-PythonPath`。没有 `py` 启动器时可用 3.12 调用 `Tools/GraphicsCapture/BuildMeshPackage.py $export --bread-source ThirdParty/RenderDocBread` 或 `Tools/GraphicsCapture/CreateCatalog.py $export`。打包需要对应子模块，目录校验需要 NumPy 和 Pillow。glTF/GLB 仅用于先检查几何与基础贴图。
- `Verify` 只回放最终呈现图。若要无 UI 参考或线性 HDR，用目标事件后的真实附件，记录 EID、资源、格式、方向和子资源。缺回放条件时只使用能核实来自同一截帧的导出做静态分析，配方仅供定位，显式保留待回放项。

## 整理同帧事件证据

[trace_target.py](../scripts/trace_target.py) 只读合并同帧选择与 Inspect 清单。`$python` 指向 Python 3.12，`$skill` 为仓库内的技能目录。支持连续传入多份选择，同一 EID 只计一次并保留全部用途。输出文件须为新路径。

```powershell
$skill = '.agents/skills/miku-frame-match'
& $python "$skill/scripts/trace_target.py" $selection --inventory "$run/Inventory/inventory.json" --output "$run/target.json"
if ($LASTEXITCODE -ne 0) { throw 'Target inspection failed' }
```

缺少 Inspect 时可省略 `--inventory` 做选择统计，保留待查项。工程盘点时可附加 `--map` 和多个 `--model`，也可不带选择文件单独盘点工程。`--inventory` 仍需同帧选择文件。组件统计的范围见[工程盘点](engine.md#盘点工程组件)。

- `boundResources` 列出已绑定资源。先用 `action.attributes` 的 `used`、`perInstance` 和 `slot` 排除未用的顶点流，对照命令确认是否使用索引缓冲。`lastCandidate` 只是消费前最近一次同资源 ID 的颜色、深度或读写绑定。深度可能只读，UAV 也可能未写，子资源可能不重叠。核对回放中的资源使用记录（如 `GetUsage`）、写掩码和实际结果，按 mip、slice 或缓冲范围追溯有效生产者。
- `Inspect` 主要覆盖 Draw 与 Dispatch，拷贝、清除、Resolve、CPU 上传、历史与别名可能不在清单中。拷贝继续追源，读取历史则确定上帧生产和失效条件。当前帧没有发现写入时标记待取证。其他帧和配方仅帮助定位，不能填补目标帧的算法和参数。
- `ExportResources.py` 用描述符 set 和纹理创建标志分目录，同一纹理通常只在首个选中使用事件保存。若后续被覆写，按版本和消费时刻补取。区分美术法线贴图与实时屏幕法线、手绘阴影遮罩与动态 Shadow Map。记录源帧的实时生产者。

## 建立子网格与绘制对应表

先按部件和源绘制填前三列。到工程盘点阶段补齐模型和材质，再在实渲时核对最后一列。每一行代表某部件的一次用途，重复绘制用相同的几何标识关联。

| 部件与用途 | 源几何和实例 | 源事件和绑定 | 引擎中的子网格 | 材质与实际覆盖 | 验证结果 |
| --- | --- | --- | --- | --- | --- |
| 头发、皮肤、服装等，标明主体或附加层 | VB/IB、索引起点与数量、基址、实例、姿势 | EID、Pass、Shader、贴图与常量 | 模型、节点、Mesh、primitive、Section | 槽名、`.mat`、`slotOverrides`、最终 Shader | 引擎 EID、轮廓、深度与代表像素 |

- **识别几何**。先在 Mesh Viewer 分别核对索引范围、顶点布局、变换和姿势。相同 VB/IB 可容纳多个范围，不同绘制也可能复用同一范围。再用像素历史、UV、覆盖区域和绘制状态区分主体、阴影、描边、双面透明层。若只能确认一批几何，保留原资产边界未知这一结论。
- **盘点工程**。下例只读取已有模型和地图。把 `$map` 和 `$model` 设为实际路径，多个模型可重复传 `--model`。Content 目录名称自定义时传 `--content-root`。

```powershell
& $python "$skill/scripts/trace_target.py" --map $map --model $model --output "$run/geometry.json"
if ($LASTEXITCODE -ne 0) { throw 'Geometry inspection failed' }
$report = Get-Content -LiteralPath "$run/geometry.json" -Encoding UTF8 -Raw | ConvertFrom-Json
$report.models[0].sections
$report.models[0].slots
$report.models[0].instances
```

- **核实实际绑定**。`--model` 按 glTF/GLB 节点和三角形类 primitive 列出候选 Section。它不解码顶点和索引，全部退化的几何可能被导入器剔除。用导入结果确认编号。按 `sections[].slot` 找到 `slots[]` 中的默认槽和原始 `materialIndex`。同时传入 v6/v7 地图时，`instances[].bindings` 按实体的 `sectionIndex`、槽名和覆盖字段列出请求的材质、Shader 和参数来源。切换 Shader 后不沿用另一程序的默认参数。共享槽会影响多个 Section。实际加载、描边筛选、剔除和绘制仍需现场核对。

## 对每组事件判断提交方式

| 证据 | 可以得出的结论 | 还需查什么 |
| --- | --- | --- |
| `vkCmdDraw`、`vkCmdDrawIndexed`、`DrawInstanced`、`DrawIndexedInstanced` | 直接提交。另记索引、实例数、起始实例和顶点范围 | 是否在 Shader 内用实例 ID 索引 GPU 产生的可见列表 |
| `vkCmdDraw*Indirect*`、`ExecuteIndirect` 或 Indirect 标记 | 通过间接参数提交 | 查父命令、子绘制、参数与计数缓冲、偏移、步长及参数来源。CPU 填写的固定参数也可用于间接命令 |
| GPU 剔除或排序 → 写入可见列表、计数或参数 → 对应绘制读取 | 可确认这部分由 GPU 驱动 | 逐实例核对同一缓冲区间和消费顺序，说明哪些分组、剔除或提交仍由 CPU 负责 |
| 只有实例数、骨骼计算、附近的 Dispatch 或导出后的静态模型 | 尚不能判定源端是否 GPU 驱动 | 补查事件树、结构化 API 参数及前后数据。证据不足时记录未知 |

## 逐项确认 Shader 输入

1. **定位读取位置**。在消费 EID 打开 Pipeline State，逐阶段对照反射、Shader 源码或反汇编。沿目标输出回查实际使用的顶点属性、插值量、系统值、常量、缓冲、纹理和采样器。插值量继续追到上一阶段的写出。遇到分支、动态索引或 Bindless，尽量调试目标顶点、像素或线程，核实实际分支和数组下标。区分仅声明、已绑定和已证实读取。
2. **解码并解释数据**。对照 `Probe/EID_*/pipeline.json`、同目录 `*_cb*.json` 和 `Bindings/EID_*/bindings.json` 的 `decodedPath`。按阶段、set/space、binding/寄存器和数组下标定位资源。缓冲核对偏移、步长、类型和取值，贴图核对 mip、切片、通道和采样方式。结合运算确认用途，例如位置差参与距离衰减、光色乘强度、投影深度与阴影深度比较。`Probe` 只解码 VS/PS 常量，其他阶段及未导出的推送常量用 RenderDoc 或回放 API 补查。
3. **追到直接来源**。按上述资源使用记录核对相同范围的有效写入。若由另一个 Pass 生成，记录生产 EID、输出附件和读取它的指令，再追该 Pass 依赖的输入。若只见 CPU 上传，记录上传内容和可证实的语义。把源帧事实与引擎接入方案分栏，不能从一次上传推定原项目的组件类型。未能确认的字段逐项注明缺少的证据。

## 记录算法与 Shader 来源

为每项效果记录 `源帧 SHA-256 / Pass 与 EID / 阶段、入口及模块哈希 / 关键指令或固定功能状态 / 绑定与常量 / 源帧中间结果 / 未确认项`。共享模块可只登记一次，各事件分别保留所用变体、参数和状态。工程盘点时将这些记录关联到[同一份实施清单](engine.md#物件渲染流程清单)。

- 保留捕获模块原始字节、反射和反汇编，核实绑定的入口、特化常量与实际分支。缺少原始源码时，从 SPIR-V、DXBC、DXIL 等实际捕获的程序还原计算。标明翻译或反编译所得的 HLSL，不能声称取得了原始源码。工具未导出的阶段需回到相应 EID 提取。
- 沿输出回查采样坐标、通道、过滤、运算顺序、精度和写出方式。深度模板、混合、Resolve 等固定功能记录对应事件、附件和 API 状态，无需为它们编造 Shader。对照中间附件与代表像素核验，不能仅靠最终图相似判定算法一致。
- 例如，若只看到已上传的 LUT，可以核实并复用其内容及采样逻辑。缺少生成过程就将生成算法列为未知。若只看到 CPU 上传的结果或跨帧历史，同样要区分已取得的数据和未捕获的生成逻辑。

## 双向追踪 Pass 依赖

对主体内点、轮廓边缘、部件交叠区分别选取代表像素。用 Event Browser 的事件层级、Marker、附件切换和绘制目的划分 Pass。缺少标记时按用途命名并注明推断，保留关键 EID。一个 Pass 可包含多个部件，同一部件也可跨多个 Pass。

沿用[同帧事件证据](#整理同帧事件证据)的变量。`--pass-event` 必须同时传入同帧 `--inventory`。`$eid` 为已定位的 Draw 或 Dispatch。沿途遇到选择表外的事件，也可直接换成它的 EID 继续查。

```powershell
& $python "$skill/scripts/trace_target.py" $selection --inventory "$run/Inventory/inventory.json" --pass-event $eid --output "$run/pass-$eid.json"
if ($LASTEXITCODE -ne 0) { throw 'Pass event inspection failed' }
$trace = (Get-Content "$run/pass-$eid.json" -Raw -Encoding UTF8 | ConvertFrom-Json).passCandidates
$trace.before
$trace.anchor
$trace.after
```

`before` 列出较早的颜色、深度或读写绑定与目标绑定重合的事件。`after` 列出后来绑定过目标颜色、深度或读写资源的事件。`parents` 保留事件分组，`bindings` 标明匹配的资源 ID 和绑定用途。每次只查直接重合的资源，结果包含共用附件的无关绘制。空结果也可能源于 Inspect 未覆盖的事件。

1. **向前**。按目标实际读取的字段、纹理和附件逐项检查生产事件。补查 Copy、Resolve、Clear、历史输入和队列同步。检查深度与模板测试、加载已有附件及目标色混合，即使 Shader 没有显式采样也可能依赖前序绘制。
2. **向后**。从目标写出的每个有效范围开始，按事件检查后续采样、测试、混合、拷贝和合成。沿每个消费者的新输出继续追。完全清除或覆盖时终止该版本的这一条路径，局部覆盖保留未覆盖区域。区分参与最终显示、写入下一帧历史和中途被丢弃的输出。
3. **验证并画图**。对照 `GetUsage`、像素历史（可用时）、事件前后附件及深度模板值，验证同一子资源和像素范围是否影响目标物件。屏幕坐标随视口、降采样和时域重投影换算。按真实分支画到 UI 合成前的目标画面，注明最终 Present 事件。共享节点只画一次，历史边标明帧号，未证实的边用虚线并写明缺失证据。

例如，一个角色可能用预通道写入的深度和法线生成屏幕阴影遮罩，遮罩还依赖阴影 Pass 的 Shadow Map。主体着色读遮罩后写入场景色，后续透明层通过混合继续修改场景色。逐条验证这些关系，避免把时间上连续的事件都连成依赖。

发现新事件时更新同帧事件集。能由导出器处理的绘制补入选择文件并在新目录补导出，其他事件保留回放记录。对新增事件继续检查提交、输入和输出，直至追到可核实的来源与去向。仍缺证的依赖保留在图上。

## 核对逐灯数据与环境输入

从目标部件实际使用的光照结果回查。若表面 Shader 读取的是光照累积或阴影遮罩，沿生产事件继续追到逐灯计算。检查当前像素或分簇使用的索引、有效灯数及缓冲字段，合并同一灯在多个部件和 Pass 的引用。

- **逐灯记录**。逐盏填写 `源 EID 与索引 / 类型与作用对象 / 坐标空间与变换 / 颜色与强度 / 半径、长度或锥角 / 范围与衰减 / 投影矩阵、图集区域及遮罩 / 证据与未知项`。核对方向符号、相机相对坐标和光色是否已乘强度。角色主光、环境方向光与主要投影光分别取证，允许同一盏灯兼任。
- **环境与显示**。分别定位材质采样、直接光、环境贡献及显示变换的输入和计算位置。记录环境贴图或缓冲、变换、曝光和调色等实际读值。源美术贴图中已有的手绘明暗保留原样，禁止把运行时光照或环境结果重新烘进材质。
- **保留可核实的边界**。如果只能看到合成后的光色或光照纹理，保留原始数值和使用方式，将缺少的逐灯参数或生成过程列为待取证。不要从灯光数组容量、像素亮度或旧场景反推布光。

## 把离线结果接入项目

`Tools/GraphicsCapture/ConversionFiles.py` 负责路径和配方检查。`sourceSpace`、`transform` 和 `surfaceRecipe` 相对当前转换配方解析。先核对导出清单的 `captureSha256` 与坐标规则的 `sourceCaptureSha256`。场景、灯光和材质实例设置留在 Map。

1. **取证期间只生成报告**。`PortSurfaceShader.py` 输出 `.port.json` 分析报告，`PortDepthNormals.py` 生成 `NormalPasses.json`。结合源模块及反汇编核对各输入，不能把报告直接作为可安装的材质或 Shader。
2. **展示流程后再写入项目**。按[引擎接口](engine.md#纯-shader-的移植路径)等价移植源算法。首次安装时，为各个绘制准备对应同帧 EID 的材质映射，明确 Surface HLSL、具名参数、UV 和附加属性。`InstallCapturedMesh.py --reports` 使用这些映射，其中 Shader 和贴图相对模型目录，`.mat` 内引用转为 Content 资源键。动态附件通过运行时绑定。
3. **区分首次安装与几何更新**。`$export` 必须是已打包且含 `Meshes/Character.gltf` 和 `Character.bin` 的目录，`$project` 是 `.project` 文件，`$recipe` 是与模型匹配的转换配方。已有模型只更新几何和预览贴图时，省略 `--reports`，按槽名保留已编写的材质。首次安装或重建材质才在命令末尾加 `--reports $mapping1 $mapping2` 等实际路径。

```powershell
& $python Tools/GraphicsCapture/InstallCapturedMesh.py $export $project --recipe $recipe
if ($LASTEXITCODE -ne 0) { throw 'Mesh installation failed' }
```

安装后再次盘点模型和地图，核查材质槽名、共享范围、UV 和骨架绑定。按清单回填差异。当前工具处理 glTF 导出包，不能从固定姿势生成未捕获的骨架或动画。
