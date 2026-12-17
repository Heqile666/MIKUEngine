# MIKUEngine

MIKUEngine 是一个 C++17 / Direct3D 12 渲染引擎。编辑器打开独立的 `.project` 内容项目，导入静态网格及带蒙皮的 glTF/GLB，在可停靠的窗口中浏览资源、编辑实体并保存场景。仓库附带的初音未来项目位于 [Projects/HatsuneMiku](Projects/HatsuneMiku/HatsuneMiku.project)。

[工程架构](Docs/Architecture.md) 介绍模块入口、目录职责和渲染流程。[历史交接记录](Docs/History/DevelopmentHandoff-2026-12-09.md) 保留当时的验证范围。莱万汀研究场景的原始截帧在 [Captures/Endfield/20261207](Captures/Endfield/20261207/README.md)。RDC 和研究资源的二进制文件通过 Git LFS 保存。

**示例模型署名**　Breath You 模型由 Sour暄制作，服装设计为しらこむぎ，角色初音未来属于 Crypton Future Media, INC.。模型用于非商业展示，项目随附原作者 ReadMe、参考姿势与蒙皮转换说明。[模型署名与规约](Projects/HatsuneMiku/Content/Characters/BreathYou/MODEL-NOTICE.md)

**编辑器图标署名**　图标采用 KEI 绘制的 2007 年初音未来官方方形头像，权利归 Crypton Future Media, INC.，按 CC BY-NC 3.0 用于非商业项目。源码资源和编辑器发行目录均附带来源、署名和许可说明。[图标使用规约](Source/MikuEditorLauncher/Resources/NOTICE.md)

## 构建和启动

在 Windows x64 上安装 Git 和 Visual Studio 2022（或 Build Tools 2022）。在 Visual Studio Installer 中选择 **使用 C++ 的桌面开发**，并勾选 **MSVC v143 x64/x86 构建工具**及 Windows SDK。构建脚本下载并校验固定版本的 DXC 1.9.2609，构建 Shader 与编辑器导入 Shader 使用同一套编译器。运行编辑器还需要 GPU 和驱动支持 Shader Model 6.6、Resource Binding Tier 3 和 Enhanced Barriers。

**首次构建**可从普通 PowerShell 执行以下命令。已有本地仓库时，在仓库根目录直接运行最后一行。

```powershell
git clone https://github.com/Heqile666/MIKUEngine.git
cd MIKUEngine
.\Build.bat
```

脚本自动准备 Git 子模块和 DirectX 12 Agility SDK，用仓库随附的 Premake 生成 `MIKUEngine.sln`，再调用 MSBuild 编译 **Dist / x64** 的编辑器及其依赖。首次构建会从 GitHub 下载 RenderDocBread 的 Windows x64 完整便携包（约 840 MiB），校验 SHA-256 后缓存到 `Build/Dependencies/`。首次恢复依赖需要访问 GitHub 和 NuGet。

| 要做的事 | 在仓库根目录运行 |
| --- | --- |
| 构建并打开项目浏览器 | `.\Build.bat -Run` |
| 构建 Debug 或 Release | `.\Build.bat -Configuration Debug` 或 `.\Build.bat -Configuration Release` |
| 生成 Visual Studio 解决方案 | `.\Build.bat -GenerateOnly` 或 `.\GenerateProjects.bat` |
| 一并编译所有测试程序 | `.\Build.bat -WithTests` |
| 用已构建的 Dist 编辑器直接打开初音示例 | `.\Build\Bin\Dist\MikuEditorLauncher.exe --project .\Projects\HatsuneMiku\HatsuneMiku.project` |

Debug 构建会把仓库提供的 `glfw3.dll` 放在可执行文件旁，Release 和 Dist 继续静态链接 GLFW。使用 Visual Studio 调试时，打开生成的 `MIKUEngine.sln`，切到 **Debug / x64**，选择启动项目 **MikuEditorLauncher** 并按 F5。新增源码或修改 Premake 配置后，再运行构建脚本即可更新工程。

