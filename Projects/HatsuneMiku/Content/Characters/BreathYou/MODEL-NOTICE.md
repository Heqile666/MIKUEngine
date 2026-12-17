# Sour式初音未来 Breath You Ver.1.00

建模为 **Sour暄**，服装设计为 **しらこむぎ**（《初音ミク -Project DIVA- F 2nd》）。角色初音未来 © Crypton Future Media, INC.。原始模型于 2017 年 8 月 31 日发布，原包 SHA-1 为 `67709a074d7b5c19a70bb6be9479a7d09c21924a`。[作者配布页](https://bowlroll.net/file/146156) · [角色使用指南](https://piapro.jp/license/character_guideline)

本项目的网格与骨骼适配由 MIKUEngine 示例适配（Codex）完成。由 PMX 转为 glTF 2.0，转换坐标和单位，根据原始骨骼权重、手臂单链 IK 与关节 SDEF 蒙皮烘焙静态站姿，双臂下垂、肘部微屈、手指轻弯。使用原作彩色贴图，按原材质划分网格段。示例场景按 PMX 的原始材质索引为皮肤、头发、深色布料、红色布料与饰边、白色布料绑定五张原作 Toon 色阶。头发和花饰另使用原作的加法球面贴图。这七张 PNG 均由原包直接复制，保留原像素。DX12 的光照、色阶和视空间球面采样由引擎实现。骨骼版本保留 PMX 的 403 个骨骼、父子关系与原始顶点权重。glTF 节点以站姿作为默认姿势，骨骼版独立的几何缓冲保存 PMX 中性顶点、法线、原始逆绑定矩阵和 SDEF 支点。引擎按顶点类型执行 BDEF 线性混合或 SDEF 双骨球面变形。动画、物理和 MMD 约束求解属于原作运行环境；示例站姿已包含上述手臂 IK 的结果。原静态版本供既有场景使用。

项目封面 `Preview.png` 是上述模型在 MIKUEngine 中的渲染截图，沿用本页署名及使用规约。

[MotionStudy.map](../../Scenes/MotionStudy.map) 使用同一份模型展示两段由本项目制作的示例动作。重心移动作的源文件为 [WeightShift.vmd](../../../SourceAssets/Animations/WeightShift.vmd)，挥手动作保存在 [Wave.anim](../../Animations/Wave.anim)。演示截图和录屏沿用本页模型署名及使用规约。

VMD 导入器使用的原始 PMX 和原版 ReadMe 存放在项目的 [SourceAssets/Characters/BreathYou](../../../SourceAssets/Characters/BreathYou)。两份文件按原包字节保留，适用下方相同规约。

作者允许编辑和再分发，要求附原版 ReadMe 及改模者说明，禁止将部件移植到其他式的模型。作者禁止商业使用、R-18、政治或宗教用途、侮辱他人或国家的用途、冒称作者及有违公序良俗的用途。随附 ReadMe 为原包字节副本。[原作者 ReadMe](Licenses/ReadMe.txt)
