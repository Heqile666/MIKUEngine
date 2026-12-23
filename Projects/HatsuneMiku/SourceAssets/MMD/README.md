# 初音未来 · MMD 配套资源报告

[MMD 制作与投稿指南](Guide/README.md) 收录素材使用规则、常用网站、配布搜索词、制作流程和可复制的借物表。

**2026-12-22 核对 · 3 首曲目，4 套文件齐全，另有 2 套待补音频。** 想直接做有主唱的视频，优先选《FREELY TOMORROW》或《WAVEFILE》短版。这两套的活动骨骼、口型和表情轨道都能按名称匹配。两套《Greenlights Serenade》使用纯伴奏和替代模型，发饰、头发等轨道仍需适配。

[完整表演目录](LocalUse/Performances/) · [套件清单](Sets.json) · [逐文件清单](Catalog.csv) · [来源与转档记录](Sources.json) · [非商用视频使用说明](LocalUse/Usage.md)

## 四套完整资源

每套均含角色模型、贴图、骨架、蒙皮权重、物理数据、舞蹈、口型、表情、镜头、Tevy Arena 舞台、音频和署名文件。点击曲名可查看加载说明。时长取自对齐后的 WAV，包含片头静音。匹配数只统计实际出现非零变化的轨道，分母为动作使用的轨道数。

| 表演与加载说明 | 配套人物 | 骨骼匹配 | 表情匹配 | 从第 0 帧播放的音频 | 投稿 |
| --- | --- | ---: | ---: | --- | --- |
| [FREELY TOMORROW](LocalUse/Performances/FreelyTomorrow/README.md) | おやぶん式 1.23d Normal | [110/110](LocalUse/Performances/FreelyTomorrow/Tracks.json) | 17/17 | [有主唱 · 4分00秒](LocalUse/Performances/FreelyTomorrow/Music/FreelyTomorrow_Frame0.wav) | [署名](LocalUse/Performances/FreelyTomorrow/VideoCredits.txt) |
| [WAVEFILE 短版](LocalUse/Performances/WAVEFILE_Short/README.md) | あにまさ 2.3 | [53/53](LocalUse/Performances/WAVEFILE_Short/Tracks.json) | 10/10 | [有主唱 · 1分35秒](LocalUse/Performances/WAVEFILE_Short/Music/WAVEFILE_Short_Frame0.wav) | [署名](LocalUse/Performances/WAVEFILE_Short/VideoCredits.txt) |
| [Greenlights Serenade · 录音室编排](LocalUse/Performances/GreenlightsSerenade/README.md) | おやぶん式 1.23d Normal | [49/156](LocalUse/Performances/GreenlightsSerenade/Tracks.json) | 10/11 | [原调伴奏 · 4分06秒](LocalUse/Performances/GreenlightsSerenade/Music/GreenlightsSerenade_Inst_Frame0.wav) | [署名](LocalUse/Performances/GreenlightsSerenade/VideoCredits.txt) |
| [Greenlights Serenade · 现场编舞](LocalUse/Performances/GreenlightsSerenade_Live/README.md) | おやぶん式 1.23d Normal | [53/160](LocalUse/Performances/GreenlightsSerenade_Live/Tracks.json) | 10/11 | [伴奏含谢幕掌声 · 4分33秒](LocalUse/Performances/GreenlightsSerenade_Live/Music/GreenlightsSerenade_LiveDance_Frame0.wav) · [纯伴奏](LocalUse/Performances/GreenlightsSerenade_Live/Music/GreenlightsSerenade_LiveDance_Inst_Frame0.wav) | [署名](LocalUse/Performances/GreenlightsSerenade_Live/VideoCredits.txt) |

### 人物适配情况

