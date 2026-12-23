# 头发物理

## 选择求解方式

选中提供骨骼动画的角色，展开 **Details → Animation Mesh Sections**，在发片分区将 **Motion source** 设为 **Physics**。选择匹配的 `.secondarymotion` 预设，勾选 **Simulation**，展开 **Hair physics**，开启 **Enabled** 并确认 **Weight** 大于零。

| Hair solver | 适用场景 |
| --- | --- |
| Realtime XPBD | 跑动、转向和交互预览。完整发链用 XPBD 求解弹性杆，降低发链数量后使用位置约束。用 **Twist inertia** 调整扭转惯性。 |
| Baked rods | 固定动画片段。后台用 Cosserat 弹性杆求解弯曲和扭转，用 **Twist stiffness** 调整抗扭刚度。 |
| PMX rigid bodies | 实时运行 Bullet 胶囊刚体链和六自由度关节。**Twist** 越大，轴向扭转范围越小，回正力越强。 |
| Hybrid guides | 实时混合发束。约束发束长度和局部弯曲，在相邻发束之间传递速度、保持横向间距并允许滑动。 |
| Legacy | 保留旧版发链行为。下文的自动补链、专用碰撞体和表面碰撞需选择前四种模式之一。 |

近景实时和烘焙共用弹性杆模型。前者使用每帧输入，后者按片段预计算并缓存。PMX 模式按当前骨架和预设生成刚体，锁住接头平移，限制摆角，用局部角弹簧保留各段的初始弯曲。这里借鉴了 MMD 的绑定方式，当前没有读取外部 PMX 文件中的物理参数。四种模式均沿用发片的绘制权重和表面碰撞。

要确认跑步时模拟是否接管，播放 `Run.anim`，把 **Drive** 从 **Animation** 切到 **Replace**，在 **Hair status** 查看有效发束及被替换的轨道。Replace 在求解时移除对应发链的动画轨道，原动画文件保持不变。**Blend** 在当前动画姿势上叠加模拟。**Auto** 接受预设的片段配置，默认保留已有关键帧的整条发链。

## 控制发束运动

实时和离线都在骨段局部坐标中限制弯曲和每步转角。短关节会受下游发束长度影响，避免把末梢当作长杠杆甩动。相邻且方向接近的发束可以交换速度，分开后各自运动。开启自碰撞时，还会根据绑定姿势下的间距抑制发束挤成一团。发根依旧随骨骼运动。

| Hair physics 属性 | 默认值 | 作用 |
| --- | --- | --- |
| Strand coupling | 0.55 | 相邻发束共享多少运动。整片头发同步摆动时可降低它。 |
| Shape memory | 0.25 | 额外拉回原始造型的强度。设为 0 后局部抗弯仍然有效。 |
| Contact friction | 0.30 | 控制发束彼此接触或遇到移动胶囊时的切向阻力。过大时可能跟着手臂走。 |
| Inertia smoothing | 30 ms | 平滑驱动速度的突变以及发束局部朝向。设为 0 可关闭。过高会增加转向延迟。 |

四项都随分区设置保存在地图的 `hairPhysics` 下，键名依次为 `cohesion`、`shapeMemory`、`friction`、`responseTime`。前三项范围为 0 到 1，最后一项在文件中以秒表示，范围为 0 到 0.15。调整 **Drag** 可改变相对气流产生的阻力。**Motion airflow** 补偿原地跑步时缺失的位移气流，设为 0 后仍会计算角色实际移动产生的阻力。

### 混合发束

**Hybrid guides** 在绑定姿态中按段长、方向和归一化弧长寻找互为近邻的引导骨段，建立稀疏的横向约束。两束头发在播放时偶然相遇不会产生新连接。约束允许发束前后滑动，接近发梢时逐渐放松。实际渲染的发片由蒙皮和表面接触修正共同得到。它无法保证三角形之间完全没有相交。

固定点跟随骨骼，自由节点在世界空间受重力、相对气流和相邻节点驱动。三点弯曲约束控制曲率，**Shape memory** 在此模式下控制保留多少原有曲率。**Inertia smoothing** 在还原局部骨骼旋转前平滑世界空间中的材料朝向。换向时仍希望发尾保持原来的方向，可逐步提高该值，过高会丢失短促动作。

