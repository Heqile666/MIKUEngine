# MMD 骨骼动作导入

`MmdMotionImporter` 把 VMD 骨骼动作和 PMX 中的骨骼约束烘焙成引擎可播放的 `.anim`。导入时需要 VMD、人物的原始 PMX，以及由这份 PMX 导出的单皮肤 `.gltf` 或 `.glb`。目标模型保留原 PMX 骨骼名称和父子关系，可以包含已经摆好的手臂和手指姿势。已烘焙的动画播放时使用网格、动画和它们引用的骨架资产。

## 在灰姑娘身上预览 PMD 舞蹈

仓库保留三张 `CinderellaMmd*.map` 场景模板。首次打开前，按对应小节在本地生成 `FreelyTomorrowStudy.anim`、`FreelyTomorrowSaugu.anim` 或 `FreelyTomorrowFull.anim`。原始表演资源保存在 `SourceAssets/MMD/LocalUse/`，这些本地资源和烘焙动作均不随仓库分发。

[RetargetPmdDance.py](RetargetPmdDance.py) 使用 Python 3 和 NumPy，读取舞蹈目录中的 `Motion.vmd` 和 `Character/Skeleton/Bones.json`。示例使用本地的《FREELY TOMORROW》。从仓库根目录运行，先检查主工作树里的 `LocalUse` 资源已同步到当前工作树。

```powershell
$source = "Projects/HatsuneMiku/SourceAssets/MMD/LocalUse/Performances/FreelyTomorrow"
$clip = "Projects/HatsuneMiku/Content/Characters/Cinderella/Animations/FreelyTomorrowStudy.anim"
python -X utf8 Tools/MmdMotion/RetargetPmdDance.py $source $clip --start 4896 --end 5220
```

脚本读取 30 fps 的源帧号，包含区间两端，以 60 Hz 采样。示例得到 649 个采样点，时长 10.8 秒。打开 [CinderellaMmdStudy.map](../../Projects/HatsuneMiku/Content/Scenes/CinderellaMmdStudy.map) 可用固定机位检查头发、布料、软组织同时模拟的结果。未导入源镜头。

- 身体、手指和腿部 IK 按目标骨架比例烘焙。默认在求解 IK 之前做 3 次对称平滑以减缓关键帧处的速度突变。可用 `--easing 0` 查看未平滑的节拍。落脚处会约束平滑引入的目标偏移。
- 膝盖弯曲方向由大腿的局部铰链轴随腿部摆动得到，避免前踢时方向突变。脚尖目标决定鞋朝向。接地时用灰姑娘 glTF 中完全由脚和脚掌骨骼驱动的顶点计算鞋底高度，必要时移动骨盆，让支撑脚留在地面。
- 肩线按两套骨架的参考姿势校准。先算头相对上胸的完整朝向，平滑大幅度转头与侧倾，分给颈骨和头骨。双眼跟随原动作视线，在眼睑内限制转动。手臂避让后，用锁骨到手腕的总扭转稳定肘部方向，再把上臂和大腿的轴向旋转分配给辅助骨。肘膝屈曲按骨轴夹角驱动，避免手臂拧转时修正骨突跳。
- [ArmClearance.py](ArmClearance.py) 在灰姑娘的头部坐标系中检查手套、指节和头发的间距，通过旋转上臂和前臂为动作留出空间，保留手掌和手指的朝向。碰撞范围按灰姑娘的模型尺寸设置，换角色时需要重新测量。
- 从 `Motion.vmd` 读取五元音、眨眼、表情权重和眼神。依据灰姑娘动作库的张口和闭眼姿势，将这些权重映射到唇、嘴角、牙齿、下颌、舌头、眼球、眼睑和眉骨。不同舞段只写入有运动的轨道。仅测试身体时使用 `--body-only`。
- 该场景通过 `garmentDrive` 的 `Replace` 模式释放下摆，用 `clothOverrides` 调整布料。肩前发束沿肩面的滑动由角色 `.secondarymotion` 中的 `drape` 配置控制。动作中不写入发骨或裙骨关键帧。

### 切换人物动作和配套镜头

两个重定向脚本都支持 `--motion`。省略时仍读取 `$source/Motion.vmd`。切换版本时，给两个脚本传入同一动作路径，使身体、表情与镜头眼位计算一致。镜头脚本另用 `--camera` 指定配套镜头。为新版本选用独立输出路径，保留原版动画和场景。

