# 发束模拟与权重绘制

实时 XPBD、离线弹性杆和发片碰撞的设置见[头发物理](HairPhysics.md)。在同一个分区内需要不同的摆动幅度时，选择 **Hair → Motion weight**，直接在目标区域绘制。灰色区域未绑定可模拟的发束。

打开 [JumpStudy.map](../Projects/HatsuneMiku/Content/Scenes/JumpStudy.map) 中的 **Body → Details → Animation Mesh Sections → Hair → Paint weights**。选择 **Hair** 层。灰色顶点未绑定预设中的发束，不能直接绘制。第一次提交笔画会启用头发模拟，优先沿用已选的 **Replace**，其他模式切到 **Blend**。设置随场景保存。**HairOutline** 使用对应表面的权重，独立配置描边后可以单独调整。

**Motion groups → Hair** 控制发束组。**Auto** 会跳过有动画轨道的发束，**Blend** 在现有动作上叠加模拟，**Replace** 在求解前去掉对应骨链的动画轨道。要检查效果，可选 **Near**，把分区的 **Physics weight** 设为 1，在 **Animation** 和 **Physics** 之间切换，观察第 59 帧触地到第 90 帧附近的发尾运动。

| 绘制通道 | 控制内容 |
| --- | --- |
| Motion weight | 默认 1。按顶点混合模拟前后的姿势，不改变共享骨骼的求解。Replace 模式下，0 保持去掉发骨关键帧后的基础姿势 |
| Mask | 默认 1。设为 0 后保留原始蒙皮姿态 |
| Pin | 默认 0。设为 1 完全固定，影响范围可小于一根骨段 |
| Stiffness | 默认 0.5。控制发束弯曲时恢复局部造型的强度 |
| Inertia | 默认 1 倍。调整动画加速度对发束的驱动，0 会去掉该项，重力和碰撞仍生效 |
| Thickness | 胶囊碰撞时的发束半径。未绘制时沿用 Hair 组半径，单位毫米 |

## Legacy 发束求解过程

未绘制且选择 **Legacy** 时使用原来的逐节求解。**XPBD** 和 **VBD** 选择的是身体求解方式，两者的头发都采用相同的 DFTL 发束求解。Legacy 下具有已绘制参数的发束也走 DFTL。当前仍需模型已有的发骨和预设中连续的导向骨链。

1. [HairBinding.h](../Source/MikuEngine/Source/Engine/Animation/HairBinding.h) 按三角形静止面积和蒙皮权重，把绘制值分摊到各根骨段。末端及从属骨骼继承最近的导向骨。重新导入后拓扑不匹配会忽略旧笔画。
2. [SecondaryMotionSolver.cpp](../Source/MikuEngine/Source/Engine/Animation/SecondaryMotionSolver.cpp) 沿用固定时间步和相对动画的惯性预测。每段把原来的弯曲方向带入已求解的父级姿态，再用弹性约束保持局部造型。该思路参考 [AMD TressFX 的局部及全局形状约束](https://github.com/GPUOpen-Effects/TressFX/blob/master/src/Shaders/TressFXSimulation.hlsl)。
3. 从发根向发尾逐段投影长度、角度和胶囊碰撞。除末端外，检测线段内部与胶囊的最近点。参考 [Müller、Chentanez、Kim 的 Dynamic Follow-the-Leader](https://matthias-research.github.io/pages/publications/FTLHairFur.pdf) 将子段的位置修正反馈到父段的切向速度。接触时关闭反馈，限制向上游传递的冲量。
4. [SkeletalMeshPose.cpp](../Source/MikuEngine/Source/Engine/Animation/SkeletalMeshPose.cpp) 按每个渲染顶点的 `Mask × (1 − Pin)` 混合模拟结果与原始蒙皮。共享同一根骨骼的局部区域也可以单独固定。关联描边按绑定空间位置匹配，允许三角形索引顺序不同。

发束碰撞采用预设中的人体胶囊。没有逐根发丝的自碰撞。受骨段角度、固定点或显示混合影响，极端动作下仍可能局部穿插。

## 验证

在仓库根目录执行以下命令。测试使用 [JumpStudy.anim](../Projects/HatsuneMiku/Content/Characters/Cinderella/Animations/JumpStudy.anim)，在内存中隔离头发，保留人物动画，比较旧算法、新算法和带有左右分区遮罩的新算法。测试不会覆盖原地图。

```powershell
New-Item -ItemType Directory -Force Build/Evidence/PhysicsPaint | Out-Null
& .\Build\Bin\Dist\SecondaryMotionTests.exe Projects/HatsuneMiku/HatsuneMiku.project --garment Hair Build/Evidence/PhysicsPaint/hair.csv
```

CSV 中的位移均相对同帧原始蒙皮，单位毫米。每帧记录发束区域的最大位移、指定固定区域和描边的最大位移、骨段长度误差与接触段数量。它可以排查固定区泄漏和异常拉伸。比较自然度还需结合渲染序列观察。

一次 60 fps、127 帧的小跳实测中，未绘制发束的最大偏移为 190.31 毫米，出现在第 54 帧，到第 127 帧降至 3.48 毫米。局部绘制测试将一侧及中间带固定，活动侧的刚度为 0.22，惯性倍率为 1.45，半径为 6 毫米。该测试只统计活动侧，其峰值为第 59 帧的 97.43 毫米，第 127 帧为 13.23 毫米。两组峰值对应不同的顶点范围，不能用它们的比值衡量刚度。屏蔽区、固定区及对应描边的附加位移均为零，未绘制发束的骨段长度误差小于 0.001 毫米。