**RenderDocBread**　普通启动不加载抓帧 DLL。需要抓帧时，用 `Build/Bin/Dist/MikuEditorLauncher.exe --renderdoc --project Projects/HatsuneMiku/HatsuneMiku.project` 显式开启捕获模式，再点击顶部的 **Attach to Editor** 连接当前编辑器；再次点击会唤起已连接的窗口。在连接页抓取一帧，双击记录可检查 D3D12 绘制和纹理。**Launch RenderDoc Standalone** 只单独启动工具，不向当前编辑器加载抓帧 DLL。窄窗口下两个按钮分别显示为 **Attach** 和 **Launch**。插件位于 `Source/MikuEditor/Plugins/DevelopmentTools/RenderDocBread/Source/`。第三方源码和便携包固定为同一版本 v1.46.145。[源码子模块](ThirdParty/RenderDocBread) · [作者的使用教程](https://zhuanlan.zhihu.com/p/2098534987763131428)

**离线截帧与资源提取**　`Tools/GraphicsCapture/Run.ps1` 提供回放校验、绘制盘点、资源导出和 glTF/GLB 打包。长期保留的原始 `.rdc`、参考图和哈希清单位于 `Captures/`，通过 Git LFS 上传；分析记录放在 `Build/Evidence/`，可再生成的导出包放在 `Build/Exports/`，仍不提交这些中间文件。克隆后运行 `git lfs install` 和 `git lfs pull` 下载完整捕获及项目资源；仅运行研究场景可用 `git lfs pull --include="Projects/HatsuneMiku/Content/**"`。[截帧流程、目录和命令](Docs/GraphicsCapture.md)

**可选的 VMD 导入器**用于把 MMD 动作烘焙成 `.anim`。仓库中的示例动作已烘焙好，可以直接播放。要导入自己的 VMD，另装 CMake 3.24 或更高版本，运行 `powershell -ExecutionPolicy Bypass -File Tools/MmdMotion/Build.ps1`，再运行 `.\Build.bat`，即可将导入器及其许可放入编辑器输出目录。[MMD 导入器说明](Tools/MmdMotion/README.md)

**从开始菜单启动**　在工作区编译 Dist 配置后运行 `pwsh -File Tools/Packaging/InstallEditor.ps1`，然后从 Windows 开始菜单打开 **MikuEditor**。安装位置在当前用户的 `%LOCALAPPDATA%\Programs\MIKUEngine`。更新引擎后再次运行同一条安装命令。项目仍在各自的项目目录中编辑。

**签署发布版本**　有发布证书时，先运行 `pwsh -File Tools/Packaging/SignEditor.ps1 -Configuration Dist -CertificateThumbprint $thumbprint -TimestampUrl $timestampUrl`，再安装或打包。`$thumbprint` 是当前用户个人证书库里的代码签名证书指纹，`$timestampUrl` 是发布方使用的 RFC 3161 时间戳服务地址。脚本用 Windows SDK 的 SignTool 签名，并验证签名、发布者和时间戳。

### 构建目录

主工程由 Premake 生成。共享输出路径在根目录的 [premake5.lua](premake5.lua) 中定义，各模块在自己的 `premake5.lua` 中声明源码和依赖。下表中的 `<配置>` 为 `Debug`、`Release` 或 `Dist`。

| 路径 | 内容 |
| --- | --- |
| `Build/VS/` | Premake 生成的 `.vcxproj` 和 `.vcxproj.filters`。工程设置在源码对应的 `premake5.lua` 中维护。 |
| `Build/Bin/<配置>/` | 编辑器和测试 EXE、配套 PDB，以及共用的 `D3D12/`、`Shaders/`、`EditorContent/` 和可选的 `Tools/`。 |
| `Build/Lib/<配置>/` | 运行时的 `MikuFoundation.lib`、`MikuRendering.lib` 和 `MikuEngine.lib`，编辑器的 `MikuEditor.lib`，以及 `imgui.lib`、`ufbx.lib` 和符号文件。 |
| `Build/Intermediate/<配置>/<项目>/` | 每个项目独立的 `.obj`、`.pch`、编译器符号数据库和增量构建记录。 |
| `Build/Intermediate/Generated/imgui/` | 应用本仓库补丁后参与编译的 ImGui DX12 源文件。 |
| `Build/Shaders/` | 内置 Shader 字节码及编译依赖，供开发和测试使用。启动器同时将运行所需文件放入 `Build/Bin/<配置>/Shaders/`。 |
| `Build/Intermediate/Tools/MmdMotionImporter/`、`Build/Tools/` | 可选 VMD 导入器的 CMake 构建树，以及构建完成的导入器和许可。 |

**升级已有工作区时**，拉取更新后在仓库根目录运行 `.\Build.bat -GenerateOnly`，重新打开 `MIKUEngine.sln`。直接运行 `.\Build.bat` 会一并生成工程并编译编辑器。确认新布局可用后，可清理旧 `Build/Obj/` 和 `Build/<项目名>/` 下生成的 `.vcxproj`、`.vcxproj.filters`。迁移时保留的旧产物可归档到 `Build/Legacy/`。

需要重新编译单个项目时，关闭使用该配置的程序，清理对应的 `Build/Intermediate/<配置>/<项目>/` 后重新构建。`.vs/` 保存本机 IDE 状态，`Projects/` 保存项目资产。测试记录和下载缓存分别位于 `Build/Evidence/` 和 `Build/Dependencies/`。

### Shader 和图形管线缓存

内置 Shader 在构建时编译，项目 HLSL 在首次使用时编译。再次打开项目会复用两层磁盘缓存：

| 路径 | 缓存内容与失效条件 |
| --- | --- |
| `<项目>/Saved/ShaderCache/` | 项目 HLSL 的 DXIL 和各入口的 `.bindings` 使用记录。缓存键覆盖编译器、选项、用途、入口和预处理源码。包含文件变化后按新键重建。读取时检查 DXIL 容器和参数掩码，损坏的入口单独重编译。 |
| `<引擎>/Saved/PipelineCache/` | DX12 驱动生成的图形管线 PSO 数据。按显卡、驱动、验证模式及根签名隔离，再按 Shader 字节码和完整图形管线状态索引。安装版保存在编辑器所在目录的 `Saved/PipelineCache/`。 |

首次使用或缓存失效时需要编译、创建管线；正常重开直接复用。PSO 缓存损坏或被驱动拒绝时会记录日志并重新创建。上述目录都是可重新生成的本机数据，不提交到仓库。缓存命中后仍需读取模型、解码贴图及上传 GPU 资源，不能将场景加载时间视为 Shader 编译时间。

启动时加 `--profile` 可记录加载阶段、CPU 帧内分项、场景视图 GPU 时间、渲染图缓冲上传量、项目 Shader 编译次数和退出时的 PSO 缓存命中率。前八帧用于预热。GPU 计时覆盖每帧首个场景视图的图命令，排除 UI、截图回读和 Present。

```powershell
.\Build\Bin\Dist\MikuEditorLauncher.exe --project .\Projects\HatsuneMiku\HatsuneMiku.project --map Scenes/Laevatein.map --profile
```

## 打开和保存项目

主项目完整保存在 `Projects/HatsuneMiku/`。目录中的 `HatsuneMiku.project` 是编辑器入口，`Content/` 保存场景和运行资源，`SourceAssets/` 保存重新导入动作所需的原始模型与许可。备份或迁移时可直接复制整个项目目录。

示例的启动地图是 `Content/Scenes/BreathYou.map`，场景通过骨骼网格组件引用 `Characters/BreathYou/BreathYou-Skeletal.gltf`。项目内的资源采用相对路径，引擎也能从仓库外打开项目。

```json
{
  "version": 1,
  "name": "Hatsune Miku · Breath You",
  "contentDirectory": "Content",
  "editorStartupMap": "Scenes/BreathYou.map"
}
```

直接启动编辑器会打开 **Project Browser**。在 **Recent Projects** 里选一个项目并点 **Open project**，或用 **Browse** 选择磁盘上的文件。进入 **New Project** 后，选择 **Blank**，填写名称和位置，核对最终路径，再点 **Create project**。新项目自带空场景和基础 Shader。编辑中的项目也可从 **File → New project / Open project** 进入同一界面，另开项目会保留当前窗口。

`contentDirectory` 相对项目描述文件，`editorStartupMap` 相对内容目录。启动时用 `--project` 指定工程，也可以直接传入 `.project` 或 `.map` 文件路径。传入地图路径时，编辑器会查找它所属的项目。若默认地图缺失，可直接指定另一张有效地图，或用 `--project` 配合 `--map` 覆盖启动地图，再到 **File → Project settings** 修正默认路径。`--shaders` 可指定编译后的着色器目录。

在内容浏览器的 `Scenes` 目录双击 [Cinderella.map](Projects/HatsuneMiku/Content/Scenes/Cinderella.map) 或 [Feisi.map](Projects/HatsuneMiku/Content/Scenes/Feisi.map)，可查看灰姑娘或菲斯及各自的夜景舞台。两张地图均提供原机位、全身和肖像视角。启动命令与材质说明见[灰姑娘和菲斯](Docs/CharacterRendering.md#灰姑娘和菲斯)。

两张地图的火焰、火星、气泡和夜空碎片使用 [GPU 粒子](Docs/Architecture.md#gpu-粒子)。在 Outliner 选中 `Flame plumes` 或 `Floating bubbles`，打开 **Details → Instances → Emission and motion**。把 **Playback rate** 设为 0 后，拖动 **Start time (s)** 可逐帧查看。其他网格也可在 **Instances** 开启 **Particle emitter**。详见[粒子发射器](Docs/CharacterRendering.md#粒子发射器)。

舞台水面通过透明材质开启背景折射、屏幕空间反射与接触泡沫。灰姑娘的火焰使用独立的热扰动网格。详见[透明表面渲染](Docs/CharacterRendering.md#透明表面渲染)和 [Pass 顺序](Docs/Architecture.md#透明表面效果)。

日常使用的 Dist 和 Release 编辑器默认关闭 D3D12 验证，Debug 编辑器默认开启 CPU 调试层。排查描述符、资源状态等绘制问题时，启动参数 `--gpu-validation` 会同时开启 CPU 调试层和 GPU 验证。比较实际帧率时各次运行应采用相同的验证设置。

- **Viewport** 工具栏左侧是变换、坐标空间和吸附，右侧可切换相机、投影、着色模式和显示选项。相机下拉框显示当前视角，示例中可选 **Portrait** 面部近景或 **Three-quarter** 侧前方全身取景。从场景相机开始导航时，编辑器沿用当前取景并切回编辑相机，地图中的相机参数保持不变。键鼠操作见下方[视口操作](#视口操作)。
- 底部状态栏的 **DC** 是上一帧提交的 Draw Call 总数，包含场景、资源预览和编辑器 UI。旁边的 **Viewport** 单列主视口的场景、背景与网格线绘制。每次实例化绘制计一次，间接绘制按其中的绘制条数计数。
- **方向光和聚光灯**的黄色箭头表示光线传播方向。在 Details 里编辑 **Aim direction (world)** 会更新灯的旋转。视口切到 **Local** 时，蓝色 Z 轴沿光线方向；**World** 模式保留世界轴。
- **Outliner / Details** 支持多选、复制粘贴、文件夹、父子挂接、组件属性和可见性编辑。可按组件类别筛选属性。Transform 的 Location、Rotation、Scale 分行显示，各行可独立恢复默认值。在 **All** 或 **Mesh** 中展开网格组件可查看 **Mesh Batches**，收起组件时批次列表也一起收起。
- **Content Browser** 双击地图或选中后按 Enter 可直接打开场景。有未保存的修改时，可选择保存、放弃或取消。要查看地图文件内容，右键选择 **Open in Asset Viewer**。路径栏可创建或导入资源，搜索栏旁的 **Filters** 可筛选类型或收藏。在 **View settings → Thumbnail size** 中可调整缩略图大小，编辑器会记住设置。网格缩略图使用统一的预览 Shader 和灯光，骨骼网格以参考姿势显示。在 **Details → Model** 中，单击缩略图可在内容浏览器中定位并选中模型文件，双击可打开模型预览。模型可从资源浏览器拖入视口，或在查看器中添加到场景。
- 在 **Content Browser** 中右键文件或文件夹，选择 **Show in File Explorer** 可在 Windows 资源管理器的上一级目录中定位它。如果 Windows 拒绝请求，诊断会显示在内容浏览器和 Output Log。右键文件可用 **Copy folder path** 复制所在目录，也可复制文件的绝对路径或相对 Content 的路径。在资源区空白处右键可导入资源、新建文件夹或 Shader。
- 内容浏览器支持目录后退和前进。默认快捷键为 **F2** 重命名、**Ctrl+D** 复制到同目录、**Delete** 打开删除确认、**F5** 刷新文件列表。
- 按 **Ctrl+Space** 或点底栏的 **Content Drawer** 打开资源抽屉。拖动面板分隔线时抽屉保持打开，按 **Esc** 或点回视口可收起。拖动抽屉标题或选择 **Dock in Layout** 可将它固定为 **Content Browser**，继续使用同一目录、筛选和选中项。内容浏览器和 **Output Log** 默认共用底部标签栏。将标签拖到面板中心可合并，拖到边缘可左右或上下分栏，拖出主窗口可作为独立窗口放到另一块显示器。编辑器会按项目记住固定面板的布局。
- 底栏的 **Output Log** 可查看日志、筛选级别和输入编辑器命令。主工具栏可撤销、重做，保存按钮旁的文件夹图标可定位当前场景。选中模型后按 **Ctrl+B** 可定位模型资源。在视口按 **G** 可隐藏编辑辅助线和图标，便于观察材质，再按一次恢复。
- 从 **Content Browser** 把表面 Shader（`.hlsl` 或 `.shader`）拖到视口中的网格，或拖到 **Mesh Batches** 中目标批次右侧的 Shader 选择框。在 Lit 视图里可调节实例参数，支持撤销、重做、恢复默认值和场景保存。示例角色使用的原作贴图见 [Breath You 的 Shader 目录](Projects/HatsuneMiku/Content/Characters/BreathYou/Shaders)。
- Outliner 中每个 Actor 占一行。Details 的 **Static Mesh** 或 **Skeletal Mesh** 取决于模型是否带 glTF skin。批次标题中的槽名沿用源模型的材质名。修改 Shader 会影响该组件中共用这个槽的所有批次。骨骼组件还可编辑骨骼的局部旋转，姿势随场景保存。
- **World Settings**　在 Outliner 中点击 **Persistent Level**，设置打开地图时使用的默认相机。
- **World Environment**　从 **Add entity → World Environment** 创建环境，或直接选中莱万汀地图中的 **Studio environment**。可设置场景颜色格式、清屏颜色、阴影遮罩和屏幕空间光照。按关卡顺序使用第一个可见环境。没有可见环境时，引擎自动选择场景颜色格式并跳过这两个自定义阶段。
- **胶囊遮蔽**　选中角色，在 **Mesh → Occlusion capsules** 中添加或编辑局部胶囊。场景光照程序负责计算遮蔽。移动、复制、隐藏网格或关闭 **Cast shadows** 时同步更新。选中 **Character key** 可单独调整方向光的 **Shadow filter radius**。
- **后处理体积**　从工具栏的 **Add entity → Post Process Volume** 添加盒子。选中后设置曝光、Bloom、景深、描边和 FXAA。勾选 **Infinite extent (Unbound)** 使其全图生效。局部体积依据相机位置、盒子范围、优先级和混合权重生效。每项前的勾选框控制是否覆盖。清除勾选会继承下层设置，勾选后填 0 可明确关闭该效果。**Post process shader** 可更换显示变换并调整自定义参数。
- **阴影**　选中方向光、点光或聚光，在 **Details → Light → Cast shadows** 中单独控制投影。网格组件上的同名开关控制该物体是否投下阴影。修改可撤销或重做，随地图保存。
- **File / Edit** 提供新建、打开、另存为、重新载入、撤销和重做。文件名上的星号表示存在未保存的编辑。切换场景或关闭窗口时可以保存、放弃或取消。
- 自动保存副本位于项目的 `Saved/Autosaves`。启动时，恢复窗口按时间从新到旧显示待恢复的场景、原目录和本地备份时间。**Restore scene** 将副本打开供检查，手动保存时写回场景。**Later** 留到下次打开项目，**Discard copy** 删除当前副本。文件夹按钮可定位该副本。布局和截图分别位于 `Saved/Editor` 和 `Saved/Screenshots`。编辑器偏好可调整自动保存、布局恢复和键盘快捷键。

### 地图与子关卡

以下两种方式都能从命令行打开地图。配合 `--project` 时，`--map` 的相对路径从项目 Content 目录算起。

```powershell
.\Build\Bin\Dist\MikuEditorLauncher.exe --project Projects\HatsuneMiku\HatsuneMiku.project --map Scenes/BreathYou.map
.\Build\Bin\Dist\MikuEditorLauncher.exe .\Projects\HatsuneMiku\Content\Scenes\MotionStudy.map
```

在 **Content Browser** 双击地图会替换当前世界的所有关卡。要在当前世界中加入另一张地图，请用 **Outliner → Levels** 下的 **Add Existing Level**。如果需要空白子关卡，先在内容浏览器选 **Add → New file...**，输入带 `.map` 的文件名。

- **Persistent Level** 随主地图保持加载。双击可见关卡名将它设为当前关卡，新放入的 Actor 会归入该关卡。要移动已有对象，请选中完整的父子层级，右键目标关卡选 **Move Selected Actors to Level**。
- 右键子关卡可隐藏、卸载或移除引用。**Always Loaded** 保持常驻。给 **Dynamic** 关卡添加 **Streaming Volumes → Add Volume** 后，打开 **Levels → Preview Streaming**，移动相机可预览已加载关卡的显示范围。
- 保存会写入主地图和修改过的子地图。另存主地图仍共用原来的子地图。单关卡 `.map` 使用 v4，引用子地图的主地图使用 v5。详见 [World、Level 与地图](Docs/WorldAndLevels.md)。

### 视口操作

在 **Outliner** 的持久关卡或可见子关卡中选中一个或多个对象，直接按 `F` 即可聚焦。鼠标可以留在对象行上。按住 `Alt` 在视口内左键拖动，即可围绕聚焦点观察。可以在编辑器偏好设置中修改 **Frame selection** 的快捷键。

其他视口快捷键在视口获得焦点或鼠标悬停时使用。按住鼠标右键时，`W / E / R / F` 用于飞行，松开后恢复工具和聚焦操作。操作参考 [Unreal Engine 视口控制](https://dev.epicgames.com/documentation/en-us/unreal-engine/viewport-controls-in-unreal-engine)。

| 操作 | 默认输入 |
| --- | --- |
| 透视视图中前进、后退和转向 | 左键拖动，纵向移动、横向转向。滚轮沿视线前进或后退 |
| 原地观察、平移 | 右键拖动观察。中键拖动或同时按左右键拖动平移 |
| 聚焦、环绕 | 按 `F` 聚焦所选对象。未选中对象时，在视口内按 `F` 取景整个场景。按住 `Alt` 加左键环绕、中键平移、右键拉近或推远 |
| 飞行 | 按住右键，`W / S` 前后、`A / D` 左右、`Q / E` 沿世界上下、`F / R` 沿相机上下。滚轮调速，`Shift` 临时加速 |
| 飞行备用键 | 右键配合方向键或小键盘 `8 / 2 / 4 / 6` 移动。`Page Up / Page Down` 或小键盘 `9 / 7` 上下移动 |
| 临时视野 | 右键加 `Z / C` 或小键盘 `1 / 3` 增大或减小视野，松开右键恢复 |
| 正交视图 | 右键拖动平移，滚轮以指针为中心缩放，同时按左右键拖动缩放 |
| 框选 | 正交视图左键拖动，透视视图 `Ctrl + Alt` 加左键拖动。`Shift` 加左键拖动追加选择。正交视图 `Ctrl` 加右键拖动移除选择，透视视图再按住 `Alt` |
| 变换 | `Q / W / E / R` 选择、移动、旋转、缩放。空格循环切换变换工具，Ctrl 加反引号切换局部和世界坐标 |
| 轴心与吸附 | 中键拖动轴心临时调整位置。移动时按住 `V` 吸附到指针命中三角形最近的顶点，移动对象及其子对象不参与目标拾取 |
| 投影与着色 | `Alt + G` 透视，`Alt + H / J / K` 前、顶、左视图，再按住 `Shift` 切换到后、底、右视图。`Alt + 2 / 3 / 4` 线框、无光照、光照 |
| 视角书签 | `Ctrl + 0–9` 记录视角，主键盘 `0–9` 召回。切换地图时清空 |
| 显示 | `G` 切换游戏视图，`Ctrl + R` 切换实时更新。关闭实时更新后，移动相机与编辑场景仍会重绘 |
| 沉浸模式 | `F11` 让视口铺满编辑器主窗口，按 `F11` 或 `Esc` 恢复停靠布局 |

## 骨骼动画

网格和动画通过 Content 相对路径引用。对于 VRM 0.x / 1.0 人形资产，可运行 `python Tools/Import/BakeVrmAvatar.py input.vrm output.glb` 转换，需要 NumPy。

打开初音项目的 [MotionStudy.map](Projects/HatsuneMiku/Content/Scenes/MotionStudy.map) 可以同时预览两段动作。两个角色引用同一份骨骼网格，一个播放从 VMD 烘焙的[抬脚重心转移](Projects/HatsuneMiku/Content/Animations/WeightShift.anim)，另一个播放用三个关键时刻制作的[挥手](Projects/HatsuneMiku/Content/Animations/Wave.anim)。

```powershell
.\Build\Bin\Dist\MikuEditorLauncher.exe --project Projects\HatsuneMiku\HatsuneMiku.project --map Scenes/MotionStudy.map
```

- **指定骨架**　在 Content Browser 右键骨骼网格，选 **Create or assign skeleton** 创建或选用项目里的 `.skeleton`。这份资产保存骨名、父骨和局部参考姿势。网格保留各自的权重与逆绑定矩阵，动作按骨名记录关键帧。共享骨架允许网格增加配饰骨。
- **选择动作**　在 Outliner 选中角色，打开 **Window → Animation → Open clip**。列表默认显示可以播放的动作，勾选 **Show incompatible clips** 可以查看其他动作和不兼容原因。旧版 `.anim` 保留原有秒数和关键帧，按轨道骨名检查。给已指定骨架的角色编辑并保存片段后，文件会记住这份骨架。
- **最大化动画窗口**　点击 Animation 工具栏右上角的方框。停靠时展开到编辑器工作区，拖成独立窗口后展开到所在显示器的工作区。再点 **Restore** 回到原来的大小或停靠位置。
- **按帧打键**　用 **New clip** 新建动作，或暂停已有动作。在 **Frame** 输入帧号并回车，也可以用旁边的减号、加号逐帧移动。VMD 片段可切换源帧率和采样帧率。打开 **Snap** 后，拖时间条、新增或移动关键帧都会吸附到当前帧网格。选择骨骼后用 **Add key** 打键，调整局部平移或旋转，最后用 **Save clip** 保存。`Go to key` 可以跳到已有关键帧的精确时间，包括两帧之间的键。
- **给角色指定动作**　把 Content Browser 里的 `.anim` 拖到 Animation 面板的动作栏。**Loop** 控制循环，**Auto play** 控制下次打开场景时是否自动播放。保存场景会写入动作的 Content 相对路径和这两个选项。每个角色拥有独立的播放时间，同一动作文件可以被多个角色引用。
- **导入 MMD 动作**　选中目标角色后使用 **Import VMD**，或把 `.vmd` 拖进 Animation 的动作栏。导入器需要原始 PMX 中的骨骼约束。初音项目已将它放在 `SourceAssets/Characters/BreathYou`，与 Content 中的模型目录对应。编辑器优先匹配同名 PMX，也能自动使用目录中唯一的 PMX。导入按钮旁的下拉菜单可指定其他源文件。生成的 `.anim` 可以继续编辑，播放时只需要动作及其目标模型。表情、刚体物理和相机轨道未接入。首次构建及打包离线导入器见[工具说明](Tools/MmdMotion/README.md)。

- **重导入**　在 Content Browser 右键 VMD 烘焙得到的动作，选 **Reimport from source**，编辑器用记录的 VMD、PMX、目标网格和采样率重新生成关键帧。**Reload saved clip** 则读取磁盘上已保存的动作。要保留手工修改的键，可先复制片段。移动整个项目时请一并携带 `SourceAssets`。项目外的源文件记录绝对路径。

运行时使用 ozz-animation 采样骨骼局部平移与旋转，再交给已有的蒙皮、包围盒、拾取和渲染路径。编译后的播放数据存放在项目的 `Saved/DerivedDataCache/Animation/`，随动作数据和目标骨序变化重新生成。动作文件采用秒作为时间单位，四元数按 `[x, y, z, w]` 保存。没有关键帧的骨骼沿用模型绑定姿势，场景中的手动骨骼旋转可以继续叠加。

手工制作的动作可以直接给肩、臂和手等主骨打关键帧。模型在 glTF skin 中声明辅助骨的目标后，引擎会在蒙皮前让它们跟随主骨。由 VMD 烘焙的片段会记录 `constraintsBaked`，以保留导入时已经求解的姿势和 IK 开关。初音模型同时保留原 PMX 的中性顶点、逆绑定矩阵和 SDEF 蒙皮信息，弯肘和屈膝时按原始顶点的变形方式计算。

## 代码入口

接入运行时使用 [MikuEngineModule.h](Source/MikuEngine/Source/Engine/MikuEngineModule.h)。场景、视图和渲染目标使用 [RendererModule.h](Source/MikuEngine/Source/Rendering/Renderer/RendererModule.h)。同时需要渲染图、RHI 或 Shader 编译器时，可使用 [RenderingModule.h](Source/MikuEngine/Source/Rendering/RenderingModule.h)。

编辑器使用 [MikuEditorModule.h](Source/MikuEditor/Source/Editor/MikuEditorModule.h)，其中导出 `MIKU::MikuEditor` 和 `MikuEditorMain`。公开宿主头仅依赖标准库，面板及渲染状态保存在私有实现中。`Editor/` 组合具体工具，`Framework/` 提供共用支撑，调用方向为 `Launcher → Editor → Framework → MikuEngine`。

| 路径 | 职责 |
| --- | --- |
| `Source/MikuEditorLauncher/` | Windows 可执行入口 |
| `Source/MikuEditor/Source/Editor/` | 编辑器入口、具体工具和应用流程。宿主状态见 [MikuEditorPrivate.h](Source/MikuEditor/Source/Editor/MikuEditorPrivate.h)，文档命令见 [EditorDocumentCommands.cpp](Source/MikuEditor/Source/Editor/Document/EditorDocumentCommands.cpp) |
| `Source/MikuEditor/Source/Framework/` | 由各工具共用的窗口、UI、相机、日志和呈现支撑 |
| `Framework/Presentation/`、`Framework/Platform/` | 前者管理窗口呈现、UI 合成和回读，后者封装 GLFW 窗口与原生文件对话框 |
| `Editor/ContentBrowser/`、`AssetTools/`、`Import/`、`Thumbnails/` | 资源浏览、引用管理、导入和缩略图准备 |
| `Editor/Document/`、`Scene/`、`Details/` | 文档命令与恢复、层级树和选择、属性编辑 |
| `Editor/Project/`、`Animation/`、`Viewport/`、`Workspace/` | 项目流程、动画编辑、视口操纵和工作区 |
| `Framework/UI/`、`Framework/Viewport/`、`Framework/Diagnostics/` | 共用的图像接口和控件、预览相机与骨架绘制、日志窗口 |
| `Source/MikuEngine/Source/Engine/Project/` | 解析项目描述、发现项目及解析内容路径 |
| `Source/MikuEngine/Source/Engine/AssetManagement/` | 导入与缓存模型、解码图像。每个世界的 [AssetManager](Source/MikuEngine/Source/Engine/AssetManagement/AssetManager.h) 分别注册和重载网格、纹理与 Shader |
| `Source/MikuEngine/Source/Engine/Animation/` | 动画片段、轨道绑定、播放与采样、实例姿势和 CPU 蒙皮 |
| `Source/MikuEngine/Source/Engine/World/` | World、持久关卡、子关卡流送、Actor、EnTT 注册表、关卡资产引用检查、射线拾取、场景同步和后处理体积混合 |
| `Source/MikuEngine/Source/Engine/Materials/` | 解析网格材质槽覆盖、环境和后处理的 Shader 参数与资源引用 |
| `Source/MikuEngine/Source/Engine/SceneManagement.cpp` | 收集组件和资产变化，生成渲染场景的增量更新 |
| `Source/MikuEngine/Source/Engine/PreviewScene.h` | 为模型预览维护独立场景和灯光 |
| `Engine/Components/`、`Engine/Serialization/` | 组件与属性、地图和组件的 JSON 读写 |
| `Source/MikuEngine/Source/Engine/Core/` | 引擎初始化、子系统注册和帧边界 |
| `Source/MikuEngine/Source/Rendering/` | `Renderer/` 管理帧调度、视图和各阶段绘制，`RenderGraph/` 安排资源依赖，`RenderBackend/` 提供 RHI 和 D3D12 实现 |
| `Source/MikuEngine/Source/Foundation/` | 基础类型、数学、内存、日志、哈希、文本和文件读写 |
| `Source/MikuEngine/Shaders/` | 根目录放通用 HLSL 头文件，`BasePass/`、`PostProcess/` 等目录放各阶段的着色器，`Shared/` 放 CPU 和 GPU 共用的数据定义 |
| `Projects/`、`Tests/`、`ThirdParty/` | 内容项目、回归测试和第三方依赖 |
| `Tools/Build/`、`Setup/`、`Shaders/`、`Packaging/` | 工程生成与编译、依赖准备、着色器工具和分发 |
| `Tools/Import/`、`MmdMotion/`、`GraphicsCapture/` | 模型转换、动作烘焙和图形捕获处理 |

运行时按 `MikuFoundation → MikuRendering → MikuEngine` 的顺序构建。游戏和渲染逻辑仍在同一调用线程按顺序执行。使用 Premake 的目标已配置好依赖，手动链接运行时的宿主需同时链接这三个库。`Engine/MikuEngineModule.h` 提供游戏侧入口，`Rendering/RenderingModule.h` 提供渲染入口，`Miku.h` 汇总两者。

源码边界和所有权见[工程架构](Docs/Architecture.md)。图资源的状态、帧槽和绘制顺序见[RenderGraph 实现](Docs/RenderGraph.md)。[第三方依赖清单](ThirdParty/RendererDependencies.md)

[Shader 绑定与资源生命周期](Docs/ShaderBindingDesign.md) 说明参数反射、槽位、图依赖和帧资源释放。角色场景、渲染阶段、HDR 后处理和莱万汀导入流程见[角色渲染](Docs/CharacterRendering.md)。

[光线追踪 RHI](Docs/RHIArchitecture.md#光线追踪-rhi) 说明如何使用 Bindless TLAS、构建与更新加速结构、创建光追管线并派发射线。场景默认使用光栅渲染。

## 模型 Shader 资源

选中模型，在 **Details** 中选择 **Mesh** 或 **All**。展开 **Static Mesh** 或 **Skeletal Mesh** 组件，打开 **Mesh Batches**。每个批次单独显示为 **Batch #N · 槽名**。无需展开批次即可在行右侧选择或拖入 Shader。展开后可查看 **Preview** 和 **Pass state**，设置 **Visible**，编辑 **Shader parameters** 和 **Textures**。

批次编号从 0 开始，取自组件最近一次同步的渲染代理。同一组件中使用同一材质槽的批次共享可见性、Shader、参数和贴图。取消勾选 **Visible** 会隐藏使用该槽的所有批次，其他批次的编号也可能变化。隐藏或尚未同步的槽仍可编辑，暂时无法预览。要恢复隐藏的批次，重新勾选该槽的 **Visible**。

单击 **Preview** 中的缩略图或 **View**，可在 **Asset Viewer** 中单独查看该批次，拖动旋转、滚轮缩放，也可以切换 Lit、Unlit 和 Wireframe。此操作不会修改场景中的模型或可见性。

带 `ByteAddressBuffer` 参数的 Shader 可以使用项目内的 `.buffer` 文件。文件保存原始二进制数据，长度须为正、能按 4 字节分组，且不超过 32 位无符号字节数。将文件导入内容浏览器后，拖到对应参数或在下拉列表中搜索。**Zero buffer** 显式使用零值缓冲，**Reset to Default** 恢复继承值。选中资源后可用 **Reimport** 更新 GPU 数据。编辑器会拒绝把图片拖到缓冲区字段。

在 **Mesh Batches** 中找到使用 **Hair** 槽的批次，从项目的 **Content → Shaders → Surfaces** 把 **Dissolve** 拖到该行右侧。展开批次的 **Shader parameters**，在 Lit 视图中拖动 **Progress** 查看头发的溶解效果，给 **Mask** 选择贴图可以控制局部溶解，**Edge color** 控制边缘颜色。也可以把同一文件拖到视口中的网格。每个实例和槽可独立编辑、复位，场景以项目相对路径保存 Shader 和纹理引用。[Dissolve.hlsl 完整示例](Projects/HatsuneMiku/Content/Shaders/Surfaces/Dissolve.hlsl)

展开批次的 **Textures**，点击文件名下拉框或右击缩略图可搜索替换贴图。候选项显示目录，悬停可放大预览。也可从内容抽屉直接拖入，或先选中贴图再点击属性旁的左箭头。比如在使用 **Body** 槽的批次中给 **Textures → Base color** 指定新的肤色贴图，只会改到选中实例的 Body 槽。清空通道会移除该处的采样图，恢复默认会重新使用模型导入的贴图。场景按网格槽保存底色覆盖及具名 Shader 参数，支持撤销、重做和保存重开。

单击贴图缩略图可在内容浏览器中定位资源，嵌入图片会定位到源模型。双击缩略图可在 **Asset Viewer** 中查看原图，滚轮以指针位置为中心缩放，双击图像切换适应窗口与原始尺寸。Shader 声明的纹理参数同样支持选图、拖入和恢复继承值。Dissolve 的 Mask 默认是纯白。

批次行右侧显示当前 Shader 名称，如 **Lit**、**Toon**、**Dissolve**。悬停名称或缩略图可查看来源，有项目文件时也会显示完整的项目相对路径。点击放大镜可在内容浏览器定位文件。要更换 Shader，可从内容浏览器拖入或在下拉框中选择。单独给槽赋值后，右侧会出现 **Reset to Default** 箭头。点击后恢复网格资产为该槽指定的 Shader，资产未指定时使用引擎内置的 **Lit**。

批次下的 **Shader parameters** 同时显示内置底色乘数 **Base color tint** 和当前 Shader 声明的参数。使用 `SampleSurface` 的 Shader 会将这个 RGBA 乘数应用到模型底色。

| Shader 文件 | 用途 |
| --- | --- |
| `.shader` | 显式指定源码、入口、参数和 `Get…()` 访问器的 v3 描述。已去掉旧预设、内置别名、直接指定 DXIL 和 `.mikushader` 路径。 |
| `.hlsl` | 可独立使用的着色程序。项目的 Lit、Toon、Unlit、Dissolve 都是实际源码。网格槽只接收 Surface。 |
| `.hlsli` | HLSL 纯文本头文件。用 `#include` 共享函数和结构体。C++ 与 HLSL 共用的布局在 `Shaders/Shared/`。 |
| `.dxil` | DXC 编译生成的字节码，内置程序位于构建输出的 `Shaders/` 目录。 |

引擎编译和运行时加载共用一份[内置 Shader 清单](Source/MikuEngine/Source/Rendering/Shader/BuiltinShaders.inc)。模型专用文件在其资产旁的 `Shaders/`。跨模型的表面 Shader、光照、后处理与共享接口在项目 `Content/Shaders/` 下按用途分组。内容浏览器隐藏 `Generated` 目录。项目材质使用可直接阅读的 HLSL，常用入口见[角色 Shader 阅读索引](Docs/CharacterRendering.md#角色-shader-阅读索引)。

用文件顶部的 `// @domain Surface` 声明网格程序，省略时默认采用 Surface。`// @domain ScreenPass` 还需声明 `// @pass SceneLighting` 或 `// @pass ShadingMask`，由场景里的 World Environment 组件选择。`// @domain PostProcess` 由后处理体积选择。灯光组件上的 `castsShadow` 控制投影。需要单张方向光阴影的效果优先选用 **Shadow priority** 最高的有效方向光。

内容浏览器支持导入 DDS 作为 Shader 资源。基础色贴图槽要求可解码的 RGBA 图像。参数覆盖、光照布局、调色缓存和帧资源的具体规则见[绑定设计](Docs/ShaderBindingDesign.md#场景参数和后处理)。

在项目 Content 内新建一个 `.hlsl` 文件，在顶层声明可编辑的 `float`、`float2`、`float3`、`float4`、`Texture2D`、`TextureCube`、`Texture3D` 或 `ByteAddressBuffer`。数值初始值是编辑器默认值。纹理以匹配维度的白图回退，原始缓冲以零值回退。声明行末可用 `@range` 指定滑条范围，`@color` 显示 HDR 颜色选择器，`@label` 指定名称。`@group("组名")` 从当前字段开始一组可折叠控件。

把 `Surface` 的 `.hlsl` 拖到视口里的角色上，只会修改命中的槽位。也可以拖到 **Mesh Batches** 中对应批次右侧的 Shader 选择框上，收起批次时也能操作。选 **Reset to Default** 恢复该槽的模型默认 Shader，保留手动调整过的参数和贴图。

要批量替换，先选中网格，再在内容浏览器里右键点击表面 Shader，选择 **Apply to all slots**。该操作会替换所选网格当前使用的每个槽位的 Shader，包括之前单独指定的槽位。之后仍可逐槽编辑。

引擎自动检查 Domain、编译入口、匹配参数和网格输入，并按当前入口需要的资源建立 Bindless 绑定。场景只记录 Shader 路径和手动编辑的值。切换时同名同类型的参数继续生效。比如把 `Texture2D Mask` 换成 `TextureCube Mask` 时，引擎会使用新声明的默认立方体。原贴图仍保存在场景中，未改写该字段时，切回原 Shader 就能恢复。

默认沿用模型的混合、深度、模板和单双面设置。需要 Shader 自己决定绘制方式时，可以在入口文件顶部添加以下可选声明。**Pass state** 显示最终状态。

```hlsl
// @domain Surface
// @blend Translucent
// @twoSided true
```

`@blend` 支持 `Opaque`、`Masked` 和 `Translucent`。显式选择时使用对应的标准深度和混合规则，清除原槽的自定义模板、排序和预通道设置。遮罩阈值来自模型。单独使用 `@twoSided true` 或 `false` 只改变面剔除。

地图使用 `meshTint` 和 `slotOverrides`。旧的 `materialTint` 和 `materialOverrides` 会触发加载错误，以免保存时遗漏旧设置。外部项目迁移时需要改字段名，将跨模型材质引用改成直接的 Shader 和参数，并把通用 Shader 路径从 `Shaders/Materials/` 更新到 `Shaders/Surfaces/`。

在 **Mesh Batches** 中展开目标批次，在 **Shader parameters** 调整数值或替换纹理，点 **Reset** 恢复继承值，保存地图可保留该槽的编辑。常用字段可放在只含声明的 `.hlsli` 中，在入口顶层使用 `#include "MyParameters.hlsli" // @parameters`。该标记只用于直接包含的参数声明，普通函数头文件照常使用 `#include`。

单选带网格的 Actor，点击 **Details → Instances**。用 **Add instance** 在组件原点添加一份，或用 **Duplicate** 复制当前实例及其自定义数据。顶部下拉框选择要编辑的实例。新副本与已有实例重叠时，修改 **Location** 即可分开。回到 **All** 后，点击 **Edit 3 instances** 等实例数量按钮可返回编辑页。

把 [Dissolve.hlsl](Projects/HatsuneMiku/Content/Shaders/Surfaces/Dissolve.hlsl) 拖到模型上，在 **Instance data** 修改单份的 **Instance tint**。所有实例共用的 **Dissolve offset** 在 **Mesh → Primitive data** 中调整。双击模型打开资产查看器，点击 **Mesh info** 查看网格槽与自定义顶点属性。当前 Shader 要求的属性缺失或分量数不匹配时，网格详情会提示使用默认值。详见[命名网格输入](Docs/CharacterRendering.md#命名网格输入)。

`Texture2D` 的 `@default(baseColor)` 继承目标槽的底色贴图，`@default(normal)` 提供平坦法线，`@default(gray)` 提供四通道中灰，`@default(black)` 提供透明黑。显式贴图覆盖优先，清空为白图和重置为继承值有不同效果。参见[角色材质拖放与顶点输入](Docs/CharacterRendering.md#跨模型使用表面材质)。

```hlsl
// @domain Surface
float Progress = 0.0; // @range(0, 1)
Texture2D Mask;

float4 PSMain(VertexOutput input) : SV_Target0
{
    float4 base = SampleSurface(input);
    clip(Mask.Sample(linearWrap, input.uv).r - Progress);
    return SurfaceOutput(base.rgb, base.a);
}
```

引擎提供 `VertexOutput`、`SampleSurface` 和 `linearWrap` 等[表面接口](Source/MikuEngine/Shaders/MeshSurface.hlsli)。显式纹理参数默认按数据读取，颜色贴图可标注 `// @srgb`。模型底色经 `SampleSurface(input)` 读取。在内容浏览器选择 **Reimport** 可重新编译。若编译失败、用途冲突或同名参数类型不兼容，保留上一次可用的程序。

表面需要在多个阶段执行同一裁剪时，在入口文件中定义 `float GetMaterialCoverage(VertexOutput input)`。返回负值的片元会在颜色、深度法线和投影阶段被丢弃。示例见 [Dissolve.hlsl](Projects/HatsuneMiku/Content/Shaders/Surfaces/Dissolve.hlsl)。

要在描边或屏幕空间光照中使用材质法线，可在同一 Surface 文件提供 `DepthNormalsPSMain`，返回编码到 `[0,1]` 的世界法线。该入口与 `PSMain` 共用布局，按各自使用的参数绑定资源。未提供时使用网格法线。详见[材质法线预通道](Docs/CharacterRendering.md#材质法线预通道)。

参数按名称和类型匹配，优先级从高到低为槽位编辑值、模型导入值、Shader 默认值。glTF 材质在 `extras.mikuSurface.parameters` 中保存数值和相对模型的资源 URI。色阶和球面贴图现在是 [Toon.hlsl](Projects/HatsuneMiku/Content/Shaders/Surfaces/Toon.hlsl) 的 `ToonRamp`、`UseRamp`、`SphereMap` 和 `SphereMode` 参数。渲染图分配资源后才将 Bindless 索引写入本次绘制的参数缓冲。

## 截图和验证

在仓库根目录用 `-WithTests` 编译完整解决方案，再按需运行下列测试。每次运行创建新的证据目录，截图命令会拒绝覆盖已有文件。`--frames` 控制总帧数，`--frames-in-flight` 控制在途帧数，默认值为 3。

```powershell
.\Build.bat -WithTests
$bin = ".\Build\Bin\Dist"
$project = ".\Projects\HatsuneMiku\HatsuneMiku.project"
$run = Join-Path "Build\Evidence" ([Guid]::NewGuid().ToString("N"))
& "$bin\RenderGraphTests.exe"
& "$bin\SceneAssetTests.exe" $project
& "$bin\EditorScenePanelsTests.exe"
& "$bin\EditorScenePanelsTests.exe" --capture-details $project "$run\details.png"
& "$bin\EditorScenePanelsTests.exe" --capture-batch $project "$run\batch.png"
& "$bin\RenderSmokeTests.exe" "$run\smoke" .
& "$bin\EditorSceneDocumentTests.exe" $project Characters/BreathYou/BreathYou.gltf "$run\documents" Build/Shaders
& "$bin\MikuEditorLauncher.exe" --project $project --frames 6 --frames-in-flight 2 --capture "$run\scene.png"
& "$bin\MikuEditorLauncher.exe" --project $project --frames 6 --capture-ui "$run\editor.png"
```

`scene.png` 用于检查渲染结果，`editor.png` 包含编辑器界面。GPU 冒烟测试覆盖连续帧、窗口尺寸变化、最小化恢复、组件编辑及还原后的像素一致性，并检查 D3D12 调试层。 支持 DXR 的设备还会验证三角形和程序化几何的命中、未命中及实例移动。Tier 1.1 及以上额外验证内联查询与 GPU 间接派发。

`EditorSceneDocumentTests` 在测试副本中生成含两个分段的小网格，验证命名属性的插值与缺失回退、实例绘制次数、拾取、撤销重做，以及保存、重新打开和项目搬动后的逐像素一致性。也可在主模型参数之后传入项目内自选模型的 Content 相对路径。