| 分区参数 | 地图字段 | 调整效果 |
| --- | --- | --- |
| Sheet strength | `sheetStrength` | 发片容易散开或互相挤扁时提高。过高会限制发束分离。 |
| Shear damping | `shearDamping` | 减少同一条发束上相邻骨段的速度差，减轻局部急折。 |
| Flow shelter | `flowShelter` | 降低下游发梢的迎风速度，让发尾能自然下垂。 |
| Flow lift | `flowLift` | 把部分水平来流向上偏转，同时扣除相应的水平分量。靠近发根时效果较强。设为 0 仍有横向气流阻力。 |

这四项均在 0 到 1 之间，存于 `hairPhysics`。气流传播采用简化的一维近似。Hybrid 还沿每条导向链逐渐降低末端质量，提高末端耗散。发根先转向，发尾保留较长的朝向历史。短发和长发都使用这个分布。

### 分叉骨与发梢

Hybrid 会检查每条链的末端是否还支撑至少两条直接相连的活动子链。如果有，就用各子链根部在分叉局部空间里的平均偏移作为虚拟末端。这样分叉关节由父链唯一驱动，各子链仍能独立弯曲。单骨分叉也优先使用子链方向，避免蒙皮重心偏向头颈。方向相互抵消时保留原先的虚拟末端或叶节点。如果链有至少两段，末端是没有子骨的叶节点，并且蒙皮沿当前方向继续延伸，Hybrid 还会按蒙皮分布估算末端力臂。虚拟末端仅供求解，不增加蒙皮骨骼。

求解器从发梢向上累加受支撑的最长弧长。短支点以承载弧长的一半估算重心距离。自身长度与重心距离的比值上限为 1。直接固定在动画骨架上的支点按这个比值分配摆角，已有模拟父段的支点取比值的平方根，最后都用几何限角封顶。两者的回正频率分别为基础频率的 1.8 和 1.6 倍。分叉在世界空间独立积分角速度，受重力、气流和支点加速度影响。到达限角时只消去继续向外的角速度。分叉不参加相邻发束的横向缝合，下游仍保留横向约束。求解器不使用由手 K 拟合的关节响应。近景 Hybrid Replace 从绑定长度开始接管，渐入模拟旋转。每条链的权重还会与地图权重相乘。灰姑娘预设的 14 条后发长链权重为 1，地图权重为 1 时完整写回物理旋转。7 条显式短链的权重为 0.78。权重决定物理旋转写回的比例，减小它会使短发更接近原姿态。各求解器共用预设权重。

Hybrid 按各段中点到链首的弧长比例调节抗弯。前 8% 保留根部支撑，之后平滑降低局部弯曲频率系数，至 65% 处降到原值的 15%，系数下限为 1。这个比例作用于频率项，实际弯曲柔度还受段数、绘制权重、时间步和质量影响。

灰姑娘预设中有 14 条后发长链，每条 9 至 17 根骨头，另有 7 条显式短链。显式配置的 196 根骨头包含 43 根中间细分骨和 53 根发梢延长骨。自动补链后，近景测试覆盖 57 条链、253 根骨头。无子段且没有虚拟末端的链尾只提供末端位置。

