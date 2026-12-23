# 裙摆与近景拖尾验证

2026-12-18，Windows x64，Dist，DX12，Threadripper PRO 5955WX，RTX 4080。对应[角色物理开发清单](CharacterSecondaryMotionWorklist.md)的 D01–D04、E01–E04。本轮报告取自 `Build/Evidence/Solvers/` 下的 `suite4.log` 及三组 `Legacy2.csv`、`XPBD4.csv`、`VBD4.csv`。[小跳说明](JumpStudy.md)给出身体四面体、逐帧数据和切换方法。

## 在编辑器中查看

- **MotionStudy**。选中播放 WeightShift 的主体，在 **Details → Animation Mesh Sections** 展开裙摆分区，点击 **Use matching preset**。开启 Realtime 与播放，预设会启用 Skirt。另一实例的 Wave 主要移动手臂，裙摆接近静止。
- **Cinderella**。在 Body 的 **Animation Mesh Sections → DressTrain** 选择 **Garment → Proxy**，展开 **Dress train** 并勾选 Enabled，Quality 选 Near。Full body 机位可看到整件衣服，Attack 的变化比 Showcase 明显。代理依赖基础蒙皮，未提供 Replace。稠密布料的实时及离线模式见[分区物理设置](GarmentPipelines.md#分区物理设置)。
- **[JumpStudy](JumpStudy.md)**。演示地图已为 Cinderella 启用 XPBD 和近景拖尾。用 **Solver** 切换 Legacy、XPBD、VBD，重新从起点播放。比较同一动作的第 39 帧起跳、第 48 帧腾空、第 59 帧接触和第 70 帧屈膝。**Skirt** 控制独立裙骨，**Dress train (near)** 控制拖尾。只切换后者会保留身体模拟，但 XPBD 和 VBD 的大腿反馈会随拖尾接触改变。
- **Feisi**。主体应用匹配预设后，打开 **Skirt**。Walk 已有裙骨关键帧，在 Blend 下叠加模拟。ObserveSIP 没有相应关键帧，在 Auto 下就会启动裙骨网。
- **Miku**。运行 `python Tools/CharacterResources/BuildMikuMotion.py --camera Three-quarter` 生成可选骨骼场景 `Scenes/MikuMotion.map`。保留 14 个材质段、灯光和两台相机。详见[静态角色适配与 Laevatein 成本评估](StaticCharacterMotion.md)。Laevatein 仍使用静态网格。
- **调试**。选中主体并开启 Debug overlay。观察近景的网格、碰撞胶囊和接触标记。面板显示当前档位、参与计算的发链数、裙网迭代次数、拖尾节点与混合权重。Reset motion 重新读取预设并清空历史。

### 自动分级

主视口在 `World::Tick` 前提供观察位置。按角色原点到主视口的距离计算，以实体世界变换的 Y 轴长度校正缩放。未指定主视口时使用活动相机，无相机则按近景。跟随件、预览、拾取共用本次结果。

| 档位 | 从近到远首次进入 | 发链 | 裙摆 | 代理布 |
| --- | --- | --- | --- | --- |
| Near | 0–5.5 m | 全部活动链 | 每子步 5 轮 | 可选 |
| Medium | 超过 5.5 m | 优先保留较长的一半，向上取整 | 每子步 2 轮 | 渐隐并停止 |
| Far | 超过 12 m | 退回动画 | 退回动画 | 停止 |

向内返回的边界分别是 11 m 和 4.5 m。物理权重和近景细节在约 100 ms 内过渡，避免跨越边界频繁跳变。每个物理步以 120 Hz 采样基础姿态，每帧最多 4 步。XPBD 和 VBD 的身体四面体在近、中景继续求解，拖尾薄壳只在近景和渐隐期间运行。拖尾单独开启时，中景完成渐隐也会跳过物理采样。阈值是本项目的起始设置，Quality 可以手动覆盖。

## 验证结论

### D01–D03 裙摆

[导入器](../Tools/MmdMotion/ExportPmxSkirt.py)检查单位、Z 轴反射、骨名、父级和索引，提取 16 列、64 个刚体、128 个关节与 6 个胶囊。四行横向连接均闭合。顶部 16 个点固定，其余 64 个点受纵向、横向、剪切、弯曲与碰撞约束。[XPBD 裙网](../Source/MikuEngine/Source/Engine/Animation/SkirtMotion.cpp)按当帧动画计算目标长度，再转为局部骨骼旋转。捕获姿态是静止目标。

- MotionStudy 第 22 帧最大节点偏移 **37.14 mm**。屈膝、转身、急停测试中两档最大骨长变化均不超过 0.000060 mm，胶囊穿透不超过 0.000030 mm。
- [真实网格回归](../Tests/SkirtMotionCases.h)在 21,672 个带裙骨权重三角形与 866 个腿部三角形之间检测交叉。WeightShift 第 1 秒的相交裙面由 304 个降至 52 个。只计双方平均目标骨权重均达 0.5 的三角形，由 252 个降至 0。Wave 静止对照前后均为 112 个，强权重组均为 0。
- **仍有低权重边界相交**。节点胶囊测试和网格三角形测试的口径不同，不能用前者代替后者。扩大胶囊对剩余交叉无明显改善，且会改变静止造型，保留原 PMX 半径。测试细节见 [PMX 说明](../Tools/MmdMotion/README.md)。
- [Feisi 裙摆回归](../Tests/FeisiSkirtCases.h)覆盖前、侧、后共六列，顶部固定，下面四层可以运动。关闭头发和身体弹簧，与同动作的纯蒙皮角色比较，Walk 的 Blend 在左前裙尖测得峰值 2.27 mm，ObserveSIP 的 Auto 测得 4.16 mm。Walk 的 Auto 保留原轨道。

### Cinderella 的前裙和长布条

[裙骨预设](../Projects/HatsuneMiku/Content/Characters/Cinderella/Cinderella-Skeletal.secondarymotion)将 **Dress** 和 **DressTrain** 分开处理。旧版九列统一截到两行，五条较长的裙片只靠根部旋转，下半截会跟着整段摆动。现在这五列按实际骨架延伸，以 `dyn_skirt7_01_f`、`dyn_skirt4_01_r` 为根的两列各四节，以 `dyn_skirt4_01_l`、`dyn_skirt2_01_s`、`dyn_skirt1_01_s` 为根的三列各三节。其余四列保持两节。每条长片还在末骨坐标系中按蒙皮范围增设一个自由衣角，末节也能旋转。

- 共九列、25 根真实骨骼和 5 个衣角点，带动 Dress 的 6,518 个源顶点。九个腰部点固定，网络含 21 条纵向边、12 个弯曲约束、2 条前幅横向接缝及 4 条对角约束。列末的 `null` 表示该列已结束，禁止跨空位缝合。衣角点不写入骨架或动画。Auto 对全部 25 根真实骨骼检查原轨道，绑定时排除拖尾占用的骨骼。
- [裙骨求解](../Source/MikuEngine/Source/Engine/Animation/SkirtMotion.cpp)保留段长和原有扭转。长布条按沿布长度逐渐降低回复频率，中段受压向外弯曲，弯曲约束限制相邻三点相对基础姿态的曲率变化。三种 Solver 均使用这套裙骨逻辑。Legacy 对照也已经补齐长条，无法用它复现旧版的整条刚性摆动。
- [独立裙骨测试](../Tests/SkirtMotionCases.h)只给根节点施加一次 18 cm、0.5 秒的竖直升降，采样 120 Hz。对腰部第一节以下各节记录相对父骨的旋转峰值，再取最小值。中景 2 轮为 **4.704°**，近景 5 轮为 **4.712°**。第 457–480 步的最大剩余旋转分别为 0.0017°、0.0027°。测试还隔离 Showcase 的 `dyn_skirt7_04_f` 轨道，验证单独一根末骨有关键帧时 Auto 会保留整组动画。

### E01–E02 拖尾

[构建脚本](../Tools/CharacterResources/BuildTrainCloth.py)从 DressTrain 拆出 10 片拖尾，排除同材质下的手部和鞋饰。6 片宽面料用 5 列，4 片窄面料用 3 列，每片 6–11 行。代理共 403 个节点、552 个三角形。预设保留三列 `rows`，额外两列来自 `midpoints`。原 glTF 仅在两个原语上增加 `extras.mikuSourceCorners` 标识。重建网格后需重烘代理。签名不一致、退化三角形或描边映射错误时拒绝绑定。

[拖尾求解](../Source/MikuEngine/Source/Engine/Animation/TrainCloth.cpp)按当前蒙皮姿态计算参考形状。Legacy 使用 1,221 个距离连接和 510 个弯曲约束，每步 3 轮。XPBD 与 VBD 共用面密度 155 g/m² 的三角薄壳，每步 4 轮，分别投影约束或逐点最小化局部能量。薄壳独立处理经向、纬向、剪切和相邻面的有符号二面角。受压时纱线更容易屈曲，载荷沿每列自腰部传向下缘。中段可以先鼓起，下缘随后追上。调试输出的 1,221 条连接在三种模式下都用于采样网格，不能把这个数当作薄壳能量项总数。

写回时保留高模相对代理面的细节，主体和描边复用同源位移。更新前重新蒙皮上帧涉及的顶点块，按 256 顶点块回写并更新法线、切线和包围盒。跳时和瞬移会清空旧速度历史。

#### 同一 14 cm 升降下的弯曲和滞后

[拖尾测试](../Tests/TrainClothCases.h)以 120 Hz 将参考姿态平滑抬升 14 cm 再放回，共 0.5 秒。频率 2.1 Hz，阻尼比 0.36，增益 1.25，位移上限 130 mm。每片衣料取中列的腰部、中段和下缘三点。中段到首尾连线的距离扣除初始折痕后取绝对值，第一秒内取峰值，再对十片求平均。整片仅平移或转动不会增加这个指标。滞后取第 20–85 步中下缘与中段向外位移的峰值时间差。

| Solver | 平均弯曲变化峰值 mm | 下缘平均滞后 ms | 下缘较晚达峰的衣片 | 落地后余摆峰值 mm | 停止 2.83 秒后残差 mm |
| --- | ---: | ---: | ---: | ---: | ---: |
| Legacy | 14.82 | 5.83 | 6/10 | 44.23 | 0.0025 |
| XPBD | 45.78 | 110.83 | 10/10 | 68.80 | 0.0188 |
| VBD | 40.65 | 113.33 | 10/10 | 75.19 | 0.0073 |

两种薄壳均通过了平均弯曲超过 25 mm、平均滞后超过 35 ms、至少 8 片下缘晚于中段达峰的测试。余摆与残差取参考高度低于 0.4 m 的裙边采样点，扣除主体升降后测量三维位移。余摆峰值取第 66–119 步，残差取第 400 步。这个受控实验与真实 JumpStudy 动作使用不同输入。

#### 接触、还原与限制

- 独立支撑测试中，Legacy、XPBD、VBD 的切向滑动分别为 59.84、21.53、30.01 mm，法向穿透均在 0.05 mm 容差内。两种薄壳另测 8 mm 初始重叠，静止时不持续施压，胶囊移动 2 mm 后测得 1.77 mm 的反向位置修正。这里的修正量用于软体反馈，单位是长度。
- 以 1 m/s 平移后急停，三种配置的峰值分别为 7.38、9.09、9.07 mm，残差均低于 0.002 mm。208 个受影响的顶点块均恢复到原蒙皮结果。[Attack 的 Legacy 实网格测试](../Tests/SecondaryMotionTests.cpp)中，第 22 帧有 37,036 个渲染角点位移超过 0.01 mm，峰值 34.85 mm。主体和描边的同源位移最大差为 0 mm。射线拾取、包围盒、上传、关停还原和跳时测试通过。
- JumpStudy 在 60 fps 比较开关拖尾的同帧顶点，三种配置均有局部角点达到 130 mm 上限。该值取整张网格中位移最大的角点，无法反映整片弯曲或平均摆幅。侧向视角下，独立的细长衣片仍可能呈现窄直轮廓。
- 薄壳有跨衣片的点面分离、面朝向保护和身体胶囊接触。它未覆盖同片任意自碰撞、连续边边碰撞、跨角色接触或任意场景地形。Cinderella 通过 `floorHeight = 0` 指定局部水平支撑面，缺省时关闭。渐隐或所需修正超过位移上限时仍可能穿地。静态场景互碰的研究范围见 [Jolt 对照实验](../Tools/PhysicsProbe/README.md)。

#### 初版基线

旧代理有 285 个节点、340 个三角形和 1,010 个距离约束。Attack 的第 22 帧有 37,072 个渲染角点位移超过 0.01 mm，最大位移 17.53 mm。无动画主体以 1 m/s 移动后急停，峰值约 2.99 mm，停止残差约 0.001 mm。另对 Showcase、Walk、Run、Attack、Idle 抽检 260 帧，同源描边均未测到位置差。

### D04 性能

本轮 JumpStudy 单角色开启调试采样，取 `Legacy2.csv`、`XPBD4.csv`、`VBD4.csv` 第 9–128 帧的 `solve_ms`，排序后按最近秩取分位数。该计时包含当前实体的次级运动采样和求解，不含完整蒙皮、场景上传与绘制。XPBD、VBD 采样与引擎录制有时间重叠，以下仅供本机调试参考。

| Solver | P50 ms | P95 ms |
| --- | ---: | ---: |
| Legacy | 0.79 | 0.94 |
| XPBD | 4.02 | 5.25 |
| VBD | 5.58 | 7.59 |

#### 历史多角色基线

下表为初版测量。Cinderella 使用三列、285 节点的旧代理。`--benchmark` 复测当前构建的多角色开销，默认使用 Legacy。要比较 JumpStudy 三种求解器，使用下方的 `--jump-study`。

使用项目真实几何、独立实例，移除材质，固定 60 Hz，预热 8 帧后计时 60 帧。包含帧边界、Tick、蒙皮、代理回写和 SyncScene 上传，**不含视图绘制或呈现**。开启档位时头发和胸部使用 Replace。右两列分别为平均求解和每帧动态几何上传。代理回写计入蒙皮时间。数值为该行所有角色的合计。

| 主体与动作 | 人数 | CPU 帧耗时 P95，关闭 / 近 / 中 / 远，ms | 求解，近 / 中 / 远，ms | 上传 MiB |
| --- | ---: | --- | --- | ---: |
| BreathYou · WeightShift | 1 | 5.10 / 5.40 / 5.47 / 5.36 | 0.32 / 0.25 / 0 | 27.56 |
| BreathYou · WeightShift | 2 | 10.53 / 10.25 / 10.37 / 9.98 | 0.64 / 0.51 / 0 | 55.13 |
| BreathYou · WeightShift | 4 | 19.36 / 20.11 / 20.35 / 19.05 | 1.25 / 0.98 / 0 | 110.26 |
| Cinderella · Showcase | 1 | 9.08 / 10.53 / 9.34 / 9.42 | 0.56 / 0.22 / 0 | 50.10 |
| Cinderella · Showcase | 2 | 18.68 / 20.52 / 17.97 / 17.91 | 1.05 / 0.42 / 0 | 100.19 |
| Cinderella · Showcase | 4 | 35.92 / 40.16 / 37.88 / 35.25 | 1.99 / 0.84 / 0 | 200.38 |

在本机，近景拖尾的开销高于裙骨网，适合优先给近景主体开启。四人近景的 CPU 帧耗时已超过 60 fps 的单帧预算，远景仍需播放动画和蒙皮。测试短时间采样会受系统调度影响。

## 复现

在仓库根目录运行。截图脚本需要 Python 3.10+ 和已构建的 Dist 编辑器，会创建独立输出目录，并在每次截图后删除本次临时地图。PMX 离线重建才需要 `pymeshio`。

```powershell
.\Build.bat -WithTests
$run = New-Item -ItemType Directory -Path ("Build/Evidence/" + [Guid]::NewGuid().ToString("N").Substring(0,8))
.\Build\Bin\Dist\SecondaryMotionTests.exe Projects/HatsuneMiku/HatsuneMiku.project
.\Build\Bin\Dist\SecondaryMotionTests.exe Projects/HatsuneMiku/HatsuneMiku.project --benchmark "$run/metrics.log"
.\Build\Bin\Dist\SecondaryMotionTests.exe Projects/HatsuneMiku/HatsuneMiku.project --jump-study "$run/jump.csv"
foreach ($solver in 'Legacy', 'XPBD', 'VBD') {
    .\Build\Bin\Dist\SecondaryMotionTests.exe Projects/HatsuneMiku/HatsuneMiku.project --jump-study "$run/$solver.csv" $solver
}
python Tools/CharacterResources/BuildTrainCloth.py --check
python Tools/CharacterResources/BuildMikuMotion.py --check
python Tools/CharacterResources/CaptureCloth.py --output "$run/views"
```

本轮集成测试记录为 `Build/Evidence/Solvers/suite2.log`，后续 `suite4.log` 增加了身体表面检查和 VBD 跨帧率复测。三种求解器的 60 fps 对照见同目录 `Legacy2.log`、`XPBD4.log`、`VBD4.log` 和同名 CSV。`Build/Evidence/MotionV2/motion3.log` 属于上一版，未包含四面体与薄壳。

初版本机证据在 `Build/Evidence/Cloth/`。打开 `final/Compare.html` 可切换六组实机画面。MotionStudy 的临时副本开启了投影，近、中景相对关闭时分别改变 7,841、7,788 个像素，远景恢复后差异为 0。七张原地图以 1280 × 720、固定 60 fps 截取第 30 帧，PNG 的 SHA-256 均与 `46f2b46` 基线一致。完整日志见 `metrics.log`。场景碰撞探针使用同目录 `MotionStudy.contacts`，三种间距的命中对数分别为 0、17、24，解析法与 Jolt 逐对一致。Jolt 仅用于选型，未加入主工程依赖。
