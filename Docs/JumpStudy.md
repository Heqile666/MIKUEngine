# 小跳与次级运动

**稠密裙装**已在 JumpStudy 和 Cinderella 两张场景默认开启。选择 **Body → Details → Animation Mesh Sections**，在 **Dress** 和 **DressTrain** 的 **Garment** 中分别选择 **Realtime** 或 **Baked**。参见[两条服装管线的设计、录制和验证](GarmentPipelines.md)和[实时与离线同步对比](../Saved/Videos/JumpStudy/Cinderella-Jump-Cloth.mp4)。下文的裙骨和低分辨率拖尾参数适用于 **Proxy**。

打开 [JumpStudy.map](../Projects/HatsuneMiku/Content/Scenes/JumpStudy.map)，选中角色的 **Body**，在 **Details → Animation Mesh Sections → Skin → Solver** 切换身体求解器。小跳地图默认启用 **VBD**、**Fitted tissue**、**Near** 和腰链模拟。未指定求解器的旧场景默认用 Legacy。切换求解器会重置该分区的模拟，比较时从同一起点播放完整一轮。

## 按分区绘制

在 **Animation Mesh Sections** 展开分区，点 **Paint weights**。选择 **Soft body** 后，先画 **Mask**，再按需要调整固定权重、刚度、体积保持、阻尼、相对密度、最大位移与碰撞厚度。蓝色表示遮罩为零，红色表示完全放开。每次松开鼠标提交一笔，保存地图保留结果。**Clear** 清除当前通道，**Reset layer** 清除整层。布料可以和另一种物理层共存，软体、头发和链条三种绘制层在同一分区内互斥。

| 分区 | 用法 |
| --- | --- |
| Skin | 自动模式用已有的 Chest、Thigh 蒙皮权重确定初始区域。手绘 Mask 后，由遮罩确定该分区内的软体范围。显式涂零会固定，清空遮罩恢复自动模式 |
| Dress | 可分别编辑原有的布料和腰饰金属环。切到 Chain 并开启 Isolate 可以隐藏挡住链节的裙片，见[铁链模拟](ChainDynamics.md) |
| Hair | 在预设绑定的发束上绘制固定点、弯曲刚度、惯性和碰撞半径，见[发束模拟](HairDynamics.md) |
| Floating swords and chains → Chains | 在跟随父级动画的子网格上独立绘制。小跳场景保持武器隐藏，测试中单独加载 |

手绘软体仅需现有蒙皮和基础动作。可在没有胸部辅助骨、没有次级运动预设的蒙皮网格上绘制。没有预设碰撞体时，只有内部固定层和行程限制。分区之间不会自动复制手绘区域，需要配合调整贴身衣服的对应分区。表面与已关联的描边共用位移。

## 贴体软组织

[FittedTissue.inl](../Source/MikuEngine/Source/Engine/Animation/FittedTissue.inl) 为局部区域拟合由 5 × 5 列、4 层节点组成的模拟体。每片 288 个四面体，深层固定，内部和表层使用不同的剪切刚度。该方法适用于局部组织，曲率很大或环绕躯干的区域建议分片处理。每个分区最多单独拟合 32 个连通区域，超出时小块会合并计算。

