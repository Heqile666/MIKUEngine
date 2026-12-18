# 《白银之城》PC 客户端资源获取与核对

本文记录国服 Windows 客户端 `1.0.0.25` 的一次实际导出。**要在 Miku 中查看角色**，拉取 Git LFS 资源后直接打开 [Alf.map](../../Projects/HatsuneMiku/Content/Scenes/Alf.map)、[Cinderella.map](../../Projects/HatsuneMiku/Content/Scenes/Cinderella.map) 或 [Feisi.map](../../Projects/HatsuneMiku/Content/Scenes/Feisi.map)。**已有 `CharacterResources` 导出目录**，可直接跳到[核对与导入](#核对与导入)。下面的客户端读取流程用于追溯来源、补缺和复查版本差异。

## 先分清三份数据

| 位置 | 内容 | 查什么 |
| --- | --- | --- |
| 本机游戏安装目录 | Windows 基础包及更新包 | 原始资源路径、容器、版本 |
| 导出工作树的 `Build/CharacterResources/<角色>/` | `Client/`、来源清单，以及部分角色的 `Project/` 快照 | 原始网格、动作、实例参数、字节码与音频 |
| [Projects/HatsuneMiku/Content](../../Projects/HatsuneMiku/Content) | 转换后的游戏工程资源 | 实际加载的网格、`.mat`、HLSL、动画与地图 |

灰姑娘和菲斯的 `project-manifest.json` 指向工程提交 [d86dcbe](https://github.com/Heqile666/MIKUEngine/commit/d86dcbe24bfa620a37e13455313c6582ffb27379)。其中的展示网格和 HLSL 来自当时的工作树。阿芙没有这份快照。核对客户端来源时看 `Client/` 和对应的 `ObjectPath`。

## 挂载和定位

当时用 .NET SDK `10.0.100` 构建本地 C# 控制台工具，引用同一提交的 `CUE4Parse` 和 `CUE4Parse-Conversion`。记录版本时同时保存客户端构建号、解析器提交、分区和容器清单。只处理有权使用的本地数据，配置文件留在本机。

1. 将读取根目录设为 `E:\SilverPalaceLauncherCN\Silver Palace\SilverPalace` 或本机对应目录。检查 `Content\Paks`、`Saved\PersistentDownloadDir\Paks`，以及存在的 `Saved\Paks`、`Saved\StartupDownloadDir\Paks`。保留同组 `.pak`、`.utoc` 和 `.ucas` 的目录关系。
2. 选择 `EGame.GAME_SilverPalace` 和 `ETexturePlatform.DesktopMobile`，通过 `DefaultFileProvider` 递归扫描，调用 `Initialize()`，加载匹配本地构建的国服归档配置，再执行 `PostMount()`。保存挂载统计、未挂载容器名称及索引。该版本警察局清单记录了 1,377 个已挂载容器、5 个未挂载容器、744,305 个索引文件。其他版本应以各自清单为准。
3. 在虚拟路径里搜索角色内部名，再按对象类型筛选。对同一逻辑资源记录实际来源包。Shader 库还要保留各补丁容器中的同名条目，索引和程序数据可能分属不同容器。

| 项目目录 | 客户端内部名 | Wwise 编号 | GLB | 参考骨架 | 材质 | PNG | 动作 | WAV | Shader Map | SM5 / SM6 |
| --- | --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 阿芙 `Alf` | `Alf` | `C04` | 10 | 6 | 38 | 91 | 1,042 | 294 | 78 | 575 / 780 |
| 灰姑娘 `Cinderella` | `Ashley` | `C01` | 33 | 17 | 69 | 193 | 1,606 | 547 | 112 | 952 / 1,252 |
| 菲斯 `Feisi` | `Faessy` | `C14` | 13 | 5 | 24 | 68 | 660 | 244 | 52 | 470 / 624 |
| 按角色合计 | | | 56 | 28 | 131 | 352 | 3,308 | 1,085 | 242 | 1,997 / 2,656 |

统计来自角色根目录的 `manifest.json`、`audio-manifest.json` 和 `Client/Shaders/manifest.json`。跨角色共用的程序在各自包中各计一次。

## 按资源类型导出

下表中的路径以 `SilverPalace/Content/ArtRes/` 为起点，`<角色>` 使用上表的客户端内部名。

| 目标 | 搜索位置 | 处理方法 |
| --- | --- | --- |
| 模型与材质 | `CharRes/Hero/<角色>/` 下的 `Meshes`、`Materials`、`Textures` | 排除 `_Physics`。按对象类型取网格、材质接口和贴图，用 glTF 2.0 导出带蒙皮的 GLB，另存材质 JSON 和 PNG。单独把 `USkeleton` 导出为 UEFormat 的 `.uemodel`。 |
| 角色动作 | `AnimRes/Hero/<角色>/` | 读取 `UAnimSequence`，跳过独立 `Curves` 目录和 `_Montage`，每批 40 个候选包，保存 `.ueanim`。 |
| 展示动作与灯光 | `LevelSequenceRes/CharShow/<角色>/` | 同时检查角色和武器的 `Anim`、灯光关卡 `Level`、灯光序列 `LGT` 和镜头 `Shot`。归档后展示动作可能在 `Client/Animations/Shared/` 下，按全名递归查找。 |
| 警察局外景 | `EnvRes/OpenWorld/PeerageDistrict/Assets/Buildings/Building_Special/PoliceOffice/PoliceOfficeA/Out/Meshes/` | 按 `UStaticMesh` 取 `Wall_07/05`、`Pillar_05/01`、`Roof_05/02`，共六个 GLB。此次未导出外景材质。来源包、LOD、三角数和尺寸见 `Build/SilverPalace/1.0.0.25/PoliceOfficeA/manifest.json`。 |

### 骨骼、武器和脸部数据

- 先核对 GLB 的 `skins`、`JOINTS_0`、`WEIGHTS_0` 和逆绑定矩阵。角色与武器有同名骨骼时，还要比较关节顺序和父子关系。项目按 GLB 实际蒙皮骨架生成 `.skeleton`。
- 灰姑娘的 `SK_AshleyDefault_C_Sword01` 和主体共用 511 骨，背后的刀链跟随 `AN_Ashley_U_Attrs_Loop`。`Sword02` 有独立的 9 骨，手持剑用 `AN_AshleySword02_U_Attrs_Loop`。两段均为 8 秒，使用同一时间起点。普通待机缺少连续的刀链展示轨道。对应实现见 [ImportAnimations.py](ImportAnimations.py) 和 [SkinPortraits.py](SkinPortraits.py)。
- 阿芙的展示动作配对为 `AN_Alf_U_Attrs_Loop` 和 `AN_AlfRifle01_U_Attrs_Loop`。脸部 24 个采样点直接读取展示脸 `SK_AlfDefault_U_Face01` 的 `ComponentPreSettings.CartoonFaceSamplePoint`，保留原顺序，见 [AlfPortrait.json](AlfPortrait.json)。[AlfLighting.json](AlfLighting.json) 记录灯光、镜头、序列和时间范围。缺少同机位 PC 截帧的部分见[角色资源接入](README.md)。

### 语音和音效

1. 从角色的 `InstanceCharacterData` 音频配置、Montage 和 Notify 的包依赖中查找 `AKE_Play_*`，交叉确认 `C01/C04/C14`。在 `SilverPalace/Content/Audio/WwiseAudio/Events/` 搜索内部名、别名及编号。菲斯的音频名也可能使用 `Feys` 或 `Feisi`。
2. 用 Wwise 事件解析关联的 WEM，按媒体内容 SHA-256 去重，保留多事件到同一媒体的关系和语言。用 vgmstream 将 WEM 解码为 PCM WAV，逐个校验采样率、声道和帧数。示例命令为 `vgmstream-cli.exe -o clip.wav clip.wem`。
3. 将 WAV 放在 `Client/Audio/<语言或类别>/`，在 `audio-manifest.json` 记录 `SourceMedia`、`Events` 和 `VerifiedWav`。三位角色合计 1,085 个 WAV，解码失败数为零。阿芙另有 7 个仅包含事件元数据的 BNK，保留于 `EventBanks`，不计入 WAV 数。用 [ImportVoices.py](ImportVoices.py) 生成项目的 `.voices` 索引。

## 从材质实例追到 Shader

1. 打开 `ReadShaderMaps`，从 `UMaterialInterface` 的 `LoadedMaterialResources` 查 `LoadedShaderMap.ResourceHash`。实例没有可读映射时沿父材质向上查找，记录原实例、实际 `ShaderOwner`、平台和全部 `MapHash`。贴图和标量实参仍按实例继承关系解析。
2. 在基础包和补丁包的 `.ushaderbytecode` 库中，用 `MapHash` 查 `ShaderIndices`、程序组和 IoStore 数据块。按组解压并按成员偏移切分，校验容器边界，保留 Pass 到程序的映射。分别记录索引所在的 `LibraryContainer` 和程序所在的 `BytecodeContainer`。
3. 检查 D3D 容器内部的 `DXIL` 或 `SHEX/SHDR` 区块。只看文件头的 `DXBC` 四个字符无法区分两类程序。归档按 `Client/Shaders/Bytecode/<平台>/<阶段>/<ShaderHash>.dxil` 或 `.dxbc` 存放。此批 131 份材质均找到关联，三个角色的 `UnmatchedMaps` 均为空。
4. 用 [ShaderBindings.csv](ShaderBindings.csv) 按材质名查平台和签名，再对照 [CapturePrograms.csv](CapturePrograms.csv) 的实测事件。客户端提供的是编译后的程序。离线反编译会得到便于分析的 HLSL，运行时编译的是项目 `.mat` 引用的适配版 HLSL。工具链、常量缓冲区和已知精度差异见 [Shaders.md](Shaders.md)。

**实例追踪示例**　阿芙的 `MI_AlfDefault_C_Body01_B02` 继承 `M_Pantyhose`，有两个 SM6 映射。下面的 PowerShell 在导出清单中核对[项目绑定表](AlfSurfaceBindings.json)选择的像素程序。只取第一个映射会漏掉这个程序。

```powershell
$resources = "../sandlance/Build/CharacterResources"
$tools = "Tools/CharacterResources"
$source = Get-Content "$resources/Alf/Client/Shaders/manifest.json" -Raw -Encoding UTF8 | ConvertFrom-Json
$slot = "MI_AlfDefault_C_Body01_B02"
$binding = (Get-Content "$tools/AlfSurfaceBindings.json" -Raw -Encoding UTF8 | ConvertFrom-Json).$slot
$links = $source.MaterialBindings | Where-Object { $_.Material -eq $slot -and $_.Platform -eq "PCD3D_SM6" }
if ($binding.shaderMap -notin $links.MapHash) { throw "Shader Map missing for $slot" }
$map = $source.ShaderMaps | Where-Object { $_.MapHash -eq $binding.shaderMap }
$program = $source.Programs | Where-Object { $_.ShaderHash -eq $binding.program -and $_.Id -in $map.Programs }
if (!$program -or $program.Stage -ne "Pixel") { throw "Pixel program missing for $slot" }
$map | Select-Object MapHash, LibraryContainer
$program | Select-Object File, BytecodeContainer
```

在这份导出中，索引来自 `pakchunk1-ShaderBytecode-WindowsClient_10_P.utoc`，程序来自 `pakchunk1-ShaderBytecode-WindowsClient.utoc`。可继续对照 [C_Body01_B02.mat](../../Projects/HatsuneMiku/Content/Characters/Alf/Materials/C_Body01_B02.mat) 和 [Stockings.hlsl](../../Projects/HatsuneMiku/Content/Characters/Alf/Shaders/Generated/Stockings.hlsl) 中的程序摘要。

## 当时的本机工具

下列名称是当时自行编写的 .NET 控制台项目，保存在导出机器的 `%TEMP%\SilverPalaceRead-*\` 工作目录中。它们和本地配置都未纳入仓库。临时目录可能被清理。仅克隆本仓库或安装 CUE4Parse 无法直接执行这些命令。

若仍有这些项目，可按 `dotnet <工具名>.dll <客户端根目录> <本地配置文件> <独立输出目录> [附加参数]` 调用 Release 版本。各模式使用不同输出目录，以免覆盖同名清单。

| 工具 | 附加参数示例 | 用途 |
| --- | --- | --- |
| `RoleProbe` | 无 | 按候选名输出 `roles-index.json`，定位到实际资源路径后再核对内部名 |
| `RoleBundle` | `mesh Ashley`、`anim-test Ashley`、`anim Ashley` | 分别导出模型与骨架、少量试样、完整动画，检查各自的 `source-manifest.json` 和 `Errors` |
| `RoleBundle` | `bindings Alf`、`audio-probe Alf`、`audio Alf C04` | 核对三位角色的事件关联、检查阿芙事件名、提取关联媒体 |
| `RoleShaderRead` | 无 | 一次扫描三位角色，输出各自的 `Bytecode/`、`manifest.json` 及汇总 `diagnostics.json` |
| `AssetRead` | `probe` 或省略 | 先检查静态网格候选，再导出警察局外景，核对清单中的 `SourcePackage` |

当时的 `Pack-CharacterModels.ps1 -Scratch <临时根目录> -Workspace <导出工作树>` 读取 `ashley-mesh/ashley-anim`、`faessy-mesh/faessy-anim`、`alf-mesh/alf-animations` 六个独立目录，按扩展名整理模型、参考骨架、材质、贴图和动画。音频、Shader 另行归档，最后将两份子清单的相对路径和统计补入角色根清单。重复打包时先在新目录核对，防止覆盖补充字段。

## 核对与导入

在仓库根目录执行。把 `$resources` 改为本机包含三个角色目录的导出根路径。下面的检查不会重写角色资源。前两条需要导出包，最后一条只读取已导入的工程。

```powershell
$resources = "../sandlance/Build/CharacterResources"
$tools = "Tools/CharacterResources"
python "$tools/ShaderArchive.py" $resources --check
python "$tools/ImportModels.py" $resources --verify
python "$tools/CheckScenes.py" --all-models
```

本次导入将 56 个 GLB 组合为 38 个客户端 glTF 和 35 套项目骨架。3,308 个动作中，2,932 个进入动作库，345 个缺少有效骨骼变化，31 个缺少匹配骨架。逐项原因见 [AnimationExclusions.csv](AnimationExclusions.csv)。有意重新生成项目资源时，按[重新生成和验证](README.md#重新生成和验证)依次处理模型、动画、音频、展示蒙皮和地图。

## 工具和参考链接

- [CUE4Parse 的 Silver Palace 适配提交 cdfa8a2](https://github.com/FabianFG/CUE4Parse/commit/cdfa8a2d2cb351331b017f15e0deeca53dc6ea6f) 对应清单中的解析器版本。
- [国服归档配置的格式与使用说明](https://github.com/formagGinoo/silverpalace-keys#usage) 用于核对分区和配置结构。历史导出使用 CN 配置，仓库不保存密钥值。
- [FModel 的 Silver Palace 更新](https://github.com/4sval/FModel/commit/394a2445) 和 [SilverPalaceExtractor 导出验证记录](https://github.com/Wrhyija1379/SilverPalaceExtractor/blob/main/docs/VALIDATION.md) 可供交叉检查。
- [vgmstream r2168](https://github.com/vgmstream/vgmstream/releases/tag/r2168) 是本次 WEM 转 WAV 使用的版本。
