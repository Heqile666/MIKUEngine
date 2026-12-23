# 角色资源接入

二次运动可直接使用项目内的预设。更换 Cinderella 网格后用 `python Tools/CharacterResources/BuildTrainCloth.py` 重新提取拖尾，追加 `--check` 只校验。详见[布料验证与对照截图](../../Docs/ClothValidation.md)和[Miku 骨骼场景生成](../../Docs/StaticCharacterMotion.md)。

在 `HatsuneMiku.project` 的内容浏览器打开 `Content/Scenes`。运行时所需文件都在项目内，原导出包和 Python 只在重建时使用。

需要定位原始资源或补查缺失数据时，先看[《白银之城》PC 客户端资源获取与核对](SilverPalace.md)。下文的导入步骤从整理好的 `CharacterResources` 目录开始。

| 场景 | 选择哪个实体 | 默认表现 | 语音和音效 |
| --- | --- | --- | ---: |
| [Alf.map](../../Projects/HatsuneMiku/Content/Scenes/Alf.map) | 阿芙 | 展示脸和步枪配套播放六秒循环，提供 Showcase、Full body 和 Portrait 三个机位 | 294 |
| [Cinderella.map](../../Projects/HatsuneMiku/Content/Scenes/Cinderella.map) | 灰姑娘 → Body | 麦克风和背后刀链随主体播放 `Showcase.anim`，可切换到 `Handheld close-up` 检查握持 | 547 |
| [Feisi.map](../../Projects/HatsuneMiku/Content/Scenes/Feisi.map) | 菲斯 | 在原舞台循环播放 `Idle.anim` | 244 |

## 换动作

在上表的地图中选中角色的骨骼网格，在动画编辑器的 **Open clip...** 中搜索 `Walk`、`Run` 或 `Attack`。列表按骨架过滤。预览无武器动作时，在 Outliner 隐藏阿芙的 `Rifle`，或灰姑娘的 `Hand sword` 和 `Floating swords and chains`。

灰姑娘和菲斯的眼部等附加网格开启 **Follow parent pose**，共用主体姿势。`SkinPortraits.py` 按三角形顶点和 UV 对应关系迁移权重。灰姑娘使用原展示动作匹配截帧，菲斯使用拟合姿势。生成的 `*-Skeletal.gltf` 复用原网格的材质和自定义顶点数据。少数无法对应的附件使用刚性跟随。原帧中的布料变形保留在网格中，未重建实时布料模拟和表情曲线驱动。