选择参考时区分观感和实现。[《樱花樱花想见你》](https://www.bilibili.com/video/BV1k44y1J7t6/#reply103442519824) 查询时约 29.5 万播放，[公开热评](https://api.bilibili.com/x/v2/reply?type=1&oid=979133914&sort=2&pn=1&ps=20) 点名头发轻盈。[《像神一样呐》](https://www.bilibili.com/video/BV1Pk4y1v7ue/?t=78) 约 135.5 万播放，[弹幕](https://comment.bilibili.com/1083627848.xml) 在 78 秒附近提到转头时的丝绸感。这两例用于观察整束轮廓、转向和落下的节奏，作者没有给出可复用的物理数值。分段质量与阻尼参考 [MMD 模型物理设置 Wiki 的长发调整](https://w.atwiki.jp/mmdphysics/pages/15.html)，按本项目的逆质量和秒制阻尼实现。没有将其他软件的刚体参数直接复制到 Hybrid。

### 发片和衣装接触

在角色的 `secondarymotion` 预设中，`hairSurface.envelopes` 用当前姿势下的衣装表面确定发片能滑动的边界。灰姑娘的后发沿背部避开裙身、拖尾和金饰，短发另用肩部和颈部两侧的小范围碰撞。降低 `slope` 会让衣装轮廓向两侧延伸更远，过低时可能让头发悬空。`cushionMeters` 控制接近表面时的过渡范围。无距离上限的包络在此范围内平滑局部起伏，并保留原始接触高度作为下限。

- 同一骨架、相同世界变换的附属网格可通过包络的 `followerSlots` 指定需要碰撞的材质槽。灰姑娘的 `HairGlowLong` 和 `HairGlowShort` 使用后发的衣装表面。附属网格单独检查三角形的顶点、边和内部，主网格的顶点修正不会自动传到附属网格。
- `rootBinding.guard` 给固定发根添加球形碰撞体。`centerMeters`、`radiusMeters` 使用锚点局部坐标，`layers` 列出需要避让的衣装层及其描边。灰姑娘只配置了拖尾和对应描边，覆盖翻到后颈的飘带。接触时按当帧蒙皮边长约束局部伸缩。独立模拟和指定仅动画的衣装层保留自己的结果。
- 只有实时 Hybrid 头发在运行时，连续慢帧在 250 毫秒以内最多执行四个固定步。运动气流按动画实际采样间隔估速，长帧仍会更新表面碰撞。跳转、瞬移和超出恢复窗口的帧会重置求解状态。

### 复现跑步和小跳对比

打开 `Scenes/HairStudy.map`，选择 **Body**，在 **Animation** 切换 `Run.anim` 和 `JumpStudy.anim`。在发片分区切换 **Hair solver**，保持 **Near**、**Replace** 和 **Weight 1**。跑步片段包含发骨动画，小跳片段没有。切换到烘焙时，等待 **Hair status** 报告缓存就绪再比较。

示例默认使用 **Hybrid guides** 和跑步。对照原动画时只改 **Drive → Animation**，恢复物理时切回 **Replace**。切换求解器会保留参数。每列中跑步与小跳的参数相同，半径均为 8 mm，开启自碰撞与表面碰撞。旧地图保留原求解器选择。

| 属性 | Hybrid guides | PMX 刚体链 | 实时 XPBD 和烘焙弹性杆 |
| --- | ---: | ---: | ---: |
| Frequency | 0.80 Hz | 1.85 Hz | 1.65 Hz |
| Damping | 0.60 | 0.61 | 0.48 |
| Inertia | 1.80 | 1.21 | 1.25 |
| Swing limit | 52.14° | 34.95° | 41.25° |
| Twist | 0.59 | 0.60 | 0.45 |
| Drag | 1.05 | 0.89 | 0.85 |
| Strand coupling | 0.43 | 0.54 | 0.50 |
| Shape memory | 0.60 | 0.18 | 0.16 |
| Inertia smoothing | 85 ms | 60 ms | 55 ms |
| Gravity scale | 1.00 | 1 | 1 |
| Motion airflow | 0.90 | 1.2 | 1.2 |
| Contact friction | 0.17 | 0.28 | 0.28 |
| Surface gap | 3 mm | 2 mm | 2 mm |
| Sheet strength | 0.30 | — | — |
| Shear damping | 0.65 | — | — |
| Flow shelter | 0.91 | — | — |
| Flow lift | 0.00 | — | — |

对比时只开启头发模拟，裙摆沿用动画。验证发束与动态衣装接触时，同时选择 **Garment → Realtime** 和 **Garment drive → Replace**，启用裙摆和拖尾。头发按衣服变形后的表面避让。固定发根可以额外推开指定的衣装层。两者都在蒙皮后修正网格，不做双向动力学求解。

### 回归测试

`HairRotation` 单独验证骨架。保留骨链与胶囊求解，不加载动画，不运行发片表面修正。使用固定模型坐标，静置 3 秒后记录 180 帧，采样率 60 Hz。第 15 至 39 帧分别对头骨施加水平 45°、前倾 30°，或对一条后发长链的首骨施加 18° 旋转。保持到第 63 帧。头骨在第 87 帧回正，单独拨发在第 66 帧释放。主 CSV 记录所选发梢相对首帧的距离和骨长误差，三个 `-bones.csv` 记录逐骨位置与相对绑定姿态的局部旋转角。旋转角包含扭转。测量弯曲时，应计算相邻骨段的夹角变化，或扣除整段刚体运动再测形变。低头测试检查后脑的共用发根、两条上支路和下方两个分叉是否各有且仅有一个控制来源。在各自父骨坐标系中，比较子骨方向相对第 15 帧的变化，要求共用发根峰值超过 8°，上支路各超过 5°，下方分叉各超过 1°。这个指标不包含随头整体转动的部分。拨发测试同时检查后半段骨节的夹角变化、释放期间发梢最大单帧位移及最终回稳误差。

`HairMotion` 读取 `HairStudy.map`，可选 Run、Walk、Attack、Start180、Stop、Idle 或 JumpStudy。省略动作名时运行全部七项。它在头部随动坐标中输出骨架轨迹，另对最终渲染网格检查新增交叉、超过 3 mm 的深埋和长度同时超过原长 1.5 倍且增加超过 10 mm 的边。骨长稳定不能证明发片没有拉伸。

`HairFlow` 用 Run 作诊断参考，输出手 K 的误差、摆幅差和速度相关性。通过条件包括活动度、局部锚点稳定、跨圈连续性和抖动。另对改名及移除受控轨道的片段执行回放一致性检查。

```powershell
$dir = 'Build/Evidence/HairFlow'
New-Item -ItemType Directory -Force $dir | Out-Null
& Build/Bin/Dist/SecondaryMotionTests.exe Projects/HatsuneMiku/HatsuneMiku.project --garment HairFlow "$dir/flow.csv"
& Build/Bin/Dist/SecondaryMotionTests.exe Projects/HatsuneMiku/HatsuneMiku.project --garment HairIntersections "$dir/body.csv"
& Build/Bin/Dist/SecondaryMotionTests.exe Projects/HatsuneMiku/HatsuneMiku.project --garment HairObjects "$dir/objects.csv"
& Build/Bin/Dist/SecondaryMotionTests.exe Projects/HatsuneMiku/HatsuneMiku.project --garment HairRotation "$dir/turn.csv"
& Build/Bin/Dist/SecondaryMotionTests.exe Projects/HatsuneMiku/HatsuneMiku.project --garment HairMotion "$dir/motion.csv"
```

编译后运行 `Build/Bin/Dist/SecondaryMotionTests.exe Projects/HatsuneMiku/HatsuneMiku.project --garment HairDrape report.csv`。发梢摆幅取头部局部空间中各采样点相对各自时间均值的均方根，排除了整个人物平移造成的假摆动。相交数量按每帧与衣服相交的发片三角形统计。另用 `HairContacts` 检查头脸、手臂、躯干，注意区分原本埋入头皮的发根和新增加的交叉。

在输出文件旁放置同名 `.settings` 文件可以覆盖测试输入。以下三行依次对应混合发束、PMX 与弹性杆，使用时只复制一行。扭转输入的物理含义随求解器变化。添加同名 `.solo` 空文件可以只跑混合发束的 HairDrape 测试，此时缺少动画基线，`new_crossings` 输出 −1。完整测试记录所有模式，`reversed_tip_pairs` 为前后两步都达到 0.1 mm 且方向变化超过 90° 的发梢顶点样本数。

```text
0.80 0.60 1.80 0.91 0.008 0.59 0.90 1.00 1.05 0.003 1 0.43 0.60 0.17 0.085 0.30 0.65 0.91 0.00
1.85 0.61 1.21 0.61 0.008 0.60 1.2 1 0.89 0.002 1 0.54 0.18 0.28 0.060
1.65 0.48 1.25 0.72 0.008 0.45 1.2 1 0.85 0.002 1 0.50 0.16 0.28 0.055
```

## 接入发束与绘制范围

参考 [Cinderella 预设](../Projects/HatsuneMiku/Content/Characters/Cinderella/Cinderella-Skeletal.secondarymotion)，按模型实际骨骼名和材质槽名填写。

- `chains[].joints` 从根到梢依次填写至少两个直接相连的关节，骨段长度须大于零，关节不能重复受控。可用 `hairRoots` 指定头发专用子树，如 `[{"anchor":"hair_main","mask":7}]`，自动补充未被显式发链占用的发束，锚点保留原动画。
- 在发片分区点击 **Physics paint → Paint weights**，选择 **Hair**。有效活动权重为 `Mask × (1 − Attachment)`。发根提高 **Attachment**，发梢逐渐放开。可局部绘制 **Stiffness**、**Inertia** 和 **Collision radius**。权重经蒙皮映射到发束，未绑定发束的区域无法靠绘制产生新发链。更换拓扑后如出现旧权重警告，清除该分区的旧绘制数据并重画。

如果发梢有很长一段只受同一根骨骼控制，可用 [RefineHairChains.py](../Tools/CharacterResources/RefineHairChains.py) 从原始 glTF 延伸末端骨骼并重新分配蒙皮权重。需要 NumPy。传入主模型路径和单独的 `--out` 目录，给每个共用骨架的附属模型添加一次 `--follower`。用 `--spacing` 设置目标段长，默认 0.08 米。一起核对并应用输出的模型、缓冲区和预设。已有动画轨道不会被重新制作。增加骨段可以让长发梢局部弯曲，摆幅还取决于阻尼、惯性和造型恢复力。

已有发骨之间还有过长的蒙皮段时，使用 [SubdivideHairChains.py](../Tools/CharacterResources/SubdivideHairChains.py)，参数同上。它根据绑定段长和有效权重选择插入点，在原父子关节间插入纯平移辅助骨，把父骨原有的权重按位置分配给新增骨段。共享骨架会沿辅助骨向上核对原父骨，并检查累乘后的绑定矩阵。角色附属模型需要同步生成。操作前保留原文件，使用独立的空输出目录。

## 在发片上绘制模拟强度

1. 打开发片分区的 **Paint weights**，选 **Hair → Motion weight** 查看热力图。仅绑定头骨的固定区域显示为灰色，无法涂刷。
2. 选择 **Brush**，将 **Strength** 设为 1、**Falloff** 设为 0（窄面板中显示为 **Mix** 和 **Fade**）。按住 Ctrl 点击 **Value** 输入 `0.15`，刷过希望少摆动的区域。再输入 `0.9` 刷另一块。即使两块区域受同一根发骨驱动，也可以分别控制。需要渐变时可用 **Smooth** 柔化交界。
3. **Motion weight** 控制每个顶点最终混入的模拟效果。0 跟随模拟前的基础姿势，1 使用完整的模拟结果。**Replace** 已移除的发骨关键帧不会因涂成 0 而恢复。这个通道独立于 **Mask**、**Attachment** 和 **Stiffness**。用 **Restore** 清除局部覆盖，未绘制的顶点默认继承 1。保存地图时，权重随对应分区保存。

## 身体、衣装和场景接触

灰姑娘使用三个方向场。后发避开背部和裙摆，侧发留在前襟和饰品外侧，刘海在头部坐标中沿脸部轮廓滑动。`Replace` 还会检查只蒙皮到头骨的后颈发片。可选的 `hairSurface.rootBinding` 用 `surface` 选定发片，用 `anchor` 骨骼局部的 `direction` 和 `fromMeters`、`fullMeters` 指定从活动区到发根的过渡。该骨骼蒙皮权重越低，固定作用越弱，未绑定到该骨的发束仍可自由运动。头顶原本就在模型内部的发根保留原始贴合位置。

在实时 Hybrid、XPBD 和 PMX 下开启 **Surface collision**，可见的场景网格实例会参与接触。物体会推开发束，摩擦会带动发束沿表面移动，发片及描边在蒙皮后再投影一次。物体本身不会受到头发反推。隐藏对象、天空标记、粒子、仅投影的网格、跟随该角色姿势的副层和同位置同模型的重叠副本会跳过。其他骨骼物体采用最近可用的蒙皮快照，尚未生成时用静态几何。烘焙发束没有场景交互。

[HairObstacles.h](../Source/MikuEngine/Source/Engine/Animation/HairObstacles.h) 按实例缓存未变化的静态三角形树。点与三角形的距离约束参考 [PositionBasedDynamics](https://github.com/InteractiveComputerGraphics/PositionBasedDynamics)，沿两次采样之间的相对运动检查最早交点，参考 [IPC Toolkit 的连续碰撞检测](https://ipc-sim.github.io/ipc-toolkit/)。本实现采用线段与三角形求交、间距投影和有限摩擦，没有引入完整 IPC 求解器。封闭网格通过射线奇偶性判断内部，开放薄片可从两侧接触。大角度转动、快速变形、同时夹在两个表面之间以及穿过采样点间隙的微小物体仍可能漏判。

| 检查 | 灰姑娘 HairStudy 的实测结果 |
| --- | --- |
| HairIntersections | Run 88 帧和 JumpStudy 127 帧，躯干、手臂、衣装、拖尾和饰件的交叉均为 0。排除绑定时已穿入头部的三角形后，头脸新增相交和深于 3 mm 的面心均为 0。 |
| HairObjects | 使用旋转角色与双实例盒子，让其中一个实例压住发梢再移开。冻结参考头发会穿入 44.51 mm，实时发片顶点、描边和面心测得的最大穿入均为 0。发骨平均避让 15.44 mm，撤离后的残差约 0.09 mm。 |
| 薄片与封闭体 | 覆盖单步平移 200 mm 的无厚度薄片、双面接近、子步、切向摩擦、复位、从盒内推出及自由退出。 |

交叉检测按渲染三角形逐帧统计，深度探针的方向固定在绑定头部坐标，避免转头改变开口处的射线方向。`bind_head_inset` 只用于识别原有头皮和脸部内埋，不豁免衣装或肢体相交。CSV 仍列出原有内埋处的全部命中。两段测试不能保证任意动作、发片自碰撞或动态裙装都没有交叉。

## 排查穿模

1. **发束穿过肩臂**。先检查预设的 `colliders`，在 `hairColliders` 补足遗漏区域。用 `a`、`b` 绑定胶囊两端，`offsetA`、`offsetB` 为各端骨骼局部偏移，偏移和 `radius` 以米计。沿肢体分段贴合粗细变化。发链与碰撞体的 `mask` 须有共同置位，默认值为 1。例如 4 与 7 可接触，4 与 1 不接触。这里的位掩码独立于绘制的 **Mask**。
2. **刘海穿脸或描边脱离**。开启 **Surface collision**，在 `hairSurface.targets` 列出脸和身体材质槽，在 `layers` 中每组首项填主发片，之后填描边、透射等副层。槽名不可重复，副层按绑定姿势下相同的顶点位置同步。小幅调节 **Surface gap**（毫米），嵌入的发根保留绑定深度。
3. **发束互穿**。开启 **Self collision**，按发束粗细调节半径。它处理发束间接触，无法保证每个发片三角形都不相交。
4. **后发穿过衣服**。在预设的 `hairSurface.envelopes` 中为长发主层添加碰撞范围。它从当前衣装表面采样，沿指定方向取外轮廓，适用于有明确外侧的叠层衣物。每个入口的 `surface` 对应一组 `layers` 的首项，`targets` 指定需要避开的材质槽。`direction` 是相对于 `anchor` 骨骼的局部方向。绑定时沿该方向的距离由 `fromMeters` 到 `fullMeters` 渐入，区间外侧完全生效。若上臂、侧发或刘海被误推，先核对方向和范围。可以给同一主层配置多个方向。

    `pitchMeters` 控制采样间隔，越小越精细。`marginMeters` 增加与表面的距离，`cushionMeters` 平滑接触开始时的修正，`slope` 限制轮廓的斜率，值越小影响范围越宽。所有范围来自资产设置，留空时只用原有碰撞。模型有开口或发根埋入表面时，仍可能局部相交。

发片在绑定姿势下靠近身体时，会记录附近的三角形以保留发根的原始嵌入深度。发束离开该区域后，这个约束按三维距离逐渐失效，仍由当前姿势的碰撞表面和包络处理接触。排查落地时个别发片突然被拉长，可在 `HairDrape` 报告中一起检查 `max_edge_excess_mm`、`head_local_second_peak_mm` 和 `crossing_faces`。前两项可以发现被平均摆幅掩盖的局部突变，最后一项用于确认修正没有引入更多穿插。

## 烘焙与缓存

选择有时长的动画后，**Baked rods** 自动查找项目下的 `Saved/DerivedDataCache/Animation/Hair/*.mhair`，未命中时后台生成。查看 **Hair status** 等待完成。片段姿势、循环、骨骼调整、发链、碰撞体或求解参数变化会影响缓存匹配。缓存保存发束旋转，播放时新增的角色世界运动不会重新参与烘焙。单个缓存超过 256 MiB 时需缩短片段。