以下命令只读检查动作与镜头，使用上文的 `$source`。先确认本地 PMD 具备作者要求的准标准骨骼。骨名优先按原字节匹配，仅在对应关系唯一时兼容全角与半角数字。检查结果统计活动骨骼匹配和表情读取，未验证成片观感。

```powershell
python -B -X utf8 Tools/MmdMotion/TestMotionSource.py --local $source --motion "$source/Motion_SAUGU.vmd" --camera "$source/Camera_LiYuMoXi.vmd" --end 7221
```

此组按 30 fps 读取，60 Hz 采样。镜头最后一键在 7105 帧，之后保持原始机位参数。蔵人P 版的音频偏移仅适用于原版。遵守本地 `Readme/SAUGU.txt` 和 `Readme/LiYuMoXi.txt`，勿再配布源数据或改件。

### 灰姑娘 SAUGU 全曲

当前 [CinderellaMmdFull.map](../../Projects/HatsuneMiku/Content/Scenes/CinderellaMmdFull.map) 使用 `FreelyTomorrowSaugu.anim` 和 `Cinderella-Dance.gltf`。舞蹈蒙皮沿用原模型的拓扑和材质，单独保存肩、髋、肘和双手的关节索引及权重，以及持麦手套的局部顶点修正。重建从原导出读取，重复运行不会叠加修改。仅针对当前角色尺寸校准，其他角色需要重新检查关节轴、碰撞体和握距。

在仓库根目录运行下面的 PowerShell 命令。将 `$blender` 设为 Blender 5.2 可执行文件。先用校准好的手指姿势重建舞蹈蒙皮，再由 Blender 生成带手侧和碰撞胶囊的握姿文件。用它重定向动作，完成接地后，第二次运行 Blender 将最终骨骼曲线和麦克风写入 `Performance.blend`。

```powershell
$source = "Projects/HatsuneMiku/SourceAssets/MMD/LocalUse/Performances/FreelyTomorrow"
$character = "Projects/HatsuneMiku/Content/Characters/Cinderella"
$take = "$character/Animations/FreelyTomorrowSaugu.anim"
$stage = "Projects/HatsuneMiku/Content/Scenes/CinderellaMmdFull.map"
$dance = "$source/Motion_SAUGU.vmd"
$camera = "$source/Camera_LiYuMoXi.vmd"
$grip = "Projects/HatsuneMiku/SourceAssets/Characters/Cinderella/MicrophoneGrip.json"
$result = "Build/Evidence/Saugu"
$binding = @("-b","--factory-startup","-t","2","--python-exit-code","1","--python","Tools/MmdMotion/BindPerformance.py","--","--output",$result,"--skin","Cinderella-Dance.gltf","--hand","hand_l","--finger-pose",$grip)
python -X utf8 Tools/MmdMotion/BuildDanceSkin.py --grip $grip
& $blender @binding
python -X utf8 Tools/MmdMotion/RetargetPmdDance.py $source "$result/Retargeted.anim" --end 7221 --motion $dance --grip "$result/Grip.json" --easing 2
python -X utf8 Tools/MmdMotion/GroundDance.py "$result/Retargeted.anim" $stage $take
& $blender @binding --clip $take
python -X utf8 Tools/MmdMotion/TestPmdDance.py $take --map $stage --grounded
python -X utf8 Tools/MmdMotion/RetargetCamera.py $source $take "$result/Camera.json" --end 7221 --map $stage --motion $dance --camera $camera --fit-performer
python -X utf8 Tools/MmdMotion/TestCamera.py $take $camera "$result/Camera.json" --map $stage --motion $dance
& $blender -b --factory-startup -t 2 "$result/Performance.blend" --python-exit-code 1 -P Tools/MmdMotion/TestDanceHands.py -- --output "$result/Hands.json"
& $blender -b --factory-startup -t 2 "$result/Performance.blend" --python-exit-code 1 -P Tools/MmdMotion/TestDanceHands.py -- --material DressTrain --output "$result/Gloves.json"
```

`BuildDanceSkin.py --grip` 和 `BindPerformance.py --finger-pose` 都读取源文件 `MicrophoneGrip.json`，其中有 15 个不带左右后缀的指节名和局部 XYZW 四元数。[GloveSkin.py](GloveSkin.py) 由蒙皮构建脚本调用，按左手麦克风的实际握柄调整 `DressTrain` 和描边共用的顶点位置，保持手指姿势、蒙皮权重和道具绑定不变。省略 `--grip` 会重建不含手套修正的版本。只试算时，可给同一条构建命令追加 `--output-bin "$result/GloveCheck.bin"`，父目录须已存在，文件名须未占用。试算只写这个二进制文件，后续 Blender 命令仍读取正式蒙皮。