求解采用 [Stable Neo-Hookean](https://www.tkim.graphics/NEO/StableNeoHookean2018.pdf) 的体积和剪切能量形式，可在 [VBD](https://graphics.cs.utah.edu/research/projects/vbd/vbd-siggraph2024.pdf) 和 [XPBD](https://matthias-research.github.io/pages/publications/neohookean.pdf) 间切换。每个 120 Hz 物理步包含 3 个子步，每子步迭代 4 轮。用蒙皮姿态的加速度驱动，按四面体重心坐标把位移传到表面，更新法线和切线，保留动画骨骼姿态。碰撞使用预设胶囊，当前贴体模式没有和衣料进行双向压力求解。

**小跳测量**　用相同的基础动作关闭头发与裙装影响，对比最终皮肤顶点。数值取左侧采样区的加权平均竖向位移，单位毫米。体积误差是各组按静止体积加权的平均相对误差在整段中的最大值。

| 求解 | 落地下沉 | 回弹 | 最后 10 帧最大绝对值 | 体积误差 |
| --- | ---: | ---: | ---: | ---: |
| XPBD | −3.59 | +2.07 | 0.084 | 2.92% |
| VBD | −3.64 | +2.15 | 0.088 | 2.80% |

运行 `SecondaryMotionTests.exe <项目文件> --garment Fitted <输出.csv>` 可复测。把 Fitted 换成 Hair 或 Chain 可运行另外两项。对比页的输入是上述三份 CSV 和一个 60 fps 的 128 帧左右拼接视频 `Sync.mp4`，每侧为 960 × 1080。运行 [BuildJumpComparison.ps1](../Tools/CharacterResources/BuildJumpComparison.ps1) 将它们嵌入一个可离线打开的 HTML 文件。

## 大腿分层和跑步布料接触

2026-12-21 的回归使用同一个角色的两个动作。在项目根目录生成逐帧数据，输出目录需已存在。

```powershell
$project = "Projects/HatsuneMiku/HatsuneMiku.project"
foreach ($test in "Thigh", "ThighXPBD", "RunContact", "Paint", "Gpu") {
    & ./Build/Bin/Dist/SecondaryMotionTests.exe $project --garment $test "./Build/$test.csv"
    if ($LASTEXITCODE) { throw "$test failed" }
}
```

- **Thigh / ThighXPBD** 用只关闭大腿模拟的角色作对照，沿膝盖到髋部的局部方向测量。VBD 外侧 672 个绘制顶点落地后平均下移 15.11 mm，第 78 帧向上回弹 4.05 mm，第 85 帧再下移 3.66 mm。第 119–128 帧平均位移的绝对值不超过 0.54 mm。膝部锚点保持不动。小跳的基础轨道未改动。
- **RunContact** 独立查询最终渲染的皮肤三角面，覆盖动画混合、替换裙骨轨道、替换裙骨轨道并启用大腿软组织三组。前 8 帧保留在 CSV 中，汇总第 9–48 帧，含循环接缝。统计时只加总同一 region 的两个分区。每个裙面每帧采样一次中心点，`over_3mm` 表示超过 3 mm 的次数，`crossing_faces` 单独统计面与面相交。中心点计数为零仍可能有边缘相交。
- **行程和固定区** 默认材质行程限制模拟节点。若身体挤占其可行空间，渲染层允许按绑定时的局部接触范围补偿。显式设置的材质行程和手绘最大距离不使用这份额外余量。只有默认的自动接缝会补齐格点以外的贴肤部分，格点锚点不动。手绘或自定义固定带保留原设定。

## 看哪里

- 先看裙摆中段和下缘。第 39 帧离地，第 48 帧腾空，第 59 帧触地，第 70 帧屈膝。**Skirt** 控制前裙和独立布条，**Dress train (near)** 控制后方十片拖尾及其描边，两组可以单独开关。观察中段先弯、下缘随后外摆的时间差。[布料验证](ClothValidation.md)给出了独立测量方法。
- 再看落地后的回弹。单独切换 **Chest** 或 **Thigh**，观察第 69–109 帧。大腿辅助骨主要影响后侧，正面可能被裙片遮挡。打开 **Debug overlay** 可查看近两秒位移、启用的四面体数量、体积误差和接触计数。
- 切换动作可在 **Details → Animation** 搜索 `JumpStudy` 或拖入 [JumpStudy.anim](../Projects/HatsuneMiku/Content/Characters/Cinderella/Animations/JumpStudy.anim)。**None** 解除绑定，**Edit** 打开动画编辑器。该动作使用 Cinderella 骨架。

## 哪些部分实时计算

动作有 52 条基础骨骼轨道，60 fps，周期 128 个帧间隔。胸部、大腿辅助骨和裙骨均无关键帧。[运行时](../Source/MikuEngine/Source/Engine/World/SecondaryMotion.cpp)按 120 Hz 重新采样基础姿态，用锚点运动驱动物理，每帧最多 4 步。所有帧号仅用于观察和测试。关闭模拟恢复基础蒙皮。Auto 遇到已有辅助轨道会保留该组动画，包括常量轨。比如 Showcase 的胸部和裙骨已有关键帧，需要实时叠加时选择 Blend。Replace 会屏蔽对应骨组原轨道，拖尾不支持此模式。

| Solver | 胸部与大腿 | 近景拖尾 |
| --- | --- | --- |
| Legacy | 内外层阻尼弹簧 | 距离、剪切和弯曲约束 |
| XPBD | 在四面体上分别投影形状与体积约束 | 投影经纬伸缩、剪切和二面角约束 |
| VBD | 逐点求解三维局部弹性能，交替正序和逆序更新 | 对相同薄壳材料逐点求解 |

三种配置共用发链和九列裙骨网。XPBD 和 VBD 启用新的发束约束。下文旧版代理与辅助骨测试使用关闭 Fitted tissue 和 Chain dynamics 的配置，用于保留原有对照。

[软组织求解器](../Source/MikuEngine/Source/Engine/Animation/TissueVolume.cpp)给两侧胸部、两侧大腿各建立一个局部代理。每个代理有 3 × 3 × 4 个节点、72 个四面体，内侧一层固定，四组共 288 个四面体。XPBD 和 VBD 使用相同的可压缩 Neo-Hookean 材料，每个物理步再分 3 个子步，每子步迭代 3 轮。内外层位移带动辅助骨，受相应骨骼影响的顶点再按四面体重心坐标和蒙皮权重修正。常规线性蒙皮以当前形态键为基础，球面变形顶点只沿用辅助骨。覆盖范围取决于绑定和蒙皮，不能推断全身或所有衣料都具有体积模拟。

[身体与布料的接触](../Source/MikuEngine/Source/Engine/Animation/SecondaryMotionSolver.cpp)通过胶囊传递。XPBD 和 VBD 让大腿形变带动裙摆及拖尾使用的胶囊，近景拖尾接触产生的修正量在下一物理步反馈到大腿。反馈有质量比例和加速度上限，裙骨网自身没有反向压力反馈。

## 当前地图参数

Body response 选择 Soft，Cloth response 选择 Light。快捷设置保留资源引用、开关、模式和权重。

| 组 | 频率 Hz | 阻尼比 | 惯性增益 |
| --- | ---: | ---: | ---: |
| Chest | 4.2 | 0.16 | 0.82 |
| Thigh | 5.2 | 0.36 | 0.95 |
| Skirt | 2.45 | 0.45 | 0.77 |
| Dress train | 2.1 | 0.36 | 1.25 |

## 旧版辅助骨落地回归

取自 `Build/Evidence/Solvers/` 下的 `Legacy2.csv`、`XPBD4.csv` 和 `VBD4.csv`。下表用 60 fps 的左胸外层辅助骨 `chest_2_l` 相对同帧基础姿态的竖向偏移，向上为正，单位为毫米。列名是[测试](../Tests/SecondaryMotionTests.cpp)使用的采样窗口，触地后的屈膝和起身仍会输入能量。

| Solver | 59–79 帧最低 | 80–100 帧最高 | 101–128 帧最低 | 109–118 帧最高 | 119–128 帧最大绝对值 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Legacy | −14.82 | +6.66 | −2.48 | +1.86 | 0.89 |
| XPBD | −15.90 | +6.51 | −2.12 | +1.68 | 0.79 |
| VBD | −15.98 | +6.68 | −2.20 | +1.73 | 0.81 |

XPBD 与 VBD 的四个极值均出现在第 69、93、102、109 帧。第 128 帧两者分别回到 −0.22 和 −0.23 mm。下表为整轮峰值。位移测量取辅助骨，实际表面还受旋转、权重和软体顶点修正影响。

| Solver | 左胸内外层位移差 mm | 左大腿辅助骨位移 mm | 前裙测点位移 mm | 最大体积误差 |
| --- | ---: | ---: | ---: | ---: |
| Legacy | 10.62 | 5.60 | 52.95 | 不适用 |
| XPBD | 9.68 | 1.72 | 52.59 | 2.97% |
| VBD | 9.70 | 1.76 | 52.60 | 3.13% |

体积误差先对单个代理的各四面体按静止体积加权平均绝对相对变化，再取所有代理和采样帧中的最大值。前裙测点为 `dyn_skirt2_02_f`。大腿辅助骨峰值在两种新求解器下均比 Legacy 小。辅助骨曲线本身无法证明表面运动更明显。

### 顶点和帧率复核

`Build/Evidence/Solvers/suite4.log` 增加了[表面检查](../Tests/SecondaryMotionTests.cpp)。单独开启身体模拟，关闭头发、裙骨和拖尾，在第 69 帧从最终顶点位移中扣除辅助骨蒙皮的贡献。剩余形变直接反映四面体对表面的修正。这组检查采用角色默认身体参数，与上表采用地图参数的测试分开运行。

| Solver | Skin 额外位移峰值 mm | Dress 额外位移峰值 mm | 30 对 120 fps 偏差 mm | 60 对 120 fps 偏差 mm |
| --- | ---: | ---: | ---: | ---: |
| XPBD | 1.745 | 1.703 | 0.00616 | 0.00402 |
| VBD | 1.776 | 1.732 | 0.01233 | 0.00586 |

表面检查中骨盆、脊柱 `spine_03`、左大腿和左小腿主骨保持基础动画姿态。关闭模拟后，顶点恢复到未模拟结果，误差小于 0.001 mm。后两列取自完整地图参数测试，比较共同采样时刻左胸内外层竖向偏移及左大腿位移组成的三维向量，报告与 120 fps 的最大差值。低于 30 fps 时引擎会限制每帧模拟步数。

## 录制与复现

本轮的[同帧交互对比](../Build/Evidence/PhysicsPaint/JumpStudy.html)与[原速和慢放视频](../Build/Evidence/PhysicsPaint/JumpStudy.mp4)保存在 `Build/Evidence/PhysicsPaint/`。左右两侧均启用实时布料，对照组关闭软体、发束与腰链。下列 `--jump-study` 命令测量旧版辅助骨代理，已有历史录制位于 `Saved/Videos/JumpStudy/`。

对照视频的前 9.4 秒比较开关，头发保持模拟。9.4 秒开始比较三种求解器，11.53 秒开始正面慢放，19.4 秒开始侧面慢放。下方曲线与渲染使用相同的基础动画、设置和固定时间步，数据由独立的 60 fps 测试进程逐帧采集。侧面读数是打开与关闭拖尾模拟时的网格最大位移，受 130 mm 限幅影响，无法通过单个峰值判断弯曲程度。

在仓库根目录运行。第一条测试命令执行完整回归，含顶点检查及两种新求解器的跨帧率检查。`--jump-study` 省略求解器参数时验证地图配置的 30、60、120 fps 并导出 60 fps 采样。指定求解器时仅运行对应的 60 fps 对照，不改地图。

```powershell
$project = 'Projects/HatsuneMiku/HatsuneMiku.project'
$tests = '.\Build\Bin\Dist\SecondaryMotionTests.exe'
& $tests $project
& $tests $project --jump-study Build/JumpStudy.csv
foreach ($solver in 'Legacy', 'XPBD', 'VBD') {
    & $tests $project --jump-study "Build/JumpStudy-$solver.csv" $solver
}
```

以下命令按地图当前求解器录制一轮无界面序列。输出目录中已有的同名帧不会被覆盖。

```powershell
& .\Build\Bin\Dist\MikuEditorLauncher.exe --project Projects/HatsuneMiku/HatsuneMiku.project --map Scenes/JumpStudy.map --frames 128 --fixed-fps 60 --width 1080 --height 1080 --capture-sequence Build/Evidence/JumpFrames
```

## 动作来源

动作来自 Quaternius 的 Universal Animation Library，由 [KinemIQ 以 CC0 发布](https://github.com/Kinemiq/free-game-animations)。使用 GLB 包中的 `Jump_take_off`、`Jump_in_the_air`、`Jump_landing` 三段和配套骨架的绑定姿势。下载包 `KinemIQ_Free_Animations_CC0_GLB.zip` 的 SHA-256 为 `64ca5ab4a92c9da079c5e88ca509391b0a58a24ccf2a1307b16e2f0fc6b23ffc`。

适配时校正肩臂绑定姿势，按目标骨架重算局部旋转，缩小起跳高度与落地屈膝幅度。脚尖接触点、膝盖和手腕经过调整，腾空按约 0.33 秒的抛物线处理。项目使用原有角色、材质和舞台。上述许可仅说明外部动作素材的来源。
