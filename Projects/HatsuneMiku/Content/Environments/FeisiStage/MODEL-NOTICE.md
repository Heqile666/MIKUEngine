# 菲斯 · 背景的截帧资源

在 MIKUEngine 中打开 [Feisi.map](../../Scenes/Feisi.map) 查看完整场景。舞台材质共用 [NightStage](../../Shaders/Surfaces/NightStage/) 下的表面 Shader，水面使用场景深度计算岸边过渡。下表记录原帧的资源绑定，引擎实际使用的 DDS 和参数见 [Materials](Materials/) 目录下各个 `.mat` 文件的 `parameters`。

[FeisiStage.gltf](FeisiStage.gltf) 包含地面、水面和远景岩石。[FeisiBackdrop.gltf](FeisiBackdrop.gltf) 包含角色身后的装饰板。[FeisiSky.gltf](FeisiSky.gltf) 包含天空和大气层。三个模型和角色共用原点和朝向，单位为米，Y 轴向上。天空半径约 1,000 米，查看角色时可单独选中角色取景。

| 模型 | 内容 | 分段 | 顶点 | 三角形 |
| --- | --- | ---: | ---: | ---: |
| [FeisiStage](FeisiStage.gltf) | 地面、水面、远景岩石和外层水面 | 6 | 35,880 | 53,065 |
| [FeisiBackdrop](FeisiBackdrop.gltf) | 卡片、印花、月相立柱和格纹装饰 | 7 | 28 | 14 |
| [FeisiSky](FeisiSky.gltf) | 天空、云、雾和远处粒子 | 11 | 19,900 | 29,528 |

装饰板在场景中具有三维位置。角色头像、数值、文字、按钮和 UID 所在的界面合成绘制已排除。远景岩石与粒子实例按各自的变换展开，重合的材质绘制共用一份几何。

引擎的 DDS 读取器尚不支持纹理 537 的 R16G16_UNORM 格式。[Water_EnvironmentBRDF.dds](Textures/Water_EnvironmentBRDF.dds) 使用 R32G32_FLOAT 存储，逐通道还原至 16 位后与抓帧数据一致。原始格式副本保留在本机 `Build/Exports/Feisi/Dds/texture_537.dds`。

## 贴图与材质槽

本目录的 [Textures](Textures/) 下有 70 份 DDS 和 18 张 glTF 预览 PNG。PNG 与对应 DDS 使用相同的部位和用途名。带 `_RAsAlpha` 的 PNG 以红色通道作为透明度。两份目录都保留了共用的抖动噪声（570）和反射环境数组（2985321）。

