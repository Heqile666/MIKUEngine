# 角色二次运动与布料接入方案

开发任务、依赖与验收见[角色物理开发清单](CharacterSecondaryMotionWorklist.md)。

资产盘点基于 MIKUEngine `46f2b46` 和 HatsuneMiku 项目。本文记录选型与设计依据。P0、P1 的骨骼二次运动见[首版验证](SecondaryMotionValidation.md)，P2、P3 的裙摆约束网、代理布、分级与选型见[布料验证](ClothValidation.md)。

## 选型结论

**先在 CPU 端增加骨骼二次运动，把结果交给现有蒙皮。** 用发束验证惯性和碰撞，用局部弹簧验证软组织，用相邻骨链组成的约束网验证裙摆。近景出现骨链无法表达的折叠、拖尾或局部褶皱时，再为指定衣片增加低模代理布。保留 ozz 动画、IK、Morph、SDEF 和现有 DX12 绘制路径。旧地图默认关闭，按角色和动作启用。

| 用途 | 推荐实现与参考 | 接入取舍 |
| --- | --- | --- |
| 头发、缎带、挂件 | 参考 [VRM 1.0 SpringBone 规范](https://github.com/vrm-c/vrm-specification/blob/master/specification/VRMC_springBone-1.0/README.md) 的链、碰撞组、球和胶囊，以及 [UniVRM 运行时](https://github.com/vrm-c/UniVRM/blob/master/Packages/VRM10/Runtime/Components/Vrm10Runtime/Springbone/Vrm10FastSpringboneRuntime.cs) | 以项目的 C++17 和 GLM 实现，锚点取当前动画姿态。沿用 glTF 资产。UniVRM 为 [MIT](https://github.com/vrm-c/UniVRM/blob/master/LICENSE.txt)，Unity 组件仅作参考 |
| 胸部、大腿等局部软组织 | [解析阻尼弹簧](https://theorangeduck.com/page/spring-roll-call) 驱动少量辅助骨 | 美术调节频率、阻尼比、各轴最大偏移和混合权重。适合表现惯性和回弹，不能保证体积守恒或精确挤压 |
| 裙摆、披风和代理布 | [XPBD 原论文](https://matthias-research.github.io/pages/publications/XPBD.pdf) 与 [PositionBasedDynamics 的 C++ 实现](https://github.com/InteractiveComputerGraphics/PositionBasedDynamics/blob/master/PositionBasedDynamics/XPBD.cpp) | 复用距离和弯曲约束思路，小规模求解可直接用 GLM 实现。[参考库](https://github.com/InteractiveComputerGraphics/PositionBasedDynamics) 使用 Eigen 和 CMake，移植代码时保留 [MIT 声明](https://github.com/InteractiveComputerGraphics/PositionBasedDynamics/blob/master/LICENSE) |
| 后续要与场景刚体、布娃娃共用碰撞世界 | 首选评估 [Jolt Physics](https://github.com/jrouwe/JoltPhysics) 的 [SoftBody 蒙皮约束](https://jrouwe.github.io/JoltPhysics/class_soft_body_shared_settings_1_1_skinned.html) | 支持限制顶点离开蒙皮位置的距离和背面阻挡。接入要增加世界、碰撞层、调度、生命周期及网格映射。仅做角色内部跟随时，先保留求解接口。Jolt 为 [MIT](https://github.com/jrouwe/JoltPhysics/blob/master/LICENSE) |
| 需要复现 PMX 原始刚体关节效果 | 另设 [Saba 与 Bullet 离线烘焙](../Tools/MmdMotion/README.md) 路线 | 适合固定舞蹈和对照，预烘焙不能响应运行时外力。当前 Bullet 3.24 仅在可选导入器中链接 |

## 资产能支持哪些效果

检查了 [7 张独立地图](../Projects/HatsuneMiku/Content/Scenes) 和 4 个实际使用的主体蒙皮网格。表内为**直接影响至少一个被索引顶点的骨骼数**，括号里是命名匹配数。无直接权重的父骨仍可带动子骨，链尾可提供骨长和方向。

| 场景与主体 | 总骨数 | 头发 | 裙摆 | 胸部辅助 | 大腿辅助 |
| --- | ---: | ---: | ---: | ---: | ---: |
| BreathYou、MotionStudy · [BreathYou-Skeletal](../Projects/HatsuneMiku/Content/Characters/BreathYou/BreathYou-Skeletal.gltf) | 403 | 39（49） | 64（80） | 未匹配 | 未匹配 |
| Alf · [AlfPortrait](../Projects/HatsuneMiku/Content/Characters/Alf/AlfPortrait.gltf) | 433 | 48（68） | 41（51） | 4（6） | 4（6） |
| Feisi · [Feisi-Skeletal](../Projects/HatsuneMiku/Content/Characters/Feisi/Feisi-Skeletal.gltf) | 511 | 72（95） | 26（32） | 6（10） | 2（2） |
| Cinderella · [Cinderella-Skeletal](../Projects/HatsuneMiku/Content/Characters/Cinderella/Cinderella-Skeletal.gltf) | 511 | 157（157） | 57（57） | 4（4） | 2（4） |

- **头发和裙摆先试 MotionStudy**。同一资产的两个独立实体分别播放 `WeightShift` 与 `Wave`，目标发裙组均无轨。先启用左、右髮链和一圈裙摆。BreathYou 单人图没有播放器，可测静止、移动实体和手调骨骼。
- **局部软组织先试 Feisi**。`dyn_body_thigh01_l/r` 各影响 485、483 个去重源顶点，分布于 Skin、Stockings、SkirtShoes。两侧 `breast_01/02` 影响 Dress 和 Skin，`breast_add_01` 只影响 Skin。先驱动主辅助骨，检查衣物同步，再调附加骨。大腿辅助骨是叶骨，适合局部位移弹簧。
- **其他角色逐个验权重**。Alf 大腿候选的权重落在 Body01 服装槽，不能据此断定皮肤会动。Cinderella 的 `dyn_body_thigh01_bck_*` 由 pelvis 带动，自身无直接权重，子骨 `02` 才影响 Dress 与 Skin。缺少局部权重时，先在 DCC 增设辅助骨并给身体、衣物同步刷权重，或制作局部修正 Morph。避免驱动主腿骨、脊椎和 IK 控制骨。
- **静态场景单列**。[Miku.map](../Projects/HatsuneMiku/Content/Scenes/Miku.map) 的 14 个角色静态网格实体需先把分段、材质覆盖和变换迁到骨骼版。[Laevatein.map](../Projects/HatsuneMiku/Content/Scenes/Laevatein.map) 主体及附加层为静态网格，需要补骨架和权重或单独制作衣片代理与锚点。

### 动作覆盖决定开关

逐一读取 2,955 个 `.anim`，其中 2,289 个直接引用上表主体的骨架路径。其余 666 个使用其他引用，未纳入本表。下表每个部位统计至少一条**直接有权重的骨轨**相对首键发生超过 1° 局部旋转的片段数。同一动作可计入多个部位。

| 主体 | 同骨架片段 | 四组均无同名骨轨 | 头发变化 | 裙摆变化 | 胸部变化 | 大腿变化 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| BreathYou | 2 | 2 | 0 | 0 | 0 | 0 |
| Alf | 845 | 146 | 445 | 441 | 303 | 0 |
| Feisi | 656 | 165 | 424 | 396 | 326 | 0 |
| Cinderella | 786 | 180 | 492 | 474 | 320 | 10 |

**建议以整条链为单位保护已有动作。** Alf 的 Showcase 已有 48 条带权发骨和 41 条带权裙骨超过阈值。Cinderella 的 Showcase 对应 144 和 55 条。Feisi 的 Idle 对应 56 和 18 条，胸部和大腿组没有轨道，换成 Walk 后有 4 条带权胸部轨道超过阈值。

1. 绑定时用 [TargetBoneIndices](../Source/MikuEngine/Source/Engine/Animation/AnimationClip.h) 检查链内受控骨和无权重的驱动骨，排除作为固定锚点的头骨、骨盆等上游骨。默认有轨保留动画，无轨且配置启用时运行模拟。常量轨也可能固定了造型，保守保留。`constraintsBaked` 参与 IK 逻辑，不能代表物理已烘焙。
2. 允许覆盖为弱混合或替换。弱混合以当帧动画为目标，仅混入限幅后的相对偏移。替换时只剔除指定链的动画通道，保留父骨动作和用户手调。每根骨只有一个物理写入者。切片段时重建掩码并渐入。
3. 可直接试 [ObserveSIP](../Projects/HatsuneMiku/Content/Characters/Feisi/Animations/Library/Explore/Strafe/AN_Faessy_N_M_ObserveSIP.anim) 和 [CaptureSIP](../Projects/HatsuneMiku/Content/Characters/Feisi/Animations/Library/Explore/Strafe/AN_Faessy_N_M_CaptureSIP.anim)。两段均约 0.93 秒，头、骨盆、双腿有动作，四组均无轨，适合在同一角色上分组做开关对照。

本次逐片段表位于本机 `Build/Evidence/SecondaryMotion/ClipCoverage.csv`，可筛选“所有目标组均无轨”。按 glTF 的 indices、JOINTS_0、WEIGHTS_0 > 0 和 skin.joints 取骨名，忽略大小写分组为 `^dyn_(hair|pigtail)` 或含 `髮`、`^dyn_skirt` 或 `^スカート`、`^(chest_|breast_)`、`^dyn_body_thigh`。依照 [AnimationClip.cpp](../Source/MikuEngine/Source/Engine/Animation/AnimationClip.cpp) 读取普通键与 v3 压缩键。对归一化四元数计算 `2 acos(clamp(abs(dot(q0, qi)), 0, 1))`。统计仅用于初筛，未计平移、缩放或父骨传递的运动，无法判断摆动来自手工还是物理烘焙。

## 引擎接入

[World::Tick](../Source/MikuEngine/Source/Engine/World/World.cpp) 在动画之后推进[二次运动](../Source/MikuEngine/Source/Engine/World/SecondaryMotion.cpp)。**每个 World 中每个姿态源每次 Tick 只推进一次物理时间，所有查询复用同一结果。** 骨骼增量在 `ComposePose` 之后、`UpdateLocalPose` 之前合入。[World::GetPose](../Source/MikuEngine/Source/Engine/Animation/SkeletalMeshPose.cpp) 按需消费最终姿态，未启用的角色继续走原采样路径。

```text
World::Tick → AdvanceAnimations → 按 GetPoseSource 去重
  → ozz 采样 → ComposePose（手调、单链 IK）→ 基础姿态正向运动学
  → 骨骼碰撞体与锚点 → 固定步求解 → 合成最终局部姿态并缓存模拟版本

GetPose → 读取最终局部姿态或采样原动画
  → UpdateLocalPose（Morph、普通蒙皮或 SDEF）
  → 可选代理布回写 → 包围盒与动态几何更新 → 各视图、拾取
```

| 位置 | 需要的改动 |
| --- | --- |
| [World](../Source/MikuEngine/Source/Engine/World/World.h)、[AnimationPlayback](../Source/MikuEngine/Source/Engine/Animation/AnimationPlayback.cpp) | 新增 `Engine/World/SecondaryMotion.cpp` 管理时间、姿态源和实例状态。纯求解器放 `Engine/Animation`，只接收数组、变换和参数，遵守[模块边界](../Tests/CheckRenderingBoundaries.ps1)。用注册表当前世界变换，包含父实体的移动 |
| [MeshSkinning](../Source/MikuEngine/Source/Engine/Animation/MeshSkinning.cpp) | 抽出基础骨骼正向运动学，使用既有求值顺序和 `localBind × T × R × S`。空姿态补单位 BonePose。由父空间和参考矩阵反解局部增量，保留动画扭转和缩放。上一帧最终姿态只作差异比较，避免将模拟反复叠到下一帧基础姿态 |
| [SkeletalMeshPose](../Source/MikuEngine/Source/Engine/Animation/SkeletalMeshPose.cpp) | 调整无播放器早退和缓存条件，加入源实体、绑定版本、模拟版本。基础采样按源复用，跟随件消费同一组局部增量，各自处理蒙皮、Morph、骨骼材质输入和包围盒。沿用原有 `revision` 与 `pendingUpload` 通知渲染 |
| [Components](../Source/MikuEngine/Source/Engine/Components/Components.h)、[MapFile](../Source/MikuEngine/Source/Engine/Serialization/MapFile.cpp) | 建议给 SkeletalMeshComponent 增加可选配置引用、开关与权重，覆盖比较、读写、资源校验、编辑器引用迁移、撤销和[场景生成器](../Tools/CharacterResources/BuildScenes.py)。旧地图缺省关闭，仅保存配置，不保存瞬时速度 |

### 多角色、换场和编辑器

- 独立 `.secondarymotion` 配置记录版本、目标骨架、骨链、弹簧、碰撞组、权重和动作覆盖。加载时按骨名、层级和参考姿态解析到索引。骨缺失或链重复写入时停用受影响组并报出原因。分组增益、频率、阻尼和限位保存在地图组件中。
- 骨架、约束拓扑和配置可共享。粒子、速度、上帧锚点和累积时间由各 World 按姿态源实体独享。保留 `followParentPose` 现有同资产或同骨架同骨序校验。Feisi 眼层、Cinderella 发光层和浮剑跟随，手持剑及 Alf 步枪仍播独立动作。一个 `mesh.instances` 数组共享姿态，独立运动的角色用独立实体。
- 使用 1/120 秒固定步，每帧最多 4 步，每步至多 3 轮发链碰撞投影。各子步重新采样动画并插值世界变换，渲染帧只蒙皮一次。低于 30 fps 时将 4 次采样分布在整帧内，丢弃超额积分时间。超过约 100 ms、瞬移、镜像或突变缩放时回到基础姿态。小步长依据见 [Small Steps](https://matthias-research.github.io/pages/publications/smallsteps.pdf)。
- 暂停与隐藏关卡冻结，恢复时重对齐锚点。删除、卸载、换图、热重载、跟随关系变化时清除旧状态，尤其注意[重载网格可保留地址](../Source/MikuEngine/Source/Engine/World/LevelAssets.cpp)。编辑器[非实时模式不执行 Tick](../Source/MikuEditor/Source/Editor/EditorApplication.cpp)，拖时间轴、倒放和调参要立即作废旧结果。首版跳时显示目标基础姿态，精确预览再从固定检查点回放。循环接缝连续才保留速度。时间跳变同时使速度历史失效。

## 三类效果的实现

**发束。** 根固定在当前头骨或发根，尾点用 Verlet 预测，按动画方向回正，投影到固定骨长与摆角锥，和头、肩、躯干胶囊做碰撞后复核骨长。短刘海高回正、长发末端低回正。按父到子顺序从方向差得到摆动旋转。分叉处只选一个主方向或分支独立绑定，防止多条链改同一父骨。

### 胸部回弹与大腿软组织抖动

首版用左右胸、左右腿各一个三维弹簧，共四组位移和速度。以实际动作的加减速、转向和落地驱动。静止时平衡点就是原姿态，避免额外叠加静态重力造成下垂。只写辅助骨，躯干、髋、膝、脚和 IK 保持动画结果。

| 菲斯试调项 | 胸部短链 | 大腿叶骨 |
| --- | --- | --- |
| 采样位置 | 动画姿态下的 `breast_02_l/r` | 动画姿态下的 `dyn_body_thigh01_l/r` |
| 写入位置 | `breast_01_l/r` 局部平移，子骨自然继承 | `dyn_body_thigh01_l/r` 局部平移 |
| 固有频率 / 阻尼比 | 4.5 Hz / 0.65 | 7 Hz / 0.80 |
| 加速度增益 / 软限幅尺度 | 0.35 / 12 m/s² | 0.30 / 26 m/s²，沿腿长轴再乘 0.15 |
| 椭球半轴上限 | 躯干上下 10、左右 5、前后 6 mm | 沿髋膝轴 1、横截面两轴各 5 mm |

**胸部。** 菲斯每侧由 `spine_03 → breast_01` 分出 `breast_02` 和 `breast_add_01` 两支。取脊柱到颈部为上方向，左右主辅助骨的连线确定横向，正交化后得到胸廓坐标。只给 01 一次偏移，让 02 和只影响皮肤的 add 跟随。近景需要更细的形变时，再给 02 一小部分相对旋转，避免子骨重复接收整份位移。紧身衣和硬质饰品可用服装配置降低增益。

**大腿。** 每侧以 `thigh → calf` 确定长轴，将两髋连线投影到横截面生成侧向，退化时使用上一帧的方向。两根叶骨在父骨空间的局部 X 偏移符号相反，避免照抄左右 XYZ。以迈步、急停和触地引起的横向运动为主，限制轴向滑动。当前每侧只有一个局部控制点，若要表现不同区域的延迟或挤压，可在近景增加前侧、外侧、后侧的独立权重或修正 Morph。

**固定步实现。** 基础动画和 IK 求值后，从不含物理偏移的锚点获取世界位置。用 1/120 秒等间隔二阶差分估算加速度，先做时间常数 30 ms 的一阶低通，再按下式软限幅。投影到各组的正交轴后分别求解，轴向状态随身体坐标系转动。

```text
aSoft = aFiltered / sqrt(1 + dot(aFiltered, aFiltered) / A²)
ω = 2πf
x'' + 2ζω x' + ω² x = -gain × aSoftAxis
ΔT = inverse(mat3(parentWorld × localBind)) × Δworld
final.translation = base.translation + blend × ΔT
```

按每步恒定外力解析积分，越过椭球时投影回边界并移除向外的法向速度。限位使用模型尺度换算，矩阵奇异时停用该组。跳时、瞬移或重新绑定时重置位置历史与速度。基础动画已有同组轨道时，Auto 保留原轨。需要对照时，Replace 在采样锚点前屏蔽该组原轨，保留躯干和腿部动作。

**衣物穿插。** 菲斯左腿这根辅助骨对受影响 Skin、Stockings、SkirtShoes 源点的平均权重约为 0.364、0.259、0.231。单位缩放下单骨平移 5 mm，三个区域的平均位移约为 1.82、1.30、1.16 mm。三个区域的顶点集合不同，这些差值无法直接代表实际穿透深度。先查近邻表面间距和描边，局部穿插时限制该组幅度或把皮肤权重投射到贴身衣物。仅用身体胶囊不能保证紧贴皮肤的衣物不穿插。

#### 菲斯动作离线试算

直接读取 glTF 层级与六段 `.anim`，对平移做线性插值、旋转做最短弧归一化线性插值，计算基础骨骼世界位置。假设单位缩放、世界变换恒定，1 单位为 1 米，每段从静止单次播放。下表取左右两侧较大的辅助骨位移峰值。Walk、Run、Attack 为对照而在内存中屏蔽了原胸部轨道，项目文件未改动。结果未经过引擎蒙皮、碰撞和画面验证。

| 动作 | 胸部峰值 mm | 大腿峰值 mm |
| --- | ---: | ---: |
| Idle | 0.047 | 0.016 |
| Walk | 1.229 | 0.731 |
| Run | 3.496 | 1.704 |
| Attack | 5.478 | 3.613 |
| ObserveSIP | 0.619 | 0.418 |
| CaptureSIP | 0.511 | 0.329 |

Attack 在只使用椭球硬限位时，左右合计胸部触限 84 次、大腿触限 40 次。加上输入软限幅后分别为 1 次和 0 次。按每侧每个触限采样点计一次。明细位于本机 `Build/Evidence/SecondaryMotion/FeisiSpringProbe.csv`。首轮验收应对比原动画、关闭效果和替换模式，查看急停收敛、衣物表面间距以及膝踝轨迹有无变化。

### 裙摆和布料

1. **骨链约束网**。腰部锚定，沿列保长，邻列设横向距离、斜向抗剪和弯曲约束，腿部用随骨胶囊。只按真实连接闭环，开衩与不同衣层分开。XPBD 用柔度除以步长平方，每个子步清零乘子、迭代内累积。将结果拟合回骨链，复用现有蒙皮。
2. **低模代理布**。只给近景指定衣片离线建连续三角网，绘制固定区和最大偏移，配置拉伸、弯曲、碰撞厚度和背面限制。用代理三角形重心坐标及法向偏移，将相对当帧蒙皮目标的差量传给高模。首版碰撞范围为角色自身球和胶囊，完整布料自碰撞、多层互碰、角色间碰撞和地面拖曳需单独评估。相同区域避免同时施加两档位移。

[Breath You.pmx](../Projects/HatsuneMiku/SourceAssets/Characters/BreathYou/Breath%20You.pmx) 含 234 个刚体、300 个关节。裙摆有 16 列、每列 5 个骨节点，64 个刚体和 128 个关节，横向连接含第 15 列到第 0 列。[当前读取补丁](../Tools/MmdMotion/SabaReaders.patch) 略过刚体与关节段。建议独立离线解析并校验索引、长度、单位、坐标轴与参考姿态，提取拓扑和碰撞体，刚体弹簧系数需重新标定。

[灰姑娘和菲斯的绑定网格](../Tools/CharacterResources/README.md) 已保留截帧衣料形变。先校准静止目标，防止再次下垂。[glTF 导入](../Source/MikuEngine/Source/Engine/AssetManagement/Importers/GltfSceneImporter.cpp) 会按三角形展开角点。灰姑娘 DressTrain 和 DressTrainOutline 共用 POSITION 130，索引分别为 14 和 109。导入时保留节点、源点到所有渲染角点的映射，共用代理绑定，避免描边开裂。每帧从干净的蒙皮基准回写，合并本帧和上帧受影响块，更新法线、切线、块及分段包围盒、上传范围和版本，同时核对[拾取](../Source/MikuEngine/Source/Engine/World/WorldCollision.cpp)、阴影、描边及[速度历史](../Source/MikuEngine/Source/Rendering/Renderer/Passes/MeshVelocity.cpp)。

## 交付顺序与验收

| 阶段 | 可验证的结果 |
| --- | --- |
| 1 · 发链与基础调度 | MotionStudy 两个实体独立启停、跳时和切动作。一个角色加预览、拾取或第二视口后，步数与结果不变。BreathYou 无播放器时随实体移动，静止后收敛 |
| 2 · 软组织与动作保护 | Feisi 先用 ObserveSIP，依次切 Idle、Walk，检查有轨组自动让给动画，皮肤与服装同步。Alf、Cinderella 展示动作保持原样，附件与独立武器无错位 |
| 3 · 裙摆网 | MotionStudy 检查腰部固定、跨列连接、屈膝穿透和循环稳定性。调试视图画骨链、球、胶囊、限位和当前轨道掩码。原地图灯光未投影，另开投影验证 |
| 4 · 近景代理布 | 用 Cinderella 的 DressTrain 单独验证。对照原姿态、转身和跳时，检查描边、阴影、拾取与包围盒。仅在骨链效果不足且性能预算允许时推进 |

性能先分项测量。现有 [SceneVertex](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/SceneVertex.h) 为 72 字节，首次[创建动态几何](../Source/MikuEngine/Source/Rendering/Renderer/Resources/RenderResources.cpp) 会上传完整顶点缓冲，随后按 256 顶点块[合并范围](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/MeshVertexRange.cpp)。按主体角点数推算，单份完整缓冲约为 BreathYou 27.56、Alf 39.56、Feisi 44.11、Cinderella 50.09 MiB。此为容量估算，实际每帧增量需要实测。避免每子步全量蒙皮或复制。

建议在相同机器、机位和动作下，比较关闭、仅骨链和增加代理布三档。用 `--profile` 记录 1、2、4 个独立角色的帧耗时，另加求解、蒙皮、脏块数、上传字节与 P95 统计。近景全开，中景减链并关闭代理布，远景回到动画。按最重要视图统一决定质量，切档渐变。用 `--frames` 配合 `--fixed-fps` 在 30、60、120 fps 比较同一模拟时刻的骨长、末端位置和穿透量，长帧、暂停、热重载和切图后不得出现非有限值或残留速度。

扩展 [EditorSceneDocumentTests](../Tests/EditorSceneDocumentTests.cpp) 的双实例、跟随、拆分和往返跳时用例，[SceneAssetTests](../Tests/SceneAssetTests.cpp) 的存取与流送用例，以及 [RenderSmokeTests](../Tests/RenderSmokeTests.cpp) 的动态几何与拾取用例。总开关关闭时，七张地图应保持原始姿态和既有截图基准。
