# RenderDocBread 截帧、分析与 Skill 索引

| 想做什么 | 从这里开始 |
| --- | --- |
| 抓一帧 MikuEditor 的 D3D12 画面 | [连接编辑器并保存 RDC](#连接编辑器并保存-rdc) |
| 已有 `.rdc`，想查某个像素、Draw 或 Shader | [Bread 窗口和工具](#从像素查到着色器) · [引擎里的分析 Skill](../.agents/skills/miku-renderdoc-bread/SKILL.md) |
| 批量盘点绘制，导出莱万汀的网格、贴图和绑定 | [离线脚本与 Vulkan 示例](GraphicsCapture.md#离线工具用法) · [两条导出路径](#两条导出路径) |
| 把效果接到 Miku 的地图、材质和灯光 | [截帧复刻 Skill](../.agents/skills/miku-frame-match/SKILL.md) · [角色渲染实现](CharacterRendering.md) |
| 查客户端原始骨架、动作和材质实例 | [《白银之城》资源获取与核对](../Tools/CharacterResources/SilverPalace.md) |

本文对应 **[RenderDocBread v1.46.145](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/README.md)**，源码提交 `d147cc2`。下方上游链接固定到这个版本。本地从 `ThirdParty/RenderDocBread/` 查阅同名文件，缺少源码时在引擎仓库根目录运行 `git submodule update --init -- ThirdParty/RenderDocBread`。构建时[安装脚本](../Tools/Setup/SetupRenderDocBread.ps1)另行校验并解压便携包到 `Build/Bin/<配置>/Tools/RenderDocBread/`。

## 连接编辑器并保存 RDC

在仓库根目录启动已构建的 Dist 编辑器。

```powershell
.\Build\Bin\Dist\MikuEditorLauncher.exe --renderdoc --project .\Projects\HatsuneMiku\HatsuneMiku.project
```

1. 打开目标地图，点击 **Attach to Editor**（窄窗口显示 **Attach**）。[捕获插件](../Source/MikuEditor/Plugins/DevelopmentTools/RenderDocBread/Source/RenderDocBreadPlugin.cpp)在创建设备前加载随包 DLL，并关闭画面上的捕获提示。以连接页状态判断是否就绪。
2. 在[连接页](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/docs/window/capture_connection.rst)点 **立即捕获帧**。双击记录可以检查画面。要保留原始数据，在 **已收集的捕获** 中右键将记录另存为 `.rdc`。
3. 记录地图、相机、分辨率和目标区域。用 `Get-FileHash -Algorithm SHA256 -LiteralPath $rdc` 核对文件，其中 `$rdc` 为保存路径。比较两帧时分别记录事件号（EID）和资源 ID。

已有文件可直接通过 **Launch RenderDoc Standalone**（**Launch**）打开工具。普通启动的编辑器不会主动加载捕获 DLL，连接按钮提示禁用时需用 `--renderdoc` 重新启动。`--capture` 和 `--capture-ui` 只保存截图。若提示其他 RenderDoc 运行库已加载，检查启动方式和 DLL 来源。

## 从像素查到着色器

以“这道描边来自哪次绘制”为例，在纹理查看器选中最终颜色附件，记录像素位置。支持[像素历史](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/docs/how/how_inspect_pixel.rst)时先找改写该像素的事件。若结果指向全屏合成，继续检查它读取的颜色、深度或遮罩纹理，沿上游查到实际生成轮廓的绘制。

| 核对内容 | 窗口和文档 | 当前 Host 的查询示例 |
| --- | --- | --- |
| 当前捕获、帧和选中的事件 | [多帧项目](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/replaylab/mcp_host/docs/REPLAY_PROJECTS.md) | `get_capture_status()`、`get_current_renderdoc_context()`、`get_frame_summary()` |
| 哪次绘制改变了像素 | [事件浏览器](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/docs/window/event_browser.rst) · [纹理查看器](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/docs/window/texture_viewer.rst) | `get_draw_calls()`、`pixel_history(resource_id, x, y, event_id)` |
| 网格、实例和深度测试 | [网格查看器](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/docs/window/mesh_viewer.rst) · [管线状态](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/docs/window/pipeline_state.rst) | `inspect_event(event_id)`、`get_pipeline_state(event_id)` |
| 哪个阶段读取了哪张贴图 | [调试 Shader](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/docs/how/how_debug_shader.rst) · [查看缓冲区](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/docs/window/buffer_viewer.rst) | `inspect_shader(event_id, stage="fragment")`、`get_bound_textures(event_id, stage="fragment")` |

表中是工具签名，供已连接 Bread 的会话查阅。可用工具以当前会话返回的列表和参数为准。[中文 MCP 说明](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/replaylab/mcp_host/README_CN.md)中有旧示例，实际注册见 [server.py](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/replaylab/mcp_host/src/server.py)。例如打开指定文件用 `open_capture(capture_path)`，传绝对路径。检查当前帧时直接查询，避免重载打断正在进行的分析。

## Skill 分工

在 MIKUEngine 仓库里按目标选择一个入口。

- **`$miku-renderdoc-bread`**　“检查当前截帧这条描边的绘制、深度状态和输入，先不改 Shader。”也适合排查捕获连接、回放环境和工具参数。
- **`$miku-frame-match`**　“把这组绘制接入 Miku 的地图，核对 Mesh Section、材质槽和灯光，再和原帧对比。”需要原始证据时沿用同一份 RDC 和选择文件。

### Bread AI 的五个内置 Skill

源码在 `ThirdParty/RenderDocBread/.agents/skills/`，便携包中可查 `replaylab/skills/`。有 Bread AI 工具时可按 [Skill 说明](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/.agents/skills/README.md)调用 `load_bread_skill(skill_id="renderdoc-explain-event")`。不确定参数时用 `list_bread_capabilities(tool="inspect_event")` 查本次可用的签名。普通仓库会话也能直接读源码文档。

| Skill | 适用问题 | 按需查阅 |
| --- | --- | --- |
| [replaylab-core](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/.agents/skills/replaylab-core/SKILL.md) | 怎样确认当前帧、绑定、原始字节和操作结果 | [缺失能力与恢复](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/.agents/skills/replaylab-core/references/capability-recovery.md) |
| [renderdoc-explain-event](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/.agents/skills/renderdoc-explain-event/SKILL.md) | 这个 EID 做了什么，前后 Pass 如何传递数据 | [整帧流程](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/.agents/skills/renderdoc-explain-event/references/frame-rendering-flow.md) · [算法分析](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/.agents/skills/renderdoc-explain-event/references/algorithm-investigation.md) |
| [renderdoc-shader-workbench](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/.agents/skills/renderdoc-shader-workbench/SKILL.md) | 怎样核实反编译结果、整理源码和验证回放替换 | [Shader 工具链](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/replaylab/mcp_host/docs/SHADER_TOOLCHAINS.md) · [工作区](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/replaylab/mcp_host/docs/SHADER_WORKSPACE.md) · [D3D 材质参数会话](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/replaylab/mcp_host/docs/MATERIAL_SESSIONS.md) |
| [renderdoc-resource-export](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/.agents/skills/renderdoc-resource-export/SKILL.md) | 怎样选择 Draw、确认顶点通道并验证导出包 | [顶点属性](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/.agents/skills/renderdoc-resource-export/references/vertex-channels.md) · [打包与验证](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/.agents/skills/renderdoc-resource-export/references/package-and-validation.md) |
| [renderdoc-unpacked-asset-intelligence](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/.agents/skills/renderdoc-unpacked-asset-intelligence/SKILL.md) | 怎样在已有项目资产中查模型、材质引用和骨架 | [资产索引和关联](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/replaylab/docs/UNPACKED_ASSET_INTELLIGENCE.md) · [UEX 与 Blender](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/.agents/skills/renderdoc-unpacked-asset-intelligence/references/uex-blender-delivery.md) |

本次 Dist 便携包的 `replaylab/tools/capabilities/custom-skills/` 另有 `renderdoc-analyzer`（离线批处理）、`replaylab-debugger`（已连接的回放）、`uex-export-asset-report`（资产统计）和 `uex-export-blender`（骨骼网格交付）。这些随包补充工具的可用性取决于宿主及项目配置。连接方式见 [Bread AI 配置](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/replaylab/README.md)，宿主与桥接职责见 [架构说明](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/replaylab/ARCHITECTURE.md)。

## 两条导出路径

| | Bread 内置导出 | MIKUEngine 离线工具 |
| --- | --- | --- |
| 入口 | [资源导出工具链](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/replaylab/docs/RESOURCE_EXPORT_TOOLCHAIN.md) | [Run.ps1](../Tools/GraphicsCapture/Run.ps1) 和 [选择文件模板](../Tools/GraphicsCapture/selection.example.json) |
| 网格 | [按实例读取 VS 输入](https://github.com/Straw1997/renderdocBread/blob/v1.46.145/replaylab/renderdoc_mcp_bridge/resource_export.py)，核对输入流和实例范围 | [导出器](../Tools/GraphicsCapture/ExportResources.py)取单实例 VS 输出，得到捕获时的静态姿势 |
| 结果 | 资源证据包和 glTF。按目标检查导出结果和实际验证记录 | [打包脚本](../Tools/GraphicsCapture/BuildMeshPackage.py)借用子模块转换器生成 glTF 和 GLB，离线运行无需连接 Bread AI |

**D3D12 截帧**可先离线用 `Inspect` 和 `Probe` 核对绘制与顶点输出。引擎的 `Package` 依赖目前只为 Vulkan 写出的 `rasterizer` 和 `colorBlend[0]`，`Catalog` 的 Shader 格式检查只覆盖 `.spv`。因此无法直接套用下面的 Vulkan 流程生成 GLB。需要常规网格输入时，在连接 Bread 的会话里用 `get_resource_export_capabilities()` 和 `inspect_resource_export(event_id, instance=0, view=0)` 先查目标绘制能否导出 glTF。这个入口不提供原始骨架或动画。

**Vulkan 样例**可从[莱万汀归档](../Captures/Endfield/20261207/README.md)复查。第 6532 帧的 EID 741 在主体选择中是辅助绘制，在附加层选择中是 `HairLayerBack`。这是同一次绘制的两种用途。以下 PowerShell 只读两份选择文件，无需 Python 或 GPU。

```powershell
$selections = "Captures/Endfield/20261207/Selections"
$body = Get-Content "$selections/Laevatein/selection.json" -Raw -Encoding UTF8 | ConvertFrom-Json
$layers = Get-Content "$selections/CharacterLayers/selection.json" -Raw -Encoding UTF8 | ConvertFrom-Json
if (!$body.captureSha256 -or $body.captureSha256 -ne $layers.captureSha256) { throw "Capture mismatch" }
$body.supportEvents -contains 741
$layers.draws | Where-Object { $_.event -eq 741 } | Select-Object event, name
```

预期先输出 `True`，再列出 `741 HairLayerBack`。批量检查可用 [trace_target.py 合并同帧事件](../.agents/skills/miku-frame-match/references/replay.md#整理同帧事件证据)。要确认该层为什么可见，继续核对 [EID 641 与 741 的几何和深度测试](../.agents/skills/miku-frame-match/references/laevatein.md#选取绘制并追踪依赖)、[后发层的位置变换](CharacterRendering.md#命名网格输入)和同帧实际附件。