表中列出本帧的绘制事件和相关材质使用的贴图。静态纹理的资源 ID 可在 [DDS 文件对照表](#dds-文件对照表) 中查找。常规预览材质只绑定底色或遮罩，未还原原游戏的全部光照、透明混合和动态效果。

### FeisiStage

| 材质槽 | EID | 预览贴图 | 其他静态纹理 ID |
| --- | ---: | --- | --- |
| Rocks | 4097 | [Rocks_BaseColor.png](Textures/Rocks_BaseColor.png) | 570、2708038、2934799、2935020、2991448 |
| RockRidge | 4107 | [RockRidge_BaseColor.png](Textures/RockRidge_BaseColor.png) | 570、2708038、2934799、2991448、2991449 |
| RocksMirrored | 4116 | [Rocks_BaseColor.png](Textures/Rocks_BaseColor.png) | 570、2708038、2934799、2935020、2991448 |
| StageFloor | 4174 | [StageFloor_BaseColor.png](Textures/StageFloor_BaseColor.png) | 2564832、2564915、2935103、2986209 |
| Water | 9245 | — | 537、570、685、686、2587030、2934797、2935402、2984869、2984883、2985607、2986255、2987168、2991452 |
| WaterSurface | 9390 | [WaterSurface_BasePattern.png](Textures/WaterSurface_BasePattern.png) | 2622402、2637338、2637341、2637344、2637345、2708046、2934999、2935006、2935011、2935390 |

### FeisiBackdrop

| 材质槽 | EID | 预览贴图 | 其他静态纹理 ID |
| --- | ---: | --- | --- |
| CardRow | 9602 | [Backdrop_CardRow.png](Textures/Backdrop_CardRow.png) | 2988658 |
| DistantPanel | 9612 | [Backdrop_DistantPanel.png](Textures/Backdrop_DistantPanel.png) | 2935026 |
| PaintedPanel | 9622 | [Backdrop_PaintedPanel.png](Textures/Backdrop_PaintedPanel.png) | 2935026 |
| Divider | 9632 | [Backdrop_Divider.png](Textures/Backdrop_Divider.png) | 2988655 |
| CardRowLeft | 9655 | [Backdrop_CardRow.png](Textures/Backdrop_CardRow.png) | 2988656 |
| MoonColumn | 9665 | [Backdrop_MoonColumn.png](Textures/Backdrop_MoonColumn.png) | 2935026、2988740 |
| CheckerPanel | 9687 | [Backdrop_CheckerPanel.png](Textures/Backdrop_CheckerPanel.png) | 2935026、2988739、2988740 |

### FeisiSky

| 材质槽 | EID | 预览贴图 | 其他静态纹理 ID |
| --- | ---: | --- | --- |
| NightSky | 4190 | — | 2576729、2622386、2622402 |
| HighClouds | 9471 | [Clouds_ColorNoise.png](Textures/Clouds_ColorNoise.png) | 2605354、2714122、2934824、2935419 |
| LowClouds | 9473 | [Clouds_ColorNoise.png](Textures/Clouds_ColorNoise.png) | 2605354、2714122、2934824、2935419 |
| HorizonClouds | 9492 | [HorizonClouds_CloudMask.png](Textures/HorizonClouds_CloudMask.png) | 685、686、2935376、2935396、2985321 |
| Mist | 9582 | [Clouds_ColorNoise.png](Textures/Clouds_ColorNoise.png) | 2605354、2714122、2934824、2935419 |
| SkyParticlesA | 9513 | [SkyParticlesA_BubbleAtlas_RAsAlpha.png](Textures/SkyParticlesA_BubbleAtlas_RAsAlpha.png) | 2633941、2637180、2637200、2637335 |
| SkyParticlesB | 9523 | [SkyParticlesB_FrameMask_RAsAlpha.png](Textures/SkyParticlesB_FrameMask_RAsAlpha.png) | 2633941、2637180、2637200、2637335 |
| SkyParticlesC | 9534 | [SkyParticlesC_TriangleMask_RAsAlpha.png](Textures/SkyParticlesC_TriangleMask_RAsAlpha.png) | 2633941、2637180、2637194、2637200 |
| SkyParticlesD | 9545 | [SkyParticlesD_SquareMask_RAsAlpha.png](Textures/SkyParticlesD_SquareMask_RAsAlpha.png) | 2633941、2637180、2637200、2637335 |
| SkyParticlesE | 9555 | [SkyParticlesE_DiscMask_RAsAlpha.png](Textures/SkyParticlesE_DiscMask_RAsAlpha.png) | 2633941、2637180、2637200、2637335 |
| SkyParticlesF | 9565 | [SkyParticlesF_TriangleMask_RAsAlpha.png](Textures/SkyParticlesF_TriangleMask_RAsAlpha.png) | 2633941、2637180、2637194、2637200 |

## DDS 文件对照表

文件名和用途依据本帧的材质绑定与纹理内容整理。未能确认的多通道遮罩仅描述所属部位和整体用途。表中格式取自项目中的 DDS 文件头。

| 资源 ID | DDS 文件 | 用途 | 尺寸 | 格式 |
| ---: | --- | --- | --- | --- |
| 537 | [Water_EnvironmentBRDF.dds](Textures/Water_EnvironmentBRDF.dds) | 水面环境反射的 BRDF 积分查找表 | 128 × 32 | `R32G32_FLOAT` |
| 570 | [Shared_DitherNoise.dds](Textures/Shared_DitherNoise.dds) | 抖动采样用的单通道噪声 | 64 × 64 | `R8_UNORM` |
| 685 | [Shared_BlueNoiseScalar.dds](Textures/Shared_BlueNoiseScalar.dds) | 单通道蓝噪声序列 | 128 × 8192 | `R8_UNORM` |
| 686 | [Shared_BlueNoiseVector.dds](Textures/Shared_BlueNoiseVector.dds) | 双通道蓝噪声序列 | 128 × 8192 | `B8G8R8A8_UNORM` |
| 2564832 | [StageFloor_FlatNormal.dds](Textures/StageFloor_FlatNormal.dds) | 地面材质的平坦法线 | 16 × 16 | `BC5_UNORM` |
| 2564915 | [StageFloor_ColorSample.dds](Textures/StageFloor_ColorSample.dds) | 地面颜色输入 | 2 × 2 | `B8G8R8A8_UNORM_SRGB` |
| 2576729 | [NightSky_ColorLUT.dds](Textures/NightSky_ColorLUT.dds) | 夜空颜色查找表 | 256 × 256 | `R16G16B16A16_FLOAT` |
| 2584764 | [Clouds_ColorNoise.dds](Textures/Clouds_ColorNoise.dds) | 高云、低云和雾共用的彩色噪声 | 512 × 512 | `BC1_UNORM_SRGB` |
| 2587030 | [Water_WaveNormalMask.dds](Textures/Water_WaveNormalMask.dds) | 水波细节方向与遮罩，采样 R、G、A 通道 | 256 × 256 | `BC3_UNORM` |
| 2605354 | [Clouds_CellNoise.dds](Textures/Clouds_CellNoise.dds) | 云雾的胞状噪声 | 256 × 256 | `BC1_UNORM_SRGB` |
| 2622386 | [NightSky_StarNoise.dds](Textures/NightSky_StarNoise.dds) | 夜空散点噪声 | 256 × 256 | `BC4_UNORM` |
| 2622402 | [SkyWater_SpeckleMask.dds](Textures/SkyWater_SpeckleMask.dds) | 天空与水面叠层共用的散点遮罩 | 256 × 256 | `BC7_UNORM` |
| 2633916 | [SkyParticlesD_SquareMask.dds](Textures/SkyParticlesD_SquareMask.dds) | 天空粒子 D 的柔边方形遮罩 | 256 × 256 | `BC1_UNORM_SRGB` |
| 2633941 | [SkyParticles_GradientMask.dds](Textures/SkyParticles_GradientMask.dds) | 天空粒子的渐变和透明度 | 256 × 256 | `BC3_UNORM_SRGB` |
| 2637179 | [SkyParticlesA_BubbleAtlas.dds](Textures/SkyParticlesA_BubbleAtlas.dds) | 天空粒子 A 的四格圆形光斑 | 512 × 512 | `BC1_UNORM_SRGB` |
| 2637180 | [SkyParticles_CellNoise.dds](Textures/SkyParticles_CellNoise.dds) | 六组天空粒子共用的胞状噪声 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 2637194 | [SkyParticles_TriangleNormal.dds](Textures/SkyParticles_TriangleNormal.dds) | 三角形天空粒子的双通道法线 | 512 × 512 | `BC5_UNORM` |
| 2637198 | [SkyParticlesC_TriangleMask.dds](Textures/SkyParticlesC_TriangleMask.dds) | 天空粒子 C 的空心三角形遮罩 | 512 × 512 | `BC1_UNORM_SRGB` |
| 2637200 | [SkyParticles_DetailNoise.dds](Textures/SkyParticles_DetailNoise.dds) | 六组天空粒子共用的彩色细节噪声 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 2637201 | [SkyParticlesE_DiscMask.dds](Textures/SkyParticlesE_DiscMask.dds) | 天空粒子 E 的圆形遮罩 | 512 × 512 | `BC3_UNORM_SRGB` |
| 2637216 | [SkyParticlesB_FrameMask.dds](Textures/SkyParticlesB_FrameMask.dds) | 天空粒子 B 的方框渐变遮罩 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 2637335 | [SkyParticles_Normal.dds](Textures/SkyParticles_Normal.dds) | 圆形和方形天空粒子的双通道法线 | 1024 × 1024 | `BC5_UNORM` |
| 2637338 | [WaterSurface_FoamNoise.dds](Textures/WaterSurface_FoamNoise.dds) | 水面叠层的泡沫状噪声 | 1024 × 1024 | `BC1_UNORM` |
| 2637341 | [WaterSurface_CellNoise.dds](Textures/WaterSurface_CellNoise.dds) | 水面叠层的胞状噪声 | 512 × 512 | `BC1_UNORM_SRGB` |
| 2637344 | [WaterSurface_CloudNoise.dds](Textures/WaterSurface_CloudNoise.dds) | 水面叠层的云状噪声 | 512 × 512 | `BC1_UNORM_SRGB` |
| 2637345 | [WaterSurface_Caustics.dds](Textures/WaterSurface_Caustics.dds) | 水面叠层的焦散纹样 | 512 × 512 | `BC1_UNORM_SRGB` |
| 2708038 | [Rocks_CloudNoise.dds](Textures/Rocks_CloudNoise.dds) | 远景岩石共用的云状噪声 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 2708046 | [WaterSurface_SoftNoise.dds](Textures/WaterSurface_SoftNoise.dds) | 水面叠层的柔和噪声 | 256 × 256 | `B8G8R8A8_UNORM_SRGB` |
| 2714122 | [Clouds_DensityNoise.dds](Textures/Clouds_DensityNoise.dds) | 云雾明暗变化噪声 | 512 × 512 | `BC1_UNORM_SRGB` |
| 2714129 | [SkyParticlesF_TriangleMask.dds](Textures/SkyParticlesF_TriangleMask.dds) | 天空粒子 F 的实心三角形遮罩 | 512 × 512 | `BC1_UNORM_SRGB` |
| 2934797 | [Water_RippleNoise.dds](Textures/Water_RippleNoise.dds) | 水面顶点和像素阶段共用的单通道噪声 | 32 × 32 | `R8_UNORM` |
| 2934799 | [Rocks_ReflectionCube.dds](Textures/Rocks_ReflectionCube.dds) | 远景岩石的高动态范围反射立方体 | 256 × 256 × 6 面 | `BC6H_UF16` |
| 2934824 | [Clouds_GradientLUT.dds](Textures/Clouds_GradientLUT.dds) | 云雾渐变查找表 | 256 × 2 | `R16G16B16A16_FLOAT` |
| 2934994 | [RockRidge_BaseColor.dds](Textures/RockRidge_BaseColor.dds) | 远景山脊底色 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 2934999 | [WaterSurface_GrainNoise.dds](Textures/WaterSurface_GrainNoise.dds) | 水面叠层的颗粒噪声 | 256 × 256 | `BC1_UNORM` |
| 2935006 | [WaterSurface_Normal.dds](Textures/WaterSurface_Normal.dds) | 水面叠层的双通道法线 | 512 × 512 | `BC5_UNORM` |
| 2935009 | [WaterSurface_BasePattern.dds](Textures/WaterSurface_BasePattern.dds) | 水面叠层的灰阶基底纹理 | 512 × 512 | `BC1_UNORM_SRGB` |
| 2935011 | [WaterSurface_Iridescence.dds](Textures/WaterSurface_Iridescence.dds) | 水面叠层的彩色光斑 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 2935020 | [Rocks_Normal.dds](Textures/Rocks_Normal.dds) | 远景岩石及镜像实例的法线 | 1024 × 1024 | `BC5_UNORM` |
| 2935026 | [Backdrop_PanelNoise.dds](Textures/Backdrop_PanelNoise.dds) | 背景装饰板共用的多通道噪声 | 512 × 512 | `BC3_UNORM_SRGB` |
| 2935054 | [Rocks_BaseColor.dds](Textures/Rocks_BaseColor.dds) | 远景岩石及镜像实例的底色 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 2935103 | [StageFloor_SurfaceDetail.dds](Textures/StageFloor_SurfaceDetail.dds) | 地面细节纹理 | 512 × 512 | `BC7_UNORM` |
| 2935376 | [HorizonClouds_GradientNoise.dds](Textures/HorizonClouds_GradientNoise.dds) | 地平线云层的双色渐变噪声 | 256 × 256 | `BC1_UNORM_SRGB` |
| 2935387 | [HorizonClouds_CloudMask.dds](Textures/HorizonClouds_CloudMask.dds) | 地平线云层轮廓和透明度 | 128 × 64 | `BC3_UNORM_SRGB` |
| 2935390 | [WaterSurface_ContrastNoise.dds](Textures/WaterSurface_ContrastNoise.dds) | 水面叠层的高对比度噪声 | 256 × 256 | `BC1_UNORM_SRGB` |
| 2935396 | [HorizonClouds_EdgeFade.dds](Textures/HorizonClouds_EdgeFade.dds) | 地平线云层的边缘渐隐遮罩 | 256 × 256 | `BC1_UNORM_SRGB` |
| 2935402 | [Water_GradientField.dds](Textures/Water_GradientField.dds) | 水面顶点和像素阶段共用的颜色渐变场 | 64 × 128 | `B8G8R8A8_UNORM` |
| 2935419 | [Clouds_SoftNoise.dds](Textures/Clouds_SoftNoise.dds) | 云雾的柔和噪声 | 256 × 256 | `BC1_UNORM_SRGB` |
| 2984869 | [Water_ScalarField.dds](Textures/Water_ScalarField.dds) | 水面顶点和像素阶段共用的标量场 | 64 × 64 | `R16_FLOAT` |
| 2984883 | [Water_VectorField.dds](Textures/Water_VectorField.dds) | 水面顶点和像素阶段共用的向量场 | 32 × 32 | `B8G8R8A8_UNORM` |
| 2985155 | [Backdrop_Divider.dds](Textures/Backdrop_Divider.dds) | 背景竖向分隔线 | 4 × 1024 | `BC1_UNORM_SRGB` |
| 2985321 | [Shared_ReflectionProbeArray.dds](Textures/Shared_ReflectionProbeArray.dds) | 反射环境立方体数组，含十一组环境 | 64 × 64 × 66 面 | `R16G16B16A16_FLOAT` |
| 2985607 | [Water_ReflectionCube.dds](Textures/Water_ReflectionCube.dds) | 水面反射环境立方体 | 128 × 128 × 6 面 | `R16G16B16A16_FLOAT` |
| 2986209 | [StageFloor_GrainNoise.dds](Textures/StageFloor_GrainNoise.dds) | 地面颗粒噪声 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 2986253 | [StageFloor_BaseColor.dds](Textures/StageFloor_BaseColor.dds) | 地面底色和浅色纹理 | 512 × 512 | `BC1_UNORM_SRGB` |
| 2986255 | [Water_SurfaceMasks.dds](Textures/Water_SurfaceMasks.dds) | 水面着色用的多通道遮罩 | 1024 × 1024 | `BC3_UNORM` |
| 2987168 | [Water_FineGrain.dds](Textures/Water_FineGrain.dds) | 水面高分辨率颗粒细节 | 2048 × 2048 | `BC1_UNORM_SRGB` |
| 2988654 | [Backdrop_MoonColumn.dds](Textures/Backdrop_MoonColumn.dds) | 月相立柱底图 | 256 × 1024 | `BC3_UNORM_SRGB` |
| 2988655 | [Backdrop_DividerGradient.dds](Textures/Backdrop_DividerGradient.dds) | 分隔线渐变遮罩 | 256 × 256 | `BC3_UNORM` |
| 2988656 | [Backdrop_LeftCardsSoftMask.dds](Textures/Backdrop_LeftCardsSoftMask.dds) | 左侧卡片组的柔边遮罩 | 128 × 128 | `BC1_UNORM_SRGB` |
| 2988658 | [Backdrop_CardRowGradient.dds](Textures/Backdrop_CardRowGradient.dds) | 卡片组渐变遮罩 | 256 × 256 | `BC1_UNORM_SRGB` |
| 2988667 | [Backdrop_DistantPanel.dds](Textures/Backdrop_DistantPanel.dds) | 远处装饰板底图 | 1024 × 512 | `BC3_UNORM_SRGB` |
| 2988693 | [Backdrop_PaintedPanel.dds](Textures/Backdrop_PaintedPanel.dds) | 背景印花装饰板底图 | 1024 × 512 | `BC3_UNORM_SRGB` |
| 2988732 | [Backdrop_CardRow.dds](Textures/Backdrop_CardRow.dds) | 两组背景卡片底图 | 1024 × 256 | `BC3_UNORM_SRGB` |
| 2988733 | [Backdrop_CheckerPanel.dds](Textures/Backdrop_CheckerPanel.dds) | 双色格纹装饰板底图 | 512 × 512 | `BC3_UNORM_SRGB` |
| 2988739 | [Backdrop_CheckerMask.dds](Textures/Backdrop_CheckerMask.dds) | 格纹装饰的黑白分区遮罩 | 512 × 512 | `BC1_UNORM_SRGB` |
| 2988740 | [Backdrop_PanelCloudNoise.dds](Textures/Backdrop_PanelCloudNoise.dds) | 月相立柱和格纹装饰的云状噪声 | 512 × 512 | `BC1_UNORM_SRGB` |
| 2991448 | [Rocks_DetailNoise.dds](Textures/Rocks_DetailNoise.dds) | 岩石和山脊共用的双色细节噪声 | 1024 × 1024 | `BC1_UNORM_SRGB` |
| 2991449 | [RockRidge_Normal.dds](Textures/RockRidge_Normal.dds) | 远景山脊切线空间法线 | 1024 × 1024 | `BC5_UNORM` |
| 2991452 | [Water_WaveVectorMask.dds](Textures/Water_WaveVectorMask.dds) | 水波方向与遮罩，顶点和像素阶段共用 | 256 × 256 | `B8G8R8A8_UNORM` |

## 来源

资源来自用户提供的 `菲斯.rdc`，D3D12 第 54913 帧。回放使用调整了渲染目标显存布局的临时副本。网格取自该帧顶点着色器输出，未重建骨骼层级或动画。文件名和槽名为便于查找而命名。

源文件 SHA-256 为 `429224d58c0be95ef3ff27a7016698ae8dfafbde727b32bafc75739cb12840cf`。

角色、场景和美术资源权利归各自权利人所有。本目录供本机渲染分析使用。
