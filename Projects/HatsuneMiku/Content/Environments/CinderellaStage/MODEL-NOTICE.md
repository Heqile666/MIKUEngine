# 灰姑娘 · 背景的截帧资源

在 MIKUEngine 中打开 [Cinderella.map](../../Scenes/Cinderella.map) 查看完整场景。舞台材质共用 [NightStage](../../Shaders/Surfaces/NightStage/) 下的表面 Shader，水面使用场景深度计算岸边过渡。下表记录原帧的资源绑定，引擎实际使用的 DDS 和参数见 [Materials](Materials/) 目录下各个 `.mat` 文件的 `parameters`。

[CinderellaStage.gltf](CinderellaStage.gltf) 包含地面、水面和远景岩石。[CinderellaBackdrop.gltf](CinderellaBackdrop.gltf) 是角色身后的装饰板，[CinderellaSky.gltf](CinderellaSky.gltf) 是天空和大气层。各模型与角色共用原点和朝向，使用米制、Y 向上。天空半径约 1,000 米，查看角色时可单独选中角色取景。

| 模型 | 内容 | 分段 | 顶点 | 三角形 |
| --- | --- | ---: | ---: | ---: |
| [CinderellaStage](CinderellaStage.gltf) | 地面、水面、远景岩石和外层表面 | 6 | 36,448 | 54,053 |
| [CinderellaBackdrop](CinderellaBackdrop.gltf) | 卡片、印花、月相立柱和格纹装饰 | 7 | 28 | 14 |
| [CinderellaSky](CinderellaSky.gltf) | 天空、云、雾和远处粒子 | 11 | 20,872 | 30,244 |

装饰板有实际的空间位置，来自场景的透明绘制。角色列表、头像、数值、文字、按钮和 UID 所在的界面合成绘制未导入。岩石和远处粒子的实例已按各自的变换展开。重合的材质绘制共用一份几何。

引擎的 DDS 读取器未支持纹理 537 的 R16G16_UNORM 格式。本目录在 [Water_EnvironmentBRDF.dds](Textures/Water_EnvironmentBRDF.dds) 中以 R32G32_FLOAT 存放该纹理，逐通道还原至 16 位后与原始数据一致。原格式副本留在本机 `Build/Exports/Cinderella/Dds/texture_537.dds`。

## 贴图与材质槽

