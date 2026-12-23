# 实时与离线服装方案

目标是同一个角色以同一段未改动的动画驱动衣片。两条路径从当前姿态采样衣片和身体表面，模拟结果只影响渲染网格。测试不向动画中写入裙摆或软组织关键帧。

## 分区重力与气流

在 **Animation Mesh Sections → 布料分区 → Fabric properties** 展开 **Material defaults** 或 **Custom material**。实时和烘焙都读取分区覆盖。没有覆盖时使用材质预设。更改后，离线模式要重新烘焙。新版本缓存还会核对足底的蒙皮采样和身体接触面。

| 控件 | 作用 |
| --- | --- |
| Gravity scale | 0–2，乘以世界重力 9.81 m/s²。Cinderella 现有预设为 0.16，设为 1 可对照标准重力。 |
| Motion airflow | 0–2，默认 1。按接地时的支撑点运动补充原地跑缺少的相对气流。设为 0 只关闭这部分补偿。 |
| Fold support | 0–1，默认 0.8。根据沿布面到最近固定点的路径、初始直线距离和当前固定带方向，抵抗布片缩短或反折。0 关闭这项支撑。 |

实时求解会把上一帧的粒子转换到当前角色空间，计算布片相对空气的速度。即使关闭跑动气流补偿，角色真实前移仍会产生迎风阻力。支撑点估算会扣除沿跑动方向已有的位移，避免重复施力。布面朝向、单位面积质量和身体遮挡会影响风压。当前没有采样场景风场或阵风。烘焙使用生成缓存时的运动，播放缓存时不会响应新增的世界位移。

用 `--garment Gpu` 对比匀速平移、等速迎风和同速顺风。用 `--garment RunDrape` 检查跑步、小跳、移动平台及重置，然后按绑定面积加权统计两轮跑步中的裙边位置。下垂量沿骨盆局部竖轴测量，离地高度沿世界竖轴测量。过度拉伸占比统计采样面片中至少一条边长超过绑定长度 1.15 倍的面积。

## 分区碰撞设置

选择角色主体，依次展开 **Details → Animation Mesh Sections → 布料分区 → Collision Settings**。该面板用于已绑定到稠密布料的分区，Garment 选 **Realtime** 或 **Baked**。分区覆盖随地图保存，配对描边跟随对应表面。旧地图沿用预设。改变离线求解参数后需要重新烘焙。

| 控件 | 使用方法 |
| --- | --- |
| Collision Target | Preset 用预设指定的身体区域。选择一个具体分区会使用该分区的整个表面。列表排除布料、附属饰件和描边。每个分区可指定一个同模型目标。 |
| Collision Thickness / Friction | 碰撞厚度以毫米显示，摩擦决定相对滑动。沿用材质属性，手绘局部厚度优先。 |
| Continuous Collision | 快速抬腿时建议保持开启。实时路径检查身体表面扫过的路径，离线路径还包括连续边边接触。关闭后保留离散检测。 |
| Self Collision | 处理同一个求解实例内的布料自碰撞。独立求解实例间不共享接触。 |
| Collision Iterations | 默认 8 轮，可设 1–32 轮。每轮包含两次方向相反的 GPU 更新或两次离线约束投影。增大数值通常会增加耗时。 |
| Penetration Recovery | 默认 1。降低数值允许残留部分穿透，设为 0 可保留检测并暂时关闭接触响应。 |
| Recovery Distance | Auto 按绑定位置计算。手动值以毫米表示渲染表面的额外修正余量。手绘最大行程和显式设置的 Live travel 或 Baked travel 优先。 |
| Collision Debug | 选中角色后在场景视口看穿透深度和受限点，悬停读取毫米值。点来自最终网格顶点和面中心的近似采样，可能标出同一材质中未绑定的部分。此开关不会重新启动求解。 |

如果穿透集中在受限点，先检查 **Physics paint → Pin / Mask / Max distance** 和行程。若目标网格缺失，可改选整片身体表面。调整恢复强度不能使未绑定的网格自动生成布料。**Reset collision** 单独还原碰撞参数，不清空涂绘或重置其他材质参数。

### 跑步对照

使用同一份 Run.anim。左侧关闭二次运动。右侧在小跳场景的近景 VBD 设置上使用 Realtime、Garment drive = Replace、Chest 和 Thigh 的 Mode = Replace，开启 Fitted tissue。关闭额外的头发和链条求解，使两侧保留相同的其他动画轨道。视频从第 19 帧开始，跳过混合过渡。

