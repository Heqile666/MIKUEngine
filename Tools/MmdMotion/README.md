# MMD 骨骼动作导入

`MmdMotionImporter` 把 VMD 骨骼动作和 PMX 中的骨骼约束烘焙成引擎可播放的 `.anim`。导入时需要 VMD、人物的原始 PMX，以及由这份 PMX 导出的单皮肤 `.gltf` 或 `.glb`。目标模型保留原 PMX 骨骼名称和父子关系，可以包含已经摆好的手臂和手指姿势。已烘焙的动画播放时使用网格、动画和它们引用的骨架资产。

## 直接导入

在 Windows PowerShell 中从仓库根目录运行。输出目录须已存在。

```powershell
$content = "Projects/HatsuneMiku/Content"
$pmx = "Projects/HatsuneMiku/SourceAssets/Characters/BreathYou/Breath You.pmx"
Build/Tools/MmdMotionImporter.exe --model $pmx --motion "Projects/HatsuneMiku/SourceAssets/Animations/WeightShift.vmd" --target "$content/Characters/BreathYou/BreathYou-Skeletal.gltf" --output "$content/Animations/WeightShift.anim" --project-root Projects/HatsuneMiku --content-root $content
```

工具会报告匹配的轨道数、骨骼数、IK 链数、单位比例和动画时长。成功时原子替换输出文件，失败时返回非零退出码并向标准错误输出诊断。编辑器调用同一个可执行文件。项目内的 VMD、PMX 和目标网格按项目相对路径写入动作，外部源文件保存绝对路径。直接调用工具时，传入示例中的项目根和内容目录可以生成可迁移的引用。不指定项目时，三个来源使用绝对路径。

## 导出 PMD 骨架清单

使用 pymeshio 3.0.1 读取 PMD 的骨骼、IK 和表情信息。下列命令在模型旁生成清单，保留原始坐标和骨骼顺序。

```powershell
python Tools/MmdMotion/ExportPmdSkeleton.py --model Character/Model.pmd --output Character/Skeleton/Bones.json
```

表情的 `vertex_count` 取自实际读取的顶点索引条目数，并核对位移数组长度。PMD 的基础顶点表不计入表情。更新已有套件时，还需同步其 `Set.json` 和 `Catalog.csv` 中的校验值。素材库的 `VerifySets.py` 会直接读取 PMD 对照表情名称、类型和顶点数。

## 对照模型与 VMD 轨道

使用同一 Python 环境运行以下命令。可传入一个 PMD 或 PMX 2.0 人物模型，以及一个或多个 VMD 0002 动作文件。工具只读取文件并输出 JSON。

```powershell
python Tools/MmdMotion/CheckVmdModel.py --model Character/Model.pmd --motion Motion.vmd
```

工具按 CP932 原始字节比对 20 字节模型名和 15 字节轨道名。`header_match` 为 `prefix` 时，模型名字段已占满，只能核对前缀。骨骼统计平移或四元数 xyz 分量绝对值超过 0.000001 的轨道，表情统计权重绝对值超过同一阈值的轨道。截断后重名的项目单列为 `ambiguous`。名称匹配不能确认模型版本、关节朝向或物理效果。

## 在编辑器里重新导入

选择有骨骼的角色，在动画面板用 **Import VMD** 创建动作。旁边的下拉菜单可以选择 PMX 和烘焙帧率。在内容浏览器右键这个动作，选择 **Reimport from source**，编辑器会根据动作记录的来源和帧率重新求解。动画面板的动作右键菜单也提供此操作。多个角色使用同一动作时，成功的重导入会更新这些实例。

**Reload saved clip** 从已有的 `.anim` 恢复，适合在外部修改过数据的情况。旧版动作和手工打键的动作可以使用此功能。需要为旧动作建立来源时，使用 **Import VMD** 选择原始文件和目标动作。若没有原始 VMD/PMX，这个动作仍可编辑和播放。

## 求解过程与适用范围

1. Saba 按 MMD 的 30 Hz 时间轴读取骨骼关键帧及各通道的 Bézier 曲线。默认每半帧求值一次，在原 PMX 骨架上处理父子变换、附加旋转和位移、关节角度限制，以及 VMD 控制的 IK 开关。
2. 工具按骨名和最近的共同父骨匹配目标关节，根据多个静止骨段推导统一的长度比例，再验证关节偏移。保留原骨轴、父链和骨段的同源骨架可直接匹配。骨名不匹配、骨轴或骨长不兼容、缩放或镜像的局部参考矩阵会报告错误。目标角色若使用另一套骨架，需要独立的骨骼映射和重定向。
3. 对每个目标关节，把该帧的 PMX 求解结果换算到目标父关节空间，然后计算 `inverse(targetLocalBind) * solvedLocal`。动画存储这个差值的平移、四元数和秒数。播放时应用 `targetLocalBind * T(delta) * R(delta)`，目标参考姿势里已有的手臂旋转只会生效一次。
4. 导出的 `.anim` v2 默认使用 60 Hz 采样，可用 `--sample-rate` 选择 30、60 或 120 Hz，省略恒等轨道并合并静止区间。`constraintsBaked: true` 表明骨骼数据已包含源模型约束的结果，播放时可直接应用。VMD 中模型缺少的骨轨会跳过。表情、相机、灯光和刚体物理不参与骨骼烘焙。文件里的控制器名称须能用其 VMD 的 Shift-JIS 字段表示。