灰姑娘的背后武器和可见锁链使用 `SK_AshleyDefault_C_Sword01` 原始绑定位置和权重。`sword0_*` 对应原帧单独存放的备用链条，默认隐藏。手持剑 `Hand sword` 使用 `SK_AshleyDefault_C_Sword02` 的独立骨架。恢复截帧姿势时，隐藏 [Handheld microphone](../../Docs/CharacterRendering.md#灰姑娘的手持麦克风)，显示 `Hand sword`，在主体选择 `Capture.anim`，手持剑选择 `CaptureSword.anim`。

[模型与材质](Materials.md)列出各版本和骨架。[动作说明](Animations.md)记录 2,932 个动作库片段、格式和[未导入原因](AnimationExclusions.csv)。另有 12 个常用动作、6 个展示动作和 3 个截帧姿势。

## 阿芙的材质与舞台

[AlfPortrait.gltf](../../Projects/HatsuneMiku/Content/Characters/Alf/AlfPortrait.gltf) 和 [RiflePortrait.gltf](../../Projects/HatsuneMiku/Content/Characters/Alf/RiflePortrait.gltf) 直接绑定 [阿芙的 33 份展示材质](../../Projects/HatsuneMiku/Content/Characters/Alf/Materials)。其中 19 份用于主体和步枪，1 份用于刘海透射，13 份用于描边。单独打开模型也能看到 [Face.mat](../../Projects/HatsuneMiku/Content/Characters/Alf/Materials/Face.mat)、[FaceDetails.mat](../../Projects/HatsuneMiku/Content/Characters/Alf/Materials/FaceDetails.mat) 和 [Skin.mat](../../Projects/HatsuneMiku/Content/Characters/Alf/Materials/Skin.mat)。地图只覆盖发丝、服装和武器的部分光照与环境参数。

展示场景的机位、角色主光和两盏聚光灯来自阿芙属性页的循环序列。海岸、画板、月光与反射探针来自菲斯舞台。阿芙缺少同机位的 PC 截帧，环境和后处理仍按当前引擎适配。

下表按[客户端原始槽位](../../Projects/HatsuneMiku/Content/Characters/Alf/Client/Materials)统计 38 份材质，包含战斗脸、展示脸、LOD 和武器变体。展示模型使用其中一部分，再加上透射与描边所需的独立材质。程序选择和常量来源见[着色程序说明](Shaders.md)。

| 部位 | 材质数 | 使用的 HLSL |
| --- | ---: | --- |
| 脸和五官细节 | 4 | [Face.hlsl](../../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/Face.hlsl) |
| 皮肤 | 1 | [Skin.hlsl](../../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/Skin.hlsl) |
| 瞳孔和角膜 | 6 | [Iris.hlsl](../../Projects/HatsuneMiku/Content/Characters/Alf/Shaders/Generated/Iris.hlsl) 和 [Cornea.hlsl](../../Projects/HatsuneMiku/Content/Characters/Alf/Shaders/Generated/Cornea.hlsl) |
| 头发 | 2 | [Hair.hlsl](../../Projects/HatsuneMiku/Content/Characters/Alf/Shaders/Hair.hlsl) |
| 服装和头饰 | 4 | [Cloth.hlsl](../../Projects/HatsuneMiku/Content/Characters/Alf/Shaders/Cloth.hlsl) |
| 丝袜 | 1 | [Stockings.hlsl](../../Projects/HatsuneMiku/Content/Characters/Alf/Shaders/Generated/Stockings.hlsl) |
| 眼圈和睫毛投影 | 4 | [EyeSparkle.hlsl](../../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/EyeSparkle.hlsl) 和 [EyeMultiply.hlsl](../../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/EyeMultiply.hlsl) |
| 玻璃和反应器外壳 | 5 | [Glass.hlsl](../../Projects/HatsuneMiku/Content/Characters/Alf/Shaders/Generated/Glass.hlsl) |
| 流体导管 | 3 | [Colloid.hlsl](../../Projects/HatsuneMiku/Content/Characters/Alf/Shaders/Generated/Colloid.hlsl) |
| 武器与配件 | 7 | [Weapon.hlsl](../../Projects/HatsuneMiku/Content/Characters/Alf/Shaders/Weapon.hlsl) |
| 步枪镜片 | 1 | [Lens.hlsl](../../Projects/HatsuneMiku/Content/Characters/Alf/Shaders/Generated/Lens.hlsl) |

## 试听语音

在 **Details → Audio Source** 里选 **Language** 和 **Clip**，用 **Play**、**Pause**、**Resume** 和 **Stop** 控制播放。默认关闭 **Autoplay**。还可在任意实体上添加 **Audio Source**，将项目里的 `.voices` 或 `.wav` 拖到 **Library**。语言数量随源包而异。SFX 为音效，Unspecified 为源包未指定语言的条目。原样保留五个静音音效。

`.voices` 保存片段 ID、名称、语言、事件名及项目相对路径。组件只保留引用、选中片段、音量、循环和自动播放设置。World 管理各实体的运行时播放状态，按需读取 WAV，随组件、关卡和地图释放。后端是 Windows XAudio2，支持非空间化的 16 位 PCM 单声道和立体声。源包中的 Wwise 事件名作为索引保留，当前未执行音频银行里的混音、触发和口型逻辑。

设计参考 [Godot AudioStreamPlayer](https://docs.godotengine.org/en/stable/classes/class_audiostreamplayer.html) 的非空间播放，以及 Bevy 的 [AudioPlayer](https://docs.rs/bevy/latest/bevy/audio/struct.AudioPlayer.html) 和 [AudioSink](https://docs.rs/bevy/latest/bevy/audio/struct.AudioSink.html) 对音频资源与运行时控制的分工。

## 重新生成和验证

从仓库根目录执行。需要 Python 3.10 以上、NumPy 和 SciPy。重建会覆盖同名生成文件和 `Alf.map`，并更新 `Cinderella.map`、`Feisi.map` 中的角色引用。若已手工修改这些内容，先保留修改。二进制资源和批量动作库使用 Git LFS。

```powershell
$resources = "../sandlance/Build/CharacterResources"
python Tools/CharacterResources/ShaderArchive.py $resources --check
python Tools/CharacterResources/ImportModels.py $resources
python Tools/CharacterResources/ImportModels.py $resources --verify
python Tools/CharacterResources/ImportAnimations.py $resources
python Tools/CharacterResources/ImportAnimations.py $resources --library --workers 8 --report Tools/CharacterResources/AnimationExclusions.csv
python Tools/CharacterResources/ImportVoices.py $resources
python Tools/CharacterResources/SkinPortraits.py
python Tools/CharacterResources/BuildScenes.py
python Tools/CharacterResources/CheckScenes.py
```

构建 Dist 编辑器后，下列命令会渲染三个角色舞台，再分别切换到行走动作。单独验证行走时隐藏阿芙的步枪和灰姑娘的两组展示武器。`--all-models` 还会分批检查所有客户端模型和材质变体。验证使用独立场景副本，结束后自动删除。输出位于 `Build/Evidence/CharacterScenes`。

```powershell
python Tools/CharacterResources/CheckScenes.py --render Build/Bin/Dist/MikuEditorLauncher.exe --clip Walk --frames 24 --all-models
```

单独检查阿芙时，下面的命令会按每秒 60 帧采样，在同一输出目录生成持枪展示、面部特写、眨眼、全身、瞄准和转身六张实机图。前四张使用默认循环，最后两张同时切换到角色和步枪的[入场片段](Animations.md)。测试结束后保留原地图的机位和动作。

```powershell
python Tools/CharacterResources/CheckScenes.py --render Build/Bin/Dist/MikuEditorLauncher.exe --alf-views --output Build/Evidence/AlfViews
```
