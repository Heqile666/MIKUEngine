# 角色骨骼动画

选中带骨骼网格的实体，在动画编辑器点 `Open clip...`，输入动作名即可预览。选择器默认显示骨架匹配的片段。悬停查看完整路径，勾选 `Show incompatible clips` 可查看其他骨架及不兼容原因。

每个角色的 `Animations` 目录提供 `Idle.anim`、`Walk.anim`、`Run.anim` 和 `Attack.anim`。走、跑这两个示例去掉了根骨水平位移，便于在原地预览。`Library` 保留源动作的根骨位移，按战斗、探索、剧情、展示等用途分组。灰姑娘的 `Assistant` 和 `World` 动作需要对应的客户端骨架。武器动作也需要对应的武器网格。

在 `Alf.map` 中，阿芙和步枪分别播放 `Showcase.anim` 与 `ShowcaseRifle.anim`。它们来自同一段六秒展示序列，使用不同骨架。转换时将两套动作一起移到脚下原点，关卡加载时同时开播。替换角色动作不会自动生成配套武器动作。单独预览不持枪的动作时，在 Outliner 中隐藏 `Rifle`。

预览入场时，把阿芙的片段换成 `ShowcaseEnter.anim`，把 Rifle 的片段换成 `ShowcaseEnterRifle.anim`，从相同时间点播放。入场持续约 7.53 秒。循环展示和入场分别带 13 和 61 条表情曲线，驱动眨眼、眉毛、口形等变化。`AlfPortrait.gltf` 使用 `AlfShow.gltf` 的骨架和表情目标，面部和五官描边与主体共用相同的形变数据。

`Alf.map` 通过骨骼网格组件的 `boneRotationInputs`、`bonePositionInputs` 将 `head` 的旋转和位置传给 `HeadRotation`、`HeadPosition`。换动作时保留这两项绑定，让脸部阴影、眼睛和发丝随头部姿势更新。用[六个视角与姿势的检查命令](README.md#重新生成和验证)核对眨眼、瞄准和转身。

在 `Cinderella.map` 中，`Body` 播放 `Showcase.anim`，背后的 `Floating swords and chains` 共用主体的骨骼姿势。`Hand sword` 同步播放 `ShowcaseSword.anim`。两段动作分别来自 `AN_Ashley_U_Attrs_Loop` 和 `AN_AshleySword02_U_Attrs_Loop`，均为 8 秒、30 Hz。两套动作共用舞台原点，手持剑的动作已包含手腕位移。切换到普通待机或行走时，在 Outliner 隐藏这两个武器实体。普通移动动作没有配套的武器展示轨道。

## 重新导入

先按[模型说明](Materials.md)生成 glTF 和共享骨架。以下命令在仓库根目录执行，转换器只使用 Python 3.10 及以上版本的标准库。

```powershell
python Tools/CharacterResources/ImportAnimations.py ../sandlance/Build/CharacterResources
python Tools/CharacterResources/ImportAnimations.py ../sandlance/Build/CharacterResources --library --workers 8 --report Tools/CharacterResources/AnimationExclusions.csv
```

第一条命令生成三位角色各四个精选片段、阿芙的两对展示片段和灰姑娘的一对展示片段。第二条命令生成动作库和[排除清单](AnimationExclusions.csv)。可用 `--role Feisi` 限定单个角色，或用 `--content` 指定 Content 根目录。重建会覆盖同名文件。要保留手工修改，请先另存副本。单个角色的 `--report` 仅包含该角色。

| 角色 | 源片段 | 动作库 | 仅基准姿势或未提供有效骨骼变化 | 缺少对应骨架 |
|---|---:|---:|---:|---:|
| Alf | 1042 | 884 | 139 | 19 |
| Cinderella | 1606 | 1388 | 206 | 12 |
| Feisi | 660 | 660 | 0 | 0 |
| 合计 | 3308 | 2932 | 345 | 31 |

动作库包含独立的定格姿势。常规动作导入骨骼位置、旋转和缩放。部分动作的叠加通道以零缩放为基准，导入时按参考姿势烘焙为可独立播放的片段。转换器不执行动画蓝图。

阿芙的两段展示动作还会读取源文件的 `CURVES`。与 glTF 的 `extras.targetNames` 同名的曲线写入 `.anim` 的 `morphTracks`。播放时根据时间插值权重，在蒙皮前按权重叠加各目标的顶点位置增量。武器独立采样骨骼，无需表情轨道。

## 格式和验证

输入使用 [UEFormat 动画格式](https://github.com/h4lfheart/UEFormat/blob/main/docs/ueanim.md)。对应导出器以每通道数值变化为准写入关键帧，具体行为见资源清单所指版本的 [CUE4Parse UEAnim.cs](https://github.com/FabianFG/CUE4Parse/blob/cdfa8a2d2cb351331b017f15e0deeca53dc6ea6f/CUE4Parse-Conversion/Writers/UEFormat/UEAnim.cs)。转换器分别补齐各通道的保持帧，把厘米、Z 向上的源变换映射为米、Y 向上的 glTF 局部姿势，再求出相对于关节绑定姿势的偏移。

普通片段使用 `.anim` v2。动作库使用 v3，首行保留骨架引用，轨道按小端序打包后使用 Base64 写入 `samples`。每个样本以 16 位无符号帧号开始，接着按 `channels` 位掩码存储位置（1，三个浮点数）、四元数（2，四个归一化有符号 16 位整数）和缩放（4，三个浮点数）。缺省通道使用单位变换。引擎按需解码并使用同一套采样、缓存和蒙皮代码。编辑器保存时写出可直接修改的 v2 关键帧。

`SceneAssetTests` 覆盖压缩轨道、损坏输入、缩放插值、缓存失效与蒙皮。场景和角色联动检查见 [CheckScenes.py](CheckScenes.py)。
