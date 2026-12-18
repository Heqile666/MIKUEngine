# 菲斯的截帧资源

在 MIKUEngine 中打开 [Feisi.map](../../Scenes/Feisi.map) 查看完整场景。角色共用的表面 Shader 位于 [Portrait](../../Shaders/Surfaces/Portrait/)，气泡和珍珠的专用实现位于 [Shaders](Shaders/)。下表记录原帧的资源绑定，引擎实际使用的 DDS 和参数见 [Materials](Materials/) 目录下各个 `.mat` 文件的 `parameters`。

打开 [Feisi.gltf](Feisi.gltf) 查看静态角色。眼部叠层与气泡在 [FeisiEffects.gltf](FeisiEffects.gltf) 中。所有模型与背景共用坐标系，单位为米，Y 轴向上，原点在角色脚底附近。使用相同变换即可对齐。

| 模型 | 内容 | 分段 | 顶点 | 三角形 |
| --- | --- | ---: | ---: | ---: |
| [Feisi](Feisi.gltf) | 角色主体、服装、头发、头饰和项链 | 11 | 73,539 | 104,504 |
| [FeisiProps](FeisiProps.gltf) | 单独保留的配件箱与箱内配件 | 2 | 12,585 | 12,904 |
| [FeisiEffects](FeisiEffects.gltf) | 眼部透明层和气泡粒子 | 5 | 508 | 454 |

项链的 23 个面片由 [Pearls.hlsl](Shaders/Pearls.hlsl) 着色。第一套 UV 读取底色和透明度，第二套 UV 还原球面法线与边缘。保留两套 UV 才能正确显示高光。项链使用双面遮罩，深度和投影共用透明度裁切。

配件箱和箱内配件在本帧有独立绘制（EID 4057、4064），最终画面中不可见。[FeisiProps.gltf](FeisiProps.gltf) 单独保留了这两组网格和原始位置。箱体有 120 个无效切线，已按网格和 UV 重建。

聚光投影 EID 6636、6674 分别使用这两组网格。箱体在最终聚光阴影图中保留 785 个深度纹素，影响左侧长发。地图中的 `Accessory case` 开启 `shadowOnly`，不计入构图范围，两个材质槽只投射局部光阴影。

模型按材质分段，保留原 UV 组。原始顶点颜色包含遮罩，保存为自定义属性 `_CAPTURE_COLOR`。眼部、粒子和透明度使用近似预览材质。仅用于投影的几何和重复绘制未作为独立模型导出。

## 贴图与材质槽

本目录的 [Textures](Textures/) 下有 69 份 DDS 和 13 张 glTF 预览 PNG。PNG 与对应 DDS 使用相同的部位和用途名。带 `_RAsAlpha` 的 PNG 以红色通道作为透明度。两份目录都保留了共用的抖动噪声（570）和反射环境数组（2985321）。

