# MIKUEngine 与 Blender 的模拟方案对照

以 [灰姑娘全曲场景](../Projects/HatsuneMiku/Content/Scenes/CinderellaMmdFull.map#L54) 为主，另核对仓库中的角色研究场景、求解器分支和渲染路径。记录于 2026-12-22。这里的“本片”指《FREELY TOMORROW》的 60 fps 录制。

**选型建议**　要边换动作边看效果，继续用 Hybrid 发束、Realtime 裙装和贴体软组织。要改善多层长裙的最终成片，先对同一段转身试引擎的 Baked，再与 Blender Cloth 烘焙对照。前者已有连续的边边碰撞，能直接验证穿层是否来自实时接触遗漏。Blender 便于改布片拓扑、固定权重和折皱参数。哪一套更好看，还缺同网格、同动作的测量和盲看。

## 从哪里开始看

| 观察到的现象 | 先查什么 | 对照时保持不变 |
|---|---|---|
| 发束中段像一根杆 | 先关发片修正观察骨链的局部转角，再逐层恢复发片、碰撞和跟随层 | 头部旋转输入、段长、重力和机位 |
| 发梢穿裙或前发钻肩 | 定位首次穿入的是骨段、蒙皮顶点还是跟随层。分别检查碰撞面覆盖、厚度和两帧间的扫掠 | 同一时刻最终衣面和发束位置 |
| 裙摆不动或像硬壳 | 先查求解器是否就绪，再量下摆相对蒙皮的位移。当前宜先单测折叠支撑 | 锚点、面密度、碰撞、重力、初始姿态 |
| 表情僵硬、手臂卡顿 | 对比 VMD 源关键帧和重定向骨轨，检查 IK、平滑、眼神及口型映射 | 关闭二次运动复查一次 |
| 编辑器卡，导出仍流畅 | 分开量物理、GPU 回读、CPU 蒙皮和渲染的耗时 | 固定角色数、物理质量、视角和采样步长 |
| 刘海中央出现黑楔 | 检查碰撞后发片内外层的顺序和背面描边 | 固定镜头、同一时刻的头部和手部姿态 |
| 裙摆附近闪白 | 分别检查织物高光和裙子背后的水面反射 | 同一套材质、机位、曝光与模拟预热 |

## 部件与开关

| 对象 | 灰姑娘全曲实际选择 | 仓库其他路径 | Blender 对照 |
|---|---|---|---|
| 后发、侧发和刘海 | Hybrid，约束系数 0.50，开启表面碰撞和自碰撞 | Legacy、Realtime、Pmx、Baked | 毛发动力学、曲线驱动或布条代理 |
| 裙摆和拖尾 | GPU 实时布料，Replace，Satin | 骨链和布片代理、CPU 离线烘焙 | Cloth，固定组、碰撞与点缓存 |
| 胸部和大腿 | 贴体四面体 VBD，左右分组 | 弹簧、代理四面体、XPBD、手绘软体 | Soft Body、布料压力、Surface Deform |
| 饰链和武器挂件 | 独立链节求解关闭 | JumpStudy 启用 | 刚体与关节约束 |
| 眼神、表情、口型、四肢 | VMD 重定向后播放骨轨 | 形态键、蒙皮、动画约束 | 骨架、约束与形态键 |
| 场景物体、粒子、水面 | 可见物体可作为发束障碍，场景没有粒子发射器，海岸为静态网格 | 网格查询、解析粒子运动 | 刚体、粒子、流体和海洋修改器按需选择 |

[枚举与默认值](../Source/MikuEngine/Source/Engine/Animation/SecondaryMotion.h#L12)分为三个选择器。顶层 `solver` 选择部分代理和软组织算法，`hairPhysics.solver` 控制发束，`garment` 控制服装。材质分区还可以有[局部配置](../Source/MikuEngine/Source/Engine/World/SecondaryMotion.cpp#L203)。`Replace`、`Blend` 和 `Auto` 决定动画与模拟如何组合，不能仅凭 `enabled` 判断末端是否真的参与了求解。

- [Cinderella.map](../Projects/HatsuneMiku/Content/Scenes/Cinderella.map#L67) 开启实时衣料，关闭头发和两组软组织。
- [HairStudy.map](../Projects/HatsuneMiku/Content/Scenes/HairStudy.map) 集中验证 Hybrid 发束，裙摆、拖尾和软组织组关闭。
- [JumpStudy.map](../Projects/HatsuneMiku/Content/Scenes/JumpStudy.map) 同时启用实时裙装、贴体组织和饰链，头发选择器缺省为 Legacy，组模式为 Auto。它适合查着地响应，不能直接代表全曲的发束效果。

## 同一帧里先算什么

1. [动作重定向](../Tools/MmdMotion/RetargetPmdDance.py#L73)读取 VMD 曲线，处理躯干和四肢、足部 IK、手臂避让，再把[表情](../Tools/MmdMotion/RetargetPmdDance.py#L164)转到面部骨骼。全片有 88 条骨轨，含 14 条[扭转和关节修正轨](../Tools/MmdMotion/RetargetPmdDance.py#L440)。[镜头](../Tools/MmdMotion/RetargetCamera.py#L212)单独适配身高、眼位和场景朝向。Blender 可用骨架动作与[形态键](https://docs.blender.org/manual/en/4.5/animation/shape_keys/workflow.html)表达这些输入。镜头的倾斜、推拉和切换会改变屏幕上的运动幅度。
2. [世界更新](../Source/MikuEngine/Source/Engine/World/SecondaryMotion.cpp#L533)按真实子步时间采样骨架，依次调用通用求解器、独立发束、贴体组织、裙骨、拖尾代理和密集布面。每条路径按绑定和开关执行。发束先于本步布面更新，不能假设两者已经在同一系统内相互施力。
3. [合成渲染姿态](../Source/MikuEngine/Source/Engine/Animation/SkeletalMeshPose.cpp#L381)时先处理贴体变形，在变形后的身体上修正衣料，再按最终表面修正发片，随后处理饰链、分区混合和跟随层。只拍骨骼可以判断关节有没有弯，但穿插验收必须再看最终网格。

[固定步长与分级](../Source/MikuEngine/Source/Engine/World/SecondaryMotion.cpp#L22)采用 120 Hz，每帧最多 4 步。60 fps 常规两步，30 fps 四步，更慢时会丢弃超额模拟时间。跳转和瞬移可能重置状态。[自动质量](../Source/MikuEngine/Source/Engine/World/SecondaryMotion.cpp#L26)按角色缩放归一化相机距离，近中档切换用 5.5 / 4.5，远档用 12 / 11，进出阈值不同以避免频繁切换。全曲锁定 Near，避免远镜头降档改变物理结果。

下文用 XPBD 表示带柔度与约束乘子的扩展位置动力学，用 VBD 表示逐顶点求解局部方程的顶点块下降。两者都有迭代次数和时间步长的影响。同名的刚度、阻尼或质量在 Blender 和引擎里未必具有相同单位。

### 动作与蒙皮复核

[腿部 IK](../Tools/MmdMotion/RetargetPmdDance.py#L323) 让膝盖的弯曲轴随大腿转动，接地高度由实际鞋底估算。全曲 60 Hz 回放中，右大腿单帧最大转角从 98.75° 降到 12.27°。两脚合计有 1,682 个低于地面超过 1 mm 的鞋底采样，修正后为 0。[回归检查](../Tools/MmdMotion/TestPmdDance.py) 的测量对象是完全由脚和脚掌骨骼驱动的顶点，不能推断帧间轨迹和全部衣物接触。

用 Blender 导入同一份 glTF，检查 175,570 个顶点的蒙皮，再把每根骨头的动画增量转换到 Blender 骨骼局部坐标系。在 23 个抽查姿势上，修复版骨架的 9 个关节点与独立前向运动学计算的最大误差约 0.0011 mm。取关节附近静长超过 2 mm 的网格边，逐姿势统计相对边长变化绝对值的第 95 百分位，再取平均。膝部从 37.46% 降到 32.08%，肘部从 14.52% 降到 13.51%，腕部从 11.04% 增至 11.28%。这是骨架蒙皮检查，未计入引擎二次运动。原始曲线的停顿和节奏仍然保留。

### 舞台与渲染复核

- 全曲动作中心对齐平坦沙面中央，运镜、固定机位和人物补光一起移动。以每帧每只鞋的最低点为样本，距离动作局部地面不足 1 cm 时，在实际沙面和水面网格上进行垂直求交。24,987 个近地样本中，至少一只脚落在水面范围内的帧数从 3,306 降到 0，步幅未缩放。
- 保持机位和动作不变单测材质。[裙身](../Projects/HatsuneMiku/Content/Characters/Cinderella/Shaders/Generated/Dress.hlsl#L855)和[拖尾](../Projects/HatsuneMiku/Content/Characters/Cinderella/Shaders/Generated/DressTrain.hlsl#L855)的两项纤维高光在掠射角平滑衰减并限制最小分母，防止折面产生异常亮斑。第 11885 帧局部 800 × 390 区域，RGB 三通道都超过 242 的像素从 8,189 降到 51。
- 裙子轮廓外的细亮点来自[水面的屏幕空间反射](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/Water.hlsl#L163)。只在灰姑娘舞台水面开启 `ReflectionOutlierFilter`，用周围八个采样的亮度和命中置信度减少孤立高亮。该处理也可能减弱少量真实反光。

## 头发、丝带与链饰

### 全曲的发束绑定

[CinderellaMmdFull](../Projects/HatsuneMiku/Content/Scenes/CinderellaMmdFull.map#L59) 的头发单独选用 `Hybrid`。上层 `VBD` 属于通用二次运动设置。`Replace` 屏蔽受控发骨的动画轨，保留头颈驱动，整体输出权重为 1。[头发参数](../Projects/HatsuneMiku/Content/Scenes/CinderellaMmdFull.map#L136)中 `constraintScale = 0.5` 调节求解过程，播放时没有混回 50% 的手工发骨动画。

[角色预设](../Projects/HatsuneMiku/Content/Characters/Cinderella/Cinderella-Skeletal.secondarymotion#L119)显式指定 21 条链，其中 14 条权重为 1，7 条为 0.78。长发包含细分骨 `__span` 和延长骨 `__strand`。[绑定器](../Source/MikuEngine/Source/Engine/Animation/SecondaryMotionBinding.cpp#L346)沿 `hair_main` 子树补齐尚未分配的分支，为符合条件的单骨估计虚拟末端。同骨架近景测试统计为 57 条链、253 根发骨。虚拟末端提供求解力臂，不增加蒙皮骨。

### 五条头发路径

| [模式](../Source/MikuEngine/Source/Engine/Animation/SecondaryMotion.h#L15) | 实际计算 |
|---|---|
| Legacy | [通用骨链求解器](../Source/MikuEngine/Source/Engine/Animation/SecondaryMotionSolver.cpp#L340)处理显式链、角度限位与胶囊接触。 |
| Realtime | [完整链集](../Source/MikuEngine/Source/Engine/Animation/HairPlayer.inl#L301)保留每节的朝向和弯扭响应，裁减链集时切换到位置式 XPBD。 |
| Baked | [离线杆模拟](../Source/MikuEngine/Source/Engine/Animation/HairPlayer.inl#L121)按约 60 Hz 采样，每个间隔四个子步，缓存旋转到 `.mhair`。烘焙时未传入场景动态障碍。 |
| Pmx | [Bullet 刚体](../Source/MikuEngine/Source/Engine/Animation/HairPmx.inl#L6)配六自由度弹簧关节，由引擎按导链构造。 |
| Hybrid | [按初始发束邻接关系](../Source/MikuEngine/Source/Engine/Animation/HairSheets.inl#L65)建立可滑移连接。近景正常步进时将 120 Hz 更新拆为两个子步，每子步做十轮弯曲、束间耦合、长度和接触迭代，再输出骨骼旋转。 |

### 50% 对哪些量生效

令 `k = constraintScale`。[弯曲与限角](../Source/MikuEngine/Source/Engine/Animation/HairSheets.inl#L120)按曲率缩放。当前弯曲柔度约为原来的两倍，原角限 θ 放宽到 `2 atan(tan(θ/2) / k)`。[求解循环](../Source/MikuEngine/Source/Engine/Animation/HairSheets.inl#L302)还将 k 用于附着回弹、相对阻尼、束间拉力、剪切耗散、扭转及输出平滑时间。部分响应经过指数换算，发梢位移不会按比例变化。`shapeMemory = 0.6` 仍定义目标曲率。

肩前两束的[贴肩系数](../Projects/HatsuneMiku/Content/Characters/Cinderella/Cinderella-Skeletal.secondarymotion#L90)由 0.94 [降到 0.47](../Source/MikuEngine/Source/Engine/Animation/HairSurface.inl#L347)，实际拉回量还受距离和遮挡限制。继续降到零会同时失去贴肩牵引。发根锚点、节长、重力、气动阻力、[束间排斥](../Source/MikuEngine/Source/Engine/Animation/HairDynamics.h#L104)和碰撞保持有效。只想让长发更软时，宜把贴肩系数独立调节。

分档测试时可固定频率 0.8 Hz、阻尼 0.6、惯性增益 1.8，只改变 k。观察急转后发根与发梢依次改变方向的时间、停步后的回摆次数以及肩前发束离开衣服的距离。当前 `flowLift = 0`，运动气流和惯性仍在起作用。若跑动时长发持续抬高，可单独检查[气流计算](../Source/MikuEngine/Source/Engine/Animation/HairSheets.inl#L179)和裙摆接触造成的上推。

### 碰撞和附件的边界

1. [导链接触](../Source/MikuEngine/Source/Engine/Animation/HairRods.h#L386)检查非相邻发段自碰和按掩码筛选的身体胶囊。对[可见场景网格](../Source/MikuEngine/Source/Engine/World/SecondaryMotion.cpp#L471)检测发段中点和末端的运动。其他蒙皮物体可能使用上一份姿态，细小物体仍可能从采样点之间漏过。
2. [发片修正](../Source/MikuEngine/Source/Engine/Animation/HairSurface.inl#L560)在蒙皮和服装更新后检查顶点与三角形中心，结合局部包络、边长限制和贴肩滑移。目标包括脸、皮肤、裙身、拖尾和金饰，配置间隙为 3 mm。发光层跟随修正。宽发片高速扫过裙边时，骨长准确也不能保证整片无穿插。
   [内外层配对](../Source/MikuEngine/Source/Engine/Animation/HairSurface.inl#L75)只检查同一发片上局部相邻且法线相向的表面，跳过头皮锚点。[厚度保护](../Source/MikuEngine/Source/Engine/Animation/HairSurface.inl#L770)只传递压缩方向的修正，允许切向滑动。旧版受挤时内层越过外层，露出背面的深色描边。固定动作和接触条件复测第 13220 至 13336 帧，刘海中部跟踪点对的次序反转由 117 帧降至 0 帧。
   相邻两束仍可能被脸部包络挤到同一深度。[分层接触](../Source/MikuEngine/Source/Engine/Animation/HairSurface.inl#L359)在包络的切平面上逐帧查询相邻发片，沿法线传递压缩位移。头皮锚定的区域不参与这个步骤。对眉心两束复测上述 117 帧，排除相交双方均完全绑定头骨的三角形后，累计相交对由 7,641 降至 0。这个结果只覆盖该处发束，其他侧发和发根仍有局部交叠。
3. 丝带状发片沿用导链和表面修正。裙上[小饰片与金叶](../Source/MikuEngine/Source/Engine/Animation/GarmentMesh.cpp#L836)按连通块跟随附近布面。[独立链饰](../Source/MikuEngine/Source/Engine/Animation/ChainDynamics.inl#L260)使用刚性链节、XPBD 球关节、同链非相邻自碰和锚点间长度限制。本场景关闭 `chainDynamics`，[备用链模型](../Projects/HatsuneMiku/Content/Scenes/CinderellaMmdFull.map#L205)隐藏。

### 与 Blender 的对应关系

Blender 的[曲线随表面变形](https://github.com/blender/blender/blob/v4.5.0/source/blender/nodes/geometry/nodes/node_geo_deform_curves_on_surface.cc#L37)通过根部 UV 跟随变形网格，[毛发插值](https://docs.blender.org/manual/en/4.2/modeling/geometry_nodes/hair/generation/interpolate_hair_curves.html)从少量导向曲线生成密集毛发。本工程用发骨驱动已有发片。两者可对照根部绑定和造型传递，曲线插值本身不求解惯性。

动力学更接近粒子系统的 [Hair Dynamics](https://docs.blender.org/manual/en/4.1/physics/particles/hair/dynamics.html)，可分别比较目标牵引、弯曲、碰撞距离和体积效应。[Blender 源码](https://github.com/blender/blender/blob/v4.5.0/source/blender/blenkernel/intern/particle_system.cc#L3251)调用布料求解器，Hybrid 使用导链和局部邻域耦合，参数值不能直接换算。金属链节可对照刚体的 [Point Constraint](https://docs.blender.org/manual/en/latest/physics/rigid_body/constraints/types/point.html)，允许围绕共用锚点转动。

## 裙摆与拖尾

### 如何判断哪条路径在工作

[场景配置](../Projects/HatsuneMiku/Content/Scenes/CinderellaMmdFull.map#L60)选择近景、`Realtime`、`Replace` 和缎面。本次全舞录制的七份日志（`Jobs/FT1.log` 至 `FT7.log`）均记录了 17,034 个布料节点、30,850 个布面三角形和 7,529 个身体三角形。排查“裙摆没动”时，先查 [GetGarmentStatus](../Source/MikuEngine/Source/Engine/World/SecondaryMotion.cpp#L291) 的 `ready`、`message`、`peakMm` 和接触计数。节点数只能确认绑定，`peakMm` 表示节点相对蒙皮目标的最大位移，单位为毫米。

- `Proxy` 用[裙骨粒子网](../Source/MikuEngine/Source/Engine/Animation/SkirtMotion.cpp#L185)响应腰部加速度，以 XPBD 约束边长和曲率，再根据胶囊接触修正姿势。[拖尾代理](../Source/MikuEngine/Source/Engine/Animation/TrainCloth.cpp#L966)支持 Legacy、XPBD 和 VBD。
- `Realtime` 与 `Baked` 共用[布面绑定](../Source/MikuEngine/Source/Engine/Animation/GarmentMesh.cpp#L1109)，将求解网格的位移和转动插值回原网格与饰件。`Groups` 按裙摆和拖尾分组混合。[Replace](../Source/MikuEngine/Source/Engine/Animation/SecondaryMotionBinding.cpp#L449) 保留腰部锚点，接管两组裙骨子树，跳过代理。因此调场景中 `skirt`、`train` 的频率和增益不会改变本片的布面运动。

### 实时积分与碰撞

[世界更新](../Source/MikuEngine/Source/Engine/World/SecondaryMotion.cpp#L572)按 120 Hz 重新采样骨姿。60 fps 通常每帧两步，最多四步。慢帧会分散采样时间并丢弃超额物理时间。跳转、瞬移会重置状态，分段录制需要预跑。

[GPU 预测](../Source/MikuEngine/Source/Engine/Animation/GarmentGpuShaders.inl#L98)将上一步位置、速度换到当前模型空间，加入重力、阻尼、气流和锚点运动。[顶点块下降](../Source/MikuEngine/Source/Engine/Animation/GarmentGpuShaders.inl#L445)为每点解一个 3×3 系统，计入惯性、经纬拉伸、剪切、二面角弯曲和接触。默认每步做 8 对 Jacobi 扫描，每四对刷新一次接触，最后用位置差更新速度并处理摩擦。

[实时布料](../Source/MikuEngine/Source/Engine/World/SecondaryMotion.cpp#L609)的每个子步都在 GPU 上提交位置和速度。常规帧只在最后一个子步执行 [D3D11 回读](../Source/MikuEngine/Source/Engine/Animation/GarmentGpu.cpp#L448)，CPU 在当帧拿到最终衣面再合成姿态。以本片 17,034 个节点、每节点 20 字节计算，60 fps 时通常每帧从两次回读减为一次，少复制 340,680 字节。30 fps 时通常从四次减为一次。初始化、循环接缝的零步长重置仍立即发布，打开 `debug` 或 `collisionDebug` 时逐子步回读以保留诊断。中途采样失败时[撤销可用状态](../Source/MikuEngine/Source/Engine/Animation/GarmentPlayer.cpp#L357)，避免套用旧帧位移。

[布料默认开启连续身体碰撞和自碰撞](../Source/MikuEngine/Source/Engine/Animation/ClothCollision.h#L9)。[空间哈希查询](../Source/MikuEngine/Source/Engine/Animation/GarmentGpuShaders.inl#L335)对身体扫描移动三角形，对布料只保留当前最近的非邻接面。层间缺少连续边边检测，快速翻折仍可能穿层。[渲染前](../Source/MikuEngine/Source/Engine/Animation/SkeletalMeshPose.cpp#L390)还在包含软组织形变的身体表面修正残余穿插，再处理头发接触。

[渲染网格的接触修正](../Source/MikuEngine/Source/Engine/Animation/GarmentMesh.cpp#L1318)先检测焊接后的顶点，再检查较长边的中点和较大三角形的中心。一条裙边即使两端都在小腿外，也可能从中间切入。边长松弛期间保留初始接触侧，并将位移投影回允许范围。手绘位移上限仍然生效。采样点检查无法覆盖面内每个位置，验证时另用实际渲染三角形做相交检测。

### 离线求解和缓存

[后台烘焙](../Source/MikuEngine/Source/Engine/Animation/GarmentPlayer.cpp#L114)按约 60 Hz 输出，每个采样间隔两步。循环片段若至少有 8 个间隔，且首尾各点的目标位移都小于 1 cm，会向下一周期多算最多 14 个间隔，融合到片头。[CPU 求解器](../Source/MikuEngine/Source/Engine/Animation/GarmentOffline.cpp#L633)最小化后向欧拉增量势能，每步最多四轮牛顿迭代，用[块 Jacobi 预条件共轭梯度](../Source/MikuEngine/Source/Engine/Animation/GarmentOffline.cpp#L151)和回溯线搜索求更新量。[三角形与边的包围盒树](../Source/MikuEngine/Source/Engine/Animation/GarmentOfflineContact.inl#L244)支持身体和自碰撞的连续点面、边边检测。求解后复查接触，交替修正穿透与拉伸，固定点或位移上限仍可能阻止完全分离。

[缓存键](../Source/MikuEngine/Source/Engine/Animation/GarmentPlayer.cpp#L61)涵盖动作、骨架、绑定、材质、碰撞和循环设置，排除角色在场景中的位置和朝向。[后台任务](../Source/MikuEngine/Source/Engine/Animation/GarmentPlayer.cpp#L114)每完成一个采样就把位移与校验值写入同目录的临时文件，循环接缝只回读并改写片头。全部成功后[原子替换](../Source/MikuEngine/Source/Engine/Animation/GarmentCache.h#L175)目标文件。取消或失败会丢弃本次临时文件，不发布半成品。

[播放](../Source/MikuEngine/Source/Engine/Animation/GarmentPlayer.cpp#L429)按 64 位文件偏移读取相邻两帧，验证后线性插值，暂停与跳转均可用。新格式把 SHA-256 校验值与缓存键、帧号及该帧数据绑定。[旧文件](../Source/MikuEngine/Source/Engine/Animation/GarmentCache.h#L50)打开时仍需顺序校验一次。读取失败时，编辑器保留原动画，显式指定 Baked 的录制会报错停止。

**全曲容量**　旧实现先在内存里为整片分配连续缓冲区，写盘和回放都依赖完整缓冲区，因而设了 512 MiB 上限。现在没有这项固定限制。每个顶点用 6 字节表示三轴局部位移，每帧另有 64 字节校验值。全曲需 `15,201 × (17,034 × 6 + 64) = 1,554,575,868` 字节，约 1.45 GiB。两帧原始位移合计 204,408 字节，另需解码结果、网格、求解器等内存。重新烘焙时要预留旧文件与临时文件同时存在的磁盘空间。

[容量回归](../Tests/GarmentCacheCases.h)使用与全曲相同的帧数和节点数，实际写盘、回写首帧并随机读取，独立测试进程采样峰值工作集约 13.4 MiB。引擎另用 11 个真实布料样本验证了循环、关掉进程后重载和坏帧拒绝。容量测试使用合成位移，不能据此推断整段离线求解耗时或峰值内存。本片实际用 Realtime。

### 本片调参

[资产](../Projects/HatsuneMiku/Content/Characters/Cinderella/Cinderella-Skeletal.secondarymotion#L3)从固定带下方逐渐放开布面，距面片顶端 14–95 mm 为过渡区。[完全活动点的目标跟随权重为零](../Source/MikuEngine/Source/Engine/Animation/GarmentMesh.cpp#L1005)，仍受位移半径、系绳、2.35 的阻尼和 0.315 倍重力影响。`foldSupport=0.68` 会在锚点至节点的距离过短或向后翻折时施加恢复量。若裙摆偏硬，可先仅降低此值，对比同一转身的折叠幅度与穿层，再单独测试弯曲刚度。离线改用 `bakedLimit=0.30` m，两条路径的活动范围也有差异。

首版 4K 录制的行程上限为 0.412 m。针对同样的 698 帧，调整至 0.46、0.47、0.48 m 分别有 1、410、404 帧检测到活动裙片与腿部相交。过大的自由行程可能让布面滑到腿的另一侧。全曲场景保留 0.46 m。

第 1117 帧的右小腿有 8 个相交面。裙边从最初的接触点滑出约 10 cm，原接触面的法线已经与当前位置的法线相背。[修正后](../Source/MikuEngine/Source/Engine/Animation/GarmentMesh.cpp#L1476)，原支撑力在沿切面滑过两个网格间距后开始衰减，四个间距后由当前表面接管。沿法线方向运动仍保留原支撑。对第 722 至 1125、7644 至 7937 帧逐帧复测，活动裙片与腿的相交降至 0 帧。统计排除固定靴饰和预热帧，不能代表全曲所有表面。

### 双侧接触验证

[挂载道具的碰撞体](../Source/MikuEngine/Source/Engine/Animation/ContactTransform.h)随角色骨骼及道具的相对平移、旋转和缩放更新。胶囊以两端较大的轴向缩放作为半径比例。道具的刚性轨迹由动画和挂载驱动，接触力作用于动态发束、布料和软组织。

[角色集成测试](../Tests/BilateralContactCases.h)使用同一静止姿势和同样的模拟步数，分别让左右手或道具压向裙摆外缘，与手臂移开、道具隐藏的对照比较。测试读取渲染网格顶点，检查受力侧、未受力侧以及双侧同时加载。[GPU 布面测试](../Tests/GarmentGpuCases.h)还反转胶囊的滑动方向，验证摩擦拖动随之反向。

| 接触条件 | 左侧向内最大位移 | 右侧向内最大位移 |
| --- | ---: | ---: |
| 手分别接触 | 28.39 mm | 33.28 mm |
| 双手同时接触 | 28.39 mm | 33.35 mm |
| 麦克风分别接触 | 14.60 mm | 14.20 mm |
| 两支麦克风同时接触 | 14.60 mm | 14.20 mm |

这里的位移来自主动压入的测试姿势。实际舞蹈只挂载左手麦克风，接触深度由动作决定。

### 与 Blender 布料对照

Blender [布料物理属性](https://docs.blender.org/manual/en/latest/physics/cloth/settings/physical_properties.html)分开设置拉伸、压缩、剪切和弯曲刚度及阻尼。[质量弹簧求解](https://github.com/blender/blender/blob/69822c6ed19f227f653699dc5aad63fe2a6f3f45/source/blender/simulation/intern/SIM_mass_spring.cc#L1321)通过[隐式共轭梯度](https://github.com/blender/blender/blob/69822c6ed19f227f653699dc5aad63fe2a6f3f45/source/blender/simulation/intern/implicit_blender.cc#L1127)解速度增量，参数不能直接照搬到本引擎的布面能量模型。[物体碰撞和自碰撞](https://docs.blender.org/manual/en/latest/physics/cloth/settings/collisions.html)可独立开启，[源码](https://github.com/blender/blender/blob/69822c6ed19f227f653699dc5aad63fe2a6f3f45/source/blender/blenkernel/intern/collision.cc#L1547)用包围盒树筛选候选面。Blender 按帧范围[烘焙](https://docs.blender.org/manual/en/latest/physics/cloth/settings/cache.html)，移动或编辑布料后需清理[点缓存](https://github.com/blender/blender/blob/69822c6ed19f227f653699dc5aad63fe2a6f3f45/source/blender/blenkernel/intern/cloth.cc#L387)再重算。

## 软组织、体积保持与其他变形

### 全曲的软组织绑定

[场景配置](../Projects/HatsuneMiku/Content/Scenes/CinderellaMmdFull.map#L59)将 Body 固定为近景质量，启用 `VBD` 和 `fittedTissue`。胸部、大腿各有左右两组，均用 `Replace` 屏蔽对应辅助骨的动画轨，保留躯干和腿部主骨运动。[预设](../Projects/HatsuneMiku/Content/Characters/Cinderella/Cinderella-Skeletal.secondarymotion#L174)中的 `springs` 提供部位、方向与蒙皮权重入口。贴体绑定成功后会把该组从弹簧列表移除，避免叠加两次回弹。

| 部位 | 频率 Hz | 阻尼 | 惯性增益 | 三轴限位 mm，按配置顺序 | 预设权重 | 每侧体网格 |
|---|---:|---:|---:|---|---:|---|
| 胸部 | 3.2 | 0.073 | 0.51 | 33、16、21 | 0.72 | 5 × 5 列，4 层节点，288 个四面体 |
| 大腿 | 3.85 | 0.135 | 0.43 | 26、20、20 | 1.00 | 5 圈，每圈 12 个扇区，4 层节点，864 个四面体 |

四组完整绑定共 **2,304 个四面体**。[胸部](../Source/MikuEngine/Source/Engine/Animation/FittedTissue.inl#L108)按蒙皮权重拟合局部表面，深面固定。[大腿](../Source/MikuEngine/Source/Engine/Animation/FittedTissue.inl#L207)沿髋膝轴围成闭合套筒，内圈跟随股骨，两端限制轴向滑移。三层材料共用节点，中层较软。每格拆为六个四面体，[剪切刚度](../Source/MikuEngine/Source/Engine/Animation/FittedTissue.inl#L309)随组织厚度与频率乘积的平方变化。调低频率会同时改变变形幅度，若只想缩短余振，先提高阻尼。

### 每步求解与接触

[世界更新](../Source/MikuEngine/Source/Engine/World/SecondaryMotion.cpp#L590)固定为 120 Hz，每帧最多追赶四步。60 fps 正常每帧两步。[贴体求解器](../Source/MikuEngine/Source/Engine/Animation/FittedTissue.inl#L555)从动画锚点加速度计算惯性，大腿另计旋转引起的各点加速度。每步分三个子步，每子步迭代四轮。[VBD](../Source/MikuEngine/Source/Engine/Animation/FittedTissue.inl#L412)交替正反序更新自由节点，逐点解 3 × 3 方程，平衡惯性、剪切和体积变化。大腿还按轴向伸缩修正截面积，衰减层间滑动。胸前的自动贴体网格会在每个子步末按节点质量限制局部体积压缩和膨胀，冲突时向本子步起点回退。若仍出现失效单元，保留整组重置作为最后保护。

组织检测身体胶囊，大腿跳过本侧胶囊。另有[手部和道具接触](../Projects/HatsuneMiku/Content/Characters/Cinderella/Cinderella-Skeletal.secondarymotion#L168)。左右各有 16 个上臂、前臂、手掌及手指碰撞体。左右手版麦克风各用两个胶囊覆盖手柄和网头，按可见挂载情况启用。[接触求解](../Source/MikuEngine/Source/Engine/Animation/FittedTissue.inl#L788)在受压时沿法线推开组织，切向位移受摩擦和压力限制。沿胸前滑动会带动表层，手的轨迹由动画驱动。[双侧测试](../Tests/BilateralContactCases.h)分别检查手指推动发束、组织受压后释放，以及麦克风隐藏、解绑和重新挂载。

[双侧软组织接触](../Source/MikuEngine/Source/Engine/Animation/TissuePair.inl)在参考姿势中匹配内侧皮肤采样点。每个子步先做各侧弹性和外部接触求解，再测量沿两侧连线的有向间距。间距不足时将方向相反的修正量按重心权重和节点逆质量分配到两个四面体，再做体积保护和速度更新。分开后接触不再施力，原有弹性和阻尼控制复原。此约束面向同一躯干上成对的贴体组织，不能覆盖任意两个自由变形网格间的自碰撞。

渲染时按四面体重心权重插值位移，同步更新法线和切线。[胸前贴身衣层与描边](../Source/MikuEngine/Source/Engine/Animation/FittedTissue.inl#L935)从最近的皮肤三角面继承位移，保留初始间距。

### 可单独滑动的贴身上衣

[Blender 拆分脚本](../Tools/MmdMotion/SplitBodice.py)按材质和同位边连通性提取上衣 2,865 面、金饰 1,757 面和对应描边。保留原 UV、权重和动作。原有渲染批次不变，面号范围保存在预设中的 `fittedPanel`。更换拓扑时需重新生成面号，材质的三角面数相同也不能保证顺序一致。

[实时上衣求解](../Source/MikuEngine/Source/Engine/Animation/FittedPanel.inl)复用面料的密度、经纬向拉伸刚度、弯曲刚度、摩擦、阻尼及厚度。每个物理步在躯干坐标系预测位移，以固定边界、边长约束、斜率平滑和有向面积下限抑制跨中线的折叠。布面可沿支撑面滑动，金饰按最近布料三角形的重心坐标跟随这部分位移。内衬和皮肤按相对间距做局部修正，配对描边共享同一组修正。手臂与道具通过外层接触采样传力，舞蹈骨骼仍由原动画驱动。该求解只用于开启实时布料的匹配预设，代理、离线烘焙和独立覆盖继续沿用原路径。

[合成顺序](../Source/MikuEngine/Source/Engine/Animation/SkeletalMeshPose.cpp#L392)为贴体变形、衣料接触修正、头发接触修正。当前实时裙装不会把压力反传给贴体组织，也无法据此保证快速运动时完全消除穿插。

### 可选路径

- [XPBD](../Source/MikuEngine/Source/Engine/Animation/FittedTissue.inl#L436)沿用同一体网格，逐单元分别投影形变和体积约束。可用 [SoftBody 笔刷](../Source/MikuEngine/Source/Engine/Animation/FittedTissue.inl#L965)覆盖自动分区，按连通区域拟合，每分区最多单独保留 32 块。有效遮罩全零会固定表面，清空遮罩可恢复预设。笔刷可独立指定固定权重、刚度、体积、密度、阻尼、限位与厚度。手绘区只在选择 XPBD 时用 XPBD，其余选择均走 VBD。
- [关闭贴体或自动拟合失败](../Source/MikuEngine/Source/Engine/Animation/FittedTissue.inl#L1088)时，VBD、XPBD 对剩余组使用[每组 72 个四面体的代理](../Source/MikuEngine/Source/Engine/Animation/TissueVolume.h#L53)，带动辅助骨并修正表面。该路径可接收近景拖尾代理的上一步接触反馈。[Legacy](../Source/MikuEngine/Source/Engine/Animation/SecondaryMotionSolver.cpp#L234)在无手绘遮罩时用内外两组弹簧驱动辅助骨。
- [饰链动力学](../Source/MikuEngine/Source/Engine/Animation/ChainDynamics.inl#L347)独立处理链节位置、转角和自碰撞，本场景关闭。引擎也支持[蒙皮前的形态键和球面蒙皮](../Source/MikuEngine/Source/Engine/Animation/MeshSkinning.cpp#L172)。本曲[表情与口型](../Tools/MmdMotion/RetargetPmdDance.py#L164)由源表情权重转换为面部骨轨。

### 如何验证

在同一动作的急停、转身和落地前后，分别关闭胸部或大腿，比较同一皮肤顶点相对局部骨架的位移。全曲场景默认关闭调试。打开后，[调试统计](../Source/MikuEngine/Source/Engine/Animation/FittedTissue.inl#L718)的 `tissueVolumeError` 先按静止体积加权求每组单元体积比偏离 1 的平均绝对值，再取各组最大值。`tissueContacts` 仅统计首个子步首轮触发的组织接触修正，不能用来判断整帧是否穿裙。

### 与 Blender 对照

Blender 的 [Soft Body Goal](https://docs.blender.org/manual/en/5.0/physics/soft_body/settings/goal.html)按顶点权重追随动画，[Edges](https://docs.blender.org/manual/en/5.0/physics/soft_body/settings/edges.html)用边弹簧控制拉伸、压缩和弯曲。[Cloth 的内部弹簧与压力](https://docs.blender.org/manual/en/latest/physics/cloth/settings/physical_properties.html)可支撑封闭外壳，目标体积作用于整体。这里按四面体控制局部体积，参数不能直接换算。验证贴身衣层跟随可用 [Surface Deform](https://docs.blender.org/manual/en/latest/modeling/modifiers/deform/surface_deform.html)绑定低模与高模。骨架的 [Preserve Volume](https://docs.blender.org/manual/en/5.1/modeling/modifiers/deform/armature.html)用于减轻蒙皮旋转时的收缩，本身不产生惯性回弹。

## 场景交互、粒子与环境效果

| 项目 | 已找到的引擎实现和边界 | Blender 对应方案 |
|---|---|---|
| 刚体与外物 | [射线、包围盒与顶点查询](../Source/MikuEngine/Source/Engine/World/WorldCollision.cpp#L108)给出几何命中。发束还会收集附近可见网格，排除天空、粒子、角色自身和同姿态的跟随网格。这里的碰撞可以推开发束，对方不会因发束撞击而获得反冲。Pmx 分支使用 Bullet，当前场景没有启用通用动态刚体世界。 | [Rigid Body](https://docs.blender.org/manual/en/4.5/physics/rigid_body/introduction.html)区分主动和被动刚体，可用约束连接链节。用作布料障碍时还要单独检查对象的 Collision 设置。 |
| 风和重力 | 布料结合表面法线、相对风速、面密度和皮肤遮挡估算气动力。发束用自己的运动气流、遮蔽和升力参数。全曲头发重力为 1 倍，布料为 0.315 倍，两者受力不同。 | 对照场景重力与[力场](https://docs.blender.org/manual/en/4.0/physics/forces/force_fields/introduction.html)。无风测试要一并关掉依赖运动速度的气流输入，再单独比较空气阻力。 |
| 粒子与发光 | [粒子发射器](../Source/MikuEngine/Source/Engine/Components/ParticleEmitterComponent.cpp#L48)按种子、粒子编号和生命周期取样，以 `x = x₀ + vt + ½at²` 求位置。支持缩放、旋转和淡入淡出。Cinderella.map 等使用该组件，全曲副本没有发射器。发光拖影不能用来判定发骨的实际长度或接触位置。 | [牛顿粒子](https://docs.blender.org/manual/en/4.5/physics/particles/emitter/physics/newtonian.html)适合按力更新。需要把上一帧自定义状态传给下一帧时可用[几何节点模拟区域](https://docs.blender.org/manual/en/4.5/modeling/geometry_nodes/simulation/simulation_zone.html)。 |
| 海岸、波纹与火焰 | 全曲的 Shore and water 使用静态网格。场景配置和运行路径没有显示域内液体、烟气或燃烧求解，也没有角色排水反馈。 | [Ocean](https://docs.blender.org/manual/en/4.5/modeling/modifiers/physics/ocean.html)用于海面，[Dynamic Paint](https://docs.blender.org/manual/en/4.5/physics/dynamic_paint/canvas.html)可记录刷子经过表面的影响，需体积流动时选[流体域](https://docs.blender.org/manual/en/latest/physics/fluid/type/domain/settings.html)。 |

## 怎样比较效果与成本

### 先明确已有证据

[历史小跳实测](GarmentPipelines.md#L138)中，Realtime 与 Baked 的前裙最大渲染顶点位移分别为 154.7 和 275.7 mm，拖尾为 156.0 和 165.8 mm。该对照的位移保护上限分别为 220 和 300 mm，差异不能全归因于求解器。该页还记录了 RTX 4080 的实时单步中位 2.63 ms、P95 6.28 ms。这些数据来自小跳，不能当作全曲的帧率或 Blender 的结果。

本片以 60 Hz 固定时间步输出。录制时只在原镜头硬切处分段，第一段先保持起始姿势 48 帧，其余段各预跑 120 帧，成片丢弃这些额外帧。预跑能减小重置影响，无法精确延续每个顶点的历史速度。比较求解器时应从同一姿态连续算完同一段。编辑器拖时间轴时的瞬间状态不适合直接和烘焙帧比较。

Windows 下的全片与沙滩分段录制、后期编码、沙滩穿插检测共用 [BatchResources.py](../Tools/MmdMotion/BatchResources.py)。脚本启用 `configure_batch()` 后默认最多使用 4 个逻辑处理器，以低于正常的优先级运行，可以通过环境变量 `MIKU_CPUS` 调整。调用 `run_batch(argv)` 或 `encode_h264(ffmpeg, input_args, output)` 时，同一登录会话内一次只运行一个子任务。分段后期优先使用 NVENC 的 H.264 编码，预设 P4，VBR，CQ 16，GOP 120。硬件编码不可用时改用双线程 libx264。该限制针对离线批处理，可能延长总导出时间，不改变编辑器交互模式或物理步长。

### 建议的三组对照

| 试验 | 只改一个因素 | 记录结果 |
|---|---|---|
| 肩发和长发 | 同一转头、低头、急停，比较 Hybrid 的 1、0.75、0.5、0.25、0。额外做一组固定贴肩牵引的对照需在求解器中把该系数独立出来 | 去除头部刚体运动后，量各关节夹角、发梢滞后毫秒数、停止后的摆幅衰减、肩发离肩距离 |
| 裙摆 | 先比较当前 `foldSupport=0.68` 与候选 0.4，再分别测引擎 Baked 和 Blender Cloth。记录两端无法对应的保护限值 | 相对蒙皮的下摆位移、边长相对误差 P95、反折恢复时间、连续穿层帧数。转身看内外层，屈膝看前裙，落地看拖尾 |
| 软组织与接触 | 关闭二次运动作为基线，再逐项打开组织、服装和头发。保持原动画和相机不变 | 体积误差、峰值和衰减时间、首次碰撞和最深穿透发生在哪一层，分开记录身体、衣层与发片 |

Blender 侧先核对米制比例、已应用缩放、静止形状、拓扑、面密度、固定区权重、重力和碰撞厚度，再对齐播放时长与采样时刻。先做无风悬垂和自由衰减，把静态伸长及衰减调到接近，再看舞蹈。输出相同机位的正侧背三视图和固定近景，同时保存模拟面与最终渲染面。开放裙片应使用双面三角形求交和持续帧数，不能将最近点距离当作有符号穿透深度。

### 优先验证的改动

1. **先找穿插发生在哪一步。** 同帧画出发骨、未修正发片、修正后的发片和衣面。若发梢没有穿过而宽发片穿过，优先增加发片边与衣面间的扫掠检查。若两层裙片先穿过，再研究布料连续自碰或离线解。
2. **分别调软与防穿。** 先保持段长、布料经纬拉伸和碰撞厚度，单改弯曲、折叠支撑或阻尼。发梢滞后不足和停步后反复弹跳是两类问题。前者先看活动角度和目标牵引，后者先看阻尼与碰撞速度修正。
3. **按耗时决定 GPU 改造范围。** 在同一机位记录物理子步、提交与回读、CPU 蒙皮和接触修正、渲染各自的中位和 P95 耗时。60 fps 每帧预算约 16.67 ms。末步回读仍可能等待 GPU 完成前面的工作。评估收益要看整帧时间与 CPU 占用，不能按回读次数等比例折算。若尝试异步回读，还要测快速转身时旧衣面导致的碰撞延迟。

可从现有测试定位回归范围，包括[发束外物接触](../Tests/HairObjectCases.h)、[发片相交](../Tests/HairIntersectionCases.h)、[GPU 衣料](../Tests/GarmentGpuCases.h)、[离线衣料](../Tests/GarmentOfflineCases.h)和[组织分层](../Tests/TissueLayerCases.h)。测试覆盖局部行为，整段成片仍需逐镜检查。

## 资料适用范围

引擎部分以链接处的当前工作树、场景配置及录制日志为依据。文中建议参数不改变本次录制。Blender 部分以各链接标注的手册版本和固定版本源码为准。旧粒子毛发、现代曲线与几何节点分别说明，不能假设任何单一版本同时提供所有旧界面。本文未进行同资产 Blender 烘焙实测。

进一步阅读可查[头发模拟与缓存](HairPhysics.md)、[布料与分区配置](GarmentPipelines.md)、[链饰动力学](ChainDynamics.md)、[二次运动验证](SecondaryMotionValidation.md)和[跨角色碰撞查询](../Tools/PhysicsProbe/README.md)。
