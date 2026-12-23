# 角色二次运动首版验证

2026-12-18，Windows x64，Dist，MSVC 14.39，Threadripper PRO 5955WX，RTX 4080，DX12。本文保留[开发清单](CharacterSecondaryMotionWorklist.md)的 P0、P1 测试基线。后续 P2、P3 已为 BreathYou 增加裙摆、为 Cinderella 增加近景拖尾，参见[布料验证](ClothValidation.md)。七张原地图和原动画文件均未修改。

后续的双层弹簧、旋转传递、短裙片绑定和落地衰减采用新参数，实测数据见[小跳验证](JumpStudy.md)。以下数据用于保留首版基线。

## 在编辑器里复现

1. 打开 `MotionStudy`，选中一个角色的主体骨骼网格，在 **Details → Animation Mesh Sections** 展开目标发片，点击 **Use matching preset**。选中预设会开启该分区的 Simulation。开启视口 Realtime 和动画播放。需要多片一起运动时，分别选择对应预设。另一个角色保持关闭即可做独立控制测试。
2. 打开 `Feisi`，在主体上使用同名预设。播放 [ObserveSIP](../Projects/HatsuneMiku/Content/Characters/Feisi/Animations/Library/Explore/Strafe/AN_Faessy_N_M_ObserveSIP.anim)，保留 Auto，头发、胸部和大腿都由当前姿态驱动。播放 [Run](../Projects/HatsuneMiku/Content/Characters/Feisi/Animations/Run.anim) 时，Auto 保留发链与胸部原轨道。要观察新求解器在跑步时的表现，可将 Hair 和 Chest 切换到 Replace。检查腿部时选 Full body 机位。
3. 用 Hair、Chest、Thigh 独立设置开关、模式、权重、频率、阻尼、增益与限位。Animation 保留动作，Blend 在动作上叠加受限偏移，Replace 屏蔽对应组的原轨道并在约 100 ms 内渐入。Auto 在一组中检测到任一已有受控轨道时保留该组动画，常量轨也受保护。预设可通过 `clips` 指定单个动作的模式，显式手选模式优先。
4. 选中主体并开启 **Debug overlay**，可见锚点、求解点、发链和碰撞体。橙色代表碰撞或触及限位，`[keyed]` 表示有轨。**Reset motion** 清除实例状态，下一次 Tick 重读预设。**Reset tuning** 恢复参数默认值。保存地图只记录配置，速度、位移和时间余量留在运行时。

| 主体预设 | 发链 | 胸部弹簧 | 大腿弹簧 | 碰撞体 | 使用限制 |
| --- | ---: | ---: | ---: | ---: | --- |
| [BreathYou](../Projects/HatsuneMiku/Content/Characters/BreathYou/BreathYou-Skeletal.secondarymotion) | 10 | 0 | 0 | 6 | 仅头发。无播放器时支持移动父实体、手调头骨 |
| [Feisi](../Projects/HatsuneMiku/Content/Characters/Feisi/Feisi-Skeletal.secondarymotion) | 13 | 2 | 2 | 6 | 左右独立。采样 breast_02，写入 breast_01。腿部只写辅助骨 |
| [Alf](../Projects/HatsuneMiku/Content/Characters/Alf/AlfPortrait.secondarymotion) | 19 | 2 | 2 | 6 | 大腿辅助骨的权重在服装上，皮肤没有对应权重 |
| [Cinderella](../Projects/HatsuneMiku/Content/Characters/Cinderella/Cinderella-Skeletal.secondarymotion) | 21 | 2 | 2 | 6 | 使用骨盆下挂链。Showcase 的既有轨道受 Auto 保护 |

`.secondarymotion` 为版本 1 的 JSON，引用 Content 相对路径和目标骨名。骨架不匹配时回退原动画。坏链、重复写入、无效权重按组报告，其他有效组继续求解。修改磁盘上的预设后，可点 Reset motion 重新绑定。静态 Miku 与 Laevatein 沿用原渲染路径。

## 功能与效果

- **画面回归**。基线为 `46f2b46`，只加了代表骨坐标日志。相同机位、1280 × 720、固定 60 fps 的第 30 帧，七张地图在默认关闭时的 PNG SHA-256 和渲染图缓冲上传量均与基线一致。另用临时地图捕获开启效果。Run 的默认机位看不到主要腿部区域，Auto 的这一帧画面相同。Full body 机位下有 1,586 个像素发生变化，最大单通道差为 4/255，效果较轻。Replace 还会改变原发束造型，截图差异包含被替换的动画。
- **时间和实例**。MotionStudy 两个实例独立播放，单独暂停、切换调试显示、预览、拾取和场景同步没有额外步进。实测零时间、无播放器、手调头骨、父实体移动、正反向跳时、长帧、瞬移、隐藏恢复、销毁、重载网格及流送换图。24 fps 连续 12 帧每帧 4 步，超过约 100 ms 的长帧回到原姿态。跳时显示目标基础姿态，继续播放后重新求解。
- **附件与衣物**。菲斯眼层、Cinderella 特效层与浮剑复用主体，步枪和手持剑独立播放。菲斯 10 个不同动作中，每秒取 10 组样本，骨盆、脊柱、大腿主骨、小腿和脚的变换与关闭时一致。与皮肤相邻的 Dress、Stockings、SkirtShoes 样本分别有 50、44、67 对，最大随动差分别约 0.097、0、0.289 mm。已调整发束加速度、速度上限、分叉和胶囊。检查范围限于选定动作、机位和样本，未验证全部衣料三角形的连续碰撞，也不能保证所有动作都无穿插。

