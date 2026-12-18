# 灰姑娘的截帧资源

在 MIKUEngine 中打开 [Cinderella.map](../../Scenes/Cinderella.map) 查看完整场景。角色共用的表面 Shader 位于 [Portrait](../../Shaders/Surfaces/Portrait/)，火焰、冠饰和发光层的专用实现位于 [Shaders](Shaders/)。下表记录原帧的资源绑定，引擎实际使用的 DDS 和参数见 [Materials](Materials/) 目录下各个 `.mat` 文件的 `parameters`。

打开 [Cinderella.gltf](Cinderella.gltf) 查看完整的静态角色。需要眼部叠层和火焰时，再载入 [CinderellaEffects.gltf](CinderellaEffects.gltf)。角色和背景均使用米制、Y 向上，原点放在角色脚底附近。各模型按相同变换放置即可对齐。

| 模型 | 内容 | 分段 | 顶点 | 三角形 |
| --- | --- | ---: | ---: | ---: |
| [Cinderella](Cinderella.gltf) | 角色主体、服装、头发、头饰、手持与悬挂配饰 | 14 | 110,634 | 143,307 |
| [CinderellaEffects](CinderellaEffects.gltf) | 眼部透明层、发光层、冠饰、火焰和粒子 | 19 | 5,930 | 6,981 |
| [CinderellaChainReserve](CinderellaChainReserve.gltf) | 地面下的链条，正常查看时可跳过 | 1 | 3,048 | 1,666 |

EID 4583 有一组链条在地面下约 2.2 米，与可见链条没有共用三角形。它单独存放在 CinderellaChainReserve.gltf 中，保留原位置。其 97 个无效切线按网格和 UV 重建。EID 11165 的 19 个粒子尺寸和透明度均为零，位置无效，保留共用贴图，跳过空几何。

主体按材质分段，保留原 UV 组。原始顶点颜色包含遮罩，存为自定义属性 `_CAPTURE_COLOR`，以免影响底色。两组火焰在 UV0 中选择当前的图集格子，UV1 保留原始坐标。依赖屏幕颜色的 EffectVolume 在通用预览中透明。

## 贴图与材质槽

