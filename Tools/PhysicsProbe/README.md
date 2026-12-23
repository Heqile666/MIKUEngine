# MotionStudy 跨角色碰撞查询对比

[开发清单](../../Docs/CharacterSecondaryMotionWorklist.md) E04 的独立选型实验。程序将同一组真实裙摆采样点分别传给项目使用的 GLM 球对胶囊投影公式和 Jolt 5.5.0 的 `PhysicsSystem::GetNarrowPhaseQuery().CollideShape`。只比较命中与查询成本，场景中未启用角色互碰，主引擎和常规构建没有增加 Jolt 链接依赖。

## 复现

1. 运行 `.\Build.bat -WithTests`，确保项目使用的 `ThirdParty/glm` 可用。
2. 准备 [Jolt Physics v5.5.0](https://github.com/jrouwe/JoltPhysics/releases/tag/v5.5.0) 源码目录。本机归档 SHA-256 为 `3DAE862A32C9092FCA5B17F8E5D32CD57E035D30C3145C00040F13CA58A866DF`。CMake 直接使用本地源码。Jolt 为 MIT 许可，分发时保留其版权和许可证文本。
3. 在仓库根目录运行以下 PowerShell 命令。实测使用 Visual Studio 2022 x64、Release、单精度、AVX2，独立探针使用 C++17。已生成样本时可以跳过主工程测试，直接执行最后一行并指定现有样本路径。

```powershell
$jolt = (Resolve-Path Build/Evidence/Cloth/JoltPhysics-5.5.0).Path
cmake -S Tools/PhysicsProbe -B Build/JoltProbe -G "Visual Studio 17 2022" -A x64 "-DJOLT_SOURCE=$jolt"
cmake --build Build/JoltProbe --config Release --target MotionCollisionProbe --parallel 6
$run = New-Item -ItemType Directory -Path ("Build/Evidence/" + [Guid]::NewGuid().ToString("N").Substring(0,8))
.\Build\Bin\Dist\SecondaryMotionTests.exe Projects/HatsuneMiku/HatsuneMiku.project --benchmark "$run/metrics.log"
.\Build\JoltProbe\Release\MotionCollisionProbe.exe "$run/MotionStudy.contacts"
```

### 样本与计时口径

[引擎集成测试](../../Tests/SecondaryMotionTests.cpp)在 MotionStudy 的第 22 帧导出米制世界坐标。每行 `p x y z r` 是 A 的一个裙摆点，排除腰部固定行后剩 64 点。每行 `c ax ay az bx by bz r` 是 B 的一个胶囊，两端是半球球心，零长轴按球体处理。共 12 个碰撞体。原位 A、B 的 x 分别为 −0.47、+0.47 m。只将 B 沿 x 负向平移，保持关节姿态、半径与 A 不变，构造两组接触情况。

每轮检查 768 个候选对。解析法遍历全部胶囊，采用 [SkirtMotion.cpp](../../Source/MikuEngine/Source/Engine/Animation/SkirtMotion.cpp) 的最近点和严格重叠判断。Jolt 使用单层静态碰撞场景，建好并优化宽相树后，逐球查询所有穿透深度大于 0 的接触，碰撞容差为 0.000001 m。一个裙摆点可以命中多个胶囊。按点和胶囊编号逐对核对结果。如果结果不一致、原间距就有接触、两种移位均无接触或输入无效，进程返回非零退出码。

每条路径预热 64 轮，交替顺序采集 101 批。每批重复 64 轮后取平均，报告批均值的 P50 和 P95，单位为微秒，指完整一轮 64 个球的总耗时。单独输出 `jolt_scene_setup_us`，包括创建静态碰撞体与优化宽相树。查询不计场景创建、动画采样、更新移动碰撞体、解穿透、积分、蒙皮或绘制。

## 2026-12-18 实测与建议

Windows x64，Threadripper PRO 5955WX。每个场景执行三次，下表为三次 P50 和三次 P95 分别取中位数。所有轮次的命中集合完全一致。

| B 向左移动 | 受影响点数 | 解析 / Jolt 命中对数 | 解析 P50 / P95，μs | Jolt P50 / P95，μs |
| --- | ---: | ---: | ---: | ---: |
| 0 m | 0 | 0 / 0 | 8.094 / 8.467 | 1.939 / 2.139 |
| 0.67 m | 10 | 17 / 17 | 8.108 / 8.216 | 5.978 / 6.159 |
| 0.75 m | 15 | 24 / 24 | 8.116 / 8.247 | 8.308 / 8.500 |

Jolt 场景初始化单次实测 23.3 至 52.1 μs。上述三种情况下，Jolt 的 P50 分别在 1.864–2.864、5.798–8.409、8.145–8.319 μs 之间，系统负载对短查询有影响。本机原始样本在 `Build/Evidence/Cloth/MotionStudy.contacts`，SHA-256 为 `344A3AEE935C3B8B42423719B65101814541DFEAA91910B26D13ED14A0E72B80`。同目录下的 `MotionStudy.Jolt.log`、`MotionStudy.Jolt.2.log`、`MotionStudy.Jolt.3.log` 为三次输出。

**当前保持角色自身的解析球胶囊碰撞。** 本样本中，当两个角色分开时，Jolt 宽相树能跳过大量候选对。接触较多时，两种路径耗时接近。对只有两个角色的场景，可先在角色对级别做包围盒剔除，进一步降低分开时的开销。不能从本实验推断整帧性能、布娃娃稳定性或与地面的摩擦效果。

若需要多角色动态互碰、地面拖曳或布娃娃，建议单独验证每个 World 持有的持久碰撞场景，实测每个子步将骨骼胶囊同步为运动体、更新宽相树、过滤自身与附件、回传接触法线和深度并解穿透的总成本。还需处理实体销毁、切图、休眠、线程调度、资产单位、Jolt 编译选项与运行库一致性。当前独立 Release 探针可执行文件约 1.07 MiB，静态库约 8.68 MiB，均留在构建目录。它们的体积不能直接当作引擎安装包增量。
