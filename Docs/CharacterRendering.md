# 角色场景与一帧渲染

## 打开莱万汀场景

在初音项目的内容浏览器里双击 `Scenes/Laevatein.map` 打开场景。也可在仓库根目录运行下面的命令。

模型、静态贴图和网格数据随仓库归档，二进制文件使用 Git LFS。克隆后运行 `git lfs install` 和 `git lfs pull`，再打开场景；只需运行场景时，可用 `git lfs pull --include="Projects/HatsuneMiku/Content/**"` 跳过 RDC 下载。原始捕获及哈希清单位于 `Captures/Endfield/20261207/`。

```powershell
.\Build\Bin\Dist\MikuEditorLauncher.exe --project Projects/HatsuneMiku/HatsuneMiku.project --map Scenes/Laevatein.map
```

`Capture view` 对应捕获时的观察角度，`Full body` 可以查看完整模型。人物主体是一个静态网格实体，包含 Skin、Eyes、Eyelashes、Clothing、Face、Weapon、Hair 等网格槽。描边、头发和衣料的附加绘制属于其子实体，会随主体移动。可以选择人物、切换视角、替换材质、Shader 和贴图，再保存、重开场景。视图矩阵、主光和局部灯光由当前相机及灯光组件提供，捕获坐标系的转换保留在项目适配代码中。

## 灰姑娘和菲斯

在初音项目中双击 `Scenes/Cinderella.map` 或 `Scenes/Feisi.map`，也可以在仓库根目录运行对应命令。

```powershell
.\Build\Bin\Dist\MikuEditorLauncher.exe --project Projects/HatsuneMiku/HatsuneMiku.project --map Scenes/Cinderella.map
.\Build\Bin\Dist\MikuEditorLauncher.exe --project Projects/HatsuneMiku/HatsuneMiku.project --map Scenes/Feisi.map
```

两张地图默认使用 `Capture view`，按原帧的 16∶9 构图取景。在视口切换到 `Full body` 查看脚底投影和水岸，切换到 `Portrait` 检查眼部、发丝和头饰。移动角色父实体时，眼部和特效随主体移动。水岸、装饰板和天空是独立实体。原帧的界面绘制已排除。

| 地图 | 角色与特效 | 舞台 | 不在相机画面中显示的子实体 |
| --- | --- | --- | --- |
| [Cinderella](../Projects/HatsuneMiku/Content/Scenes/Cinderella.map) | [灰姑娘与火焰](../Projects/HatsuneMiku/Content/Characters/Cinderella/MODEL-NOTICE.md) | [CinderellaStage](../Projects/HatsuneMiku/Content/Environments/CinderellaStage/MODEL-NOTICE.md) | `Reserve chains` 保留了原帧地面下的链条 |
| [Feisi](../Projects/HatsuneMiku/Content/Scenes/Feisi.map) | [菲斯与气泡](../Projects/HatsuneMiku/Content/Characters/Feisi/MODEL-NOTICE.md) | [FeisiStage](../Projects/HatsuneMiku/Content/Environments/FeisiStage/MODEL-NOTICE.md) | `Accessory case` 仅参与局部光投影 |

### 灰姑娘的手持麦克风

打开 `Scenes/Cinderella.map`，切换到 `Handheld close-up` 查看右手握持效果。`Body` 的子实体 `Handheld microphone` 使用 [Microphone-Skeletal.gltf](../Projects/HatsuneMiku/Content/Characters/Cinderella/Microphone/Microphone-Skeletal.gltf)。所有顶点绑定到 `hand_r`，通过 **Follow parent pose** 跟随主体动画。舞蹈场景使用 [左手绑定版](../Projects/HatsuneMiku/Content/Characters/Cinderella/Microphone/Microphone-Left-Skeletal.gltf)，制作流程见 [MMD 动作导入](../Tools/MmdMotion/README.md)。要恢复原武器，隐藏 `Handheld microphone`，再显示 `Hand sword`。

[独立模型](../Projects/HatsuneMiku/Content/Characters/Cinderella/Microphone/Microphone.gltf)的原点在握心，沿本地 +Y 指向网头。独立模型和左右手绑定版共用 [8 个材质](../Projects/HatsuneMiku/Content/Characters/Cinderella/Microphone/Materials/)、角色的 [Gilding.hlsl](../Projects/HatsuneMiku/Content/Characters/Cinderella/Shaders/Gilding.hlsl) 和 `Surface_HighlightMatCap.dds`。引擎用 sRGB 格式的 `BaseColor.dds`，glTF 预览用 `BaseColor.png`。法线贴图只影响编织网。`SurfaceMasks.png` 的红、绿、蓝通道分别控制金属度、粗糙度和发光遮罩。

用 Blender 5.2 打开 [Microphone.blend](../Projects/HatsuneMiku/SourceAssets/Characters/Cinderella/Microphone.blend) 编辑握柄、金饰、网头和尾盖。保留根对象、材质名与打包贴图，保存后可在仓库根目录运行以下命令，重新导出独立网格、左右手绑定网格、贴图和材质。绑定版会读取灰姑娘的骨架、`Cinderella-Skeletal.gltf` 和 `Capture.anim` 计算握持位置。

```powershell
blender -b --python-exit-code 1 -P Projects/HatsuneMiku/SourceAssets/Characters/Cinderella/export_microphone.py
```

### 灰姑娘的地面投影

灰姑娘的展示和舞蹈场景用 `Moonlight` 生成 4096 × 4096 的方向光阴影图。角色移动时，投影区域随投影物的包围盒调整。光源方向固定在世界空间，所以在正面镜头里影子落在身后偏右，转到侧面或绕到背后时屏幕方向会变化。

[沙滩材质](../Projects/HatsuneMiku/Content/Environments/CinderellaStage/Materials/StageFloor.mat) 的 `DiskSine` 控制光源角半径的正弦值。[软阴影采样](../Source/MikuEngine/Shaders/Lighting/DiskShadow.hlsli) 先用 17 个位置搜索遮挡物，再根据遮挡物到接收面的深度差计算半影，用 32 次比较采样过滤。鞋跟接触处边缘较清晰，远离地面的头发和裙摆投影更软。

材质的 `renderState.receivesShadowMaps` 默认为 `true`，与 `castsDirectionalShadow` 分开控制。灰姑娘的脸、眼睛、头发、刘海和对应描边关闭阴影图接收，保留原有面部着色。检查时同时查看脚下、远端发梢投影及转头近景。禁止接收阴影图也会屏蔽其他物体通过阴影图投到这些材质上的阴影。

### 调整材质和灯光