`RetargetPmdDance.py --grip` 读取第一次 Blender 运行生成的 `$result/Grip.json`。换握姿后，需从蒙皮重建开始依次运行。两份手部报告的 `sha256` 应指向同一份 Blender 文件。`Hands.json` 检查手部皮肤，`Gloves.json` 检查手套和袖口。`framesWithMicHits` 只统计与麦克风相交的采样帧数，`framesWithHits` 还包括所选材质的自交和两手之间的交叉。两次检查都不会统计手套与皮肤之间的交叉。

表情来自同一份 VMD 的 13 条活动表情曲线和双眼骨。普通眨眼、笑眼和左右单眼分别驱动，五元音混合同时控制开口、宽度与前突，休止时让唇线闭合。嘴角叠加笑容、困惑和紧张，牙齿独立避让。左手的 15 根手指采用握柄姿势，腕部跟随舞蹈。另一只手通过手掌、手指和道具的表面间隔来调整上臂和前臂，不修改骨长。

`GroundDance.py` 为这版演出保持至少一只脚接地。它在沙面三角形上测量鞋跟和前掌，跟踪同一鞋底点的水平位移，通过加权最小二乘抑制滑步，再平滑骨盆高度并用两段式 IK 求解膝踝，保持鞋的朝向。原舞蹈中双脚同时离地的小跳也会被压低。要保留腾空动作，可以直接使用 `Retargeted.anim`，跳过接地步骤和 `--grounded` 检查。支撑约束思路参考 Kovar、Schreiner 和 Gleicher 的 [Footskate Cleanup for Motion Capture Editing](https://pages.cs.wisc.edu/~kovar/footskateCleanup.pdf)。这里使用目标角色的鞋底几何，支撑权重由逐帧离地距离决定。

`ArmContactMesh.py` 用于离线检查两侧前臂、手套、手和道具的蒙皮三角形，按采样点报告横穿。它只读骨骼矩阵，不修改骨骼动画。采样点之间的高速运动、完全包裹、共面重叠或实时布料变形仍需另行检查。

### 拆分贴身上衣

在上一步生成的 Blender 工程副本中，按材质和连通性拆出上衣、金饰与配对描边。脚本会重开输出文件，检查骨骼权重、三角面、UV、动作和指定帧的位置误差。

```powershell
& $blender -b --factory-startup -t 2 "$result/Performance.blend" --python-exit-code 1 -P Tools/MmdMotion/SplitBodice.py -- --output "$result/Bodice" --frames 1052 3183 4860 6060 7704 11824
```

用 `Bodice/Separated.blend` 检查分件。`Bodice/Parts.json` 中的 `fittedPanel` 对应角色 `.secondarymotion` 同名字段。第一项是承力布片，后续各项是附着物。每一项的 `ranges` 记录原材质内从 0 开始、含首不含尾的三角面区间，描边按位置配对。网格重新导出后需要重新生成并核对这些区间。引擎沿用原有渲染批次，在 `Realtime` 模式为该区域建立独立的布料粒子和边约束。

引擎录制加上 `--camera-track "$result/Camera.json" --frames 14443 --fixed-fps 60 --garment-mode Realtime`。Blender 文件展示骨骼、蒙皮及道具绑定，头发、布料和软组织由引擎运行。镜头文件独立于地图，编辑器默认视口不会自动播放它。此版配乐从原 WAV 第 30,870 个采样点开始，采样率 44,100 Hz。按 60 fps 每帧 735 个音频采样点，分段渲染时按全片帧号计算偏移，去掉物理预热帧。

#### 分段并行导出

[ExportDance.py](ExportDance.py) 在镜头切换处分段，按片段把缓存写到输出文件旁的独立目录。每段在引擎中预热，首段 48 帧，后续段 80 帧。拼接时去掉预热帧，并检查 H.264 的分辨率、采样数、时间戳和 AAC 时长。不同段不共享布料历史，切镜前后的模拟状态可能存在小差异。输出路径需为新文件。请先安装 FFmpeg 或用 `--ffmpeg` 指定其路径。

```powershell
$env:MIKU_CPUS = "12"
python -X utf8 Tools/MmdMotion/ExportDance.py "$result/Camera.json" "$result/Performance.mp4" --map Scenes/CinderellaMmdFull.map --audio "$source/Music/FreelyTomorrow.wav" --skip-samples 30870 --jobs 2 --height 2160 --decode-threads 4 --saugu-titles "$source"
```

`--height 2160` 将引擎场景渲染目标和录制分辨率都设为 3840 × 2160。默认高度为 1080。导出副本中的 TAA 渲染比例设为 1，原地图保持不变。片段和成片都按目标尺寸检查。4K 模式每个进程所需显存较多，建议根据显存余量选择并发数。

`--saugu-titles` 只适用于上述灰姑娘、SAUGU 和黎雨沫曦的组合。它在开场远景叠加片名，在最后一次切镜后 12 帧开始淡入借物表，直至最后一个动态画面。全片保留 14,443 帧，不追加定格和静音。完整出处链接写入 MP4 的 comment 和同名 `-Credits.txt`。需要支持 drawtext 的 FFmpeg、微软雅黑、Constantia 和 Century Gothic 字体。其他演出请去掉此参数，按实际素材署名。

`--jobs` 控制同时录制的片段数，默认为 2，可设为 1 至 6。长片段优先，空出名额且整机负载允许时就启动下一段，两次启动至少间隔 2 秒。合成仍按镜头的原始时间顺序进行。所有进程共用 `MIKU_CPUS` 指定的逻辑处理器集合，默认 4 个。录制期间每 250 毫秒采样一次整机负载，在 70% 之前缩小可用处理器集合。其他进程造成的瞬时峰值仍可能超过阈值。临时动作和地图仅在校验内容未改变后清除，视频片段和日志留在磁盘。

### 原版全曲验证

全曲场景使用 `FreelyTomorrowFull.anim`。重烘焙后可用 [TestPmdDance.py](TestPmdDance.py) 重建逐帧足部变换，检查鞋底、轨道采样和关节突跳。镜头以同一条动作的眼位为基准，截取片段时需注意 `--clip-start` 和动作的源起点一致。

```powershell
$fullClip = "Projects/HatsuneMiku/Content/Characters/Cinderella/Animations/FreelyTomorrowFull.anim"
$map = "Projects/HatsuneMiku/Content/Scenes/CinderellaMmdKuraudo.map"
python -X utf8 Tools/MmdMotion/RetargetPmdDance.py $source $fullClip --end 7600
python -X utf8 Tools/MmdMotion/TestPmdDance.py $fullClip --map $map
python -X utf8 Tools/MmdMotion/RetargetCamera.py $source $fullClip Build/FreelyTomorrow-Camera.json --map $map --end 7600
```

沙滩场景的角色原点在平坦沙面中央，世界位置为 `(0.28366, -0.01636, -2.31281)` 米。使用 `--map` 时，测试将每只鞋距离局部地面不足 1 cm 的最低点转换到世界空间，按沙面和水面三角形的插值高度判断落点。换动作或移动角色后，重新测试并生成镜头文件。这个检查只覆盖离散的近地采样点。

Windows 版编辑器使用 Media Foundation 写入无声 H.264 MP4，也可以按从零开始的解码帧号导出 PNG。下面的命令使用新的输出目录，画面宽高均为偶数。

```powershell
$editor = ".\Build\Bin\Dist\MikuEditorLauncher.exe"
$out = New-Item -ItemType Directory -Path ("Build/Evidence/Dance-" + [guid]::NewGuid().ToString("N"))
& $editor --project Projects/HatsuneMiku/HatsuneMiku.project --map Scenes/CinderellaMmdStudy.map --garment-mode Realtime --frames 648 --fixed-fps 60 --width 1920 --height 1080 --capture-video "$out/dance.mp4" | Out-Host
& $editor --decode-video "$out/dance.mp4" --video-frame 403 --capture "$out/frame403.png" | Out-Host
```

示例从第一个模拟步结束时开始录制。剪辑时取录制帧 47 至 646，包含两端。这样能给模拟留出 0.8 秒预热时间。原曲 `Music/FreelyTomorrow_Frame0.wav` 取 164 至 174 秒，音轨另行合成。素材署名见本地舞蹈目录的 `VideoCredits.txt`。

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

## 提取 BreathYou 裙摆网络

使用 Python 3 和 `pymeshio` 3.0.1，在仓库根目录运行下面的检查。去掉 `--check` 即可从 PMX 重建已有预设中的裙摆网和对应胶囊，保留发链、其他碰撞体、弹簧及动作覆盖。运行游戏时只需预设和骨骼资产。

```powershell
python Tools/MmdMotion/ExportPmxSkirt.py --model "Projects/HatsuneMiku/SourceAssets/Characters/BreathYou/Breath You.pmx" --content Projects/HatsuneMiku/Content --preset Characters/BreathYou/BreathYou-Skeletal.secondarymotion --scale .08 --check
```

脚本用目标骨架的局部参考矩阵验证骨名、父级、0.08 单位比例与 Z 轴反射。每列包含一个固定腰点和四个自由端点。16 列共 64 个刚体，提取 64 个纵向、64 个横向关节以及髋部和双腿的 6 个胶囊。`links` 按排记录与下一列相连的列号，末列只在有对应 PMX 关节时连接首列。本模型四排均闭合。求解器依据这些连接生成抗剪约束，开口处保持分离。

每排使用 PMX 质量和 X、Z 旋转限位的内接摆角。碰撞使用独立的掩码 4。模板针对 `スカート_排_列` 的规则骨架，一排内质量或摆角不同、缺少骨骼、存在跨列跳接时会终止导入并保留原预设。

### 骨链和实际蒙皮复测

在仓库根目录执行下列命令。[SkirtMotionCases.h](../../Tests/SkirtMotionCases.h) 由集成测试自动调用。只打印结果时可以省略 `--benchmark` 和日志路径。

```powershell
.\Build.bat -WithTests
$run = New-Item -ItemType Directory -Path ("Build\Evidence\" + [guid]::NewGuid().ToString("N").Substring(0,8))
& ".\Build\Bin\Dist\SecondaryMotionTests.exe" ".\Projects\HatsuneMiku\HatsuneMiku.project" --benchmark "$run\skirt.log"
```

- `PMX triangles` 行列出参与检查的裙摆、腿部皮肤三角形数和共享参考顶点数。对裙骨有正权重的 21,672 个三角形检查 `Body` 中对足或膝骨有正权重的 866 个三角形。排除描边、鞋袜、其他服片与共边接触，验证两侧没有相同位置的参考顶点。
- `step` 是从零开始的 120 Hz 子步编号。固定 5 轮迭代，前 12 步渐入。先后使用未模拟和开启裙摆的姿态做实际蒙皮，逐三角形检查边穿过对方三角形内部。排除共面和仅触及边界的情形。`skin crossings off/on` 是开关前后的相交裙面数，同一个裙面只计一次。`strong` 仅计双方三角形对各自骨组的平均权重均达到 0.5 的相交裙面。
- `Skirt ... iterations` 对 5 轮和 2 轮约束分别执行手动屈膝、转身和停止。`peak`、`max bone stretch`、`max capsule penetration`、`stopped` 分别记录最大自由点位移、纵向骨长变化、自由点与胶囊重叠深度、停止两秒多以后的残余位移，单位均为毫米。

本次 `WeightShift` 的 0.3、0.5、0.7、0.8、1.0 秒采样分别由 212、233、275、301、304 个相交裙面降至 62、60、52、52、52 个。腿部静止的 `Wave` 在 0.3 秒的相交裙面数保持 112。开启后的高权重组在上述采样点均为 0。该测试只覆盖列出的时间和三角形组，仍有低权重交界处相交，不能据此推算穿透体积或整段动画的可见穿插。

本机另存一份调参记录 `Build/SkirtChecks/CoverageSkin.log`。其中 `s` 是腿胶囊半径倍率，`frame` 同上述子步编号，`blend` 为实际混入权重，`overlap` 是相交裙面数与参与检查的裙面总数，`strict` 与 `strong` 同义。`intersecting_cm2` 和 `area` 分别累计两组相交裙面整片面积，不能当作穿透面积。`coverage`、`reduced` 以每个角点分配三分之一面面积，估算进入原始和调参后腿胶囊的比例。`depth_mm` 是裙摆角点进入原始腿胶囊的最大深度，`d` 是左膝骨和其形变骨的位置差，均用毫米。将腿胶囊放大 5%、10%、15% 对 1 秒的相交裙面数没有改善，并影响静止造型，保留原 PMX 半径。