本目录的 [Textures](Textures/) 下有 100 份 DDS 和 18 张 glTF 预览 PNG。DDS 按材质部位和用途命名。下表中的数字是 RenderDoc 资源 ID，可在 [DDS 文件对照表](#dds-文件对照表) 中查找。角色和背景各自保留了 570、685、686、1606309 这四份共用纹理。

预览 PNG 与对应的 DDS 使用相同的部位和用途名。带 `_RAsAlpha` 的文件以红色通道作为透明度。通用 glTF 预览使用简化材质，无法重现原游戏的全部光照、透明混合与动态效果。

### Cinderella

| 材质槽 | EID | 预览贴图 | 其他静态纹理 ID |
| --- | ---: | ---: | --- |
| Bangs | 4412 | 1493629 | 570、1484480、1484545、1484662、1484664、1484681、1484692、1484700、1486799、1486862、1486918、1492259 |
| DressTrain | 4422 | 1484716 | 570、1484489、1484504、1484539、1484677、1484697、1484702、1484713、1484723、1486810、1500302 |
| Dress | 4429 | 1494904 | 570、1484678、1484680、1484697、1484698、1484722、1485475、1486810、1493657、1495990、1500302 |
| Face | 4443 | 1492188 | 570、1474165、1492194、1492222、1492234、1492263 |
| FaceDetails | 4450 | 1494877 | 570、1461191、1474165、1492222、1500305 |
| Skin | 4466 | 1493632 | 570、1484483、1484691、1484697、1484701、1486810、1493650、1493678 |
| GoldLeaves | 4480 | 1542940 | 570、1477766、1484697、1492260、1492267、1500302、1537531、1542939 |
| Hair | 4490 | 1493629 | 570、1484480、1484545、1484662、1484664、1484681、1484692、1484700、1486799、1486862、1486918、1492259 |
| Crown | 4499 | 1537497 | 570、1461191、1484697、1485524、1486810、1493679、1493682、1500302、1537492、1541866 |
| Iris | 4513 | 1492187 | 570、1492214、1492222 |
| Shoes | 4566 | 1494904 | 570、1477785、1484678、1484697、1485475、1486975、1493680、1493681、1495990、1495992、1500232、1500302 |
| FloatingProps | 4576 | 1608025 | 570、1461191、1477352、1500302、1608109、1608139 |
| Chains | 4583 | 1608137 | 570、1461191、1477352、1500302、1608075、1608135 |
| HandProps | 4592 | 1608025 | 570、1461191、1477351、1500302、1608109、1608139 |

### CinderellaEffects

| 材质槽 | EID | 预览贴图 | 其他静态纹理 ID |
| --- | ---: | ---: | --- |
| EyeHighlights | 10573 | 1492232 | 570、1606309 |
| EyeShadow | 10590 | 1492232 | 570 |
| IrisOverlay | 10609 | 1492187 | 570、1492214、1492222、1492257、1606309 |
| EyeRim | 10615 | 1492187 | 570、1492214、1492222、1492257、1606309 |
| HairGlowShort | 10961 | 1486906 | 570、1486786、1486791 |
| HairGlowLong | 10979 | 1486906 | 570、1486786、1486791 |
| CrownAura | 11002 | 1613905 | 685、686、1478970、1486791、1606309、1613896、1613897、1613914、1614029 |
| EmberGlow | 11043 | 1613309 | 1486791 |
| Sparks | 11083 | — | 1498869 |
| EffectVolume | 11097 | — | — |
| FireBursts | 11114 | 1500189 | 1486761、1498824 |
| GlowA | 11131 | 1613309 | 1486791、1498824、1614724 |
| GlowB | 11140 | 1613309 | 1486791、1498824、1614724 |
| GlowC | 11149 | 1613309 | 1486791、1498824、1614724 |
| FlameParticles | 11171 | 1485735 | 1486998、1487906、1498824 |
| GlowD | 11187 | 1613309 | 1486791、1498824、1614724 |
| GlowE | 11196 | 1613309 | 1486791、1498824、1614724 |
| GlowF | 11205 | 1613309 | 1486791、1498824、1614724 |
| HeatDistortion | 11232 | 1487049 | 1486831 |

### CinderellaChainReserve

| 材质槽 | EID | 预览贴图 | 其他静态纹理 ID |
| --- | ---: | ---: | --- |
| ParkedChains | 4583 | 1608137 | 570、1461191、1477352、1500302、1608075、1608135 |

## DDS 文件对照表

文件名和用途依据本帧的材质绑定、纹理内容及可核对的采样方式整理。多通道遮罩以部位和用途区分，未确认的通道含义不作推断。下表按资源 ID 排列，格式取自项目中 DDS 的文件头。

| 资源 ID | DDS 文件 | 用途 | 尺寸 | 格式 |
| ---: | --- | --- | --- | --- |
| 570 | [Shared_DitherNoise.dds](Textures/Shared_DitherNoise.dds) | 抖动采样用的单通道噪声 | 64 × 64 | `R8_UNORM` |
| 685 | [Shared_BlueNoiseScalar.dds](Textures/Shared_BlueNoiseScalar.dds) | 单通道蓝噪声序列 | 128 × 8192 | `R8_UNORM` |
| 686 | [Shared_BlueNoiseVector.dds](Textures/Shared_BlueNoiseVector.dds) | 双通道蓝噪声序列 | 128 × 8192 | `B8G8R8A8_UNORM` |
| 1461191 | [Surface_BlackMask.dds](Textures/Surface_BlackMask.dds) | 共用的黑色遮罩 | 2 × 2 | `B8G8R8A8_UNORM_SRGB` |
| 1474165 | [Face_TransparentMask.dds](Textures/Face_TransparentMask.dds) | 脸部材质的全透明输入 | 1 × 1 | `B8G8R8A8_UNORM` |
| 1477351 | [HandProps_RedMask.dds](Textures/HandProps_RedMask.dds) | 手持配饰的常量红色遮罩 | 1 × 1 | `B8G8R8A8_UNORM` |
| 1477352 | [FloatingProps_YellowMask.dds](Textures/FloatingProps_YellowMask.dds) | 悬挂配饰和链条的常量黄色遮罩 | 1 × 1 | `B8G8R8A8_UNORM` |
| 1477766 | [GoldLeaves_BlueMask.dds](Textures/GoldLeaves_BlueMask.dds) | 金叶饰片的常量蓝色遮罩 | 1 × 1 | `B8G8R8A8_UNORM` |
| 1477785 | [Shoes_CausticPattern.dds](Textures/Shoes_CausticPattern.dds) | 鞋面流动光斑纹样 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 1478970 | [CrownAura_CellNoise.dds](Textures/CrownAura_CellNoise.dds) | 冠饰光效的胞状噪声 | 512 × 512 | `BC3_UNORM` |
| 1484480 | [Hair_LayerMasks.dds](Textures/Hair_LayerMasks.dds) | 头发叠层绘制的多通道遮罩 | 1024 × 1024 | `BC3_UNORM` |
| 1484483 | [Skin_DetailMasks.dds](Textures/Skin_DetailMasks.dds) | 皮肤细节分区遮罩 | 512 × 512 | `BC3_UNORM` |
| 1484489 | [DressTrain_RegionMasks.dds](Textures/DressTrain_RegionMasks.dds) | 裙摆分区遮罩 | 1024 × 1024 | `BC3_UNORM` |
| 1484504 | [DressTrain_ShadingMask.dds](Textures/DressTrain_ShadingMask.dds) | 裙摆着色遮罩 | 512 × 512 | `BC1_UNORM` |
| 1484539 | [DressTrain_SurfaceMasks.dds](Textures/DressTrain_SurfaceMasks.dds) | 裙摆表面参数，顶点和像素阶段共用 | 1024 × 1024 | `BC3_UNORM` |
| 1484545 | [Hair_ShadingMask.dds](Textures/Hair_ShadingMask.dds) | 发束着色遮罩 | 512 × 512 | `BC3_UNORM` |
| 1484662 | [Hair_StripeMasks.dds](Textures/Hair_StripeMasks.dds) | 发丝着色用的多通道条带图 | 256 × 256 | `BC7_UNORM` |
| 1484664 | [Hair_StripePattern.dds](Textures/Hair_StripePattern.dds) | 发丝黑白条纹 | 256 × 256 | `BC1_UNORM_SRGB` |
| 1484677 | [DressTrain_DetailMask.dds](Textures/DressTrain_DetailMask.dds) | 裙摆细节遮罩 | 512 × 512 | `R8_UNORM` |
| 1484678 | [Dress_RegionMasks.dds](Textures/Dress_RegionMasks.dds) | 连衣裙和鞋面分区遮罩 | 1024 × 1024 | `BC3_UNORM` |
| 1484680 | [Dress_DetailMask.dds](Textures/Dress_DetailMask.dds) | 连衣裙细节遮罩 | 512 × 512 | `R8_UNORM` |
| 1484681 | [Hair_StrandMasks.dds](Textures/Hair_StrandMasks.dds) | 发束分区和发丝细节 | 1024 × 1024 | `BC3_UNORM` |
| 1484691 | [Skin_CrackMask.dds](Textures/Skin_CrackMask.dds) | 皮肤裂纹遮罩 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 1484692 | [Hair_GradientMasks.dds](Textures/Hair_GradientMasks.dds) | 发束渐变遮罩 | 512 × 512 | `BC3_UNORM` |
| 1484697 | [Surface_DetailNoise.dds](Textures/Surface_DetailNoise.dds) | 服装、皮肤和饰品共用的细节噪声 | 512 × 512 | `BC7_UNORM` |
| 1484698 | [Dress_ShadingMasks.dds](Textures/Dress_ShadingMasks.dds) | 连衣裙着色遮罩 | 512 × 512 | `BC1_UNORM` |
| 1484700 | [Hair_DepthVertexMask.dds](Textures/Hair_DepthVertexMask.dds) | 头发深度绘制使用的顶点遮罩 | 512 × 512 | `BC1_UNORM` |
| 1484701 | [Skin_RegionMasks.dds](Textures/Skin_RegionMasks.dds) | 皮肤区域遮罩 | 512 × 512 | `BC3_UNORM` |
| 1484702 | [DressTrain_Normal.dds](Textures/DressTrain_Normal.dds) | 裙摆切线空间法线 | 2048 × 2048 | `BC5_UNORM` |
| 1484713 | [DressTrain_LayerMask.dds](Textures/DressTrain_LayerMask.dds) | 裙摆叠层遮罩 | 512 × 512 | `BC1_UNORM` |
| 1484716 | [DressTrain_BaseColor.dds](Textures/DressTrain_BaseColor.dds) | 裙摆底色和透明裁剪 | 2048 × 2048 | `BC3_UNORM_SRGB` |
| 1484722 | [Dress_LayerMasks.dds](Textures/Dress_LayerMasks.dds) | 连衣裙叠层遮罩 | 512 × 512 | `BC1_UNORM` |
| 1484723 | [DressTrain_FineDetailMask.dds](Textures/DressTrain_FineDetailMask.dds) | 裙摆高分辨率细节遮罩 | 2048 × 2048 | `BC1_UNORM` |
| 1485475 | [Dress_SurfaceMasks.dds](Textures/Dress_SurfaceMasks.dds) | 连衣裙和鞋面共用的表面参数 | 1024 × 1024 | `BC3_UNORM` |
| 1485524 | [Crown_ShadingMask.dds](Textures/Crown_ShadingMask.dds) | 头饰着色遮罩 | 256 × 256 | `BC1_UNORM` |
| 1485735 | [Flame_Flipbook.dds](Textures/Flame_Flipbook.dds) | 火焰粒子主序列图，8 × 8 | 1024 × 1024 | `BC3_UNORM_SRGB` |
| 1486761 | [FireBurst_WispAtlas.dds](Textures/FireBurst_WispAtlas.dds) | 爆燃效果的火舌图集 | 256 × 256 | `B8G8R8A8_UNORM_SRGB` |
| 1486786 | [HairGlow_StrandMasks.dds](Textures/HairGlow_StrandMasks.dds) | 发光层发束遮罩 | 1024 × 1024 | `BC3_UNORM_SRGB` |
| 1486791 | [Glow_ColorNoise.dds](Textures/Glow_ColorNoise.dds) | 头发、冠饰和余烬共用的彩色噪声 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1486799 | [Hair_StreakGradient.dds](Textures/Hair_StreakGradient.dds) | 发束条带渐变图 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1486810 | [Surface_ColorNoise.dds](Textures/Surface_ColorNoise.dds) | 裙装、头饰和皮肤共用的彩色噪声 | 1024 × 1024 | `BC3_UNORM` |
| 1486831 | [HeatDistortion_Normal.dds](Textures/HeatDistortion_Normal.dds) | 热浪扭曲方向图 | 1024 × 1024 | `BC5_UNORM` |
| 1486862 | [Hair_StreakMask.dds](Textures/Hair_StreakMask.dds) | 发束条带遮罩 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1486906 | [HairGlow_FlameAtlas.dds](Textures/HairGlow_FlameAtlas.dds) | 发梢火光图集，透明度存于 A 通道 | 1024 × 1024 | `BC3_UNORM_SRGB` |
| 1486918 | [Hair_CoverageMasks.dds](Textures/Hair_CoverageMasks.dds) | 头发覆盖和深度裁剪遮罩 | 1024 × 1024 | `BC3_UNORM_SRGB` |
| 1486975 | [Shoes_FacetPattern.dds](Textures/Shoes_FacetPattern.dds) | 鞋面晶体切面纹样 | 512 × 512 | `BC7_UNORM` |
| 1486998 | [Flame_DetailFlipbook.dds](Textures/Flame_DetailFlipbook.dds) | 火焰粒子细节序列图，8 × 8 | 1024 × 1024 | `BC3_UNORM_SRGB` |
| 1487049 | [HeatDistortion_Flame.dds](Textures/HeatDistortion_Flame.dds) | 热浪的火焰形状和透明度 | 512 × 512 | `BC3_UNORM_SRGB` |
| 1487906 | [Flame_CellNoise.dds](Textures/Flame_CellNoise.dds) | 火焰粒子的胞状噪声 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1492187 | [Iris_BaseColor.dds](Textures/Iris_BaseColor.dds) | 虹膜底色和透明度 | 512 × 512 | `BC3_UNORM_SRGB` |
| 1492188 | [Face_BaseColor.dds](Textures/Face_BaseColor.dds) | 脸部底色和五官 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 1492194 | [Face_DetailMask.dds](Textures/Face_DetailMask.dds) | 面部局部细节遮罩 | 1024 × 1024 | `BC7_UNORM` |
| 1492214 | [Iris_RadialMask.dds](Textures/Iris_RadialMask.dds) | 虹膜放射纹遮罩 | 256 × 256 | `BC1_UNORM_SRGB` |
| 1492222 | [Face_ShadingMasks.dds](Textures/Face_ShadingMasks.dds) | 脸部和眼部共用的着色遮罩 | 1024 × 1024 | `BC7_UNORM` |
| 1492232 | [Eyes_OverlayAtlas.dds](Textures/Eyes_OverlayAtlas.dds) | 眼部高光和投影图集 | 256 × 256 | `BC3_UNORM_SRGB` |
| 1492234 | [Face_MouthMasks.dds](Textures/Face_MouthMasks.dds) | 面部口鼻区域遮罩 | 512 × 512 | `BC3_UNORM` |
| 1492257 | [Iris_Highlight.dds](Textures/Iris_Highlight.dds) | 虹膜高光纹样 | 128 × 128 | `BC3_UNORM_SRGB` |
| 1492259 | [Hair_Normal.dds](Textures/Hair_Normal.dds) | 头发切线空间法线 | 2048 × 2048 | `BC5_UNORM` |
| 1492260 | [GoldLeaves_ColorRamp.dds](Textures/GoldLeaves_ColorRamp.dds) | 金叶饰片的颜色渐变 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1492263 | [Face_SideMask.dds](Textures/Face_SideMask.dds) | 面部两侧的渐变遮罩 | 512 × 512 | `BC7_UNORM` |
| 1492267 | [GoldLeaves_RegionMasks.dds](Textures/GoldLeaves_RegionMasks.dds) | 金叶饰片分区遮罩 | 1024 × 1024 | `BC3_UNORM` |
| 1493629 | [Hair_BaseColor.dds](Textures/Hair_BaseColor.dds) | 头发和刘海底色 | 2048 × 2048 | `BC3_UNORM_SRGB` |
| 1493632 | [Skin_BaseColor.dds](Textures/Skin_BaseColor.dds) | 皮肤底色和纹样 | 2048 × 2048 | `BC1_UNORM_SRGB` |
| 1493650 | [Skin_Normal.dds](Textures/Skin_Normal.dds) | 皮肤切线空间法线 | 2048 × 2048 | `BC5_UNORM` |
| 1493657 | [Dress_FineDetailMask.dds](Textures/Dress_FineDetailMask.dds) | 连衣裙高分辨率细节遮罩 | 2048 × 2048 | `BC1_UNORM` |
| 1493678 | [Skin_SurfaceMasks.dds](Textures/Skin_SurfaceMasks.dds) | 皮肤表面参数，顶点和像素阶段共用 | 2048 × 2048 | `BC3_UNORM` |
| 1493679 | [Crown_DetailMask.dds](Textures/Crown_DetailMask.dds) | 头饰细节遮罩 | 1024 × 1024 | `BC1_UNORM` |
| 1493680 | [Shoes_RegionMasks.dds](Textures/Shoes_RegionMasks.dds) | 鞋面分区遮罩 | 2048 × 2048 | `BC1_UNORM` |
| 1493681 | [Shoes_FacetMasks.dds](Textures/Shoes_FacetMasks.dds) | 鞋面三角切面遮罩 | 2048 × 2048 | `BC3_UNORM` |
| 1493682 | [Crown_SurfaceMasks.dds](Textures/Crown_SurfaceMasks.dds) | 头饰表面参数，顶点和像素阶段共用 | 512 × 512 | `BC3_UNORM` |
| 1494877 | [FaceDetails_BaseColor.dds](Textures/FaceDetails_BaseColor.dds) | 眼部和口腔等细节的底色图集 | 2048 × 2048 | `BC3_UNORM_SRGB` |
| 1494904 | [Dress_BaseColor.dds](Textures/Dress_BaseColor.dds) | 连衣裙和鞋面共用的底色及透明裁剪 | 2048 × 2048 | `BC3_UNORM_SRGB` |
| 1495990 | [Dress_Normal.dds](Textures/Dress_Normal.dds) | 连衣裙和鞋面共用的法线 | 2048 × 2048 | `BC5_UNORM` |
| 1495992 | [Shoes_FacetColor.dds](Textures/Shoes_FacetColor.dds) | 鞋面晶体切面颜色 | 2048 × 2048 | `BC1_UNORM_SRGB` |
| 1498824 | [Fire_SoftNoise.dds](Textures/Fire_SoftNoise.dds) | 火焰与光晕共用的柔和噪声 | 256 × 256 | `BC1_UNORM_SRGB` |
| 1498869 | [Sparks_HDR.dds](Textures/Sparks_HDR.dds) | 余烬亮点的高动态范围纹理 | 512 × 512 | `BC6H_UF16` |
| 1500189 | [FireBurst_Flipbook.dds](Textures/FireBurst_Flipbook.dds) | 爆燃粒子主序列图，8 × 8 | 128 × 128 | `BC3_UNORM_SRGB` |
| 1500232 | [Shoes_ReflectionMatCap.dds](Textures/Shoes_ReflectionMatCap.dds) | 鞋面彩色球形反射图 | 128 × 128 | `BC1_UNORM_SRGB` |
| 1500302 | [Surface_HighlightMatCap.dds](Textures/Surface_HighlightMatCap.dds) | 饰品、裙装等共用的球形高光图 | 128 × 128 | `BC3_UNORM_SRGB` |
| 1500305 | [FaceDetails_WhiteMask.dds](Textures/FaceDetails_WhiteMask.dds) | 面部细节材质的纯白遮罩 | 128 × 128 | `BC1_UNORM_SRGB` |
| 1537492 | [Crown_Normal.dds](Textures/Crown_Normal.dds) | 头饰切线空间法线 | 1024 × 1024 | `BC5_UNORM` |
| 1537497 | [Crown_BaseColor.dds](Textures/Crown_BaseColor.dds) | 头饰底色 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 1537531 | [GoldLeaves_SurfaceMasks.dds](Textures/GoldLeaves_SurfaceMasks.dds) | 金叶饰片的表面参数 | 1024 × 1024 | `BC3_UNORM` |
| 1541866 | [Crown_RegionMasks.dds](Textures/Crown_RegionMasks.dds) | 头饰分区遮罩 | 1024 × 1024 | `BC3_UNORM` |
| 1542939 | [GoldLeaves_Normal.dds](Textures/GoldLeaves_Normal.dds) | 金叶饰片切线空间法线 | 2048 × 2048 | `BC5_UNORM` |
| 1542940 | [GoldLeaves_BaseColor.dds](Textures/GoldLeaves_BaseColor.dds) | 金叶饰片底色和透明裁剪 | 2048 × 2048 | `BC3_UNORM_SRGB` |
| 1606309 | [Shared_ReflectionProbeArray.dds](Textures/Shared_ReflectionProbeArray.dds) | 反射环境立方体数组，含五组环境 | 64 × 64 × 30 面 | `R16G16B16A16_FLOAT` |
| 1608025 | [Props_BaseColor.dds](Textures/Props_BaseColor.dds) | 手持和悬挂配饰共用的底色 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 1608075 | [Chains_SurfaceMasks.dds](Textures/Chains_SurfaceMasks.dds) | 链条表面参数 | 256 × 128 | `BC3_UNORM` |
| 1608109 | [Props_Normal.dds](Textures/Props_Normal.dds) | 手持和悬挂配饰共用的法线 | 1024 × 1024 | `BC5_UNORM` |
| 1608135 | [Chains_Normal.dds](Textures/Chains_Normal.dds) | 链条切线空间法线 | 512 × 256 | `BC5_UNORM` |
| 1608137 | [Chains_BaseColor.dds](Textures/Chains_BaseColor.dds) | 链条底色 | 512 × 256 | `BC1_UNORM_SRGB` |
| 1608139 | [Props_SurfaceMasks.dds](Textures/Props_SurfaceMasks.dds) | 手持和悬挂配饰共用的表面参数 | 512 × 512 | `BC3_UNORM` |
| 1613309 | [EmberGlow_SoftMask.dds](Textures/EmberGlow_SoftMask.dds) | 余烬与周围光晕的柔边遮罩 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 1613896 | [CrownAura_SwirlNoise.dds](Textures/CrownAura_SwirlNoise.dds) | 冠饰光效的双色旋涡噪声 | 512 × 512 | `B8G8R8A8_UNORM` |
| 1613897 | [CrownAura_FlameMask.dds](Textures/CrownAura_FlameMask.dds) | 冠饰火焰轮廓 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1613905 | [CrownAura_RayMask.dds](Textures/CrownAura_RayMask.dds) | 冠饰放射光轮廓 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1613914 | [CrownAura_SpikeMask.dds](Textures/CrownAura_SpikeMask.dds) | 冠饰尖刺遮罩 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1614029 | [CrownAura_ColorNoise.dds](Textures/CrownAura_ColorNoise.dds) | 冠饰光效的彩色噪声 | 1024 × 1024 | `BC3_UNORM_SRGB` |
| 1614724 | [EmberGlow_CloudNoise.dds](Textures/EmberGlow_CloudNoise.dds) | 余烬光晕的云状噪声 | 512 × 512 | `BC1_UNORM_SRGB` |

## 来源

资源来自用户提供的 `灰姑娘.rdc`，D3D12 第 29916 帧。本机为回放调整了临时副本的渲染目标显存布局。网格取自该帧顶点着色器输出，未重建骨骼层级或动画。文件名和槽名为便于查找而命名。

源文件 SHA-256 为 `71d898b439e8a59485e0340a70c849c1a29675f670d723bccc550483d280ba99`。

角色、场景和美术资源权利归各自权利人所有。本目录供本机渲染分析使用。
