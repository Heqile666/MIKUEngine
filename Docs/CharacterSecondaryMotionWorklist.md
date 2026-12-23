# 角色物理开发清单

配套[技术方案](CharacterSecondaryMotion.md)，基线为 `46f2b46`。P0、P1 见[首版验证记录](SecondaryMotionValidation.md)。P2、P3 见[裙摆与拖尾验证](ClothValidation.md)。原有地图默认关闭。E03 的 Laevatein 部分和 E04 属于选型评估，未将静态角色重绑或跨角色刚体世界纳入运行时。

| 里程碑 | 任务 | 交付结果 |
| --- | --- | --- |
| P0 基础接入 | A01–A07 | 物理按动画时间推进，旧场景默认关闭 |
| P1 首版实时效果 | B01–B07、C01–C04 | 头发、胸部和大腿可单独调节，完成多角色回归 |
| P2 裙摆 | D01–D04 | 骨链约束网、腿部碰撞和质量分级 |
| P3 按需扩展 | E01–E04 | 近景衣片、静态场景适配或场景物理选型 |

## 已有依据

- [x] 已检查七张地图、四个主体网格的骨架、权重及跟随关系，见[资产盘点](CharacterSecondaryMotion.md#资产能支持哪些效果)。
- [x] 已检查 2,955 个动作文件，其中 2,289 个直接引用四套主体骨架。筛选表位于本机 `Build/Evidence/SecondaryMotion/ClipCoverage.csv`。
- [x] 已用菲斯六段动作离线试算四组辅助骨弹簧，24 行结果位于本机 `Build/Evidence/SecondaryMotion/FeisiSpringProbe.csv`。运行时测试另覆盖起跑、转身、急停与重落地。穿插检查仅覆盖选定视角、样本点和胶囊。

## P0　基础接入

运行时入口见[实例调度](../Source/MikuEngine/Source/Engine/World/SecondaryMotion.cpp)、[配置绑定](../Source/MikuEngine/Source/Engine/Animation/SecondaryMotionBinding.cpp)和[求解器](../Source/MikuEngine/Source/Engine/Animation/SecondaryMotionSolver.cpp)。

- [x] **A01　建立开关关闭时的基线**。固定地图、动作、机位、时间和渲染设置，保存七张图的截图、代表骨变换、帧耗时和上传量。测试只修改临时地图副本。
- [x] **A02　定义角色配置**。新增可选 `.secondarymotion` 资产，记录骨架、骨链、分组、碰撞体、参数和动作覆盖。加载时验证骨名、层级、重复写入和参数范围。未配置时不开启，失配时报告具体组并回退动画。
- [x] **A03　提取基础姿态**。复用 ozz、手调和 IK，在 `ComposePose` 后获取未叠加物理的骨骼变换。处理无动画、空姿态、父实体变换和根运动。测试零增量时与原姿态一致。
- [x] **A04　调度与状态隔离**。在 `World::Tick` 的 `AdvanceAnimations` 之后按 `GetPoseSource` 去重。World 按源实体持有速度、锚点和时间余量。两个相同网格实体可独立播放，跟随件不重复求解。
- [x] **A05　固定步与回写**。初值 120 Hz、最多追赶 4 步。按子步时间取锚点，处理零子步和超长帧。局部偏移在 `UpdateLocalPose` 前合成，渲染帧只蒙皮一次。调整 `GetPose` 的无播放器早退条件，缓存纳入源实体和模拟版本，关闭后恢复原姿态。预览、拾取和额外视口不增加积分次数。
- [x] **A06　处理暂停与状态重置**。隐藏和暂停时冻结。跳时、倒放、非连续循环、瞬移、热重载、撤销和跟随关系变化时清理历史。删除、卸载和换图释放状态。非实时编辑器没有 Tick 时也能立即显示跳时结果。
- [x] **A07　保护已有动作**。按动作和整条受控骨链实现 Auto、Animation、Blend、Replace。Auto 默认保留已有轨道，排除固定上游锚点。Replace 只屏蔽被接管的轨道。用菲斯 Idle → Walk → Idle 验证掩码重建和渐入，原始 `.anim` 保持不变。

主要入口为 [World.cpp](../Source/MikuEngine/Source/Engine/World/World.cpp)、[AnimationPlayback.cpp](../Source/MikuEngine/Source/Engine/Animation/AnimationPlayback.cpp)、[SkeletalMeshPose.cpp](../Source/MikuEngine/Source/Engine/Animation/SkeletalMeshPose.cpp)、[MeshSkinning.cpp](../Source/MikuEngine/Source/Engine/Animation/MeshSkinning.cpp) 和 [LevelAssets.cpp](../Source/MikuEngine/Source/Engine/World/LevelAssets.cpp)。

## P1　首版实时效果

编辑器入口见[二次运动面板](../Source/MikuEditor/Source/Editor/Details/SecondaryMotionDetails.cpp)，多场景、帧率和性能验证见[集成测试](../Tests/SecondaryMotionTests.cpp)。

- [x] **B01　骨骼碰撞体**。配置头、肩、躯干、髋和大腿的球体及胶囊，支持分组和局部偏移。碰撞体跟随基础骨骼，支持旋转、缩放和子步插值。
- [x] **B02　发束与挂件**。实现 Verlet 预测、回正、阻尼、骨长、摆角和碰撞约束，保留骨骼扭转。MotionStudy 左右两实例独立启停，BreathYou 无动画时移动实体也能驱动发束。
- [x] **B03　软组织公共求解器**。实现三轴阻尼弹簧、加速度低通与软限幅、椭球限位、局部增量转换。测试静止回零、匀速、急停、冲击和长帧。起调参数及数值对照见[软组织方案](CharacterSecondaryMotion.md#胸部回弹与大腿软组织抖动)。
- [x] **B04　胸部回弹**。菲斯左右独立采样 `breast_02`，驱动 `breast_01`，02 和 add 继承。先用 ObserveSIP、CaptureSIP 验证无轨输入，再用 Walk、Run、Attack 比较原动画与替换模式。检查服装、皮肤和描边的相对位置。
- [x] **B05　大腿软组织**。菲斯驱动 `dyn_body_thigh01_l/r`，按髋膝轴限制纵向位移。对比起步、转身、急停和落地，检查丝袜与皮肤间距。开关前后膝踝轨迹必须一致。
- [x] **B06　角色预设与附件**。为 BreathYou、Feisi、Alf、Cinderella 分别配置实际有权重的部位。核对 Alf 服装权重及 Cinderella 的 pelvis 下挂链。眼层、发光层和浮剑跟随主体，步枪与手持剑保持独立播放器。
- [x] **B07　处理穿插与形变不足**。按近景回放记录穿插部位，先调限幅和碰撞体。仍有问题时再局部修正服装权重、增加辅助骨或修正 Morph，保证同一部位只叠加一次。

### 编辑器与首版验收

- [x] **C01　配置读写与资源管理**。更新组件相等比较、地图读写、引用检查、改名迁移、场景生成器与撤销重做。保存后重开，参数一致，瞬时物理状态不写入地图。
- [x] **C02　实时调参与调试显示**。Details 提供总开关、部位开关、模式、权重、频率、阻尼、增益、限位和重置。视口显示锚点、求解点、骨链、碰撞体、命中情况和当前轨道掩码。
- [x] **C03　多场景回归**。按下表完成对照。新增用例通过 `World::Tick` 推进时间，保留现有直接调用 `AdvanceAnimations` 的播放测试。对比单视口与额外预览、拾取时各源实体的子步计数和最终姿态。关掉物理后七张地图与 A01 基线一致，开启后无非法数值、跨角色串动、历史残影或重复步进。
- [x] **C04　性能与帧率验证**。同机同机位下用 1、2、4 个独立实体比较关／开，记录求解、蒙皮、脏块、上传量和帧耗时 P95。用 30、60、120 fps 在相同模拟时刻比较峰值、末端位置与收敛时间，记录偏差和测试环境。

| 场景 | 首版必查项 |
| --- | --- |
| MotionStudy | 同模型双实例、不同动作、单独暂停、额外视口与拾取 |
| BreathYou | 无播放器、手调骨骼、父实体移动、瞬移后复位 |
| Feisi | 六段动作、四组弹簧、已有骨轨保护、衣物同步 |
| Alf、Cinderella | 展示动作保持、跟随件同步、独立武器、Morph 和材质输入 |
| Miku、Laevatein | 静态模型保持原画面，不创建无效模拟 |
| 临时流送测试图 | 隐藏、恢复、卸载、重载、切换主图、复用实体编号 |

编辑器入口为 [MeshDetails.cpp](../Source/MikuEditor/Source/Editor/Details/MeshDetails.cpp)、[MapFile.cpp](../Source/MikuEngine/Source/Engine/Serialization/MapFile.cpp)、[MapAssetReferences.h](../Source/MikuEditor/Source/Editor/AssetTools/MapAssetReferences.h) 和 [BuildScenes.py](../Tools/CharacterResources/BuildScenes.py)。

按 [README 验证命令](../README.md#截图和验证) 构建并分别运行测试。重点扩展 [AnimationClipTests](../Tests/AnimationClipTests.cpp)、[EditorSceneDocumentTests](../Tests/EditorSceneDocumentTests.cpp)、[SceneAssetTests](../Tests/SceneAssetTests.cpp) 和 [RenderSmokeTests](../Tests/RenderSmokeTests.cpp)，同时执行[模块边界检查](../Tests/CheckRenderingBoundaries.ps1)。每次保留独立的截图与指标目录。

## P2　裙摆和轻量布料

数据由 [PMX 导入器](../Tools/MmdMotion/ExportPmxSkirt.py) 生成，运行时见 [SkirtMotion](../Source/MikuEngine/Source/Engine/Animation/SkirtMotion.cpp)，几何回归见 [SkirtMotionCases](../Tests/SkirtMotionCases.h)。实测低权重区域仍有部分三角形交叉。

- [x] **D01　离线拓扑导入**。从 Breath You PMX 提取裙摆连接和碰撞体，校验单位、坐标系、索引和骨名。对照 16 列、64 个裙摆刚体和 128 个裙摆关节，检查闭环与开衩。
- [x] **D02　XPBD 骨链网**。复用 B01，加入腰部固定、纵向保长、横向连接、抗剪、弯曲和腿部碰撞。先在 MotionStudy 验证屈膝、转身、循环和停止时的稳定性。
- [x] **D03　服装适配与渲染回归**。校准静止造型，避免截帧衣物重复下垂。检查穿透、描边、拾取、包围盒和投影。MotionStudy 需在测试副本中开启投影。
- [x] **D04　质量分级**。依据 C04 数据确定近、中、远景的链数与更新策略。多视口共享同一档位，切换平滑，复测多人帧耗时。

## P3　按需扩展

拖尾的[离线构建](../Tools/CharacterResources/BuildTrainCloth.py)、[运行时求解与回写](../Source/MikuEngine/Source/Engine/Animation/TrainCloth.cpp)和[回归测试](../Tests/TrainClothCases.h)已接入。另见[静态角色迁移与成本](StaticCharacterMotion.md)和[Jolt 选型实测](../Tools/PhysicsProbe/README.md)。

- [x] **E01　近景代理布**。若骨链无法表达拖尾折叠，用 Cinderella 的 DressTrain 做低模三角代理、约束、固定区和重心绑定，保留截帧细节，同一区域关闭骨链重复位移。
- [x] **E02　代理布回写**。保留源点到主体、描边角点的映射，从干净蒙皮基准更新法线、切线、前后帧脏块、包围盒、速度历史与上传范围。对照 DressTrainOutline，验收接缝、阴影和拾取。
- [x] **E03　静态角色适配**。需要动态效果时，Miku 迁移到骨骼版并核对分段材质。Laevatein 先评估补骨架、刷权重或独立衣片代理的成本。
- [x] **E04　场景交互选型**。出现角色互碰、地面拖曳、布娃娃或刚体交互需求时，再用同一测试场景评估 Jolt 的碰撞、性能与接入成本。