- glTF 的每个分段通过材质索引选择槽位。槽内的 `extras.mikuMaterial` 使用相对模型的 URI，例如 `Materials/Hair.mat`。未指定外部材质的标准 glTF 由导入器根据 PBR 数据创建内嵌材质。
- [灰姑娘的头发材质](../Projects/HatsuneMiku/Content/Characters/Cinderella/Materials/Hair.mat) 用 `shader` 指定 HLSL，`parameters` 绑定 DDS 和可调参数，`renderState` 设置深度、模板和混合。`.mat` 中的资源路径均相对项目的 Content 目录。指定外部材质后，引擎读取该文件的贴图参数和渲染状态，glTF 保留原有 PBR 信息供其他工具预览。
- [公共表面函数](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/)处理灯光、反射和阴影。灰姑娘和菲斯各自的 `Shaders/Generated/` 保存按网格槽翻译的着色器。用 [材质程序索引](CharacterMaterialPrograms.md) 从槽名查原帧事件、程序和绑定。主光优先选当前视图的方向阴影灯。没有方向阴影时，按颜色亮度、强度和漫反射权重选择方向光。
- [NightStage](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/) 负责舞台。反射方向通过地图的 `worldEnvironment.worldToReference` 转到环境立方体贴图的坐标系。两张地图使用原始抓帧的 Z 向上基底。使用引擎坐标系制作的环境贴图可保留默认单位矩阵。
- `Night environment` 所用的 [ContactShadows.hlsl](../Source/MikuEngine/Shaders/Lighting/ContactShadows/ContactShadows.hlsl) 在 `ShadingMask` 阶段按当前视图深度计算接触遮蔽，`ContactRadius` 控制采样半径。人物轮廓由 [几何描边](CharacterMaterialPrograms.md#人物几何描边) 绘制，线宽、视深和顶点方向由各槽的原始材质及网格提供。曝光、Bloom、远景景深和 TAA 在 `Post Process Volume` 调整。地图保留相机姿态和视场角，抖动由引擎的 TAA 生成。

### 复用到其他模型与舞台

在 **Details → Mesh** 中展开网格组件，打开 **Mesh Sections**。按分段编号和槽名找到目标行。右侧显示当前材质。展开后可在 **Preview** 中查看该分段的绘制结果，在 **Shader** 中更换程序，在 **Shader parameters** 中编辑数值和缓冲区，在 **Textures** 中编辑当前 Shader 声明并使用的贴图参数。同一组件中引用同一槽的多个分段共用材质和可见性，预览仍按分段显示。

- 拖入 `.mat` 会替换该槽的整套材质，清除该槽之前的 Shader、参数和染色覆盖，保留可见性。恢复默认材质可重新使用网格指定的材质。
- 只拖入表面 `.hlsl` 时，切换程序会清空该槽的贴图和数值参数覆盖，保留染色与可见性。新程序与材质原程序不同时，使用新程序自己的参数默认值。
- 这些编辑保存在当前组件的 `slotOverrides` 中。希望多个模型共用修改时，编辑它们引用的同一份 `.mat` 并重新导入。

| 调整对象 | 数据来源与用法 |
| --- | --- |
| 面部与眼睛 | `HeadOrigin`、`HeadForwardLocal` 和 `HeadSideLocal` 定义头部局部坐标。方向遮罩控制明暗交界，`IrisTint` 设置虹膜色调。眼睛反射和闪点使用独立半透明网格槽。 |
| 头发与衣料 | `HairHeightRange` 以米为单位给出发束局部高度范围，`TipDissolve` 控制发梢消隐。材质通过 `@vertexAttribute` 读取附加顶点输入。描边由单独的槽执行顶点变形，沿用主体的投影。 |
| 局部光与高光 | 在聚光灯的 `Light response` 中选择 `Portrait spot` 或 `Local`，材质分别使用 `SpotRadianceScale` 或 `LocalRadianceScale`。位置、朝向、能量、衰减和投影取自灯光组件。旋转方向光或移动聚光灯可以检查皮肤、衣料和发丝上的光照变化。 |
| 皮肤与阴影 | `ScatteringMasks`、`IrradianceTint` 和 `RimTint` 分别控制分区、间接光与边缘色。面部和虹膜的阴影在头部局部坐标中使用 24 个锚点采样当前阴影图。 |
| 浅水与火焰 | [SurfaceView.hlsli](../Source/MikuEngine/Shaders/Lighting/SurfaceView.hlsli) 从不透明深度计算视线上两表面的距离。水面按局部法线方向计算水深，`ShoreDepth` 控制起泡深度。粒子使用 `IntersectionFade` 软化与场景的交界。两者均以米为单位。 |
| 火光散射 | [FireVolume.hlsl](../Projects/HatsuneMiku/Content/Characters/Cinderella/Shaders/FireVolume.hlsl) 在球体背面界定的范围内读取场景深度和法线，用发光粒子自身的位置、颜色、`Radius` 和 `FalloffExponent` 求衰减。场景点光源独立照亮物体。 |

角色主体和眼部叠层使用带蒙皮的 `*-Skeletal.gltf`，保留原帧的 UV、材质和着色器输入。眼部叠层通过 **Follow parent pose** 同步。菲斯默认播放 `Idle.anim`。灰姑娘的 `Body` 通过 `Showcase.anim` 一同驱动身体、浮空刀和锁链，`Hand sword` 同步播放独立的 `ShowcaseSword.anim`。对照原帧时将主体切换为 `Capture.anim`，手持剑切换为 `CaptureSword.anim`。

客户端模型与原舞台的区别见[角色资源接入](../Tools/CharacterResources/README.md)。项目 HLSL 近似重建原帧的光照与混合。水波和热扰动随 `GetViewUniforms().worldTimeSeconds` 推进，运动速度和相位由单帧估计。运行时资源均在项目 `Content/` 内，无需 RDC 或参考图。

### 对照抓帧中的像素着色器

按网格槽追踪同一批几何的多次绘制。两份抓帧中，所选角色与舞台事件分别使用了 94 和 85 个不同的像素着色器。用 RenderDoc 读取 DXIL、着色器反射信息和每次绘制的常量缓冲，再用 `dxil-spirv` 和 `spirv-cross --hlsl --shader-model 66` 生成中间 HLSL。寄存器编号需要与当前事件的资源绑定一起看。同一份程序可用于不同材质，贴图、参数和输出目标随绘制变化。角色材质中保留了原程序的运算顺序及部分中间变量名。视图、灯光、阴影、坐标变换和材质参数通过引擎接口提供。

| 来源绘制 | 项目接入 |
| --- | --- |
| 灰姑娘 10240、菲斯 9068 | [Face.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/Face.hlsl) 把主光投到头部前向和右向，按左右方向镜像第二套 UV，合并方向遮罩的 R、G 通道求阴影边界。 |
| 灰姑娘 10169、10317，菲斯 9005、9154 | [灰姑娘长发](../Projects/HatsuneMiku/Content/Characters/Cinderella/Shaders/Generated/Hair.hlsl)与[菲斯长发](../Projects/HatsuneMiku/Content/Characters/Feisi/Shaders/Generated/Hair.hlsl) 按材质设置条纹频率和各向异性高光。灰姑娘长发用第三套 UV 的纵坐标、覆盖图绿通道和五阶抖动控制发梢消隐。深度、颜色和投影复用同一裁剪入口。 |
| 灰姑娘 10961、10979、11114、11171 | [HairGlow.hlsl](../Projects/HatsuneMiku/Content/Characters/Cinderella/Shaders/HairGlow.hlsl) 处理发束边界、扰动和深度淡出。[FlameSheet.hlsl](../Projects/HatsuneMiku/Content/Characters/Cinderella/Shaders/FlameSheet.hlsl) 读取图集帧、实例色、侵蚀和流动噪声。 |
| 灰姑娘 10639、10641、10750，菲斯 9471、9473、9582 | [CloudRibbons.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/CloudRibbons.hlsl) 对云纹分层滚动采样，使用渐变图透明度和随距离衰减的雾透射率。`PhaseSeconds` 控制相位，播放时间来自当前世界。 |
| 灰姑娘 4610、菲斯 4174 | [Shore.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/Shore.hlsl) 在平铺后绕纹理中心旋转 UV，按视角、表面法线与两层动态噪声计算细砂闪点。 |

在 `Night environment` 中选择 **Contact shadows**，引擎会启用 [ContactLighting.hlsl](../Source/MikuEngine/Shaders/Lighting/ContactShadows/ContactLighting.hlsl)。它声明灯光组件的附加参数，读取当前视图的深度与方向光，Alpha 输出短距离接触阴影的可见度，RGB 保持为零。局部灯从 `GetSceneLight` 读取，按组件的响应模式进入 [PortraitLocal](../Source/MikuEngine/Shaders/Lighting/Portrait/PortraitLocal.hlsli) 或 [PortraitSpot](../Source/MikuEngine/Shaders/Lighting/Portrait/PortraitSpot.hlsli)。两张地图各有两盏方向光和两盏聚光灯，灰姑娘另有三盏点光源。

点光源和聚光灯的 `softSourceRadius` 以米为单位。`sourceTangent` 是组件空间的发光轴，随实体旋转。聚光灯把它投影到垂直于照射方向的平面上，再归一化。传入零向量或平行向量时沿用默认投影方向。阴影深度和材质受光使用同一根轴。光源长度通过 `sourceLength` 编辑，材质不需要另存投影朝向、光源长度和软半径。角色专用的距离压缩在灯光的附加参数中配置。

相机 `infiniteFarPlane` 对应编辑器的 **Infinite far plane**。默认关闭，透视投影开启后使用近裁剪距离除以视距作为反向深度。相机仍保存有效的 `farClip` 供切回有限视距或正交视图时使用。场景里的远处网格可以正常写深度。需要固定在背景上的传统天空仍可使用 `isSky`。

#### 采样、时序重建与后处理

- 纹理槽分别核对过滤、寻址和 mip 偏移。原帧的部分各向异性采样器使用 4 倍过滤和 −1.469643 的 mip 偏移。[MaterialSampling.hlsli](../Projects/HatsuneMiku/Content/Shaders/Common/Surface/MaterialSampling.hlsli) 按当前渲染与输出宽度计算 `log2(renderWidth / displayWidth) - 0.3`。保留未偏移、显式 LOD 和显式梯度采样各自的语义。
- 两张地图在 `Post Process Volume` 中设置 `temporalAA.renderScale = 4/9`。4K 输出时有效渲染区为 1707 × 960。引擎使用 41 个抖动相位、五点重建和独立的 R8 历史权重。切换视图清空历史，未启用降分辨率时沿用原有的 TAA 路径。
- 降分辨率渲染时，有运动的网格先经 [速度扩张和遮挡校正](CharacterMaterialPrograms.md#运动时的描边) 重投影。`TemporalAA::RejectShading` 检查邻域颜色与历史是否一致，`TemporalAA::SpatialAA` 计算边缘方向及亚像素偏移，`TemporalAA::Upscale` 在显示网格做五点重建。原帧中的运动与导入网格的差别见[描边在 4K 重建中的变化](CharacterMaterialPrograms.md#描边在-4k-重建中的变化)。
- [PortraitFilm](../Projects/HatsuneMiku/Content/Shaders/PostProcess/PortraitFilm/PortraitFilm.hlsl) 通过 `@convolutionBloom` 和 `@localExposure` 请求引擎的卷积泛光及局部曝光 Pass，最后用 PQ 编码和调色 LUT 合成。频谱、调色表和舞台立方体由项目加载，历史颜色和深度由当前视图产生。

启用 `@localExposure true` 的后处理材质可提供 `float2 LocalExposurePSMain(VertexOutput Input) : SV_Target0`。第一通道输出 log₂ 亮度，第二通道由材质定义，两个通道共用后续模糊。入口收到降采样后的场景色，可取当前视图的法线缓冲。未提供入口时引擎使用默认单通道亮度。PortraitFilm 用第二通道记录特定表面的覆盖率，影响高光对比度。
- 单帧无法重建此前的动画与完整运动历史。当前时序重建用邻域深度检查处理遮挡变化，尚未接入逐物体速度和原引擎的全套历史判定。水面反射也缺少原帧的跨帧追踪。

glTF 的 `TEXCOORD_2` 及后续 UV 集作为命名顶点属性导入。通过 `// @vertexAttribute("TEXCOORD_2")` 标注 `float2` 输入即可按需读取，未提供对应 UV 的网格使用声明的默认值。

### 阴影与材质槽

`Character key` 组件的 `direction` 控制光照方向。正交投影的朝向与光照有夹角，`shadowProjection.referenceDirection` 保留两者的相对方向。主光旋转时，投影随之旋转。主光在同一张图集中保留头部、身体和附件的独立正交投影。各槽的 `CastBias` 分别给出深度偏移和斜率项。方向光的 `Shadow transition` 模式提供计算阴影软硬过渡的方向，未指定时使用投影灯自身的方向。

`GetViewUniforms().rasterViewport` 保存当前绘制的像素原点和宽高。阴影图集内的每个方向光分区或局部光面都有自己的矩形。需要按分区计算噪声时，用 `SV_Position.xy - rasterViewport.xy` 得到局部坐标。屏幕采样继续使用 `viewportSize`。

方向光投影可按材质单独设置覆盖和剔除。`opaqueDirectionalShadow: true` 保留顶点变换与深度偏移，只用光栅化深度，跳过颜色材质的透明度和溶解裁剪。未设置时沿用阴影入口。`directionalShadowDoubleSided` 默认继承材质及灯光的双面选项，显式指定时优先于两者。这些选项只影响已有投影资格的方向光绘制，不改变局部光、相机和自定义深度的覆盖。

在 `.mat` 的 `renderState` 下，`castsDirectionalShadow` 和 `castsLocalShadow` 分别控制方向光和局部光投影。两项默认开启，仍受网格组件的 `castsShadow` 与透明材质深度入口限制。描边和刘海透射层关闭两项，避免在同一位置再次写入未经偏移的深度。灰姑娘头冠只参与局部光投影。链条、漂浮道具和手持物的 `DirectionalReception` 控制它们接收主角阴影的程度。

网格的 `shadowOnly`（编辑器 **Shadow only**）让可见实体保留投影，跳过相机绘制与视口拾取。静态和骨骼网格均可用，仍需开启投影。菲斯地图中的配件箱使用该选项，两个材质槽都关闭方向光投射。

聚光组件的 `shadowBorderTexels`（**Shadow border**）指定阴影图每边预留的纹素数，默认为零。投影矩阵的 XY 缩放再乘以 `1 - 2 * shadowBorderTexels / resolution`，灯光照明锥角保持不变。两张地图的主聚光各预留 4 个纹素，分辨率分别为 1024 和 256。

方向光的 `shadowProjection.regions` 为每个分区指定层号 `layer`、网格局部中心 `center`、米制投影范围 `size`、平面旋转角 `rollDegrees` 和图集矩形 `viewport`。层号 1 到 31 各用一次，矩形不能重叠。网格槽的 `directionalShadowLayer` 选择投射层，`directionalShadowMask` 按位选择接收层。没有独立分区的层共用默认投影。运行时按实例变换合并同层范围，灯光方向决定投影朝向。角色大幅旋转或骨骼越出预设范围时需复查边界。

### 自定义深度与模板

在 `.mat` 的 `renderState.customDepth` 中可指定 `priority`、`doubleSided`、`depthCompare`、`depthWrite` 和 `stencil`。引擎按优先级从小到大绘制，使用独立的 D32S8 附件。可选的 `void CustomDepthPSMain(VertexOutput Input)` 负责该阶段的裁剪。未提供入口时，有覆盖函数的材质复用深度裁剪，其余只写几何深度与模板。

两张地图依次绘制面部、头发和头饰，分别以 128、64、32 为模板参考值和写掩码。材质从 `scenePass.customDepthTextureIndex` 和 `scenePass.customStencilTextureIndex` 读取深度与模板。模板使用 `Texture2D<uint2>` 的绿色通道。未分配资源时两个索引均为 `0xffffffffu`。普通场景深度仍单独用于脸部边界和深度丢弃测试。

### 透明表面渲染

将 `.mat` 的 `alphaMode` 设为 `"BLEND"`，在 `renderState` 中按需开启以下布尔选项。它们默认关闭。渲染器按当前视图的可见网格调度 [RenderGraph Pass](Architecture.md#透明表面效果)。

| 开关 | 材质接口与示例 |
| --- | --- |
| `sampleSceneColor` | 在 `PSMain` 中通过 `scenePass.sceneColorTextureIndex` 读取较低排序优先级已绘制的背景。同一优先级共享一张快照。需要折射的物体应排在被折射的透明物体之后。 |
| `screenSpaceReflections` | `true` 保留短距离追踪，`DepthNormalsPSMain` 返回 `ReflectionSurface(Input, WorldNormal)`。`"hierarchical"` 启用分层追踪，返回 `HierarchicalReflectionSurface(WorldNormal, Roughness, DeviceDepth)`。两者都从 `scenePass.sceneReflectionTextureIndex` 读取未预乘的 RGB 与 Alpha 置信度。[Water.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/Water.hlsl) 在两次绘制中写入相同的波峰深度，按置信度混合反射与场景探针。 |
| `reflectTranslucency` | 在请求屏幕反射的透明材质中开启，默认关闭。所有接收面共享当前视图的反射颜色。开启后会额外绘制已启用的屏幕雾和独立透明物体，包括景深后透明层。依赖场景色、反射或接触的透明绘制，以及写深度、模板的绘制不会进入该副本。 |
| `surfaceContact` | 复用上面的表面输出。通过 `scenePass.surfaceContactTextureIndex` 采样到可见不透明边缘的估计距离，范围为 0 到 1 米。用 `ContactWidth` 和 `ContactFoam` 调节岸边泡沫的宽度与强度。 |
| `distortion` | 独立的扰动槽输出 `DistortionVector(Input, UVOffset, Coverage)`。普通透明层合成后，[HeatHaze.hlsl](../Projects/HatsuneMiku/Content/Characters/Cinderella/Shaders/HeatHaze.hlsl) 对背景做深度受限的热扰动。 |
| `prepassPriority` | 深度预通道按升序稳定排序。同优先级保留原有的绘制顺序。 |
| `isolatedLayer`、`layerPriority` | 在光照视图按优先级绘制到独立颜色和深度模板。该组不与扭曲、景深后透明、SSR、表面接触和场景色快照混用。 |
| `isolatedLayer`、`layerStencilMask` | 颜色层按模板掩码分组，非零时要求主模板至少命中一位。含 `@gbuffer Layer` 和 `GBufferPSMain` 且参加深度预处理的材质另写 GBuffer。刘海透射层与刘海使用同一个 Shader，透射层关闭 `depthPrepass`，只参与颜色合成。 |
| `beforeFog` | 混合材质可在高度雾前读取较早的场景色、反射与深度，并用 `depthWrite` 提交表面深度。与 `distortion`、`isolatedLayer`、`afterDepthOfField` 互斥。 |
| `afterDepthOfField` | 在远景景深之后、泛光和调色之前绘制发光发束、火焰与气泡。仅适用于混合材质，与 `distortion` 互斥。排序优先级在各自阶段内生效。显式使用 `@blend` 会重置导入的透明状态。 |

在世界环境组件上可独立选择两种行为，旧地图默认关闭。原始事件和对应 shader 见[独立透明层与热扰动](CharacterMaterialPrograms.md#独立透明层与热扰动)。

- **Separate translucency**（`separateTranslucency`）把景深后材质绘制到单独的半精度目标，Alpha 存储剩余透过率。默认混合会随之切换，显式混合因子优先。普通透明材质需要把 Alpha 设为 Zero、OneMinusSrcAlpha，纯加色可保留透过率。HDR 场景的中间颜色与景深均保留半精度，最终合成时按场景颜色格式写出。
- **Additive distortion**（`additiveDistortion`）逐分量累加正负位移，点采样偏移后的场景颜色。由材质按目标位置深度计算可见性。默认路径继续使用加权位移、深度检查与线性采样。

使用可选纹理前先检查索引是否为 `0xffffffffu`。反射和接触距离都依赖当前视图的不透明深度，无法还原画外或被遮挡的细节。可在近景和全身机位间切换检查轮廓。

两张地图都使用 `ContactShadows` 光照模型。后处理体积分别引用 [CinderellaPortraitFilm.mat](../Projects/HatsuneMiku/Content/Materials/PostProcess/CinderellaPortraitFilm.mat) 和 [FeisiPortraitFilm.mat](../Projects/HatsuneMiku/Content/Materials/PostProcess/FeisiPortraitFilm.mat)，共用 [PortraitFilm.hlsl](../Projects/HatsuneMiku/Content/Shaders/PostProcess/PortraitFilm/PortraitFilm.hlsl) 显示变换。通过 `ExposureScale` 设置曝光，用 `SoftFocus` 和 `FocusRadius` 调整柔焦，用 `BloomCutoff` 抑制暗部泛光。阴影、中间调和高光可独立调色。

### 粒子发射器

两张地图共用[引擎的 GPU 粒子路径](Architecture.md#gpu-粒子)。灰姑娘有 7 个发射器、755 个粒子，菲斯有 4 个发射器、519 个粒子，均为裁剪前容量。启用 **Preserve particle order** 后，发射器以单个透明层排序，层内保持源实例顺序。需要逐粒穿插排序时保持默认关闭。

从 Outliner 选中下表中的实体，打开 **Details → Instances**。在 **Emission and motion** 中调节数量、运动和生命周期，在 **Local transform** 中移动单个发射点。切换到 **Mesh**，在网格组件的 **Mesh Sections** 中展开使用 **Sprite** 槽的分段，在 **Textures → SpriteAtlas** 中选择图集，在 **Shader parameters** 中调节图集行列数、亮度和柔边。粒子不拦截视口拾取。

| 实体 | 使用的数据和行为 |
| --- | --- |
| 灰姑娘的 `Flame plumes`、`Flame wisps` | 从原帧的局部 UV 与图集 UV 还原 18 张主火焰和 22 张小火焰的中心、尺寸与图集格。两组均使用 8×8 图集，分别按每秒 23 帧和 28 帧播放并插值。 |
| 灰姑娘的 `Ember halos`、`Rising sparks` | 8 个光晕、109 颗火星分别从顶点输出还原初始位置和颜色，每个源实例生成一个粒子。 |
| 菲斯的 `Floating bubbles` | 3 个实例使用原始图集矩形、颜色和极低的 Alpha 值。通过 [BubbleSheet.hlsl](../Projects/HatsuneMiku/Content/Characters/Feisi/Shaders/BubbleSheet.hlsl) 在景深后混合。 |
| 两座舞台的 `Drifting frames`、`Firefly dust`、`Golden fragments` | 天空 B、E、F 三层使用 [SkySprite.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/SkySprite.hlsl)。每个实例保留原位置、大小、朝向、颜色、V 轴方向与消隐值。B、F 为定向面片，E 面向相机。其余天空层沿用捕获几何。 |

单帧无法确定原工程的发射曲线、速度或播放帧率。这些运动参数是近似值。对应的静态槽通过地图的 `slotOverrides` 隐藏。要检查原始几何，先隐藏相应发射器实体，再打开原角色特效或天空网格中对应槽的可见性。

#### 复用方式

将 [ParticleSprite.gltf](../Projects/HatsuneMiku/Content/Effects/ParticleSprite.gltf) 加入场景，选择 **Add → Particle Emitter**。该网格为中心对齐的 1 米 XY 面片，[ParticleSprite.mat](../Projects/HatsuneMiku/Content/Effects/Materials/ParticleSprite.mat) 使用加法混合。给 [AtlasSprite.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Particles/AtlasSprite.hlsl) 的 `SpriteAtlas` 选择贴图。`AtlasGrid` 按列、行填写，单图保留 `[1, 1]`。将 `FramesPerSecond` 设为 0 可停在各实例的 `FirstFrame`。灰度形状贴图可将 `RedChannelMask` 设为 1。

- 每个显式网格实例对应一个发射点。没有实例时使用局部原点。每处粒子数除以寿命就是平均每秒生成量。单组件总量上限为 16,384。发射范围、初速度和加速度在组件局部空间计算，位置单位为米。淡入和淡出使用寿命比例。
- 开启 `faceCamera` 时，各视图分别计算朝向，保留发射点的局部 Z 轴旋转和缩放，关闭投影。关闭此选项可直接使用三维网格。多个粒子共用同一份网格与材质。只有同一透明排序优先级全为可交换的加法混合时，才会合并连续可见的透明实例。
- 地图的 `components.particleEmitter` 只保存配置。运行时按世界时间、种子与代次计算循环粒子，世代交替时更新随机值。**Playback rate** 设为 0 时固定采样 **Start time (s)**。保存和重开会从配置的时间重新播放。
- 自定义表面 Shader 可声明 `// @instanceData` 后接 `float4 ParticleState = float4(0, 0, 1, 0);`。四个分量依次为存活秒数、归一化年龄、淡入淡出系数和本次生命周期的随机值。运动由引擎更新，颜色与透明度由材质决定。其他自定义实例参数会从发射点继承。

### 复查原机位

在启动命令后追加 `--width 3840 --height 2160 --frames 32 --capture` 和输出 PNG 路径。限定帧数时默认每步为 1/60 秒。可在正数 `--frames` 下指定 `--fixed-fps 45` 或 `--fixed-fps 33.75`，让离线验证独立控制动画步长和采样序号。交互视窗仍按实际时间推进。用 [CompareFrames.py](../Tools/GraphicsCapture/CompareFrames.py) 与各自叠加 UI 前的原帧比较，保持原分辨率和方向。下表记录 RTX 4080 上 8 位 RGB 各通道的平均绝对误差。动态版的粒子位置和动画相位会影响单帧误差。验证保存和重开时应在相同帧数下比较两次引擎输出。

| 角色 | D3D12 原帧 | 首次迁移 | 材质与光照调整后 | CPU 粒子 | GPU 粒子与第二轮材质调整 | 透明表面、材质与调色 | 对照 DXIL 调整后 | 着色器直译、采样器与时序重建后 | 投影、特效和舞台更新后 | 分区投影、自定义深度与水岸 | 局部曝光、聚光、材质相位与珍珠 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 灰姑娘 | 29916 | 11.91 | 9.84 | 9.93 | 9.33 | 8.57 | 7.88 | 3.97 | 2.52 | 2.40 | 2.37 |
| 菲斯 | 54913 | 9.36 | 7.59 | 7.61 | 7.10 | 6.52 | 6.12 | 2.84 | 2.23 | 2.11 | 1.99 |

局部曝光、聚光、材质相位与珍珠这一轮保持时序重建设置不变。整帧误差从 2.4046、2.1057 降至 2.3714、1.9869。灰姑娘裙摆材质采样点从 6.835 降到 5.923，菲斯左侧长发区域从 6.398 降到 5.368。分别关闭菲斯配件箱的投影、曝光覆盖率和聚光边界，整图误差依次回到 2.0307、2.0340 和 1.9926。

头部矩形区域的误差分别从 4.809、4.825 降至 4.785、4.610。单独统计脸部材质采样点时，灰姑娘从 4.728 升到 4.811，菲斯从 3.881 升到 4.066。单独检查面部投影偏置时，菲斯恢复偏置前的整帧误差为 1.9894，恢复后上升约 0.00046。保留与原始投影顶点程序一致的深度偏置。

菲斯项链以 144 个珍珠材质采样点单独核验。只替换珍珠程序和材质后，采样点误差从 27.660 降为 10.988，项链和周围颈部区域从 6.599 降为 4.958。对照页选择菲斯后可用「项链修改前」和「放大项链」检查球面法线、亮斑和轮廓。

验证副本与正式项目的 4K 输出逐字节一致。副本另测了转动主光、禁用主光投影、关闭主聚光、移动角色、切换近景和改变裙装的深度偏移。完整记录位于本机 `Build/Evidence/CharacterMigration/FilmMatch/Verification.json`，打开同目录的 `Compare.html` 可查看原帧、上一版及差异图。

分区投影、自定义深度与水岸一轮的记录见 `Build/Evidence/CharacterMigration/PartitionPass/Verification.json`。灰姑娘和菲斯整图 RGB8 平均绝对误差分别从 2.5226、2.2331 降至 2.4046、2.1057。像素最大通道误差的第 95 百分位分别从 17、12 降至 16、10。左侧远处水岸的矩形区域从 7.74、7.46 降至 2.51、2.44。头部区域变化较小，灰姑娘从 4.821 降至 4.809，菲斯从 4.814 升至 4.825。菲斯的另一处海面选区从 0.811 升至 0.820。

单独替换粒子路径、保持原材质时，4K 第 32 帧与 CPU 版的单通道最大差值分别为 3 和 0。此前一轮加入透明表面效果后，再对照 DXIL 调整材质、灯光和舞台。每像素三个通道中最大绝对误差的第 95 百分位分别从 47 降为 41、从 28 降为 26。

加入透明表面效果前，使用相同材质在 1920 × 1080 下比较两种粒子路径，开启 `--profile`，对 24 次视图采样取平均值。灰姑娘的 RenderGraph 缓冲上传量从每视图 237,283 字节降至 25,844 字节，菲斯从 163,884 字节降至 13,912 字节。统计量包含整个视图的缓冲上传。本次测试中两种路径的 GPU 耗时接近。

### 头发描边与透射复查

本机打开 `Build/Evidence/CharacterMigration/Layer/Compare.html` 可以切换两名角色的原帧、前一版和当前版本。三者使用相同机位和 3840×2160 输出，排除 UI。引擎图取第 32 帧。原帧对应的绘制和资源见[材质程序记录](CharacterMaterialPrograms.md#刘海透射与分层合成)。

| RGB8 平均绝对误差 | 灰姑娘，前一版 → 当前 | 菲斯，前一版 → 当前 |
| --- | ---: | ---: |
| 头发描边覆盖区 | 17.610 → 16.848 | 16.146 → 15.772 |
| 刘海描边覆盖区 | 13.971 → 13.501 | 15.821 → 15.565 |
| 刘海透射覆盖区 | 4.747 → 3.806 | 5.873 → 4.578 |
| 头部矩形 | 4.497 → 4.093 | 4.310 → 4.060 |
| 躯干矩形 | 5.537 → 5.356 | 4.427 → 4.453 |
| 全图 | 2.299 → 2.188 | 1.938 → 1.920 |

描边覆盖区取原帧对应绘制前后的 GBuffer B 变化，透射覆盖区取刘海第二次绘制前后的 RGB 变化。以像素中心把有效视口的掩码映射到 4K。其余选区用原有评测矩形。细线仍有断续，菲斯躯干误差略增。另在诊断副本对齐采样序号和投影，只验证单帧覆盖及合成，不用它替代上表的显示结果。

## 渲染职责

`World` 通过持久关卡访问组件，通过 `AssetManager` 查找当前世界的网格、纹理与 Shader。[World::SyncScene](../Source/MikuEngine/Source/Engine/World/World.cpp) 将组件和资产变化同步到渲染代理。`SceneRenderer` 根据代理和视图声明 RenderGraph 的资源与 Pass，RenderGraph 通过 RHI 记录命令，DX12 后端实现资源、管线及提交。

```mermaid
flowchart LR
    World[World / ECS] --> Scene[Scene / PrimitiveSceneProxy]
    Editor[编辑器视口] --> View[SceneView]
    Scene --> Renderer[SceneRenderer]
    View --> Renderer
    Renderer --> Graph[RenderGraph]
    Graph --> RHI[RenderBackend / RHI]
    RHI --> DX12[Direct3D12RenderBackend]
```

`@pass ShadingMask` 的屏幕程序可在头部声明 `// @surfaceMask true`。HDR 视图在深度预通道启用 RGBA8 的第二个颜色目标，材质用 `out float4 SurfaceMask : SV_Target1` 写入，阴影遮罩程序通过 `scenePass.surfaceMaskTextureIndex` 按像素读取。仅背景光需要该目标时用 RG8。项目约定前两个通道仍保留覆盖率与抑制量，后两个通道由配套表面及阴影程序解释。

材质可以检查 `GetViewUniforms().hasScreenFog`，让雾前表面延迟到屏幕阶段一次计算。没有该入口的场景保留材质雾。雾后透明材质仍需自行处理透射和散射。

需要半分辨率对齐的背景光程序可在头部声明 `// @alignLightWrapMask true`。只在视图宽或高为奇数时绘制到向上取偶数的遮罩纹理，复制末列或末行的像素填满边界。着色器以该纹理的实际宽高归一化坐标，同时将采样限制在有效视图的像素中心内。未声明该选项时，遮罩尺寸仍等于视图尺寸。

需要同时读取未补齐深度的程序可以改用 `// @alignLightWrapMask pixelOffsets`。只在补齐时，`LightWrap::PadCoverage` 输出 RGBA8，RG 保留原遮罩的前两个通道，BA 保存被复制像素在对应 2×2 区域内的横、纵偏移。半分辨率程序对遮罩做一次点采样，再用 `2 * uint2(SV_Position.xy) + uint2(sample.ba)` 读取同一像素的深度。偶数尺寸直接按相同 UV 点采样，不解码偏移。`true` 仍完整复制原通道。

一帧入口是 `Source/MikuEngine/Source/Rendering/Renderer/SceneRenderer.cpp`。场景绘制阶段在 `Passes/`，后处理链在 `Passes/PostProcess/`，网格批次、绘制列表与命令在 `Mesh/`。

下表将角色视图中常见的 GPU 事件对应到 C++ 入口。完整顺序、可选分支和后处理子步骤见[混合渲染管线](Architecture.md#混合渲染管线)。

| GPU 事件 | C++ 入口 | 职责 |
| --- | --- | --- |
| `PrePass`、`Velocity` | `RenderPrePass`、`RenderVelocity` | 写深度、法线与表面标记，按需计算运动矢量。 |
| `SingleLayerWaterDepthPrepass` | `RenderTranslucencyDepth` | 单独写入水面法线和深度。 |
| `BasePass`、`SkyPass` | `RenderBasePass`、`RenderSkyPass` | 不透明和遮罩几何写五张 GBuffer，天空写场景色。 |
| `AmbientOcclusion`、`ScreenSpaceLighting` | `RenderScreenSpaceLighting` | 计算环境遮蔽和接触光照。 |
| `ShadowDepths`、`CustomDepth` | `RenderShadowDepths`、`RenderCustomDepth` | 生成反向 Z 阴影图集和独立深度模板。 |
| `LocalLights`、`ShadowProjection`、`DirectLighting` | `RenderDeferredLighting`、`RenderShadowProjection` | 按需计算角色点光，投影方向光阴影，再计算舞台光照和角色聚光。 |
| `CartoonOutline` | `RenderForwardOpaque` | 先将角色描边画入主场景。 |
| `CartoonBasePass`、`CartoonComposite` | `RenderCartoonBasePass` | 在独立深度模板上处理主光与刘海透射，再等深合成到主场景。 |
| `DeferredReflectionsAndSkyLighting`、`ForwardOpaque` | `RenderDeferredReflectionsAndSkyLighting`、`RenderForwardOpaque` | 先叠加探针反射和珍珠材质的天空漫反射，再画剩余前向几何。纯前向路径在角色层之前画不透明物体。 |
| `EditorPrimitives` | `RenderEditorPrimitives` | 按视图请求绘制编辑辅助网格。 |
| `SingleLayerWater::ScreenSpaceReflections`、`Translucency::ContactDistance` | `RenderScreenSpaceReflections`、`RenderSurfaceContact` | 从已着色场景和接收面计算反射及接触距离。 |
| `SingleLayerWater::Composite`、`Fog`、`Translucency(Standard)` | `RenderTranslucency`、`RenderFog` | 绘制水面并刷新采样深度，再合成雾和常规透明物体。 |
| `Distortion::Apply`、`DepthOfField::Recombine`、`LightWrap::Composite` | `RenderDistortion`、`AddFarDepthOfFieldPasses`、`AddLightWrapPasses` | 先对背景应用热扰动和可选景深，再计算发缘背景光。 |
| `ComposeSeparateTranslucency` | `ComposeSeparateTranslucency` | 将独立前景合入处理好的背景。 |
| `ScreenSpaceOutline`、`TemporalAA`、`Tonemap`、`FXAA` 等 | `RenderPostProcessing` | 组织描边、抗锯齿、泛光、色调映射与后处理材质。 |
| `ResolveSceneColor` 或 `SelectionOutline` | `ResolveSceneColor` | 将最终颜色写入显示纹理。选中轮廓不参与曝光和时域历史。 |

主视口先调用 `World::SyncScene` 同步图元、灯光和环境，再用 `World::BuildViewFamily` 按相机位置计算后处理，并把结果和后处理材质绑定保存到每个视图中。`Renderer::ExecuteViewFamily` 为每个视图创建一份 `SceneRenderer` 和 `RenderGraph`。渲染器持有该视图的场景纹理、绘制列表和阴影投影，各阶段显式接收图引用。延后执行的绘制回调按值持有所需数据。提交结束后，`OnFrameSubmitted` 将结果交给 `SceneViewState`，跨帧历史由视图状态保存。

选中 **Studio environment**，在 **Lighting model** 中选择 `Studio`。`components.worldEnvironment` 保存模型名、光照分辨率、场景颜色格式、清屏颜色和参数覆盖。`StudioLighting.hlsl` 通过 `@lightParameters` 引用 [LightParameters.hlsli](../Source/MikuEngine/Shaders/Lighting/Studio/LightParameters.hlsli)，逐灯参数随灯光组件存入地图。

莱万汀的 **Post Process Volume** 对全图生效。`components.postProcessVolume.settings` 保存曝光、景深、描边、Bloom 和 FXAA。`postProcessMaterials` 引用 [DisplayTransform.mat](../Projects/HatsuneMiku/Content/Materials/PostProcess/DisplayTransform.mat)，由它指定显示变换程序及参数。该材质在 `ReplacingTonemapper` 阶段接管内置色调映射，调色 LUT 由 GPU 生成。网格和后处理复用 `ShaderBindings`，各入口只登记 DXC 反射中用到的材质资源。

`Character key` 的方向光组件持有 `castsShadow`、`shadowProjection`、偏移与强度。角色的主光遮罩沿用单个主方向光的 PCSS 采样，按 `shadowPriority` 选择有效的投影方向光，相同优先级按场景顺序选择。`Character key` 的优先级为 1，主光辐照度由颜色和灯光强度共同决定。原遮罩始终按全强度输出，故迁移后的 `shadowStrength` 为 1。其它方向光仍可参与标准 Lit 和 Toon 材质的阴影。每盏点光或聚光可独立开启投影，角色材质通过 `GetCharacterLight` 采样当前阴影图并衰减局部光。

背景由 `Environments/StudioBackdrop`、`StudioEffects` 和 `StudioFloor` 中的场景实体组成，使用原背景网格、立方体贴图及 HLSL 资产。网格沿 ECS、代理、批次路径提交，背景没有独立的 `RenderBackground` 阶段。`isSky` 网格使用远深度，跳过阴影图，也不扩大编辑器的整场景取景范围。BasePass 不声明背景专用 Shader 句柄。编辑器资产预览的环境绘制仍由独立的预览环境服务提供。

## 角色 Shader 阅读索引

从材质的 `.hlsl` 开始读。文件开头是该材质的参数，`PSMain` 是颜色绘制入口。`.hlsli` 是通过 `#include` 复用的 HLSL 文本头文件。项目沿用现有扩展名和入口，函数、结构体与布尔变量参考 UE 的 `PascalCase`、`F` 和 `b` 命名习惯。材质、纹理和公式名称按当前实现的用途命名。截帧无法恢复原工程的变量名。

| 想看什么 | 从这里开始 | 继续读 |
| --- | --- | --- |
| 后发层、发丝方向和多层高光 | [HairLayerBack.hlsl](../Projects/HatsuneMiku/Content/Characters/LaevateinLayers/Shaders/HairLayerBack.hlsl) | [HairShading.hlsli](../Projects/HatsuneMiku/Content/Shaders/Common/Character/HairShading.hlsli) 的 `ShadeHair`、`GetStrandHighlight`、`EvaluateHairKeyLight` |
| 刘海覆盖、颜色和深度 | [HairLayerFront.hlsl](../Projects/HatsuneMiku/Content/Characters/LaevateinLayers/Shaders/HairLayerFront.hlsl) | `DepthNormalsPSMain` 采样覆盖图，颜色入口调用 [ShadeOutline](../Projects/HatsuneMiku/Content/Characters/LaevateinLayers/Shaders/CharacterOutline.hlsli) |
| 皮肤和脸部阴影 | [Skin.hlsl](../Projects/HatsuneMiku/Content/Characters/Laevatein/Shaders/Skin.hlsl)、[Face.hlsl](../Projects/HatsuneMiku/Content/Characters/Laevatein/Shaders/Face.hlsl) | `EvaluateFaceShadow` 按头部空间的光照方向读取距离场，[SkinShading.hlsli](../Projects/HatsuneMiku/Content/Characters/Laevatein/Shaders/SkinShading.hlsli) 负责肤色和高光 |
| 虹膜视差、眼球高光和睫毛 | [Eyes.hlsl](../Projects/HatsuneMiku/Content/Characters/Laevatein/Shaders/Eyes.hlsl)、[Eyelashes.hlsl](../Projects/HatsuneMiku/Content/Characters/Laevatein/Shaders/Eyelashes.hlsl) | [EyeShading.hlsli](../Projects/HatsuneMiku/Content/Characters/Laevatein/Shaders/EyeShading.hlsli) 负责头部方向与光照 |
| 布料发光、金属、环境反射 | [Clothing.hlsl](../Projects/HatsuneMiku/Content/Characters/Laevatein/Shaders/Clothing.hlsl)、[MetalFittings.hlsl](../Projects/HatsuneMiku/Content/Characters/Laevatein/Shaders/MetalFittings.hlsl) | [SurfaceShading.hlsli](../Projects/HatsuneMiku/Content/Characters/Laevatein/Shaders/SurfaceShading.hlsli) 的 `ShadeSurface` 和 `GetEnvironmentLighting` |
| 点光、聚光、线光、边缘光 | [CharacterLighting.hlsli](../Projects/HatsuneMiku/Content/Shaders/Common/Character/CharacterLighting.hlsli) | [CharacterDiffuse.hlsli](../Projects/HatsuneMiku/Content/Shaders/Common/Character/CharacterDiffuse.hlsli) 的 `EvaluateLocalLighting` |
| 主光遮罩和半分辨率遮挡 | [CharacterShadows.hlsl](../Source/MikuEngine/Shaders/Lighting/Studio/CharacterShadows.hlsl)、[StudioLighting.hlsl](../Source/MikuEngine/Shaders/Lighting/Studio/StudioLighting.hlsl) | [CharacterShadow.hlsli](../Source/MikuEngine/Shaders/Lighting/Studio/CharacterShadow.hlsli) 和 [StudioSceneTextures.hlsli](../Source/MikuEngine/Shaders/Lighting/Studio/StudioSceneTextures.hlsli) |
| 泛光、暗角、调色和显示编码 | [DisplayTransform.hlsl](../Projects/HatsuneMiku/Content/Shaders/PostProcess/DisplayTransform/DisplayTransform.hlsl) | [StudioGrade.hlsli](../Projects/HatsuneMiku/Content/Shaders/PostProcess/DisplayTransform/StudioGrade.hlsli) 负责 LUT 的生成和采样 |

## 跨模型使用表面材质

打开 `Scenes/BreathYou.map`，选中初音，在 **Mesh Sections** 中找到 **Hair** 槽。静态和骨骼版本都引用 [初音的 Hair.mat](../Projects/HatsuneMiku/Content/Characters/BreathYou/Materials/Hair.mat)，它通过 [Toon.hlsl](../Projects/HatsuneMiku/Content/Characters/BreathYou/Shaders/Toon.hlsl) 读取头发的色阶图与球面贴图。要试用莱万汀的着色方式，可把资源拖到该行或视口中命中的头发上。

| 拖入资源 | 生效范围 | 地图记录 |
| --- | --- | --- |
| [莱万汀的 Hair.mat](../Projects/HatsuneMiku/Content/Characters/Laevatein/Materials/Hair.mat) | 同时使用该材质的 Shader、贴图、数值和深度模板状态。跨模型复用前需核对 UV 和顶点输入。 | `slotOverrides.Hair.materialAsset` |
| [莱万汀的 Hair.hlsl](../Projects/HatsuneMiku/Content/Characters/Laevatein/Shaders/Hair.hlsl) | 只切换表面程序，保留当前材质的深度、模板、混合与单双面设置。需要为新程序指定头发底色图、控制图及高光贴图。 | `slotOverrides.Hair.shaderAsset` |

展开 **Shader parameters** 后，可在 **Hair highlights** 调整主高光偏移、锐度和强度，在 **Strands** 调整发丝缩放和偏移。这些覆盖写入 `slotOverrides.Hair.shaderParameters`。在 Shader 文件顶部可用 `@blend` 选择标准绘制方式，或用 `@twoSided` 指定单双面。实际结果见 **Pass state**。

材质入口接收 [VertexOutput](../Source/MikuEngine/Shaders/MeshSurface.hlsli)。[网格顶点阶段](../Source/MikuEngine/Shaders/LocalVertexFactory.hlsli) 将导入和蒙皮后的数据变换到世界空间。约定如下。

| 材质字段 | glTF 输入 | 缺失时的行为 |
| --- | --- | --- |
| `Input.worldPosition` | `POSITION` | 必需 |
| `Input.normal` | `NORMAL` | 按三角形生成面法线 |
| `Input.tangent` | `TANGENT` | 按三角形位置和 UV 生成，退化 UV 使用法线的稳定垂直方向。`w` 是副切线符号，镜像变换会翻转它 |
| `Input.uv`、`Input.uv1` | 底色 UV（通常为 `TEXCOORD_0`）、`TEXCOORD_1` | 首套缺失用零，第二套缺失复用首套 |
| `Input.color` | `COLOR_0` | 白色，RGB 颜色的透明度补 1 |
| `Input.instanceID` | 组件内实例的下标 | 普通网格为 0。用 `GetDrawTransform(Input)` 取得当前实例的变换 |

普通 Mesh 可以绘制同一批 Surface 程序。要做出对应外观，还要给目标网格匹配 UV、法线贴图、渐变图或脸部距离场。拖入描边程序不会创建外扩网格，也不会自动生成刘海的模板遮挡层。在 **World Environment** 组件中选择内置光照模型并调整其参数。在后处理体积的 **Post Process Materials** 中按顺序添加后处理材质。

[HairParameters.hlsli](../Projects/HatsuneMiku/Content/Shaders/Common/Character/HairParameters.hlsli) 与 [CharacterParameters.hlsli](../Projects/HatsuneMiku/Content/Shaders/Common/Character/CharacterParameters.hlsli) 是手写属性声明。普通 `.hlsli` 复用函数和结构体。编辑器按着色器各入口反射结果显示有效控件。修改槽位时只更新参数和资源绑定。改变声明或算法后，在对应入口上执行 **Reimport**。

接口参考 [Unity URP Lit 的顶点数据](https://github.com/Unity-Technologies/Graphics/blob/master/Packages/com.unity.render-pipelines.universal/Shaders/LitForwardPass.hlsl)、[Unity 材质属性](https://docs.unity3d.com/6000.0/Documentation/Manual/SL-Properties.html)、UE `LocalVertexFactory.ush` 的材质输入组装和 [UE 槽位](https://dev.epicgames.com/documentation/en-us/unreal-engine/creating-and-using-material-instances-in-unreal-engine)。当前项目延用 DXC、Bindless 和现有渲染后端。

## 命名网格输入

Surface HLSL 的顶层浮点声明可以指定数据来源。下面的 Shader 用红色表示组件数据，绿色表示实例数据，蓝色表示逐顶点权重。使用相同材质的模型可以显示不同颜色。

```hlsl
// @domain Surface
// @vertexAttribute("WindWeight")
float Weight = 0.0;

// @primitiveData
float HitStrength = 0.0; // @range(0, 1)

// @instanceData
float Phase = 0.5; // @range(0, 1)

float4 PSMain(VertexOutput Input) : SV_Target0
{
    return SurfaceOutput(float3(HitStrength, Phase, Input.Weight), 1);
}
```

| 声明 | 数据归属 | 修改位置 |
|---|---|---|
| `@vertexAttribute("WindWeight")` | glTF primitive 的 `_WindWeight`，按顶点插值 | 模型源文件。在资产查看器点 **Mesh info → Vertex attributes** 查看每种属性的类型和覆盖分段数 |
| `@primitiveData` | 整个 Mesh 组件，所有实例共用 | **Primitive data**，存入地图中的 `primitiveData` |
| `@instanceData` | 单个实例 | **Instances**，存入 `instances[i].customData` |
| 无来源标记 | 现有材质参数 | 在网格组件的 **Mesh Sections** 中展开目标分段，编辑 **Shader parameters** |

名称区分大小写。`@vertexAttribute` 省略括号时使用声明名。支持 `float` 到 `float4`，分别对应 glTF 的 `SCALAR` 到 `VEC4`。读取属性时去掉 glTF 自定义名称的第一个下划线。某个分段缺少属性或分量数不匹配时使用声明初值，未指定初值时为零。自定义流按原始数值传递，不自动推断坐标系或蒙皮语义。纹理和缓冲仍由材质绑定。

[莱万汀外扩层](../Projects/HatsuneMiku/Content/Characters/LaevateinLayers/Shaders/ShellAttributes.hlsli) 使用 `@vertexAttribute("ReferenceOffset", positionFromOffset)`。此模式把网格空间的 `float3` 偏移变换到世界空间，在顶点阶段加到当前顶点位置，再插值得到 `Input.ReferencePosition`。普通网格缺少该流时偏移为零。标准顶点固定为 72 字节。

离线导入时，[转换规则](../Captures/Endfield/20261207/Conversion/CharacterLayersPort.json) 用 `"operation": "positionDelta"` 把参考位置转换到网格空间，再减去对应顶点的 `POSITION`。转换由规则指定，普通自定义属性保留局部原值。外扩层的 [Materials](../Projects/HatsuneMiku/Content/Characters/LaevateinLayers/Materials/) 通过 `Characters/Laevatein/SourceData/` 引用与本体共用的贴图，独有贴图位于 `Characters/LaevateinLayers/SourceData/`。模型中的 URI 相对模型文件，材质与地图中的资源键相对项目内容目录。

莱万汀的后发层（EID 741）直接使用捕获中的 `_output1`，与发丝主体共用参考空间变换。这样两层在近景中也能保持相同深度，避免反投影误差引起闪烁。轮廓和前层仍使用各自的外扩位置。对应事件见[第 6532 帧的说明](../Captures/Endfield/20261207/README.md)。

单选模型后在 **Details → Instances** 中增加、复制或移除实例。下拉框每次选中一份，**Local transform** 和 **Instance data** 只修改这一份。实例变换相对组件，空列表默认绘制一个原点实例。实例共享 Shader 绑定和骨骼姿势。相同绕序的连续不透明实例按分段合并绘制，镜像绕序变化时拆分，透明实例按深度单独排序。可用 **Reset** 移除某项覆盖。组件数据和实例数据独立于材质槽的参数。切换 Shader 后，只有与新输入同名同类型的组件和实例字段参与绑定。

只有顶点属性会分配插值语义，通过 `Input` 读取。物体和实例字段按声明名读取。像素阶段通过绘制记录和 `Input.instanceID` 寻址，只有这两类数据的材质可复用标准顶点程序。顶点插值容量由目标平台的编译器检查。跨槽位共享字段时应保持同名字段的类型、默认值、范围与颜色标记一致，检查器会标出冲突。修改组件数值无需重编 Shader。可参考 [Dissolve.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Dissolve.hlsl)。

## 资产和实时输入

- 模型的 `extras.mikuMaterial` 指向独立材质。材质的 `parameters` 通过名称绑定静态贴图、光照中心和头部基向量，`renderState` 指定深度、模板、透明排序与混合。DDS 保留原压缩格式与 mip，附加数据在离线转换时映射为命名属性。打光中心、接触阴影中心和头部基向量使用网格局部坐标，随组件变换。各入口只登记实际读取的资源。
- `components.worldEnvironment.worldToReference` 用列主序存储世界到棚景的仿射变换。CPU 用双精度求逆，在视图中发布正反两套单精度矩阵。未指定时采用单位矩阵。`StudioView.hlsli` 用当前视图计算相机、投影和主光阴影变换。`StudioSceneTextures.hlsli` 读取当前帧深度、法线、光照、遮罩、场景色、Bloom 和调色表。写深度时读取预通道快照，避免读写同一附件。
- `StudioLights.hlsli` 按方向光组件的 `Directional role` 选择角色主光和环境光。没有指定用途时，首个方向光同时提供方向和强度。局部光使用 `SceneLight` 和同索引的 `LightParameters`。灯光参数与投影开关保存在灯光组件。网格的 `occlusionCapsules` 保存局部端点、半径、范围和强度。渲染器按可见网格及其实例变换端点，按最大轴缩放半径。光照程序累加各胶囊的对数可见性。`OcclusionVisibility.dds` 是 256×1 的可见性系数表，和后处理的调色表用途不同。
- 灯光的 `shadowProjection.localToClip` 在灯光局部空间定义。角色主光挂在莱万汀下，移动父级会同时更新灯光和投影。PCSS 用图集的宽高分别计算采样步长，并把采样点限制在当前灯的区域内。方向光的 `shadowFilterRadius` 以纹素为单位，默认 `filterScale` 为 `[1, 1]`，莱万汀在地图里指定 `[1, 0.5]` 以保持原先横向 4、纵向 2 个纹素的搜索半径。
- HDR、Bloom、FXAA、景深和显示变换沿 RenderGraph 执行。`SceneViewState` 为视口保管景深历史，切换场景、尺寸变化或失效时重新建立。莱万汀场景未开启 TAA。

## 共享裁剪

在 Surface 主文件中声明一个返回有符号覆盖值的函数。下面是 UV 水平裁剪的最小示例。

```hlsl
// @domain Surface
Texture2D BaseColorMap; // @srgb
float Cutoff = 0.5; // @range(0, 1)

float GetMaterialCoverage(VertexOutput input)
{
    float alpha = BaseColorMap.Sample(linearWrap, input.uv).a * draw.baseColorFactor.a;
    return min(input.uv.x - Cutoff, alpha - draw.alphaThreshold);
}

float4 PSMain(VertexOutput input) : SV_Target0
{
    float4 color = SampleSurface(input, BaseColorMap);
    return SurfaceOutput(color.rgb, color.a);
}
```

像素入口会先初始化网格数据，再执行 `clip(GetMaterialCoverage(input))`。零保留，负数丢弃。可使用 UV、插值属性、材质贴图、物体和实例数据。投影使用灯光视图，避免依赖相机屏幕坐标、当前帧颜色或尚未写完的深度图。

声明 `GetMaterialCoverage` 后，需在其中写明各阶段共享的裁剪条件，包含需要的 Alpha 测试。未声明该函数且缺少专用深度或阴影入口时，默认入口可使用 `BaseColorMap` 的 Alpha。已有的 `DepthNormalsPSMain`、`ShadowDepthPSMain` 可以保留各自的额外处理。单独写在 `PSMain` 里的 `clip` 只影响颜色阶段。透明材质要主动参与投影仍须提供专用阴影入口。

## 材质法线预通道

模型法线贴图按 UV 保存表面凹凸方向。预通道读取它，按材质的解码与切线基变换得到世界法线，再把结果写到当前视图的 `SceneNormals`。描边和屏幕空间光照按屏幕像素读取后者；它不是额外下载的模型贴图。`SceneNormals` 使用 RGBA16F，避免先量化到 8 位再转换到源八面体编码造成误差。

独立表面 HLSL 可在同一个文件顶层提供可选入口 `float4 DepthNormalsPSMain(VertexOutput input, bool frontFace : SV_IsFrontFace) : SV_Target0`，通常返回 `float4(worldNormal * 0.5 + 0.5, 1)`。入口复用 `PSMain` 的参数布局、槽位参数和 Bindless 纹理，不需要新增描述文件或为每个 Shader 修改 C++。没有该入口的旧 Shader 继续使用默认的网格法线。此入口应只读取材质资源、顶点和视图数据，不能采样正在写入的 `SceneNormals` 或深度附件。Alpha 的 0 表示未覆盖，正常表面返回 1；项目适配代码可在大于等于 1 的范围保存附加数据，内置描边只按覆盖标记判断轮廓。

法线贴图和切线基的计算见 [CharacterNormals.hlsli](../Projects/HatsuneMiku/Content/Shaders/Common/Character/CharacterNormals.hlsli)。主头发与刘海前层分别使用自己的覆盖贴图裁剪。材质的 `renderState.prepass` 可单独指定 `normalWrite`、`depthCompare`、`depthWrite` 和模板状态。预通道、主颜色和阴影共用同一份材质声明。

项目的源适配将原法线缓冲的两位分类标记存成 Alpha 的 1～4，读取时恢复到原来的 0、1/3、2/3、1；衣料附加效果会读取这个标记。对于光照累积使用的线性采样，先分别编码四个 texel，再进行插值，与原来的量化八面体法线图一致。原截帧中供描边读取的另一个法线资源只是完整复制，逐字节核对相同，因此这里直接复用当前法线数据。

## 莱万汀的眼部、投影和后处理

在 `Scenes/Laevatein.map` 中选择 `Capture view` 可以检查第 6532 帧的原机位。以下设置来自该场景。

- `Eye shadows` 挂在角色下，使用独立资产 `LaevateinLayers/EyeShadows.gltf`。EID 727 和 730 各有 36 个顶点、32 个三角形。顶点由该帧的着色器输出经 `ClipToWorld.json` 还原。两层使用模板参考值 4、20 和读取掩码 20，分别以纹理 86545、86563 乘色。可用材质的 `Strength` 和 `ShadowTint` 调整强度与颜色。
- 表面 HLSL 可定义 `void ShadowDepthPSMain(VertexOutput input)`，复用表面材质参数绘制阴影。没有这个入口的透明材质仍跳过投影。EID 768 的衣料按 EID 342 的透明度抖动规则投影，颜色通道保留透明混合。该入口在 [TranslucentClothing.hlsl](../Projects/HatsuneMiku/Content/Characters/Laevatein/Shaders/TranslucentClothing.hlsl)。`shadowProjection` 中的 `twoSidedCasters` 和 `casterDepthBias` 只控制阴影图光栅化，本场景按 D16 阴影图设置为双面和 −8。
- 原机位在 `.map` 中使用零投影偏移，未启用 `temporalAA`，保留单帧 FXAA。显示变换的五点采样权重取自 [DisplayTransform.mat](../Projects/HatsuneMiku/Content/Materials/PostProcess/DisplayTransform.mat) 中的 `parameters.DisplayNeighborWeight`。当前值为 0.125，归一化后中心权重为 2/3，上下左右各为 1/12。光照累积直接使用全屏 UV，分辨率由场景的 `lightingDownsample` 控制。
- `farDepthOfField.stabilizePackedHistory` 只影响远景景深。在 R11G11B10F 历史尚未建立时，从邻域约束范围的偏暗侧初始化，减少平坦区域因低精度量化而持续偏亮的现象。景深只使用本视口生成的历史。
- 显示变换读取的资源 63981 具有 `ColorTarget | ShaderRead` 标记。该帧只记录了 EID 921 和 937 对它的读取，缺少生成过程。项目在 `ColorGradingPSMain` 中用 `StudioGrade.hlsli` 的曲线和 `StudioGradeWeights.hlsli` 的拟合系数近似原变换。GPU 在 32³ 个 LogC 色点上求值，写入 1024×32 的 RGBA16F 纹理。入口显式声明 `// @colorGrading static`，每个视口首次生成后复用，重新编译或重置视图时重建。显示变换通过 `scenePass.colorGradingTextureIndex` 采样。
- 显示变换使用 `GetViewUniforms().bloomIntensity`。地图把原来的独立混合权重 0.36604023 迁入体积的 `bloomIntensity`，设为 0 时关闭 Bloom。
- 离线标定只用颜色样本拟合 RGB 映射，不使用屏幕位置。需要重新标定时，安装 NumPy、SciPy 并运行 `py -3.12 Tools/GraphicsCapture/CalibrateColorGrade.py <参考色表.dds> <项目外输出目录>/StudioGradeWeights.hlsli`。渲染和构建均不依赖参考色表。6,410 个未参与拟合的颜色样本的平均 sRGB 误差为 0.664 / 255。

此前的原始截帧对比在 RTX 4080 上用 3840×2160 的原机位渲染 32 帧，参考为 Vulkan 捕获中叠加 UI 前的 EID 937 颜色输出 64011。以 `Tools/GraphicsCapture/CompareFrames.py --flip-reference-y` 校正参考图方向后比较 RGB。这组数据记录原始游戏对比。两组均使用实时生成的调色表和单帧 FXAA，对照组沿用原显示滤波参数并关闭景深历史初始化修正。表中为 8 位通道平均绝对误差，括号内为区域左上角坐标、宽和高。

| 区域 | 对照组 | 当时设置 |
| --- | ---: | ---: |
| 整帧 | 1.346 | 0.768 |
| 眼部 (1740, 590, 240, 60) | 5.738 | 5.070 |
| 头发及面部 (1590, 256, 560, 590) | 3.150 | 2.534 |
| 裙摆 (1415, 1820, 736, 340) | 1.661 | 1.450 |
| 腿部 (1570, 1960, 490, 200) | 1.739 | 1.524 |

## 来源和可复现导入

原始捕获、导出步骤及资源意义见[截帧资源说明](GraphicsCapture.md)。来源与权利说明见 [MODEL-NOTICE.md](../Projects/HatsuneMiku/Content/Characters/Laevatein/MODEL-NOTICE.md)。

- [Laevatein.map](../Projects/HatsuneMiku/Content/Scenes/Laevatein.map) 保存实体、相机、灯光、后处理体积、槽位覆盖和世界设置。编辑器保存此文件即可。项目中没有第二份场景设置。
- 模型的 `extras.mikuMaterial` 引用 `Materials/` 下的 `.mat`，材质文件保存默认值。实时纹理通过渲染器绑定。构建、打开和渲染场景无需 Python、RenderDoc 或截帧归档。
- [Conversion](../Captures/Endfield/20261207/Conversion/) 和同级 `Selections` 只供命令行工具读取，记录截帧事件与通道对应关系、坐标变换和源资源语义。相对引用从转换规则所在目录解析。导出包和绑定报告写到项目外。反射临时文件随分析结束而清理。

### 更新角色几何

使用 Python 3.12 和 NumPy。先按[离线工具用法](GraphicsCapture.md#离线工具用法)导出并打包主体网格，沿用该次的 `$exportDirectory`。另开终端时将它设为含 `MeshPackage.json` 的实际批次目录。在仓库根目录执行下列命令，沿用现有 glTF 的材质引用。该命令只更新角色网格和 glTF 用于预览的基础颜色纹理，保持已有 `.mat` 与场景文件不变。

```powershell
$project = 'Projects/HatsuneMiku/HatsuneMiku.project'
$rules = 'Captures/Endfield/20261207/Conversion'
$mesh = $exportDirectory
if (!$mesh -or !(Test-Path -LiteralPath "$mesh/MeshPackage.json")) { throw 'Set $exportDirectory to the packaged mesh directory' }
$tools = 'Build/Bin/Dist/Tools/RenderDocBread/replaylab/tools'
$work = 'Build/Evidence/Endfield/Conversion'
py -3.12 Tools/GraphicsCapture/InstallCapturedMesh.py $mesh $project --recipe "$rules/CharacterPort.json"
```

外扩层使用同一工具。将 `$mesh` 指向与 [CharacterLayersPort.json](../Captures/Endfield/20261207/Conversion/CharacterLayersPort.json) 同一来源的 CharacterLayers 导出目录，改用 `--recipe "$rules/CharacterLayersPort.json"`。规则直接记录 UV 和其他属性对应的输出名，几何更新复用现有 glTF 的材质引用。源捕获哈希不匹配时工具会停止写入。

### 离线查看绑定和法线

`PortSurfaceShader.py` 临时运行 SPIRV-Cross 和 DXC，按寄存器与空间提取指定绘制的输入，结束时只保留 `.port.json` 分析报告。`PortDepthNormals.py` 额外检查法线预通道使用的顶点属性，输出 `NormalPasses.json`。它们都不会改写项目里的材质、地图或着色器。

```powershell
py -3.12 Tools/GraphicsCapture/PortSurfaceShader.py $mesh 602 $project Skin `
  --tools $tools --output "$work/Skin" --recipe "$rules/CharacterPort.json"
```

手工维护材质时，在 `Shaders/` 声明输入并编写着色程序，在 `Materials/` 下的 `.mat` 中填写程序路径和默认值。场景中的局部调整随地图保存。

首次运行 `InstallCapturedMesh.py --reports` 时提供已编写的表面材质映射。报告的贴图路径使用相对模型的 URI。工具将其转换成相对 Content 的资源键，写入 `.mat`，再把材质引用写入 glTF。反射报告、旧编号绑定和标记为渲染附件的输入会被拒绝。

## 加载和性能

项目 HLSL 的 DXIL 缓存在项目 `Saved/ShaderCache/`，驱动图形管线缓存在引擎 `Saved/PipelineCache/`。前者按源码及编译设置失效，后者还按显卡、驱动、根签名和图形管线状态隔离。PSO 缓存损坏或被驱动拒绝时自动重建。D3D12 设备初始化时若已加载 RenderDoc，则跳过驱动 PSO 磁盘缓存的读写。这样可以避免抓帧时生成的驱动二进制影响普通运行。加载页显示实际导入、编译 / 缓存读取、管线创建、资源上传等阶段、资源数量及耗时。

用 `--profile` 观察视图提交时间、GPU 时间和参数上传量。先等程序编译和 PSO 缓存预热。录屏、PNG 读回和编码会影响整帧耗时，统计单个视图时应单独查看 `Scene view profile`。

## 验证

`SceneAssetTests` 覆盖第二 UV、深度/模板/混合状态、阴影投影、灯光形状 / 衰减 / 着色响应和 Bloom 参数保存 / 加载、撤销快照和无 GPU 世界发布。`RenderSmokeTests` 覆盖两种 HDR 颜色格式、多级 Bloom、后处理抗锯齿、最终输出 Alpha、实时阴影遮罩与降采样光照的参数更新、调整尺寸、返回 LDR 后的像素一致性，以及 PSO 磁盘缓存命中、状态区分和损坏重建，并检查 DX12 调试层。`Tests/CheckRenderingBoundaries.ps1` 检查编辑器、Renderer、RenderGraph 和 DX12 RHI 的依赖方向。

`py -3.12 Tests/GraphicsCaptureConversionTests.py` 检查分析输出与资产隔离、旧绑定拒绝、渲染附件拒绝和重导入保护。`EditorSceneDocumentTests` 可额外指定多资产地图，在项目副本中用活动相机绘制，保存后重开并逐字节比较 RGBA。没有活动相机时，测试按父子变换和场景取景标记计算包围盒。天空被遮挡时会额外在空场景里验证天空绘制。

做像素回归时应固定相机、窗口尺寸、帧数和后处理设置。用修改前的同引擎截图判断重构误差，与原始游戏画面的差异另行统计。