本目录的 [Textures](Textures/) 下有 70 份 DDS 和 18 张 glTF 预览 PNG。DDS 按材质部位和用途命名。下表中的数字是 RenderDoc 资源 ID，可在 [DDS 文件对照表](#dds-文件对照表) 中查找。角色和背景各自保留了 570、685、686、1606309 这四份共用纹理。

预览 PNG 与对应的 DDS 使用相同的部位和用途名。带 `_RAsAlpha` 的文件以红色通道作为透明度。通用 glTF 预览使用简化材质，无法重现原游戏的全部光照、透明混合与动态效果。

### CinderellaStage

| 材质槽 | EID | 预览贴图 | 其他静态纹理 ID |
| --- | ---: | ---: | --- |
| Rocks | 4531 | 1612960 | 570、1479029、1498833、1612988、1613020 |
| RockRidge | 4541 | 1612946 | 570、1479029、1498833、1612950、1613020 |
| RocksMirrored | 4550 | 1612960 | 570、1479029、1498833、1612988、1613020 |
| StageFloor | 4610 | 1613163 | 1461147、1461230、1613027、1613176 |
| Water | 10408 | — | 537、570、685、686、1480467、1606423、1606607、1606668、1606695、1607990、1612954、1613072、1613204 |
| WaterSurface | 10553 | 1607979 | 1499875、1607969、1608016、1608039、1608120、1608127、1613045、1613053、1613059、1613064 |

### CinderellaBackdrop

| 材质槽 | EID | 预览贴图 | 其他静态纹理 ID |
| --- | ---: | ---: | --- |
| CardRow | 10770 | 1621886 | 1621839 |
| DistantPanel | 10780 | 1621916 | 1621891 |
| PaintedPanel | 10790 | 1621880 | 1621891 |
| Divider | 10800 | 1607079 | 1621917 |
| CardRowLeft | 10823 | 1621886 | 1620153 |
| MoonColumn | 10833 | 1621896 | 1621885、1621891 |
| CheckerPanel | 10855 | 1622947 | 1621877、1621885、1621891 |

### CinderellaSky

| 材质槽 | EID | 预览贴图 | 其他静态纹理 ID |
| --- | ---: | ---: | --- |
| NightSky | 4626 | — | 1474036、1607984、1608016 |
| HighClouds | 10639 | 1480436 | 1493671、1498878、1606430、1608131 |
| LowClouds | 10641 | 1480436 | 1493671、1498878、1606430、1608131 |
| HorizonClouds | 10660 | 1607992 | 685、686、1606309、1613054、1613055 |
| Mist | 10750 | 1480436 | 1493671、1498878、1606430、1608131 |
| SkyParticlesA | 10681 | 1613236 | 1482655、1613279、1613879、1613886 |
| SkyParticlesB | 10691 | 1613240 | 1482655、1613279、1613879、1613886 |
| SkyParticlesC | 10702 | 1613056 | 1482655、1613271、1613279、1613879 |
| SkyParticlesD | 10713 | 1517982 | 1482655、1613279、1613879、1613886 |
| SkyParticlesE | 10723 | 1613283 | 1482655、1613279、1613879、1613886 |
| SkyParticlesF | 10733 | 1614031 | 1482655、1613271、1613279、1613879 |

## DDS 文件对照表

文件名和用途依据本帧的材质绑定、纹理内容及可核对的采样方式整理。多通道遮罩以部位和用途区分，未确认的通道含义不作推断。下表按资源 ID 排列，格式取自项目中 DDS 的文件头。

| 资源 ID | DDS 文件 | 用途 | 尺寸 | 格式 |
| ---: | --- | --- | --- | --- |
| 537 | [Water_EnvironmentBRDF.dds](Textures/Water_EnvironmentBRDF.dds) | 水面环境反射的 BRDF 积分查找表 | 128 × 32 | `R32G32_FLOAT` |
| 570 | [Shared_DitherNoise.dds](Textures/Shared_DitherNoise.dds) | 抖动采样用的单通道噪声 | 64 × 64 | `R8_UNORM` |
| 685 | [Shared_BlueNoiseScalar.dds](Textures/Shared_BlueNoiseScalar.dds) | 单通道蓝噪声序列 | 128 × 8192 | `R8_UNORM` |
| 686 | [Shared_BlueNoiseVector.dds](Textures/Shared_BlueNoiseVector.dds) | 双通道蓝噪声序列 | 128 × 8192 | `B8G8R8A8_UNORM` |
| 1461147 | [StageFloor_FlatNormal.dds](Textures/StageFloor_FlatNormal.dds) | 地面材质的平坦法线 | 16 × 16 | `BC5_UNORM` |
| 1461230 | [StageFloor_ColorSample.dds](Textures/StageFloor_ColorSample.dds) | 地面颜色输入 | 2 × 2 | `B8G8R8A8_UNORM_SRGB` |
| 1474036 | [NightSky_ColorLUT.dds](Textures/NightSky_ColorLUT.dds) | 夜空颜色查找表 | 256 × 256 | `R16G16B16A16_FLOAT` |
| 1479029 | [Rocks_ReflectionCube.dds](Textures/Rocks_ReflectionCube.dds) | 远景岩石的高动态范围反射立方体 | 256 × 256 × 6 面 | `BC6H_UF16` |
| 1480436 | [Clouds_ColorNoise.dds](Textures/Clouds_ColorNoise.dds) | 高云、低云和雾共用的彩色噪声 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1480467 | [Water_WaveNormalMask.dds](Textures/Water_WaveNormalMask.dds) | 水波细节方向与遮罩，采样 R、G、A 通道 | 256 × 256 | `BC3_UNORM` |
| 1482655 | [SkyParticles_CellNoise.dds](Textures/SkyParticles_CellNoise.dds) | 六组天空粒子共用的胞状噪声 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 1493671 | [Clouds_SoftNoise.dds](Textures/Clouds_SoftNoise.dds) | 云雾的柔和噪声 | 256 × 256 | `BC1_UNORM_SRGB` |
| 1498833 | [Rocks_CloudNoise.dds](Textures/Rocks_CloudNoise.dds) | 远景岩石共用的云状噪声 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 1498878 | [Clouds_DensityNoise.dds](Textures/Clouds_DensityNoise.dds) | 云雾明暗变化噪声 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1499875 | [WaterSurface_SoftNoise.dds](Textures/WaterSurface_SoftNoise.dds) | 水面叠层的柔和噪声 | 256 × 256 | `B8G8R8A8_UNORM_SRGB` |
| 1517982 | [SkyParticlesD_SquareMask.dds](Textures/SkyParticlesD_SquareMask.dds) | 天空粒子 D 的柔边方形遮罩 | 256 × 256 | `BC1_UNORM_SRGB` |
| 1606309 | [Shared_ReflectionProbeArray.dds](Textures/Shared_ReflectionProbeArray.dds) | 反射环境立方体数组，含五组环境 | 64 × 64 × 30 面 | `R16G16B16A16_FLOAT` |
| 1606423 | [Water_RippleNoise.dds](Textures/Water_RippleNoise.dds) | 水面顶点和像素阶段共用的单通道噪声 | 32 × 32 | `R8_UNORM` |
| 1606430 | [Clouds_GradientLUT.dds](Textures/Clouds_GradientLUT.dds) | 云雾渐变查找表 | 256 × 2 | `R16G16B16A16_FLOAT` |
| 1606607 | [Water_ReflectionCube.dds](Textures/Water_ReflectionCube.dds) | 水面反射环境立方体 | 128 × 128 × 6 面 | `R16G16B16A16_FLOAT` |
| 1606668 | [Water_ScalarField.dds](Textures/Water_ScalarField.dds) | 水面顶点和像素阶段共用的标量场 | 64 × 64 | `R16_FLOAT` |
| 1606695 | [Water_VectorField.dds](Textures/Water_VectorField.dds) | 水面顶点和像素阶段共用的向量场 | 32 × 32 | `B8G8R8A8_UNORM` |
| 1607079 | [Backdrop_Divider.dds](Textures/Backdrop_Divider.dds) | 背景竖向分隔线 | 4 × 1024 | `BC1_UNORM_SRGB` |
| 1607969 | [WaterSurface_GrainNoise.dds](Textures/WaterSurface_GrainNoise.dds) | 水面叠层的颗粒噪声 | 256 × 256 | `BC1_UNORM` |
| 1607979 | [WaterSurface_BasePattern.dds](Textures/WaterSurface_BasePattern.dds) | 水面叠层的灰阶基底纹理 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1607984 | [NightSky_StarNoise.dds](Textures/NightSky_StarNoise.dds) | 夜空散点噪声 | 256 × 256 | `BC4_UNORM` |
| 1607990 | [Water_GradientField.dds](Textures/Water_GradientField.dds) | 水面顶点和像素阶段共用的颜色渐变场 | 64 × 128 | `B8G8R8A8_UNORM` |
| 1607992 | [HorizonClouds_CloudMask.dds](Textures/HorizonClouds_CloudMask.dds) | 地平线云层轮廓和透明度 | 128 × 64 | `BC3_UNORM_SRGB` |
| 1608016 | [SkyWater_SpeckleMask.dds](Textures/SkyWater_SpeckleMask.dds) | 天空与水面叠层共用的散点遮罩 | 256 × 256 | `BC7_UNORM` |
| 1608039 | [WaterSurface_Normal.dds](Textures/WaterSurface_Normal.dds) | 水面叠层的双通道法线 | 512 × 512 | `BC5_UNORM` |
| 1608120 | [WaterSurface_CellNoise.dds](Textures/WaterSurface_CellNoise.dds) | 水面叠层的胞状噪声 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1608127 | [WaterSurface_ContrastNoise.dds](Textures/WaterSurface_ContrastNoise.dds) | 水面叠层的高对比度噪声 | 256 × 256 | `BC1_UNORM_SRGB` |
| 1608131 | [Clouds_CellNoise.dds](Textures/Clouds_CellNoise.dds) | 云雾的胞状噪声 | 256 × 256 | `BC1_UNORM_SRGB` |
| 1612946 | [RockRidge_BaseColor.dds](Textures/RockRidge_BaseColor.dds) | 远景山脊底色 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 1612950 | [RockRidge_Normal.dds](Textures/RockRidge_Normal.dds) | 远景山脊切线空间法线 | 1024 × 1024 | `BC5_UNORM` |
| 1612954 | [Water_SurfaceMasks.dds](Textures/Water_SurfaceMasks.dds) | 水面着色用的多通道遮罩 | 1024 × 1024 | `BC3_UNORM` |
| 1612960 | [Rocks_BaseColor.dds](Textures/Rocks_BaseColor.dds) | 远景岩石及镜像实例的底色 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 1612988 | [Rocks_Normal.dds](Textures/Rocks_Normal.dds) | 远景岩石及镜像实例的法线 | 1024 × 1024 | `BC5_UNORM` |
| 1613020 | [Rocks_DetailNoise.dds](Textures/Rocks_DetailNoise.dds) | 岩石和山脊共用的双色细节噪声 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 1613027 | [StageFloor_SurfaceDetail.dds](Textures/StageFloor_SurfaceDetail.dds) | 地面细节纹理 | 512 × 512 | `BC7_UNORM` |
| 1613045 | [WaterSurface_Iridescence.dds](Textures/WaterSurface_Iridescence.dds) | 水面叠层的彩色光斑 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 1613053 | [WaterSurface_FoamNoise.dds](Textures/WaterSurface_FoamNoise.dds) | 水面叠层的泡沫状噪声 | 1024 × 1024 | `BC1_UNORM` |
| 1613054 | [HorizonClouds_GradientNoise.dds](Textures/HorizonClouds_GradientNoise.dds) | 地平线云层的双色渐变噪声 | 256 × 256 | `BC1_UNORM_SRGB` |
| 1613055 | [HorizonClouds_EdgeFade.dds](Textures/HorizonClouds_EdgeFade.dds) | 地平线云层的边缘渐隐遮罩 | 256 × 256 | `BC1_UNORM_SRGB` |
| 1613056 | [SkyParticlesC_TriangleMask.dds](Textures/SkyParticlesC_TriangleMask.dds) | 天空粒子 C 的空心三角形遮罩 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1613059 | [WaterSurface_Caustics.dds](Textures/WaterSurface_Caustics.dds) | 水面叠层的焦散纹样 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1613064 | [WaterSurface_CloudNoise.dds](Textures/WaterSurface_CloudNoise.dds) | 水面叠层的云状噪声 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1613072 | [Water_WaveVectorMask.dds](Textures/Water_WaveVectorMask.dds) | 水波方向与遮罩，顶点和像素阶段共用 | 256 × 256 | `B8G8R8A8_UNORM` |
| 1613163 | [StageFloor_BaseColor.dds](Textures/StageFloor_BaseColor.dds) | 地面底色和浅色纹理 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1613176 | [StageFloor_GrainNoise.dds](Textures/StageFloor_GrainNoise.dds) | 地面颗粒噪声 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 1613204 | [Water_FineGrain.dds](Textures/Water_FineGrain.dds) | 水面高分辨率颗粒细节 | 2048 × 2048 | `BC1_UNORM_SRGB` |
| 1613236 | [SkyParticlesA_BubbleAtlas.dds](Textures/SkyParticlesA_BubbleAtlas.dds) | 天空粒子 A 的四格圆形光斑 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1613240 | [SkyParticlesB_FrameMask.dds](Textures/SkyParticlesB_FrameMask.dds) | 天空粒子 B 的方框渐变遮罩 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 1613271 | [SkyParticles_TriangleNormal.dds](Textures/SkyParticles_TriangleNormal.dds) | 三角形天空粒子的双通道法线 | 512 × 512 | `BC5_UNORM` |
| 1613279 | [SkyParticles_GradientMask.dds](Textures/SkyParticles_GradientMask.dds) | 天空粒子的渐变和透明度 | 256 × 256 | `BC3_UNORM_SRGB` |
| 1613283 | [SkyParticlesE_DiscMask.dds](Textures/SkyParticlesE_DiscMask.dds) | 天空粒子 E 的圆形遮罩 | 512 × 512 | `BC3_UNORM_SRGB` |
| 1613879 | [SkyParticles_DetailNoise.dds](Textures/SkyParticles_DetailNoise.dds) | 六组天空粒子共用的彩色细节噪声 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 1613886 | [SkyParticles_Normal.dds](Textures/SkyParticles_Normal.dds) | 圆形和方形天空粒子的双通道法线 | 1024 × 1024 | `BC5_UNORM` |
| 1614031 | [SkyParticlesF_TriangleMask.dds](Textures/SkyParticlesF_TriangleMask.dds) | 天空粒子 F 的实心三角形遮罩 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1620153 | [Backdrop_LeftCardsSoftMask.dds](Textures/Backdrop_LeftCardsSoftMask.dds) | 左侧卡片组的柔边遮罩 | 128 × 128 | `BC1_UNORM_SRGB` |
| 1621839 | [Backdrop_CardRowGradient.dds](Textures/Backdrop_CardRowGradient.dds) | 卡片组渐变遮罩 | 256 × 256 | `BC1_UNORM_SRGB` |
| 1621877 | [Backdrop_CheckerMask.dds](Textures/Backdrop_CheckerMask.dds) | 格纹装饰的黑白分区遮罩 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1621880 | [Backdrop_PaintedPanel.dds](Textures/Backdrop_PaintedPanel.dds) | 背景印花装饰板底图 | 1024 × 512 | `BC3_UNORM_SRGB` |
| 1621885 | [Backdrop_PanelCloudNoise.dds](Textures/Backdrop_PanelCloudNoise.dds) | 月相立柱和格纹装饰的云状噪声 | 512 × 512 | `BC1_UNORM_SRGB` |
| 1621886 | [Backdrop_CardRow.dds](Textures/Backdrop_CardRow.dds) | 两组背景卡片底图 | 1024 × 256 | `BC3_UNORM_SRGB` |
| 1621891 | [Backdrop_PanelNoise.dds](Textures/Backdrop_PanelNoise.dds) | 背景装饰板共用的多通道噪声 | 512 × 512 | `BC3_UNORM_SRGB` |
| 1621896 | [Backdrop_MoonColumn.dds](Textures/Backdrop_MoonColumn.dds) | 月相立柱底图 | 256 × 1024 | `BC3_UNORM_SRGB` |
| 1621916 | [Backdrop_DistantPanel.dds](Textures/Backdrop_DistantPanel.dds) | 远处装饰板底图 | 1024 × 512 | `BC3_UNORM_SRGB` |
| 1621917 | [Backdrop_DividerGradient.dds](Textures/Backdrop_DividerGradient.dds) | 分隔线渐变遮罩 | 256 × 256 | `BC3_UNORM` |
| 1622947 | [Backdrop_CheckerPanel.dds](Textures/Backdrop_CheckerPanel.dds) | 双色格纹装饰板底图 | 512 × 512 | `BC3_UNORM_SRGB` |

## 来源

资源来自用户提供的 `灰姑娘.rdc`，D3D12 第 29916 帧。本机为回放调整了临时副本的渲染目标显存布局。网格取自该帧顶点着色器输出，未重建骨骼层级或动画。文件名和槽名为便于查找而命名。

源文件 SHA-256 为 `71d898b439e8a59485e0340a70c849c1a29675f670d723bccc550483d280ba99`。

角色、场景和美术资源权利归各自权利人所有。本目录供本机渲染分析使用。
