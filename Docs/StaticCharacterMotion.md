# 静态角色的可选运动适配

对应[开发清单](CharacterSecondaryMotionWorklist.md) E03。保留原有 `Miku.map` 和 `Laevatein.map`。前者可以复用项目中的骨骼资产，后者只有截帧几何，先评估制作成本。

## 生成 Miku 动态副本

在仓库根目录使用 Python 3.10+ 和现有的 Dist 编辑器。脚本仅依赖标准库。

```powershell
python Tools/CharacterResources/BuildMikuMotion.py --check
python Tools/CharacterResources/BuildMikuMotion.py --camera Three-quarter
.\Build\Bin\Dist\MikuEditorLauncher.exe --project Projects/HatsuneMiku/HatsuneMiku.project --map Scenes/MikuMotion.map
```

[生成器](../Tools/CharacterResources/BuildMikuMotion.py)默认新建 `Content/Scenes/MikuMotion.map`，已有文件不会覆盖。默认保留 Portrait 相机。上例改用 Three-quarter 观察全身。默认循环播放 WeightShift，开启 [Breath You 预设](../Projects/HatsuneMiku/Content/Characters/BreathYou/BreathYou-Skeletal.secondarymotion)。在编辑器打开 Realtime 后可在主体的 **Animation Mesh Sections** 展开对应分区、调整运动分组。选用其他文件名时，`--output` 接受相对工作目录的路径，例如 `Projects/HatsuneMiku/Content/Scenes/MikuWave.map`。

| 参数 | 用途 |
| --- | --- |
| `--clip Wave` | 预览项目已有的挥手动作 |
| `--no-motion` | 同一动作关闭二次运动，用于对照 |
| `--clip none --no-motion` | 只显示骨骼版站姿，用于检查材质、姿态和镜头 |
| `--clip none` | 保留二次运动，移动实体或手动转头来驱动 |

### 为什么可以合并

原图由 14 个同变换的静态网格实体分别引用 `BreathYou.gltf` 中的各个段。骨骼版 `BreathYou-Skeletal.gltf` 使用相同的索引、UV、纹理和材质表，静止几何来自中性顶点、站姿和 SDEF 权重。生成器将角色合成一个骨骼实体，保留 14 个绘制段和 403 根骨骼。灯光和两台相机原样保留，默认相机索引从 15 重映射为 2。各段的开关和变换不再独立，源场景若存在单段隐藏、材质覆盖或不同变换，生成器会拒绝合并。

检查共 133,810 个三角形、8 个材质文件。材质槽 12 为未绘制的 Tears，纹理和材质表保留该槽。发影与腮红使用槽 13、14。模型没有独立的 Outline 网格，核对重点是透明裁剪、花饰与头发的轮廓以及瞳孔高光。资源说明见[原模型与动作出处](../Projects/HatsuneMiku/Content/Characters/BreathYou/MODEL-NOTICE.md)。

| 绘制段 | 材质文件 |
| --- | --- |
| Body | Body.mat |
| Face、Arm marking、Hair shadow、Blush | Skin.mat |
| Eyes and lashes、Iris、Eye highlights | Eyes.mat |
| Hair | Hair.mat |
| Dark fabric | DarkFabric.mat |
| Crimson fabric、Crimson trim | CrimsonFabric.mat |
| White fabric | WhiteFabric.mat |
| Flowers | Flowers.mat |

### 同机位核对

在 1280 × 720、固定 60 fps、第 30 帧测试八种组合。原静态图与骨骼版无动作、关闭物理的站姿有少量像素差异。判据是任一 RGB 通道的绝对差，取值 0 至 255。两机位均未发现缺失段或明显轮廓破损。另测了 WeightShift 与 Wave、物理开关、已有文件保护、单段隐藏时拒绝合并。P2 初次接入裙摆后复测八种组合，站姿结果一致。Three-quarter 的 WeightShift 动作开启头发与裙摆后，34,303 个像素变化，9,771 个像素的最大通道差超过 8。

| 静态与骨骼站姿 | 变化像素 / 921,600 | 差值大于 8 的像素 | 最大通道差 |
| --- | ---: | ---: | ---: |
| Portrait | 34 | 1 | 9 |
| Three-quarter | 26 | 1 | 31 |

本机证据位于 `Build/Evidence/SecondaryMotion/StaticMotion/`。其中 `MikuMotion.map` 是可复制到项目 Scenes 目录的示例，`first/` 和 `p2/` 保存 P1、P2 临时地图、日志、截图和 `diff.json`。截图可在启动命令后添加 `--frames 30 --fixed-fps 60 --width 1280 --height 720 --capture Build/Evidence/MikuMotion.png` 复测，每次使用新的输出文件名。

## Laevatein 的成本与建议

[截帧说明](../Projects/HatsuneMiku/Content/Characters/Laevatein/MODEL-NOTICE.md)与实际 glTF 一致。主体、表面附加层、眼影都缺少 skin、关节索引和权重。三者分别有 77,040、97,691、72 个位置记录，合计 208,966 个三角形。主体使用截帧变换，部分附加层已经烘焙到场景空间。

| 方案 | 工作量判断 | 前置条件与风险 |
| --- | --- | --- |
| 补骨架 | 高 | 重新确定截帧姿态下的关节中心、骨轴、父子层级和逆绑定。还要处理眼影、武器挂接、材质中的位置输入，并制作或重定向动作。单一静帧不能恢复原骨架 |
| 刷权重 | 高，依赖骨架 | 主体和皮肤接缝需要人工指定影响范围，特别是头发、多层服装和硬质饰件。可对已验证逐索引一致的层复制权重，保留各层原始厚度与局部坐标系。仅用空间近邻容易跨层串动 |
| 独立衣片代理 | 小范围试做成本最低 | 先选择一片封闭边界清楚的衣片，人工绘制固定区与自由边，建立目标到附加层的映射，再接入能接受静态网格的驱动路径。静止场景需要实体运动或外力输入。衣片代理本身无法提供全身动作 |

**优先局部验证衣片。** 透明衣物有 2,122 个位置、3,566 个三角形，按共享索引分为 3 个连通分量。相比之下，Clothing 有 17,538 个位置、524 个分量，Hair 有 11,564 个位置、237 个分量。将位置按米保留五位小数后，同位置合并的分量数分别为 1、75、105。这个统计可用于评估接缝工作量，不能直接作为焊接规则。透明层应先人工检查是否有适合自由摆动的区域，并验证透明排序。

在主体与附加层逐段比较三角形索引并应用各自节点矩阵后，Hair 与 HairOutline、HairLayerFront、HairLayerBack 的索引序列均相同。前两者与主体的同序位置最大差约 1.035 mm，后者为 0。Clothing 与 ClothingOutline、Garment details 与 GarmentOutline 也逐索引相同，最大位置差分别为 1.232、1.244 mm。可传递相同的位移并保留各层基准差。ClothingEffectBack 和 ClothingEffectFront 各只有 156 个位置，不能套用主体索引。

按当前角点展开和 [72 字节顶点](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/SceneVertex.h)估算，全套几何重写约 43.05 MiB，四个头发层约 11.82 MiB，透明衣物单段约 0.73 MiB。这是单次完整写入的容量估算，实际脏块和上传量须等适配后测量。本机 `audit.py` 与 `Laevatein.txt` 保存在上述证据目录。原 Laevatein 场景继续使用静态路径。