表中列出本帧的绘制事件和相关材质使用的贴图。静态纹理的资源 ID 可在 [DDS 文件对照表](#dds-文件对照表) 中查找。常规预览材质只绑定底色或遮罩，未还原原游戏的全部光照、透明混合和动态效果。

### Feisi

| 材质槽 | EID | 预览贴图 | 其他静态纹理 ID |
| --- | ---: | --- | --- |
| Pearls | 3971 | [Pearls_BaseColor.png](Textures/Pearls_BaseColor.png) | 570 |
| Headdress | 3987 | [Headdress_BaseColor.png](Textures/Headdress_BaseColor.png) | 570、2605310、2637342、2992120、2992122、2992126、2992131、2992892 |
| FaceDetails | 4002 | [FaceDetails_BaseColor.png](Textures/FaceDetails_BaseColor.png) | 570、2576860、2990519、2990520、2992118 |
| Face | 4009 | [Face_BaseColor.png](Textures/Face_BaseColor.png) | 570、2991325、2992108、2992109、2992110、2992118 |
| Dress | 4025 | [Dress_BaseColor.png](Textures/Dress_BaseColor.png) | 570、2605310、2637342、2991296、2991309、2991311、2991326、2991359、2991436 |
| Skin | 4041 | [Skin_BaseColor.png](Textures/Skin_BaseColor.png) | 570、2637342、2991300、2991318、2991431、2991432 |
| Iris | 4079 | [Iris_BaseColor.png](Textures/Iris_BaseColor.png) | 570、2991415、2992118 |
| Stockings | 4133 | [SkirtShoes_BaseColor.png](Textures/SkirtShoes_BaseColor.png) | 570、2584746、2637342、2991315、2991355、2991401、2991419、2991435 |
| Hair | 4143 | [Hair_BaseColor.png](Textures/Hair_BaseColor.png) | 570、2583430、2583514、2991433、2992123、2992893、2992897、2992939 |
| Bangs | 4150 | [Hair_BaseColor.png](Textures/Hair_BaseColor.png) | 570、2583430、2583514、2991433、2992123、2992893、2992897、2992939 |
| SkirtShoes | 4160 | [SkirtShoes_BaseColor.png](Textures/SkirtShoes_BaseColor.png) | 570、2605310、2637342、2677187、2991315、2991355、2991356、2991419、2991435、2992105 |

### FeisiProps

| 材质槽 | EID | 预览贴图 | 其他静态纹理 ID |
| --- | ---: | --- | --- |
| Case | 4057 | [Case_BaseColor.png](Textures/Case_BaseColor.png) | 570、2564876、2581092、2605310、2677186、2992886、2992890、2992913、2992921 |
| CaseAccessories | 4064 | [CaseAccessories_BaseColor.png](Textures/CaseAccessories_BaseColor.png) | 570、2564876、2581092、2605310、2677186、2992880、2992883、2992918、2992921 |

### FeisiEffects

| 材质槽 | EID | 预览贴图 | 其他静态纹理 ID |
| --- | ---: | --- | --- |
| EyeHighlights | 9409 | [Eyes_OverlayAtlas.png](Textures/Eyes_OverlayAtlas.png) | 570、2985321 |
| EyeShadow | 9425 | [Eyes_OverlayAtlas.png](Textures/Eyes_OverlayAtlas.png) | 570 |
| IrisOverlay | 9443 | [Iris_BaseColor.png](Textures/Iris_BaseColor.png) | 570、2985321、2990502、2991415、2992118 |
| EyeRim | 9447 | [Iris_BaseColor.png](Textures/Iris_BaseColor.png) | 570、2985321、2990502、2991415、2992118 |
| BubbleParticles | 9731 | [BubbleParticles_BubbleAtlas_RAsAlpha.png](Textures/BubbleParticles_BubbleAtlas_RAsAlpha.png) | 2597011 |

## DDS 文件对照表

文件名和用途依据本帧的材质绑定与纹理内容整理。未能确认的多通道遮罩仅描述所属部位和整体用途。表中格式取自项目中的 DDS 文件头。

| 资源 ID | DDS 文件 | 用途 | 尺寸 | 格式 |
| ---: | --- | --- | --- | --- |
| 570 | [Shared_DitherNoise.dds](Textures/Shared_DitherNoise.dds) | 抖动采样用的单通道噪声 | 64 × 64 | `R8_UNORM` |
| 2564876 | [Surface_BlackMask.dds](Textures/Surface_BlackMask.dds) | 共用的黑色遮罩 | 2 × 2 | `B8G8R8A8_UNORM_SRGB` |
| 2576860 | [Face_TransparentMask.dds](Textures/Face_TransparentMask.dds) | 脸部材质的全透明输入 | 1 × 1 | `B8G8R8A8_UNORM` |
| 2581092 | [Case_YellowMask.dds](Textures/Case_YellowMask.dds) | 配件箱与箱内配件共用的常量黄色遮罩 | 1 × 1 | `B8G8R8A8_UNORM` |
| 2583430 | [Hair_StripePattern.dds](Textures/Hair_StripePattern.dds) | 发丝黑白条纹 | 256 × 256 | `BC1_UNORM_SRGB` |
| 2583514 | [Hair_StripeMasks.dds](Textures/Hair_StripeMasks.dds) | 发丝着色用的多通道条带图 | 256 × 256 | `BC7_UNORM` |
| 2584746 | [Stockings_HighlightMatCap.dds](Textures/Stockings_HighlightMatCap.dds) | 长袜表面的高光球形贴图 | 256 × 256 | `BC1_UNORM_SRGB` |
| 2597011 | [BubbleParticles_SoftNoise.dds](Textures/BubbleParticles_SoftNoise.dds) | 气泡粒子柔和噪声 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 2605310 | [Surface_HighlightMatCap.dds](Textures/Surface_HighlightMatCap.dds) | 饰品、裙装等共用的球形高光图 | 128 × 128 | `BC3_UNORM_SRGB` |
| 2637342 | [Surface_StreakMasks.dds](Textures/Surface_StreakMasks.dds) | 服饰、头饰与皮肤共用的条纹遮罩 | 512 × 512 | `BC7_UNORM` |
| 2677186 | [Case_ColorRamp.dds](Textures/Case_ColorRamp.dds) | 配件箱与箱内配件的颜色渐变条 | 128 × 1 | `B8G8R8A8_UNORM_SRGB` |
| 2677187 | [SkirtShoes_ReflectionMatCap.dds](Textures/SkirtShoes_ReflectionMatCap.dds) | 裙装和鞋的金属反射球形贴图 | 256 × 256 | `BC1_UNORM_SRGB` |
| 2985321 | [Shared_ReflectionProbeArray.dds](Textures/Shared_ReflectionProbeArray.dds) | 反射环境立方体数组，含十一组环境 | 64 × 64 × 66 面 | `R16G16B16A16_FLOAT` |
| 2990502 | [Iris_Highlight.dds](Textures/Iris_Highlight.dds) | 虹膜高光图案 | 128 × 128 | `BC3_UNORM_SRGB` |
| 2990504 | [FaceDetails_BaseColor.dds](Textures/FaceDetails_BaseColor.dds) | 眼部等五官细节的底色与透明度 | 2048 × 2048 | `BC3_UNORM_SRGB` |
| 2990519 | [FaceDetails_EyeMask.dds](Textures/FaceDetails_EyeMask.dds) | 眼周细节的局部遮罩 | 512 × 512 | `BC7_UNORM` |
| 2990520 | [FaceDetails_RegionMask.dds](Textures/FaceDetails_RegionMask.dds) | 五官区域遮罩 | 512 × 512 | `BC1_UNORM` |
| 2990522 | [Pearls_BaseColor.dds](Textures/Pearls_BaseColor.dds) | 珍珠项链的底色和透明度 | 1024 × 1024 | `BC3_UNORM_SRGB` |
| 2991296 | [Dress_DetailMask.dds](Textures/Dress_DetailMask.dds) | 上身服饰细节遮罩 | 512 × 512 | `BC1_UNORM` |
| 2991300 | [Skin_Normal.dds](Textures/Skin_Normal.dds) | 皮肤切线空间法线 | 1024 × 1024 | `BC5_UNORM` |
| 2991305 | [Iris_BaseColor.dds](Textures/Iris_BaseColor.dds) | 虹膜底色和透明度 | 512 × 512 | `BC7_UNORM_SRGB` |
| 2991309 | [Dress_Normal.dds](Textures/Dress_Normal.dds) | 上身服饰切线空间法线 | 2048 × 2048 | `BC5_UNORM` |
| 2991311 | [Dress_LayerMasks.dds](Textures/Dress_LayerMasks.dds) | 上身服饰的分层遮罩 | 512 × 512 | `BC1_UNORM` |
| 2991315 | [SkirtShoes_RegionMasks.dds](Textures/SkirtShoes_RegionMasks.dds) | 裙装、长袜与鞋的多通道分区遮罩 | 1024 × 1024 | `BC3_UNORM` |
| 2991318 | [Skin_RegionMasks.dds](Textures/Skin_RegionMasks.dds) | 皮肤分区遮罩 | 512 × 512 | `BC3_UNORM` |
| 2991321 | [Skin_BaseColor.dds](Textures/Skin_BaseColor.dds) | 皮肤底色 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 2991325 | [Face_SideMask.dds](Textures/Face_SideMask.dds) | 面部轮廓两侧的遮罩 | 512 × 512 | `BC7_UNORM` |
| 2991326 | [Dress_RegionMasks.dds](Textures/Dress_RegionMasks.dds) | 上身服饰的多通道分区遮罩 | 1024 × 1024 | `BC3_UNORM` |
| 2991355 | [SkirtShoes_Normal.dds](Textures/SkirtShoes_Normal.dds) | 裙装、长袜与鞋的切线空间法线 | 2048 × 2048 | `BC5_UNORM` |
| 2991356 | [SkirtShoes_LayerMasks.dds](Textures/SkirtShoes_LayerMasks.dds) | 裙装和鞋的分层遮罩 | 512 × 512 | `BC1_UNORM` |
| 2991359 | [Dress_SurfaceMasks.dds](Textures/Dress_SurfaceMasks.dds) | 上身服饰的多通道表面参数 | 1024 × 1024 | `BC3_UNORM` |
| 2991401 | [Stockings_DetailNormal.dds](Textures/Stockings_DetailNormal.dds) | 长袜的细节法线 | 2048 × 2048 | `BC5_UNORM` |
| 2991415 | [Iris_RadialMask.dds](Textures/Iris_RadialMask.dds) | 虹膜放射状分区遮罩 | 256 × 256 | `BC1_UNORM_SRGB` |
| 2991418 | [Dress_BaseColor.dds](Textures/Dress_BaseColor.dds) | 上身服饰底色和透明度 | 2048 × 2048 | `BC3_UNORM_SRGB` |
| 2991419 | [SkirtShoes_DetailMask.dds](Textures/SkirtShoes_DetailMask.dds) | 裙装、长袜与鞋的共用细节遮罩 | 512 × 512 | `BC1_UNORM` |
| 2991428 | [SkirtShoes_BaseColor.dds](Textures/SkirtShoes_BaseColor.dds) | 裙装、长袜与鞋的底色和透明度 | 2048 × 2048 | `BC3_UNORM_SRGB` |
| 2991431 | [Skin_SurfaceMasks.dds](Textures/Skin_SurfaceMasks.dds) | 皮肤的多通道表面参数 | 1024 × 1024 | `BC3_UNORM` |
| 2991432 | [Skin_DetailMasks.dds](Textures/Skin_DetailMasks.dds) | 皮肤细节遮罩 | 512 × 512 | `BC3_UNORM` |
| 2991433 | [Hair_ShadingMask.dds](Textures/Hair_ShadingMask.dds) | 发丝明暗遮罩 | 512 × 512 | `BC1_UNORM` |
| 2991435 | [SkirtShoes_SurfaceMasks.dds](Textures/SkirtShoes_SurfaceMasks.dds) | 裙装、长袜与鞋的多通道表面参数 | 1024 × 1024 | `BC3_UNORM` |
| 2991436 | [Dress_DetailNormal.dds](Textures/Dress_DetailNormal.dds) | 上身服饰的补充法线细节 | 1024 × 1024 | `BC7_UNORM` |
| 2992105 | [SkirtShoes_DetailNormal.dds](Textures/SkirtShoes_DetailNormal.dds) | 裙装和鞋的补充法线细节 | 1024 × 1024 | `BC7_UNORM` |
| 2992108 | [Face_MouthMasks.dds](Textures/Face_MouthMasks.dds) | 嘴部及面部细节分区遮罩 | 512 × 512 | `BC3_UNORM` |
| 2992109 | [Face_DetailMask.dds](Textures/Face_DetailMask.dds) | 面部局部细节遮罩 | 1024 × 1024 | `BC7_UNORM` |
| 2992110 | [Face_ShadingMasks.dds](Textures/Face_ShadingMasks.dds) | 面部明暗区域遮罩 | 512 × 512 | `BC7_UNORM` |
| 2992111 | [Eyes_OverlayAtlas.dds](Textures/Eyes_OverlayAtlas.dds) | 眼部高光和阴影的叠层图集 | 256 × 256 | `BC3_UNORM_SRGB` |
| 2992116 | [Headdress_BaseColor.dds](Textures/Headdress_BaseColor.dds) | 发带与头饰的底色和透明度 | 1024 × 1024 | `BC3_UNORM_SRGB` |
| 2992118 | [Face_DirectionalMask.dds](Textures/Face_DirectionalMask.dds) | 面部与眼部共用的方向遮罩 | 1024 × 1024 | `BC7_UNORM` |
| 2992120 | [Headdress_Normal.dds](Textures/Headdress_Normal.dds) | 头饰切线空间法线 | 1024 × 1024 | `BC5_UNORM` |
| 2992122 | [Headdress_LayerMasks.dds](Textures/Headdress_LayerMasks.dds) | 头饰分层遮罩 | 256 × 256 | `BC1_UNORM` |
| 2992123 | [Hair_StrandMasks.dds](Textures/Hair_StrandMasks.dds) | 发束多通道遮罩 | 512 × 512 | `BC3_UNORM` |
| 2992126 | [Headdress_SurfaceMasks.dds](Textures/Headdress_SurfaceMasks.dds) | 头饰多通道表面参数 | 512 × 512 | `BC3_UNORM` |
| 2992129 | [Face_BaseColor.dds](Textures/Face_BaseColor.dds) | 脸部底色 | 1024 × 1024 | `BC7_UNORM_SRGB` |
| 2992131 | [Headdress_RegionMasks.dds](Textures/Headdress_RegionMasks.dds) | 头饰多通道分区遮罩 | 512 × 512 | `BC3_UNORM` |
| 2992880 | [CaseAccessories_SurfaceMasks.dds](Textures/CaseAccessories_SurfaceMasks.dds) | 箱内配件表面参数 | 512 × 512 | `BC3_UNORM` |
| 2992881 | [Case_BaseColor.dds](Textures/Case_BaseColor.dds) | 配件箱底色和透明度 | 1024 × 1024 | `BC3_UNORM_SRGB` |
| 2992883 | [CaseAccessories_DetailMask.dds](Textures/CaseAccessories_DetailMask.dds) | 箱内配件细节遮罩 | 512 × 512 | `R8_UNORM` |
| 2992886 | [Case_DetailMask.dds](Textures/Case_DetailMask.dds) | 配件箱细节遮罩 | 512 × 512 | `R8_UNORM` |
| 2992887 | [CaseAccessories_BaseColor.dds](Textures/CaseAccessories_BaseColor.dds) | 箱内配件底色和透明度 | 1024 × 1024 | `BC3_UNORM_SRGB` |
| 2992890 | [Case_SurfaceMasks.dds](Textures/Case_SurfaceMasks.dds) | 配件箱表面参数 | 512 × 512 | `BC3_UNORM` |
| 2992892 | [Headdress_DetailMask.dds](Textures/Headdress_DetailMask.dds) | 头饰局部细节遮罩 | 256 × 256 | `BC1_UNORM` |
| 2992893 | [Hair_LayerMasks.dds](Textures/Hair_LayerMasks.dds) | 发丝分层遮罩 | 1024 × 1024 | `BC3_UNORM` |
| 2992897 | [Hair_RegionMasks.dds](Textures/Hair_RegionMasks.dds) | 发束多通道分区遮罩 | 1024 × 1024 | `BC1_UNORM` |
| 2992911 | [Hair_BaseColor.dds](Textures/Hair_BaseColor.dds) | 头发和刘海的底色和透明度 | 2048 × 2048 | `BC3_UNORM_SRGB` |
| 2992913 | [Case_Normal.dds](Textures/Case_Normal.dds) | 配件箱切线空间法线 | 1024 × 1024 | `BC5_UNORM` |
| 2992918 | [CaseAccessories_Normal.dds](Textures/CaseAccessories_Normal.dds) | 箱内配件切线空间法线 | 1024 × 1024 | `BC5_UNORM` |
| 2992921 | [Case_CellNoise.dds](Textures/Case_CellNoise.dds) | 配件箱与箱内配件共用的斑点噪声 | 512 × 512 | `R8_UNORM` |
| 2992939 | [Hair_Normal.dds](Textures/Hair_Normal.dds) | 头发和刘海的切线空间法线 | 2048 × 2048 | `BC5_UNORM` |
| 3331822 | [BubbleParticles_BubbleAtlas.dds](Textures/BubbleParticles_BubbleAtlas.dds) | 气泡粒子的四格图集 | 1024 × 1024 | `BC1_UNORM_SRGB` |

## 来源

资源来自用户提供的 `菲斯.rdc`，D3D12 第 54913 帧。回放使用调整了渲染目标显存布局的临时副本。网格取自该帧顶点着色器输出，未重建骨骼层级或动画。文件名和槽名为便于查找而命名。

源文件 SHA-256 为 `429224d58c0be95ef3ff27a7016698ae8dfafbde727b32bafc75739cb12840cf`。

角色、场景和美术资源权利归各自权利人所有。本目录供本机渲染分析使用。
