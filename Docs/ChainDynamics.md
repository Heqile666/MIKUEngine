# 铁链模拟

选中角色后打开 **Details → Animation Mesh Sections → Dress → Paint weights**。将视图中的物理类型切到 **Chain**，可在裙片材质内单独调整金属链节。**Simulation** 和 **Chain dynamics** 同时启用时才求解。关闭 **Chain dynamics** 会保留权重并恢复上游蒙皮与衣料的结果。武器附件采用同样的操作，在 **Floating swords and chains** 的 **Chains** 分区绘制。小跳场景默认隐藏武器附件，测试会单独加载它。

| 通道 | 含义 |
| --- | --- |
| Mask | 0 仅跟随原始位置，1 放开惯性运动。默认 1 |
| Pin | 锚定权重。默认每串首尾为 1，其他链节为 0。可自行放开某一端 |
| Density | 相对质量，默认 1，参与移动与转动惯量 |
| Damping | 阻尼比，默认 0.4 |
| Angle | 相对当前衣料或动画参考方向的偏转角上限，默认 1 弧度 |
| Thickness | 非相邻链节间自接触球的半径，默认 4 毫米。两个半径之和受局部链节间距限制 |

每个独立金属环作为一个刚体。每个角点的绘制结果随地图保存，求解时按焊接后的顶点取平均值。可以用 **Connected** 一次填充整环。未识别为链节的网格显示灰色。衣料遮罩与链节权重存在不同的图层中。默认表面和关联描边共享求解结果，取消关联可单独编辑。

## 求解与验证

[ChainDynamics.inl](../Source/MikuEngine/Source/Engine/Animation/ChainDynamics.inl) 按位置焊接三角形，找出独立几何岛。根据共用蒙皮骨骼、大小、间距和双向近邻关系识别由至少四个独立几何岛组成的开放链。多个武器链在绑定姿态重叠时，通过蒙皮权重区分。连续带状网格、闭环或分叉链不在自动识别范围内。

每次动画和衣料求解结束后，取当前链节的参考姿态，以位置和四元数维护独立刚体。相邻链节使用球形关节，考虑质量和转动惯量联合修正锚点。实现参考 Müller 等人的 [Detailed Rigid Body Simulation with Extended Position Based Dynamics](https://matthias-research.github.io/pages/publications/PBDBodies.pdf) 与 Macklin 等人的 [Small Steps in Physics Simulation](https://mmacklin.com/smallsteps.pdf)，使用约 240 Hz 的子步，每子步进行六次交替方向的约束投影。在同一串内处理非相邻链节的近似球接触，不求解跨链或金属环三角形级别的接触。相邻固定点间采用绑定姿态的链节间距作为伸长上限。若动画或衣料把两个固定点拉开到超过整串长度，为保留两端位置，求解器按原始间距比例分摊不可避免的伸长。动画暂停时不重复积分，跳转、切换动作和较大位移后重新初始化。

```powershell
New-Item -ItemType Directory -Path Build/Evidence/PhysicsPaint -Force | Out-Null
& ./Build/Bin/Dist/SecondaryMotionTests.exe Projects/HatsuneMiku/HatsuneMiku.project --garment Chain Build/Evidence/PhysicsPaint/Chain.csv
```

[测试代码](../Tests/ChainCases.h) 对照同一动作下启用、禁用链条物理后的顶点位置。小跳覆盖腰链和单独加载的武器网格，Showcase 再用带武器轨道的动画验证。输出记录峰值位移、固定端偏差、刚体三角形边长误差、描边位移和相邻链节间距变化。

在 Cinderella 小跳的 120 帧测试中，自动识别到 **Dress** 上的三串金属饰件和 **Chains** 上的五串武器链。两套网格的固定端偏差均为 0，单环三角形边长误差均小于 0.00012 毫米。腰链相邻中心的最大超长从上游衣料输出的 48.263 毫米降到 5.919 毫米。第 70 帧附近，布料把两个挂点拉到了整串链条的可达范围之外，因此仍可能看见环间空隙。测试逐帧校验超长不能超过两端间距所需的最小比例伸长再加 0.2 毫米。武器网格的小跳测试为独立加载，场景内的武器仍保持原有隐藏状态。