在项目根目录执行 `Build/Bin/Dist/SecondaryMotionTests.exe Projects/HatsuneMiku/HatsuneMiku.project --garment RunPhysics Build/RunPhysics.csv`。该测试在内存副本中删除被接管的轨道，对照一个完整跑步周期的渲染顶点。随后单独修改前裙的碰撞目标、迭代与恢复参数，验证分区隔离、暂停时切换调试和烘焙缓存更新。用 `RunContact` 可独立统计裙面穿透。

## 方案一 · 实时

用 GPU 顶点块下降法（VBD）在局部求解位置更新，配合身体表面与衣料自身的几何接触。与按骨节摆动相比，面网格允许一块裙片上存在多个折弯。实时路线优先把计算放到 GPU，按 120 Hz 采样角色，不依赖已知后续动作。每个角色独立维护历史，暂停、跳转、瞬移和远近切换不能借用其他角色的状态。

选择依据是 [SIGGRAPH 2025 的 OGC 论文，图 13](https://graphics.cs.utah.edu/research/projects/ogc/Offset_Geometric_Contact-SIGGRAPH2025.pdf#page=16) 的连衣裙实验。GPU VBD 可用于此类问题。论文采用特定的接触能量、截断方法和硬件。这里单独验证本项目的碰撞覆盖范围与实际耗时，不沿用论文的防穿透结论或性能数据。

## 方案二 · 离线

对相同的服装使用后向欧拉、带回溯的牛顿类迭代和预条件共轭梯度法（PCG），在完整动画上依次计算身体接触、衣片摩擦和自碰撞。参考 [Large Steps in Cloth Simulation](https://graphics.cs.cmu.edu/?p=712) 与 [Marvelous Designer 的模拟参数](https://support.marvelousdesigner.com/hc/en-us/articles/47358125463321-Simulation-Properties)。本项目实现独立求解器。原参考片的作者在 [2023 年 6 月 24 日 09:07 的回复](https://www.bilibili.com/video/BV1jG4y1K7bP/) 确认在 MD 预先烘焙。

后台任务只读绑定数据和动画快照，缓存记录每个节点相对同帧蒙皮的位移。播放按时间插值，可以暂停、往返拖动和循环。缓存绑定到动画、网格和材质，输入改变后需要重新生成。取消或失败时不覆盖有效结果。

## 共同验证

用 JumpStudy 检查腰部固定、下摆弯曲、接触、越界、恢复、重复播放、缓存失效和渲染边界。区分单步求解成本、带上传回读的动画开销和完整引擎帧时间。原有的 Legacy、XPBD、VBD 及稀疏代理保留，便于对照。

## 在编辑器内使用

打开 [JumpStudy.map](../Projects/HatsuneMiku/Content/Scenes/JumpStudy.map) 或 [Cinderella.map](../Projects/HatsuneMiku/Content/Scenes/Cinderella.map)，选中角色下的 **Body**，展开 **Details → Animation Mesh Sections → DressTrain**。两张场景都默认使用 Realtime、Near 和 Satin。保持 Simulation 开启，改用 Baked 时会按当前动画自动匹配缓存。前裙在 **Dress** 中单独设置。

| Garment | 用途 | 操作 |
| --- | --- | --- |
| Proxy | 原有裙骨及 403 点拖尾 | 旧地图默认选项，沿用原来的 Solver |
| Realtime | 交互、改动作、临时外力引起的角色位移 | 选择后自动切到 Near，播放动作以积累速度。暂停保留当前画面，跳转后重新建立运动历史 |
| Baked | 固定动作、循环播放、拖动时间轴 | 选择后自动查找缓存。缺少缓存时点 Bake clip，有结果后可用 Rebake clip 更新。Cancel bake 保留之前的有效缓存 |

**Solver** 继续控制软组织和原代理。两种稠密模式都从 **Fabric** 选择 Satin、Chiffon 或 Denim。三者有不同的面密度、经纬向刚度、剪切、折弯、厚度和摩擦。要单独比较前裙或拖尾，用 **Skirt** 和 **Dress train** 的开关及权重。测试使用 Satin。打开 Auto 质量时，实时布料只在近景工作，离线缓存不受相机距离影响。

**Garment drive** 与求解方式独立：

- **Groups**（旧地图默认）沿用 Skirt 和 Dress train 的设置。两个分组都用 **Blend** 时，在原动作摆动上叠加模拟。
- **Replace** 在当前求解器中接管整套裙骨，结果只写回使用该配置的分区。可先在 Cinderella 的 Body 上选 `Run.anim`，再切换这两档看同一动作。实时模式播放约 100 ms 后完成过渡。离线模式切档后用 **Bake clip** 生成对应缓存。没有匹配缓存时保留原动画。

分区配置中的 `"garmentDrive": "Replace"` 适用于 `"garment": "Realtime"` 或 `"Baked"`。Proxy 忽略此设置。预设中的 `clothReplace` 记录腰部 `anchor` 和直属衣片 `roots`，接管这些根及后代。Cinderella 共有 57 根裙骨，前裙和拖尾共用其中两根。独立求解可避免同一根骨骼上的设置互相覆盖。缺少整套绑定或验证失败时，保留衣装动画并在 Cloth status 显示原因。

## 分区物理设置

选中角色的 **Body**，展开 **Details → Animation Mesh Sections**。单击名称可高亮并展开分区，双击名称、点击缩略图或 **View** 可在 **Asset Viewer** 单独查看当前姿态。拖动旋转，滚轮缩放。隐藏的分区仍可配置，预览前在 **Mesh Sections** 恢复可见。

**Inherited** 表示使用地图已有的角色默认值。第一次修改模拟参数后，该分区变成 **Custom**，保存地图即可保留下次使用。**Reset to inherited** 恢复默认配置，同时保留来源和混合权重。未匹配到骨骼或布料绑定的分区也能保存配置，需指定兼容预设才能产生形变。

**Link outline** 默认让成对表面和描边共用配置。取消勾选时会复制当前配置，之后可以分别调整。重新关联时如果双方设置不同，确认后以当前分区为准。独立配置会增加求解开销，关联描边可以避免重复计算和轮廓错位。

| 控件 | 作用范围 | 调整效果 |
| --- | --- | --- |
| Animation / Physics | 当前分区和预设中配对的描边 | Animation 显示原动画，保留已调权重。Physics 应用已有绑定，未绑定的分区继续蒙皮 |
| Physics weight | 当前分区和配对描边 | 0 显示原动作，1 显示完整模拟结果。只混合最终渲染姿态，可以暂停对比，无需重烘焙 |
| Preset / Simulation / Solver / Quality | 当前分区及关联描边 | 可独立指定预设、启停模拟和选择求解器与质量。Debug overlay 显示所选分区的调试信息 |
| Motion groups | 当前分区及关联描边 | 按蒙皮权重和骨骼层级显示对应组。可调头发、胸部、大腿的模式、权重、频率、阻尼、惯性和限制。Groups 模式还能调前裙和拖尾的组开关与权重 |
| Pin width / Free at | 当前布料表面 | 从各片顶边向下量，单位毫米。前者以内固定，后者起达到完整活动度，中间平滑过渡 |
| Mobility / Follow | 当前布料表面 | 分别缩放活动度和跟随频率。Replace 下自由点的跟随频率为零，Follow 只影响固定过渡带 |
| Garment / Garment drive / Fabric | 当前分区及关联描边 | 选择代理、实时或离线，切换分组驱动或整套接管，选择面料 |
| Fabric properties | 当前分区及关联描边 | 面密度、经纬刚度、剪切、弯曲、屈曲、阻尼、厚度、摩擦、跟随频率、惯性、重力、行程和地面高度。实时与离线各自使用对应的行程限制 |

以 Cinderella 为例，**DressTrain** 调拖尾，**Dress** 调前裙。查看纯模拟时，选 **Realtime → Replace**，将相关分区设为 **Physics**，权重设为 1，播放动画。**Cloth status** 显示求解状态和接管的动画轨道数。使用 **Baked** 时，改动求解输入后如无匹配缓存，请点 **Bake clip**。拖动参数松手后应用，可用 **Reset panel** 或 **Reset fabric properties** 恢复预设。手动覆盖的面料参数会保留到重置，切换预设会清除原预设的材质和衣片覆盖。

角色的 `.secondarymotion` 中，`clothMesh` 定义表面与描边、骨骼名前缀、裁片筛选、碰撞范围、固定带和饰品附着规则。拖尾沿用预设中 `train` 的槽位和腰线。`clothMaterials.shared` 与所选面料共同提供求解参数。

地图的 `skeletalMesh.sectionPhysics` 只存已编辑的分区。每项包含分区编号 `section`、可选的联动描边编号 `outline` 和 `settings`。其中 `clothSections` 按原始表面编号存储衣片设置，`clothOverrides` 只记录自定义面料参数。长度存为米。`skeletalMesh.secondaryMotion` 为旧地图的继承来源，`sectionMotionWeights` 保留独立的渲染混合权重。编辑分区不会改写原预设或动画。

## 布料权重绘制

打开 **Details → Animation Mesh Sections → DressTrain → Paint weights**，或在分区预览里选 **Cloth paint**。绘制视图使用绑定姿态，播放动画时也能稳定落笔。点 **Material view** 可切回当前动画姿态。只有预设已绑定的裙片和拖尾提供绘制入口，灰色表示同一分区内未绑定到布料的几何体，笔刷不会修改它们。

| 通道 | 范围 | 效果 |
| --- | --- | --- |
| Mask | 0 到 1 | 0 只随蒙皮运动，1 允许完整的布料响应，中间值逐渐放开。固定带和分区活动度仍然生效 |
| Max distance | 0 到 480 毫米 | 限制相对蒙皮位置的偏移，0 固定。未绘制处沿用当前实时或离线面料的行程 |
| Pin | 0 到 1 | 覆盖自动固定带，1 固定，0 放开。与 Mask 的方向相反 |
| Thickness | 0.1 到 50 毫米 | 调节局部碰撞厚度，影响身体碰撞和布料自碰撞 |

**Mask** 色带中，蓝、绿、黄、橙、红依次对应 0、0.25、0.5、0.75、1。默认勾选 **Include pins**，预览同时考虑固定权重、零行程和分区活动度。取消勾选可单独查看原始遮罩。悬停可读取数值，**Wire** 和 **Vertices** 分别叠加线框和顶点。

- 用 **Brush** 左键涂抹，调 **Size**、**Strength**、**Falloff** 控制范围、强度和边缘衰减。按住 Shift 涂到通道最小值，Ctrl 临时平滑，Esc 取消当前笔。用 **Restore** 局部恢复继承值。
- **Smooth** 平滑邻点，**Box** 框选可见顶点，**Connected** 点击填充相连的整片，**Gradient** 从最小值拖向目标值，Shift 反转渐变。渐变只影响可见顶点，旋转到背面可以补画。
- **Fill** 填满此通道的可编辑区域，**Auto** 按默认固定带和面料生成权重，**Clear** 清除该通道的覆盖并恢复继承。右键或 Alt 加左键旋转，中键平移，滚轮缩放，**Focus** 重新取景。

例如要固定拖尾上段，保留下摆活动，把 **Mask** 的目标值设为 1，选择 **Gradient**，从腰部向下摆拖动。松开鼠标后这一笔作为一次场景编辑提交，支持撤销和重做。设为 **Physics → Realtime** 并启用 **Simulation** 即可在播放中查看。**Baked** 需要重新 **Bake clip**。绘制结果随地图保存到对应分区的 `settings.clothPaint`，与关联描边共用。重新导入导致拓扑不匹配时，旧权重会被拒绝，可在绘制视图点 **Clear stale paint** 后重新绘制。

## 网格和接触

- [绑定代码](../Source/MikuEngine/Source/Engine/Animation/GarmentMesh.cpp)从 Cinderella 的 Dress 和 DressTrain 提取前裙 12 片、拖尾 10 片。共 17,034 个模拟点和 30,850 个三角形，中位边长 10.75 毫米。腰部固定，向下逐渐放开。将解算后的位移和方向变化传回正反面和描边，沿用原蒙皮、材质和骨骼。
- [角色预设](../Projects/HatsuneMiku/Content/Characters/Cinderella/Cinderella-Skeletal.secondarymotion)中的 `clothFollow` 按每片参考高度调整对蒙皮的跟随。前裙在 24 厘米内逐渐降到原频率的 88%。8 片长拖尾在 38 厘米内降到 52%。2 片不足 65 厘米的膝侧短片保留完整回复力，仍参与模拟。两种求解器共用此分布。回复刚度按频率平方变化，相对速度阻尼随频率变化。该分布参与缓存键。
- 整套 Replace 不使用 `clothFollow` 的动画跟随曲线：`skirt_main` 与其上游的骨盆继续移动腰部固定点，腿和胯部仍按动作蒙皮用于碰撞。腰部过渡带保留回复力，完全自由的布点不再受跟随弹簧驱动。两条路径仍保留碰撞、重力和相对参考形状的行程保护。
- 24 个腰链环和 32 片金叶饰根据邻近裙片和共同的骨骼权重选择附着点。每件饰品整体平移和旋转，描边同步，不独立计算环间碰撞。贴身上衣、手套、腰带和鞋饰保留原蒙皮。服装背面视图隐藏角色和头发时，手套和鞋饰仍会显示在相应位置。
- 身体碰撞使用腿和胯部的 7,529 个蒙皮三角形。模型本身已包含静态垂坠，额外重力采用 0.16 倍，配合向当前蒙皮形状的弱回复。接触针对这个预先贴合的造型校准。这里没有手臂、鞋饰、场景物体或头发与布料的双向耦合。
- [实时求解器](../Source/MikuEngine/Source/Engine/Animation/GarmentGpu.cpp)通过 D3D11 硬件计算着色器运行。每步 16 轮并行顶点块更新，分两次更新空间哈希和最近的身体、自碰撞三角面。沿移动身体表面保留接触间隙。每帧最多补算四步，低帧率会丢弃多余模拟时间。实时版未做完整的连续边边检测，高速、薄层交叠时仍可能穿透。GPU 初始化失败会给出提示并保留蒙皮。
- [离线求解器](../Source/MikuEngine/Source/Engine/Animation/GarmentOffline.cpp)在 CPU 上按后向欧拉构造增量势能，采用带回溯的 Gauss–Newton 和分块预条件 PCG。用扫掠包围盒层次结构筛选点面、边边接触，再做摩擦、接触和拉伸修正。强挤压时仍可出现局部拉伸。初始重叠、固定点和位移限制不一定能同时满足所有接触。
- 当前依赖匹配的材质槽、轮廓、UV、预设和骨骼结构。未通过绑定时显示原因，继续使用可用的代理。没有为其他角色自动制作裁片。

## 缓存

后台任务读取动画、骨骼、绑定和材质的快照。每秒约 60 个样本，每个间隔算两步。连续循环在首尾使用一小段重叠模拟，混合相对于蒙皮的位移。使用三个有符号 16 位数存储每个点的位移，精度约 0.015 毫米。每个样本一算完就写入临时文件，循环融合仅回读和重写需要的片头记录。没有原来的 512 MiB 单片限制。文件位于项目的 `Saved/DerivedDataCache/Animation/Garments`，扩展名为 `.mcloth`。

动画内容、绑定、替换轨道、手动骨骼调整、循环状态、材质和求解版本参与缓存键。[存储](../Source/MikuEngine/Source/Engine/Animation/GarmentCache.h)按帧写入 64 字节校验值与每节点 6 字节位移。新结果全部写完、关闭并核对长度后才原子替换旧缓存。重烘焙期间需要足够空间同时存放两份。取消时保留原文件，临时记录不能用于断点续算。

[播放](../Source/MikuEngine/Source/Engine/Animation/GarmentPlayer.cpp#L416)保留相邻两帧的压缩数据，跳转可直接按 64 位偏移读取。新格式逐帧核验 SHA-256，旧格式在首次打开时流式校验全片。坏帧会使编辑器退回动画，显式 Baked 批量导出会中止并报告帧号。烘焙限定在角色局部空间，场景内额外的移动、转向和碰撞应选 Realtime。更改模拟设置或离开场景会结束当前任务。

## 实时与离线对比

- [小跳，20.27 秒](../Saved/Videos/JumpStudy/Cinderella-Jump-Cloth.mp4)使用没有 `dyn_skirt` 轨道的 JumpStudy 动画。约第 4 秒开始侧面四倍慢放，第 9.5 秒切到裙装背面，第 11.6 秒开始背面慢放。隐藏身体和头发时仍保留身体碰撞。慢放只重复采样帧。
- [展示动作，8 秒](../Saved/Videos/JumpStudy/Cinderella-Showcase-Cloth.mp4)保留 Showcase 的 56 条裙骨轨道，使用 Blend 叠加模拟。为看清下摆，录制时将相机后移到全身构图。两段视频均为左侧实时、右侧离线，同一段内使用相同机位。
- [逐帧测量表](../Saved/Videos/JumpStudy/Cinderella-Cloth-Comparison.csv)按动作和采样帧列出两种模式的前裙、拖尾、两侧下摆和金叶饰位移，单位为毫米。

| 128 帧小跳，60 Hz 采样 | Realtime | Baked |
| --- | ---: | ---: |
| 前裙最大渲染顶点位移 | 154.7 mm | 275.7 mm |
| 拖尾最大渲染顶点位移 | 156.0 mm | 165.8 mm |
| 两侧下摆平均横向位移的峰峰值 | 31.9 / 34.1 mm | 39.2 / 22.5 mm |
| 金叶饰最大渲染顶点位移 | 55.7 mm | 84.6 mm |
| 末帧最大模拟点位移 | 29.3 mm | 21.8 mm |
| 位移保护上限 | 220 mm | 300 mm |

最大位移相对于同一帧、关闭两组裙装模拟的蒙皮对照。渲染顶点包含厚度和局部转动，数值会与中面模拟点不同。位移大的位置主要在屈膝时的前裙。峰值描述运动幅度，无法单独评价布料质量。

下摆横向范围取 DressTrain 绑定位置低于 18 厘米、距中线超过 16 厘米的两组角点，按模型 X 轴负侧和正侧分别求每帧平均横移，再取极差。它与单独跟踪某一片布末端的结果不同。展示动作共 480 帧，实时与离线的拖尾最大位移分别为 158.0 和 201.3 毫米。

本机 RTX 4080，Dist 构建，小跳实时单步中位约 2.63 ms，P95 为 6.28 ms，包含采样、提交和回读。忽略首帧初始化后，每个 60 Hz 动画帧全部次级运动求解中位约 7.1 ms，角色蒙皮及变形中位约 11.5 ms，另有渲染等开销。首次创建计算资源与编译着色器时会有约半秒停顿。测量时另有烘焙任务在运行。视频为定步录制，不代表实时帧率。

小跳缓存有 129 个样本，占 13,184,380 字节。展示动作有 481 个样本，占 49,160,188 字节。两个文件首尾的位移样本均逐字节一致。小跳烘焙与新进程回放逐帧比对了前裙、拖尾、下摆和金叶饰的记录，全部吻合。暂停后跳回第 69 帧，扣除随跳转重置的独立软组织形变后，两段动画的衣料位移与顺播相差均不到 0.001 毫米。

`RunCompare` 用 60 Hz 的第 9–40 帧对比整套 Replace。相同帧的渲染顶点平均位置差，以前裙、下摆负 X 侧、下摆正 X 侧为序：实时 Blend 对 Replace 为 **109 / 134 / 229 mm**，离线 Blend 对 Replace 为 **136 / 208 / 216 mm**，两条路径的 Replace 之间为 **98 / 158 / 185 mm**。这些值表示模式之间的差异，不是相对物理真值的误差。测试同时验证 57 条裙轨均被屏蔽、腰部与身体仍随动作移动、两档离线缓存不混用，以及暂停拖动的 Replace 与顺播一致。

## 缓存回归测试

在仓库根目录用 Dist 构建运行。第二条命令会写出约 1.45 GiB 的临时文件，用合成位移测试全曲规模的读写和跳转，结束后清理。

```powershell
& Build/Bin/Dist/SecondaryMotionTests.exe --garment-cache Build/CacheTest
& Build/Bin/Dist/SecondaryMotionTests.exe --garment-cache-large Build/CacheTest
```

## 从仓库根目录复验

```powershell
$project = 'Projects/HatsuneMiku/HatsuneMiku.project'
$editor = '.\Build\Bin\Dist\MikuEditorLauncher.exe'
$tests = '.\Build\Bin\Dist\SecondaryMotionTests.exe'
& $editor --project $project --map Scenes/JumpStudy.map --garment-mode Realtime
& $editor --project $project --map Scenes/JumpStudy.map --bake-garment
& $editor --project $project --map Scenes/JumpStudy.map --garment-mode Baked
& $editor --project $project --map Scenes/Cinderella.map --bake-garment
& $tests $project
& $tests $project --garment Realtime Build/Realtime.csv
& $tests $project --garment Bake Build/Bake.csv
& $tests $project --garment Baked Build/Playback.csv
& $tests $project --garment ShowcaseLive Build/ShowcaseLive.csv
& $tests $project --garment ShowcaseBaked Build/ShowcaseBaked.csv
& $tests $project --garment RunCompare Build/RunGarmentCompare.csv
```