默认每次最多求解 6400 万个骨骼采样点。按 `(末帧 × 采样率 / 30 + 1) × PMX 骨骼数` 计算。超出时工具会在开始求解前报告实际工作量。需要导入较长的动作时，可以显式传入 `--max-joint-samples 数量`。

## 从源码构建

Windows x64 使用 VS 2022 的 C++ 工作负载、Windows SDK、CMake 3.24 或更新版本、Git。Python 仅用于生成和验证示例。

```powershell
./Tools/MmdMotion/Build.ps1
```

CMake 将 VS 工程、编译中间文件和依赖构建在 `Build/Intermediate/Tools/MmdMotionImporter/`，将 Release 导入器及其许可输出到 `Build/Tools/`。

首次构建会校验并展开 CMake 中锁定 SHA-256 的 Saba 与 Bullet 源码。离线构建可指定已经解压的对应版本。可选 `-ToolsetVersion` 用于选择本机已安装的 MSVC 工具集。

```powershell
./Tools/MmdMotion/Build.ps1 -SabaSource D:/deps/saba -BulletSource D:/deps/bullet3-3.24
```

发布时一并携带 `Build/Tools/MmdMotionImporter.exe` 和 `Build/Tools/MmdMotionImporter-Licenses.txt`。Saba 使用提交 `29b8efa8b31c8e746f9a88020fb0ad9dcdcf3332`。构建在私有副本上应用 `SabaReaders.patch`，为读取过程添加长度与引用检查，并使用目标关键帧的插值曲线。补丁仅解析求解需要的 PMX 区段。Bullet 3.24 作为 Saba 的链接依赖使用。[Saba 源码](https://github.com/benikabocha/saba/tree/29b8efa8b31c8e746f9a88020fb0ad9dcdcf3332) · [Bullet](https://github.com/bulletphysics/bullet3)

## 示例与回归

骨骼版 glTF 的网格位置和法线取自中性 PMX。默认站姿保存在骨骼节点上。两者分别通过原 PMX 的逆绑定矩阵和默认关节变换求值。`ExportPmxSkin.py` 用于制作共享原 PMX 顶点池、顶点顺序及权重的 glTF 导出物。它需要 NumPy 和 pymeshio 3.0.1，转写骨骼版的几何缓冲及 glTF 描述，静态版继续使用自己的顶点。单位转换比例应与模型导出时相同。

```powershell
python Tools/MmdMotion/ExportPmxSkin.py --model "Projects/HatsuneMiku/SourceAssets/Characters/BreathYou/Breath You.pmx" --target "Projects/HatsuneMiku/Content/Characters/BreathYou/BreathYou-Skeletal.gltf" --scale .08
```

支持 SDEF 的网格以 glTF 自定义顶点属性保存 `_MIKU_SDEF_C`（XYZ 为中心，W 为开关）和 `_MIKU_SDEF_R0`、`_MIKU_SDEF_R1`（原始双骨支点参数）。三者与 POSITION 共享网格空间，使用稀疏访问器，仅写入 SDEF 顶点。其余顶点继续按 JOINTS_0 和 WEIGHTS_0 执行普通蒙皮。

`WeightShift.vmd` 是由 `MakeWeightShift.py` 生成的两秒原创示例。人物屈膝、重心移向右腿、左脚抬起后归位。模型的作者与使用规约见项目内 `Characters/BreathYou/MODEL-NOTICE.md`。下面的验证命令需要 Python 3.10+、NumPy，并将 `$pmx` 指向合法取得并解包的原始 PMX。

```powershell
$content = "Projects/HatsuneMiku/Content"
$pmx = "Projects/HatsuneMiku/SourceAssets/Characters/BreathYou/Breath You.pmx"
$mesh = "$content/Characters/BreathYou/BreathYou-Skeletal.gltf"
$vmd = "Projects/HatsuneMiku/SourceAssets/Animations/WeightShift.vmd"
$clip = "$content/Animations/WeightShift.anim"
python Tools/MmdMotion/MakeWeightShift.py $vmd
Build/Tools/MmdMotionImporter.exe --model $pmx --motion $vmd --target $mesh --output $clip --project-root Projects/HatsuneMiku --content-root $content
python Tools/MmdMotion/TestWeightShift.py $mesh $clip --importer Build/Tools/MmdMotionImporter.exe --model $pmx --motion $vmd
```

验证脚本独立重算 121 个采样点的关节世界坐标，检查支撑脚漂移、抬脚高度、IK 跟踪、循环首尾和手臂参考姿势。它还会把同一骨架和网格完整封装为 GLB，比较两种输入的烘焙输出，并检查坏文件导入失败后已有动画仍然可用。