- **FREELY TOMORROW** 的[动作作者](https://bowlroll.net/file/2573)使用おやぶん式 1.23a。本地是同系列 1.23d Normal。动作中实际使用的轨道全部同名，原配镜头保留到第 7600 帧。
- **WAVEFILE 短版** 适合先试播。全部 140 条骨骼轨道同名，其中 53 条有动作。片头静音长度依据[配套示例](https://github.com/mrdoob/three.js/blob/r171/examples/webgl_loader_mmd_audio.html)设置。
- **Greenlights Serenade 两版** 的 VMD 都记录了模型名前缀 `らぶ式ミクV4Xポニー`，20 字节字段在下一个日文字符中间截断。[なつき的动作包](https://nac.sakura.ne.jp/wp/)未附这份模型。本地两版各有 107 条活动骨骼轨道未匹配，包括单马尾、前发、发带和领带。五个元音都能匹配，表情缺「にこ」。原动作分别使用「にこ」和「にこり」，保留两条独立轨道。

文件和轨道已做离线核对。实际播放时仍需检查肩臂、发饰、布料、脚部接触和口型同步，尚未逐镜验收。

### 加载顺序与时间线

1. 在同一套目录中加载 `Character/` 里的 PMD 和 `Stage/TevyArena.pmx`，保持模型、贴图与 Toon 的相对路径。
2. 选中人物载入 `Motion.vmd`，其中包含身体、手指、IK、表情和口型。切到摄像机模式再载入 `Camera.vmd`。
3. 选择上表的一条 `*_Frame0.wav`，设为第 0 帧起播，按 30 fps 播放。音频已对齐，无需再次偏移。保留尾音与尾镜时，使用下表建议范围。

| 表演 | 建议播放帧 | 动作与镜头 | 音频对齐记录 |
| --- | ---: | --- | --- |
| FREELY TOMORROW | 0–7600 | [动作](LocalUse/Performances/FreelyTomorrow/Motion.vmd) · [原镜头](LocalUse/Performances/FreelyTomorrow/Camera.vmd) · [黎雨沫曦版](LocalUse/Performances/FreelyTomorrow/Camera_LiYuMoXi.vmd) | [片头补 3 帧，音乐约在第 7211 帧结束](LocalUse/Performances/FreelyTomorrow/Sync.json) |
| WAVEFILE 短版 | 0–2862 | [动作](LocalUse/Performances/WAVEFILE_Short/Motion.vmd) · [镜头](LocalUse/Performances/WAVEFILE_Short/Camera.vmd) | [片头补 160 帧](LocalUse/Performances/WAVEFILE_Short/Sync.json) |
| Greenlights Serenade · 录音室编排 | 0–7382 | [动作](LocalUse/Performances/GreenlightsSerenade/Motion.vmd) · [镜头](LocalUse/Performances/GreenlightsSerenade/Camera.vmd) | [从伴奏开头裁去 37 帧](LocalUse/Performances/GreenlightsSerenade/Sync.json) |
| Greenlights Serenade · 现场编舞 | 0–8250 | [动作](LocalUse/Performances/GreenlightsSerenade_Live/Motion.vmd) · [镜头](LocalUse/Performances/GreenlightsSerenade_Live/Camera.vmd) | [片头补 50 帧，按编舞调整段落，可选第 7359 帧加入掌声](LocalUse/Performances/GreenlightsSerenade_Live/Sync.json) |

两套 Greenlights Serenade 都使用 Omoi 的录音室原调伴奏，均无主唱。现场编舞版另有谢幕掌声，未使用演唱会录音。两套的动作、镜头和对齐 WAV 要成套使用。

### 每套目录里有什么

| 相对路径 | 文件内容 |
| --- | --- |
| `Character/*.pmd`、`Character/Skeleton/` | 角色网格和材质，`Bones.json` 记录骨架、IK 和表情顶点数，`SkinWeights.csv` 记录逐顶点蒙皮权重 |
| `Character/Physics/RigidBodies.json` | 单独导出的刚体和关节参数，供头发、服饰等物理模拟使用 |
| `Stage/` | Tevy Arena 的 PMX、GLB 和贴图 |
| `Motion.vmd`、`Camera.vmd` | 人物动作与摄像机关键帧 |
| `Music/`、`Sync.json` | 原始音源、对齐 WAV 与同步记录 |
| `Tracks.json`、`FrameIndex.csv` | 轨道匹配明细、逐帧关键帧数量 |
| `Set.json`、`README.md`、`VideoCredits.txt` | 文件路径与校验值、加载说明、可复制的视频署名 |

## 两套待补音频

下列目录已有模型、动作、镜头和舞台。按多平台非商用投稿的收录条件，仍缺合适的录音，未计入上面的四套。

| 曲目 | 骨骼匹配 | 表情匹配 | 未收录原因 |
| --- | ---: | ---: | --- |
| [39](LocalUse/Pending/39/Set.json) | 56/147 | 12/15 | [两个候选版本都只核实到 Niconico](LocalUse/Pending/39/Music/README.md) |
| [Hand in Hand](LocalUse/Pending/HandInHand/Set.json) | 53/175 | 11/15 | [尚未核实对应 2015 年录音的多平台投稿条件](LocalUse/Pending/HandInHand/Music/README.md) |

## 可跨平台非商用投稿的音乐

[离线试听 7 首曲目、8 个版本](LocalUse/Music/Play.html) · [音源许可和署名](LocalUse/Music/VideoAudio.csv) · [动作配乐状态](LocalUse/Music/Pairings.csv)

按库内[授权记录](LocalUse/Music/VideoAudio.csv)，仅收录允许个人非商用视频投稿且未限定平台，或明确覆盖至少两个平台的音源。**两版 Greenlights Serenade 目前只登记了 YouTube 和 Niconico，B 站的投稿范围未核实。** 音源条件仅适用于音乐，发布前还需分别核对人物、动作和镜头的使用条件。

公开发布时请按实际使用情况署名，并分别核对角色、模型、动作和镜头条款。

| 曲目 | 授权依据 | 用途 |
| --- | --- | --- |
| [FREELY TOMORROW](LocalUse/Performances/FreelyTomorrow/Music/README.md) | [Mitchie M 个人视频投稿条件](https://ssl.form-mailer.jp/fms/f58084e3215162) | 蔵人P 单人版，含原始起点与对齐版 |
| [WAVEFILE 短版](LocalUse/Performances/WAVEFILE_Short/Music) | [ラマーズP](https://piapro.jp/t/T2Ol) 标注限非营利用途 | 有对应动作、镜头及已补静音的 WAV |
| [Greenlights Serenade · 官方原调伴奏](LocalUse/Performances/GreenlightsSerenade/Music/README.md) | [Omoi 第 21 号伴奏包](https://goo.gl/1127jk) | 原调 Inst，无主唱，按要求在 Niconico 登记创作树或在 YouTube 注明来源 |
| [Greenlights Serenade · 现场编舞配伴奏](LocalUse/Performances/GreenlightsSerenade_Live/Music/README.md) | [Omoi 第 21 号伴奏包](https://goo.gl/1127jk) · [Joseph SARDIN 掌声](https://bigsoundbank.com/applause-600-people-s0021.html) | 同一首伴奏，按现场编舞延长过门和尾奏，无现场录音、无主唱，另附 CC0 掌声 |
| [Snow Magic of Visions、夜が明けるまで、電脳乙女](LocalUse/Music/Tomozo) | [友蔵保管庫](https://tomozo-music.net/vocaloid/) 允许视频使用及加工 | 独立歌曲，建议署名 |
| [Electrodoodle](Open/Music/Electrodoodle) | [Kevin MacLeod](https://incompetech.com/music/royalty-free/index.html?isrc=USUAN1200079) · [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) | 器乐曲，需署名、保留许可链接、说明改动 |

[FREELY TOMORROW 配布记录](LocalUse/Sources/FreelyTomorrow/README.md) · [SAUGU 人物动作](LocalUse/Performances/FreelyTomorrow/Motion_SAUGU.vmd)与[黎雨沫曦镜头](LocalUse/Performances/FreelyTomorrow/Camera_LiYuMoXi.vmd)已配对。需准标准骨骼，人物映射、音频起点及构图见[适配说明](LocalUse/Performances/FreelyTomorrow/README.md#saugu-动捕与黎雨沫曦镜头)。蔵人P 原配保留为默认套件。

## 开放许可素材

| 入口 | 内容 | 使用条件 |
| --- | --- | --- |
| [Tevy Arena](Open/Stages/TevyArena) | 约 16 × 10 米大舞台，46,122 个三角面，10 盏灯可调方向 | [tevy](https://tevy.dev/models/concert-stage) · CC0 |
| [Grab3D Concert](Open/Stages/Grab3DConcert) | 约 6 × 4 米小舞台，71,332 个三角面，含话筒、灯架和音箱 | [Grab3D](https://grab3d.com/models/buildings/concert-stage/) · CC0 |
| [Gene 动作索引](Open/Animations/Gene/Index.csv) | 40 份原始表情、姿态及动作 VMD，非初音专用 | [名古屋工业大学](https://github.com/mmdagent-ex/gene/tree/c7eace43dffaccff6ad0597433ef85fa57c91e03) · CC BY 4.0，见[署名和边界](Open/Attribution.md) |
| [Electrodoodle](Open/Music/Electrodoodle) | Kevin MacLeod 的电子器乐曲，约 2 分 46 秒，无初音人声 | [作者页](https://incompetech.com/music/royalty-free/index.html?isrc=USUAN1200079) · CC BY 4.0，保留[署名](Open/Music/Electrodoodle/Credit.txt) |

两座舞台均有 GLB 原件和 PMX 2.0 转换版。PMX 按每米 10 个 MMD 单位换算，台面为 Y = 0。保留同级 `Textures` 目录，PMX 使用基础色贴图。法线、金属度、粗糙度和发光效果以原始 GLB 为准。每套三张 2048 × 2048 贴图。[转换记录](Open/Stages/README.md)

## 原始 VMD 关键帧统计 · 30 fps

| 表演 | 骨骼帧 | 表情帧 | 镜头帧 | 骨骼关键帧 | 表情关键帧 | 镜头关键帧 | 音频状态 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| [FREELY TOMORROW](LocalUse/Performances/FreelyTomorrow) | 0–7300 | 0–7272 | 0–7600 | 21,888 | 4,117 | 221 | 有，原投稿版 |
| [WAVEFILE 短版](LocalUse/Performances/WAVEFILE_Short) | 0–2809 | 0–2804 | 0–2816 | 14,160 | 1,279 | 70 | 有，短版 |
| [39](LocalUse/Pending/39) | 0–6530 | 0–6455 | 0–6530 | 132,363 | 3,130 | 188 | [已排除单平台版本](LocalUse/Pending/39/Music/README.md) |
| [Hand in Hand](LocalUse/Pending/HandInHand) | 0–9300 | 0–9061 | 0–9301 | 243,019 | 4,821 | 187 | [多平台许可未确认](LocalUse/Pending/HandInHand/Music/README.md) |
| [Greenlights Serenade](LocalUse/Performances/GreenlightsSerenade) | 0–7325 | 0–7335 | 0–7350 | 236,105 | 4,705 | 240 | [原调纯伴奏](LocalUse/Performances/GreenlightsSerenade/Music/README.md) |
| [Greenlights Serenade 现场版](LocalUse/Performances/GreenlightsSerenade_Live) | 0–8080 | 0–8090 | 0–8250 | 236,714 | 4,761 | 245 | [伴奏剪辑，另附谢幕掌声](LocalUse/Performances/GreenlightsSerenade_Live/Music/README.md) |

每套包含完整的原始 VMD、镜头和说明。`FrameIndex.csv` 逐帧列出各通道关键帧数量，0 表示这一帧没有新关键帧。帧间仍由 VMD 原有插值控制，未把动作重采样为逐帧烘焙数据。`Tracks.json` 包含原始帧范围及与本地骨架的名称比对。

《39》《Hand in Hand》和两版《Greenlights Serenade》使用[なつき发布的动作](https://nac.sakura.ne.jp/wp/)，原目标为らぶ式初音。四套本地人物均为おやぶん式 1.23d Normal。

## 人物、音乐和许可

- [おやぶん式 1.23d Normal](LocalUse/Performances/FreelyTomorrow/Character/OyabunMiku_123d_Normal.pmd) 包含 16,729 个顶点、26,323 个三角面、272 根骨骼、15 条 IK 链、59 个可用表情、126 个刚体和 120 个关节。[骨架](LocalUse/Performances/FreelyTomorrow/Character/Skeleton/Bones.json) · [蒙皮](LocalUse/Performances/FreelyTomorrow/Character/Skeleton/SkinWeights.csv) · [物理](LocalUse/Performances/FreelyTomorrow/Character/Physics/RigidBodies.json) · [模型原页](https://uu.getuploader.com/oyabun_no_souko/download/83) · [使用条件](LocalUse/Performances/FreelyTomorrow/Character/ReadMe/利用規約.txt)

- [あにまさ初音 Ver 2.3](LocalUse/Performances/WAVEFILE_Short/Character/miku_v2.pmd) 包含 12,354 个顶点、22,961 个三角面、17 个材质、140 根骨骼、7 条 IK 链和 30 个表情。[骨架](LocalUse/Performances/WAVEFILE_Short/Character/Skeleton/Bones.json) · [蒙皮](LocalUse/Performances/WAVEFILE_Short/Character/Skeleton/SkinWeights.csv) · [45 个刚体、27 个关节](LocalUse/Performances/WAVEFILE_Short/Character/Physics/RigidBodies.json)
- [11 个 KEITEL 摄影姿势](LocalUse/Poses/KEITEL/) 使用 VPD 格式。09、10 按作者要求关闭两侧脚部和脚尖 IK。
- [友蔵的 3 首独立 WAV](LocalUse/Music/Tomozo/) 允许在作品中加工使用，单独列出，不和其他歌的动作配对。
- [各包许可、原始出处与署名](LocalUse/Usage.md) · [Open 署名](Open/Attribution.md) · [角色权利方说明](https://piapro.net/intl/en_for_creators.html)。

[LocalUse](LocalUse/) 存放有独立使用条件的源素材，已从 Git 排除。公开视频时只分享成片，打包工程时排除该目录。[Open](Open/) 内按 CC0 或 CC BY 等各自许可使用，舞台许可不覆盖人物和音乐。

## 离线校验与引擎导入

在本目录执行 `python VerifySets.py` 可检查完整套件的文件、校验值、动作与镜头轨道、音频登记、起点、分段剪辑和谢幕音效。脚本还会直接读取 PMD，核对骨架清单中的表情名称、类型和顶点数。本次核对了 7 份骨架清单，共 355 条表情记录，包含各套件内的模型副本。

四套提供的是 MMD 源素材。引擎的 [MMD 导入工具](../../../../Tools/MmdMotion/README.md) 需要角色 PMX 和目标蒙皮模型。套内的 PMX 是舞台文件。原有 [Breath You](../Characters/BreathYou/) 和默认场景保持不变，未生成运行时动画。