### 菲斯软组织实测

下表是 Auto 下相对关闭状态的左侧辅助骨位置峰值，单位 mm，采样频率 10 Hz。数值为 0 的胸部组保留原来的关键帧。

| 动作 | 胸部 | 大腿 |
| --- | ---: | ---: |
| Idle | 0.040 | 0.009 |
| ObserveSIP | 0.558 | 0.302 |
| CaptureSIP | 0.444 | 0.218 |
| Walk | 0 | 0.526 |
| Run | 0 | 1.593 |
| Attack | 0 | 2.860 |
| RunStart_F | 0 | 1.679 |
| RunPivot_L | 0 | 2.554 |
| RunStop_F_LU | 0 | 2.035 |
| HeavyLand | 4.439 | 2.813 |

Run 将发链和胸部切换至 Replace，大腿维持 Auto。取前 0.6 秒、18 个相同时间点，共 72 个固定子步。渐入后左侧胸部和大腿相对父骨绑定位置的偏移峰值约为 **3.49 mm 和 1.59 mm**。下表位置误差包括发链端点。另将无播放器主体以 1 m/s 移动 0.5 秒后急停，记录进入并保持在平衡点 0.1 mm 内所需时间，发梢参考点取静置两秒后的结果。

| 帧率 | 相对 120 fps 最大位置差 | 胸部收敛 | 大腿收敛 | 发梢收敛 |
| ---: | ---: | ---: | ---: | ---: |
| 30 | 0.00616 mm | 300 ms | 167 ms | 767 ms |
| 60 | 0.00489 mm | 283 ms | 167 ms | 750 ms |
| 120 | 0 | 275 ms | 167 ms | 742 ms |

## 性能

[集成测试](../Tests/SecondaryMotionTests.cpp)在菲斯 Walk 中用同一网格创建独立实体，Hair、Chest 为 Replace，大腿为 Auto，固定 60 Hz。每档预热 8 帧，测量 60 帧。使用项目的骨骼与几何数据，去除材质，CPU 计时含帧边界、Tick、蒙皮和 SyncScene 上传，**不含视图绘制与呈现**。各项均为所有角色合计。脏块与上传量在开关两档相同。

| 人数 | 关闭 P95 | 开启 P95 | 开启平均求解 | 平均蒙皮 关 / 开 | 每帧脏块 | 每帧动态几何上传 |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 8.05 ms | 8.55 ms | 0.193 ms | 3.61 / 3.74 ms | 2,510 | 44.11 MiB |
| 2 | 15.86 ms | 16.59 ms | 0.343 ms | 7.24 / 7.18 ms | 5,020 | 88.22 MiB |
| 4 | 31.28 ms | 31.73 ms | 0.660 ms | 14.27 / 14.17 ms | 10,040 | 176.45 MiB |

本机四实例下，蒙皮耗时和几何上传量值得优先优化。不能从此表推断完整场景帧率。

## 复测与本机证据

```powershell
.\Build.bat -WithTests
$bin = ".\Build\Bin\Dist"
$project = ".\Projects\HatsuneMiku\HatsuneMiku.project"
$run = New-Item -ItemType Directory -Path ("Build\Evidence\" + [Guid]::NewGuid().ToString("N").Substring(0,8))
& "$bin\SecondaryMotionTests.exe" $project --benchmark "$run\metrics.log"
& "$bin\SceneAssetTests.exe" $project
& "$bin\EditorScenePanelsTests.exe"
& "$bin\EditorSceneDocumentTests.exe" $project Characters/BreathYou/BreathYou.gltf "$run\doc" Build/Shaders
& "$bin\RenderGraphTests.exe"
& "$bin\RenderSmokeTests.exe" "$run\smoke" .
powershell -NoProfile -ExecutionPolicy Bypass -File Tests/CheckRenderingBoundaries.ps1
```

上述测试均通过。完整文档测试在本次开发的中间构建上通过，后续单独复测面板、场景资产、预设迁移与工程依赖。缺失骨名、重复控制、错误层级、越界权重、骨架失配等用例会刻意触发警告。

本机 `Build/Evidence/SecondaryMotion/` 保存了 `Compare.html` 的九组开关对照、`metrics.log`、`comparison.json`、`before/`、`final/`、`Maps/` 及 `EditorTests/`。临时地图已移出项目的 Scenes 目录。这些构建产物不进版本库。
