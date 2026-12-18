# 灰姑娘和菲斯的材质程序与原帧绑定

从[场景与材质说明](CharacterRendering.md#灰姑娘和菲斯)进入项目。排查单个材质时，先选定抓帧和网格槽，再按下表中的事件号查程序和资源。相同的像素着色器可以使用不同的常量、纹理视图和顶点流。下文的 EID、程序 ID 和资源 ID 都只在对应抓帧内有效。

| 目录名 | 捕获文件 | 帧号 | 文件 SHA-256 |
| --- | --- | --- | --- |
| Cinderella | 灰姑娘.rdc | 29916 | `71d898b439e8a59485e0340a70c849c1a29675f670d723bccc550483d280ba99` |
| Feisi | 菲斯.rdc | 54913 | `429224d58c0be95ef3ff27a7016698ae8dfafbde727b32bafc75739cb12840cf` |

## 从事件查到程序

以下路径相对仓库根目录，`<角色>` 取上表中的目录名。`Build/` 下的文件是本次离线导出和核验的中间数据。场景运行时使用 `Projects/HatsuneMiku/Content/` 中的资产。

| 位置 | 查找方法 |
| --- | --- |
| `Build/Exports/<角色>/extraction.json` | 对照帧号、哈希、`uiExcluded` 和各模型的 `sections`。原始位置以厘米计，减去 `sourceOriginCm` 后按 X、Z、Y 重排并乘 0.01 得到模型局部米制坐标。方向只重排轴。 |
| `Build/Exports/<角色>/actions.json`、`draw.json` | 前者查事件次序和调度，后者按 EID 查 `vs`、`ps`、`vb`、`ib`、`psres`、`out` 和 `depth`。 |
| `Build/Exports/<角色>/DDS-Names.txt` | 用 `psres` 中的资源 ID 查静态纹理名。对场景色、深度等动态输入，沿资源 ID 回查写入它的事件。 |
| `Build/CharacterMigration/NextPass/Samplers/<角色>.json` | 先查 EID，再查 s 槽。每行依次记录 mip 偏移、最大各向异性、U 寻址模式、最小和最大 LOD、缩小过滤及 mip 过滤。 |
| `Build/CharacterMigration/Fidelity/DXIL/<角色>/` | 已导出的材质事件查 `event<EID>.json` 中的 `shader`、`slots` 和 `buffers`。按程序 ID 找 `.bin`、`.asm` 和反译的 `.hlsl`，按事件号查 `<EID>_cb<槽号>.bin`。 |
| `Build/Exports/NextStage/CharacterLights/<角色>/metadata.json`、`Build/Exports/NextStage/CharacterIBL/<角色>/metadata.json` | 前者记录角色聚光调度，后者记录面部锚点调度和反射合成。按 EID 对照程序、资源格式和常量缓冲。 |

在仓库根目录运行以下命令可列出灰姑娘裙装的原始像素着色器和绑定。每条 `psres` 依次给出 t 槽、资源 ID、视图格式、字节偏移和字节数。

```powershell
$source = 'Build/Exports/Cinderella'
$events = Get-Content "$source/draw.json" -Raw -Encoding UTF8 | ConvertFrom-Json
$draw = $events.PSObject.Properties['10264'].Value
$draw.ps
foreach ($binding in $draw.psres) {
    $binding -join '  '
}
```

## 衣物和饰品

下表以 `Build/CharacterMigration/NextPass/manifest.json` 的数组为基础，并补入鞋面的原始事件。四列依次是基础 GBuffer、切线与各向异性、主体着色和描边的 EID。列顺序遵循清单，实际回放时描边先于主体。从角色 glTF 的材质槽读取 `extras.mikuMaterial`，即可定位[灰姑娘](../Projects/HatsuneMiku/Content/Characters/Cinderella/Materials/)或[菲斯](../Projects/HatsuneMiku/Content/Characters/Feisi/Materials/)的 `.mat`。文件里的 `shader` 指向 HLSL 入口，`parameters` 记录贴图和数值，`renderState` 控制深度、模板和混合。两个角色的入口位于各自的 `Shaders/Generated/`。

| 角色 | 网格槽 | 基础 | 切线 | 主体 | 描边 |
| --- | --- | --- | --- | --- | --- |
| 灰姑娘 | DressTrain | 4422 | 5174 | 10271 | 10020 |
| 灰姑娘 | Dress | 4429 | 5167 | 10264 | 10012 |
| 灰姑娘 | GoldLeaves | 4480 | 5220 | 10279 | 10067 |
| 灰姑娘 | Crown | 4499 | 5206 | 10215 | 9968 |
| 灰姑娘 | Shoes | 4566 | — | 10205 | 10057 |
| 灰姑娘 | FloatingProps | 4576 | 5190 | 10187 | 10087 |
| 灰姑娘 | Chains | 4583 | 5197 | 10180 | 10095 |
| 灰姑娘 | HandProps | 4592 | 5183 | 10195 | 10078 |
| 菲斯 | Headdress | 3987 | 4787 | 9115 | 8885 |
| 菲斯 | Dress | 4025 | 4758 | 9090 | 8839 |
| 菲斯 | Stockings | 4133 | 4745 | 9046 | 8956 |
| 菲斯 | SkirtShoes | 4160 | 4752 | 9038 | 8932 |

### 裙装的纹理绑定

下文的 t 槽均为原始程序的 SRV 寄存器。每行按槽号递增列出绑定，名称取自 `DDS-Names.txt`。程序是否实际采样某个槽还需查看对应的指令和分支。灰姑娘 E10264 与 E10271 共用 PS 1609357，菲斯 E9090 使用 PS 3245276。

| 事件 | 槽 | 依次绑定的纹理 |
| --- | --- | --- |
| 灰姑娘 E4429 | t2–t7 | Dress_Normal、Dress_BaseColor、Dress_SurfaceMasks、Surface_DetailNoise、Dress_RegionMasks、Dress_DetailMask |
| 灰姑娘 E5167 | t0–t1 | Dress_Normal、Dress_LayerMasks |
| 灰姑娘 E10264 | t13–t18 | Dress_Normal、Dress_BaseColor、Dress_SurfaceMasks、Surface_DetailNoise、Dress_RegionMasks、Dress_ShadingMasks |
| 灰姑娘 E10264 | t19–t24 | Shared_DitherNoise、Dress_LayerMasks、Dress_DetailMask、Surface_HighlightMatCap、Surface_ColorNoise、Dress_FineDetailMask |
| 灰姑娘 E10012 | t9–t14 | 与 E10264 的 t13–t18 相同 |
| 菲斯 E9090 | t13–t18 | Dress_Normal、Dress_BaseColor、Dress_SurfaceMasks、Surface_StreakMasks、Dress_RegionMasks、Dress_DetailNormal |
| 菲斯 E9090 | t19–t23 | Dress_DetailMask、Shared_DitherNoise、Surface_HighlightMatCap、Dress_LayerMasks、Surface_HighlightMatCap |

两次裙装主体绘制的 s0 和 s1 都使用 4 倍各向异性和约 −1.469643 的 mip 偏移，U 寻址分别为 Wrap、ClampEdge。s5–s8 的 mip 偏移为 0。要判定某张纹理所用的采样器，需在对应程序的采样指令中配对 t 槽和 s 槽。

## 头发、皮肤和眼睛

在[角色表面程序](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/)中按 `Hair`、`Skin`、`Face` 和 `Iris` 查找入口。下表的空项表示未在此列单列事件。刘海的两次主体绘制使用相同的 PS 和纹理，末路顶点流偏移从 128 变为 132 字节、从 112 变为 116 字节。核对透射层时要保留第二次绘制。

| 角色 | 网格槽 | 基础 EID | 切线 EID | 描边 EID | 主体 EID | 主体 PS ID |
| --- | --- | --- | --- | --- | --- | --- |
| 灰姑娘 | Hair | 4490 | 5154 | 10113 | 10169 | 1609261 |
| 灰姑娘 | Bangs | 4412 | 5229 | 10038 | 10317 + 10324 | 1609381 |
| 灰姑娘 | Skin | 4466 | — | 10132 | 10296 | 1609375 |
| 灰姑娘 | Face | 4443 | — | 9985 | 10240 | 1609339 |
| 灰姑娘 | FaceDetails | 4450 | — | 9993 | 10247 | 1609339 |
| 灰姑娘 | Iris | 4513 | — | — | 10231 | 1609335 |
| 菲斯 | Hair | 4143 | 4802 | 8912 | 9005 | 2938627 |
| 菲斯 | Bangs | 4150 | 4796 | 8904 | 9154 + 9161 | 2938624 |
| 菲斯 | Skin | 4041 | — | 8968 | 9133 | 2938633 |
| 菲斯 | Face | 4009 | — | 8865 | 9068 | 2938787 |
| 菲斯 | FaceDetails | 4002 | — | 8857 | 9073 | 2938787 |
| 菲斯 | Iris | 4079 | — | — | 9061 | 2938791 |

| 主体事件 | 槽 | 依次绑定的纹理 |
| --- | --- | --- |
| 灰姑娘 E10169、E10317、E10324 | t14–t19 | Hair_Normal、Hair_CoverageMasks、Hair_ShadingMask、Hair_BaseColor、Hair_StrandMasks、Hair_GradientMasks |
| 同上 | t20–t25 | Hair_LayerMasks、Shared_DitherNoise、Hair_StripeMasks、Hair_StripePattern、Hair_StreakMask、Hair_StreakGradient |
| 菲斯 E9005、E9154、E9161 | t14–t18 | Hair_Normal、Hair_BaseColor、Hair_RegionMasks、Hair_StrandMasks、Hair_ShadingMask |
| 同上 | t19–t22 | Hair_LayerMasks、Shared_DitherNoise、Hair_StripeMasks、Hair_StripePattern |
| 灰姑娘 E10296 | t12–t20 | Skin_Normal、Skin_DetailMasks、Skin_BaseColor、Skin_SurfaceMasks、Surface_DetailNoise、Skin_RegionMasks、Shared_DitherNoise、Surface_ColorNoise、Skin_CrackMask |
| 菲斯 E9133 | t12–t18 | Skin_Normal、Skin_RegionMasks、Skin_BaseColor、Skin_SurfaceMasks、Surface_StreakMasks、Skin_DetailMasks、Shared_DitherNoise |
| 灰姑娘 E10240 | t12–t18 | Face_MouthMasks、Face_BaseColor、Face_TransparentMask、Face_ShadingMasks、Face_SideMask、Face_DetailMask、Shared_DitherNoise |
| 菲斯 E9068 | t12–t18 | Face_MouthMasks、Face_BaseColor、Face_ShadingMasks、Face_DirectionalMask、Face_SideMask、Face_DetailMask、Shared_DitherNoise |
| 灰姑娘 E10231 | t12–t15 | Iris_BaseColor、Face_ShadingMasks、Iris_RadialMask、Shared_DitherNoise |
| 菲斯 E9061 | t12–t15 | Iris_BaseColor、Face_DirectionalMask、Iris_RadialMask、Shared_DitherNoise |

灰姑娘头发描边 E10113、E10038 的 t11–t16 对应主体的 t14–t19。菲斯头发描边 E8912、E8904 的 t11–t15 对应主体的 t14–t18。两帧中虹膜 t13 分别引用面部的不同遮罩，替换贴图时要按角色保留这一关系。

## 人物几何描边

灰姑娘的可见角色有 13 次描边颜色绘制，菲斯有 9 次。下表按原帧提交顺序列出预通道与颜色绘制的 EID。最后一列统计该次绘制前后 HDR 缓冲中 RGB 改变的像素数，有效视口为 1707 × 960。五官细节和灰姑娘的鞋子在捕获机位没有改变 RGB，项目保留了它们的几何和材质槽。

| 角色 | 材质槽 | 深度 EID | 颜色 EID | 改变 RGB 的像素 |
| --- | --- | ---: | ---: | ---: |
| 灰姑娘 | CrownOutline | 2497 | 9968 | 135 |
| 灰姑娘 | FaceOutline | 2375 | 9985 | 11 |
| 灰姑娘 | FaceDetailsOutline | 2383 | 9993 | 0 |
| 灰姑娘 | DressOutline | 2443 | 10012 | 605 |
| 灰姑娘 | DressTrainOutline | 2435 | 10020 | 24 |
| 灰姑娘 | BangsOutline | 2512 | 10038 | 669 |
| 灰姑娘 | ShoesOutline | 2426 | 10057 | 0 |
| 灰姑娘 | GoldLeavesOutline | 2474 | 10067 | 25 |
| 灰姑娘 | HandPropsOutline | 2416 | 10078 | 387 |
| 灰姑娘 | FloatingPropsOutline | 2399 | 10087 | 427 |
| 灰姑娘 | ChainsOutline | 2407 | 10095 | 944 |
| 灰姑娘 | HairOutline | 2458 | 10113 | 2071 |
| 灰姑娘 | SkinOutline | 2485 | 10132 | 388 |
| 菲斯 | DressOutline | 1979 | 8839 | 1256 |
| 菲斯 | FaceDetailsOutline | 1896 | 8857 | 0 |
| 菲斯 | FaceOutline | 1902 | 8865 | 64 |
| 菲斯 | HeaddressOutline | 1918 | 8885 | 375 |
| 菲斯 | BangsOutline | 1963 | 8904 | 776 |
| 菲斯 | HairOutline | 1956 | 8912 | 2740 |
| 菲斯 | SkirtShoesOutline | 1988 | 8932 | 998 |
| 菲斯 | StockingsOutline | 1882 | 8956 | 45 |
| 菲斯 | SkinOutline | 1941 | 8968 | 290 |

- **顶点扩张**　[PortraitOutline.hlsli](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/PortraitOutline.hlsli) 从顶点色 BA 解码八面体方向，在切线空间转到世界空间，再投影到当前视平面。R 控制线宽，G 控制沿观察射线的偏移。材质常量提供偏移幅度、偏移下限和线宽系数。顶点着色器使用视深和水平半视场角的正切计算衰减。14 个带遮罩的槽在 LOD −1 读取原纹理 R 通道，皮肤使用 Clamp，其余使用 Wrap。
- **深度与颜色**　glTF 描边图元复用主体顶点和反向三角形索引，与原帧剔除正面等效。深度预通道使用 `greaterOrEqual`，写深度和模板 8，同时将法线目标清为零，避免遮挡处保留身后的表面法线。透明度裁切放在 `DepthNormalsPSMain`。菲斯头发和刘海的原预通道为全覆盖。颜色绘制使用 `equal`，关闭混合、模板测试和深度写入。片元由 `SV_Position` 反投影得到扩张后的观察方向，原位置用于导数与阴影采样。
- **面部**　两个角色的 Face 与 FaceDetails 共用 [FaceOutline.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/FaceOutline.hlsl)。原帧头部三轴按模型局部空间保存，在运行时应用模型变换。光照方向从主灯组件读取，再应用材质的方向旋转。五官遮罩、方向覆盖和明暗偏移按各槽的原始纹理和常量绑定。
- **发丝与刘海**　灰姑娘 E10038、E10113 与菲斯 E8904、E8912 的描边读取扩张位置的单个自定义深度及模板像素。模板位 32 控制头饰遮挡，深度差在 20 至 21 厘米之间过渡。方向阴影用未外扩的表面位置投影，查屏幕阴影遮罩 R 通道。灰姑娘的两个发束槽使用捕获中的原始切线，顶点程序对副切线归一化。菲斯沿用其顶点程序的叉乘结果。着色入口见 [PortraitHairOutlineInputs.hlsli](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/PortraitHairOutlineInputs.hlsli)。
- **透明度裁切**　两份截帧的视图常量第 176 行提供当前采样序号、周期和投影偏移。所有五相位裁切共同读取零起始的 `ViewUniforms.sampleIndex`。世界时间仍驱动纹理流动。评测副本可以用相机投影偏移对齐同一个采样点，正式地图保持自己的视图设置。
- **早期核验**　用导入后的网格与原始相机离线复算顶点，逐槽比较 PostVS 的屏幕位置。最大一组 P95 为 0.022572 像素，单顶点最大误差为 0.492864 像素。该指标只反映顶点投影。比较输出颜色时，把原帧改变 RGB 的区域映射到 4K 并向外扩一像素。新增描边区域的 RGB 平均绝对误差按 0–255 计，灰姑娘从 20.14 降到 16.71，菲斯从 17.78 降到 15.35。此次沿用已有的时序重建。

### 描边在 4K 重建中的变化

原帧的顶点和颜色着色器决定几何覆盖与受光。在相同投影和采样序号下，灰姑娘 E10038、E10113 和菲斯 E8904、E8912 合计改变 14,070 个 GBuffer 像素。复测时引擎的描边绘制覆盖全部这些位置，两人各多出 1 个。这里统计 GBuffer 改变的位置，与上表仅统计 RGB 变化的口径不同。

灰姑娘 E11439、E11451、E11459 和菲斯 E9909、E9921、E9929 分别对应历史颜色检查、空间边缘采样、显示分辨率重建。引擎在 [TemporalAntiAliasing.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Passes/PostProcess/TemporalAA.cpp) 按渲染尺寸创建中间纹理，由视图管理历史。相机抖动和源像素采样使用同一方向。地图保留默认机位。

- [TemporalRejection](../Source/MikuEngine/Shaders/PostProcess/TemporalRejection.hlsl) 在着色分辨率比较当前和历史的 3×3 颜色范围，双向裁剪后估计局部残差和变化，保存颜色参考、历史保留权重及边缘亮度。静态路径用视图变化和深度邻域处理失效。透明层使用合成后的输入。
- [TemporalSpatialAA](../Source/MikuEngine/Shaders/PostProcess/TemporalSpatial.hlsli) 根据亮度确定边缘方向，沿边缘向两侧各检查三个采样点。偏移量和滤波宽度写入两个八位通道。用原帧亮度和活动掩码独立回放，灰姑娘 E11451、菲斯 E9921 输出的两个通道与原件逐字节一致。
- [TemporalUpscale](../Source/MikuEngine/Shaders/PostProcess/TemporalAA.hlsl) 在缺少逐像素运动矢量时使用原程序的输入像素宽度分支。中心和十字邻域按亮度加权，再合成裁剪后的历史和当前颜色。先前仅凭累积权重缩窄滤波范围，会使细线出现断续。原帧中的角色在运动，当前静态网格只能复用同位置历史，仍有发梢位置和锐度差异。

方向光接收沿用原程序的两种坐标。角色独立描边一般从外扩前的位置投影采样，灰姑娘 E10078、E10087、E10095 直接读取光栅位置。发丝投射阴影时采用完整轮廓，观察相机的裁切依旧按材质执行。局部光与反射使用与原 GBuffer 一致的线性 UNORM 量化。眼部反光在雾合成前加入环境探针和引擎局部光的漫反射。

在两张地图的默认机位运行 32 帧，按原始 GBuffer 的最终可见绘制标识分区，以最近邻映射至 3840 × 2160。与无界面原帧比较的 RGB 平均绝对误差如下，范围为 0–255。映射区域可能包含相邻材质。数据与三栏对照保存在本机 `Build/Evidence/CharacterMigration/PortraitPass/Verification.json` 和 `Compare.html`。

| 区域 | 灰姑娘修复前 | 灰姑娘修复后 | 菲斯修复前 | 菲斯修复后 |
| --- | ---: | ---: | ---: | ---: |
| 全部人物描边 | 12.96 | 10.13 | 13.16 | 9.58 |
| 头发和刘海描边 | 16.30 | 11.80 | 15.37 | 11.59 |
| 刘海描边 | 13.65 | 6.87 | 15.71 | 8.30 |
| 脸部描边 | 15.24 | 6.98 | 17.21 | 9.90 |

### 运动时的描边

两份截帧都提供主体的上一帧位置。把原始顶点输出变换回局部空间后，灰姑娘 13 组和菲斯 9 组描边均满足同一关系。上一帧描边位置等于上一帧主体位置加上当前帧的外扩向量。两帧共用这次外扩，轮廓宽度变化不会被误认为网格位移。用 22 组原始顶点核对，复用外扩后最大重投影误差为 0.00068 个 4K 像素。

- [MeshVelocity](../Source/MikuEngine/Source/Rendering/Renderer/Passes/MeshVelocity.cpp) 按视图保存实例变换。变形网格在下一次上传覆盖顶点缓冲之前，由 `Velocity::StorePreviousPositions` 单独保存位置。深度相等的可见面复用深度预通道的顶点程序与剔除状态。像素程序用外扩后的设备深度和逆投影恢复裁剪空间 W，按原帧编码保存屏幕位移及设备深度差。代理重新注册时丢弃旧对应关系。
- [TemporalMotion](../Source/MikuEngine/Shaders/PostProcess/TemporalMotion.hlsl) 对应灰姑娘 E11412、E11420、E11428 和菲斯 E9882、E9890、E9898。先清零，再比较 3×3 内四组相对深度，向上一帧网格投票并保留最近的候选表面。累加和取最大值的 UAV 使用 `ReadWriteUAV` 声明，保证渲染图保留清零步骤。在遮挡边缘，低分辨率颜色参考使用扩张后的速度，显示分辨率历史使用经过遮挡校正的速度。
- 历史样本以五次双线性采样重建。运动一致性同时进入当帧的历史保留判断和下一帧的颜色参考。只有重投影可信时才缩窄重建核。正交视图、原生分辨率抗锯齿和 GPU 发射器未接入网格速度通道。实例和姿势没有更新时可跳过网格速度绘制。
- 透视视图使用时序升采样时，[SceneViewState](../Source/MikuEngine/Source/Rendering/Renderer/View/SceneViewState.cpp) 跨平移和旋转保留历史。即使没有网格速度纹理，[TemporalMotionDilateCS](../Source/MikuEngine/Shaders/PostProcess/TemporalMotion.hlsl) 也可单独计算相机运动。它从深度选中的像素去掉投影抖动，先扣除物体位移，再通过上一帧和当前帧的无抖动矩阵投到上一帧。天空只跟随旋转。上帧位于相机背后或视口外的样本不能用于积累。
- 切换镜头或重新取景时，编辑器通过 `SceneViewDescription::cameraCut` 重新开始采样。视图投影、渲染比例或场景变化仍会重置历史。景深预滤波没有运动补偿，在相机移动时单独丢弃旧样本。

用两份截帧的顶点数据在隔离测试场景中保持上一帧姿势，再用引擎的变形上传接口切到当前姿势。灰姑娘用采样序号 23，菲斯用 17。每人的两次对照在切换前的 PNG 哈希一致。下表只统计切换帧，误差口径与静态表相同。两组测试的输入历史不同，不能用运动表和静态表直接计算改进幅度。

| 区域 | 灰姑娘原位置采样 | 灰姑娘重投影 | 菲斯原位置采样 | 菲斯重投影 |
| --- | ---: | ---: | ---: | ---: |
| 全部人物描边 | 16.08 | 9.46 | 19.65 | 9.12 |
| 头发和刘海描边 | 14.92 | 11.07 | 25.95 | 10.85 |
| 刘海描边 | 7.85 | 6.76 | 9.74 | 8.11 |
| 脸部描边 | 9.54 | 7.75 | 14.66 | 9.82 |

按全部人物像素比较重投影速度，每个方向的平均绝对误差分别为 0.00163 和 0.00143 个 4K 像素。灰姑娘仍有 29 个、菲斯有 3 个像素在至少一个方向上相差超过 1 像素，头发与刘海描边没有此类偏差。颜色还会受到更早的姿势、透明层合成及着色差异影响。两张正式地图仍是静态网格，未写入诊断用的历史数据。交互对照和统计见本机 `Build/Evidence/CharacterMigration/StrandMotion/` 下的 `Compare.html`、`Verification.json`、`MotionStats.json` 与 `Voting.json`。

## 局部光、面部可见度和反射

以下双列均按灰姑娘、菲斯排列。事件列使用 EID，括号内为程序 ID。灯光索引、数组层和缓冲行号从零起算，只用于原帧复核。项目中的位置、方向、颜色及投影由场景组件和当前模型变换提供。

| 原帧步骤 | 灰姑娘 | 菲斯 | 关键绑定与输出 |
| --- | --- | --- | --- |
| 局部灯 PS | 9773 (1609259) | 8615 (2632008) | t0 深度，t1 世界法线，t2–t5 为 GBuffer B、C、D 与切线，t6 AO，t7 灯光记录，t8–t9 网格与灯光索引，t12 模板。 |
| 舞台直接光 PS | 9859 (1609378) | 8712 (2632084) | 可作为检查后续角色聚光增量的场景色起点。 |
| 面部锚点 CS | 9876 (1609478) | 8729 (1391818) | t0 角色记录，t1 角色映射，t2 历史，t3 为 4096² 阴影图。u0 的可见度送入下一行的 t10。 |
| 角色聚光 CS | 9909 (1609582) | 8762 (2581234) | t1 深度，t2 法线，t3–t6 为 B、C、D 与切线，t7 AO，t8 灯光，t9 投影，t10 面部可见度，t11 模板，t12 阴影数据，t13–t15 记录像素数、掩码和坐标。u0 累加到场景色。 |
| 后续调度 CS | 9920 (1609576) | 8773 (2581232) | 灰姑娘没有有效调度，菲斯调度 1439 组，实测该次场景色增量为零。 |
| 角色层合成 PS | 10336 (1609398) | 9173 (2632297) | t0 为角色中间色，资源 ID 分别为 1609155、3245712。t1 为深度。 |
| 环境反射 PS | 10350 (1609494) | 9187 (2986888) | t0 球谐系数，t4 探针数组，t5–t6 空间索引，t7 深度，t8–t12 法线、B、C、D 与切线，t13 为 Water_EnvironmentBRDF，t15 SSAO。 |
| 场景色复制 PS | 10363 (1609428) | 9200 (2986837) | 有效区域内 RGB 与上一行输出一致。查金属反射时回溯上一行。 |

### 对照原始数据

- **主光**　皮肤主体 E10296、E9133 的 t4 可查 `Build/Exports/NextPass/<角色>/t4.bin`。按 `float4` 读，灰姑娘第 9、10 行和菲斯第 3、4 行分别记录辐射强度和方向。t0 提供球谐光照数据。局部灯程序另见 `Build/CharacterMigration/NextPass/PS9773.hlsl`、`PS8615.hlsl`。
- **面部锚点**　每个角色在 t0 中占 51 个 `float4`，两帧角色索引分别为 2、0。从记录第 3 行开始取 24 点，分组边界分别为 17、16。原 CS 对投影做 5×5 PCF，按权重汇总，去掉极值后量化到 0.1，再混合历史。项目的 [PortraitFaceShadow.hlsli](../Source/MikuEngine/Shaders/Lighting/Portrait/PortraitFaceShadow.hlsli) 用模型局部锚点和实时阴影图重算，供脸和虹膜共用。 锚点与普通表面共用聚光深度还原和灯光组件的 `spotDepthBias`。两者分别使用 5×5 和 3×3 滤波范围，端点按投影的小数部分加权。锚点先合并再平方。原始 PS 10240 和 9068 的偏移场景深度 t8 使用线性钳位 s2，自定义深度 t9 使用点采样 s1。
- **角色聚光**　t8 每盏灯占 14 个 `float4`，对应聚光索引为 4、1。GBuffer B 的 RGB 为金属度、镜面参数或皮肤覆盖率、粗糙度，A 转为字节后低四位为 12 的像素进入角色分支。C 存基色和 AO。D.g 转为字节取低三位，1、2、3、4 分别为衣物饰品、头发、皮肤和面部。D.b 的低七位减一得到可见度索引，面部使用 t10 可见度的平方。实现见 [PortraitSpot.hlsli](../Source/MikuEngine/Shaders/Lighting/Portrait/PortraitSpot.hlsli)。
- **延迟材质输入**　局部灯和探针之前，按原帧读取的 GBuffer 格式量化法线、金属度、粗糙度、切线、各向异性及 AO。[PortraitSurfaceInputs.hlsli](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/PortraitSurfaceInputs.hlsli) 和 [PortraitHairInputs.hlsli](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/PortraitHairInputs.hlsli) 共用基色的 sRGB 八位存取。独立颜色层仍保留浮点精度。
- **聚光投影与高光**　CS9909、CS8762 的 t8 每盏灯有 56 个 32 位字。从 0 开始，字 14、15 的半精度分量给出光源半径、软半径、长度及镜面系数，前三项从厘米换算成米。字 16–18 为发光轴，字 25 的第二个字节控制距离压缩。后者由灯光参数 `portraitDistanceCompression` 传入，两个角色聚光分别对应 0 和 127。投影横轴与发光轴反向，纵轴取灯光方向与发光轴的叉积。可用 t12 第 4–6 行核验方向。
- **环境探针**　灰姑娘取 `Shared_ReflectionProbeArray` 的索引 3，菲斯取索引 6，分别导出到 `Environments/<角色>Stage/Textures/<角色>Probe.dds`。每个立方体有 6 个 64×64 面和 7 级 mip，球形影响半径为 5 米。角色在 [DeferredReflectionsAndSkyLightingPS](../Source/MikuEngine/Shaders/Lighting/DeferredLighting.hlsl) 中计算 `lerp(0.04, BaseColor, Metallic)`，投影与采样见 [SphereProbe.hlsli](../Source/MikuEngine/Shaders/Lighting/SphereProbe.hlsli)。原帧 D.r 字节 90 对应常见的镜面分支，菲斯珍珠 E3971 使用 122，另有漫反射贡献。
- **菲斯项链**　[菲斯网格](../Projects/HatsuneMiku/Content/Characters/Feisi/Feisi.gltf) 的 [Pearls.mat](../Projects/HatsuneMiku/Content/Characters/Feisi/Materials/Pearls.mat) 采用双面遮罩。深度预通道 E1825、阴影 E6691、8261、8390 和着色 E9022 用 UV0 在 LOD −1 读透明度，按相同的五相位噪声裁切。E3971 和 E9022 从 UV1 还原视空间半球法线。E9022 中的 t4 方向和能量绑定实时主灯，t0 使用舞台球谐系数。环境合成 E9187 的 D.r 同时开启漫反射和镜面分支，前者乘场景遮蔽。项目在 [Pearls.hlsl](../Projects/HatsuneMiku/Content/Characters/Feisi/Shaders/Pearls.hlsl) 写材质属性，在主光颜色层之后执行 [DeferredReflectionsAndSkyLightingPS](../Source/MikuEngine/Shaders/Lighting/DeferredLighting.hlsl)。回放确认 E1825 和 E9022 以 `greaterOrEqual` 写深度，E9022 的模板参考值为 1。E3971 只比较 `equal`，不写深度，模板参考值为 138，写掩码为 254。

### 截帧顺序与引擎阶段

下表依据两帧的绘制附件、资源读取和 DXIL 类型归类，事件号只对应本文开头的捕获。角色主体着色器中能看到 `CartoonBasePass` 常量布局。原帧缺少完整的调试事件名。下表将操作对应到 [Miku 的 RenderGraph 事件](Architecture.md#混合渲染管线)，合成等名称按职责概括。

| 操作 | 灰姑娘 | 菲斯 |
| --- | --- | --- |
| `PrePass`、`SingleLayerWaterDepthPrepass` | 2181–2512、4346 | 1701–1988、3901 |
| `BasePass`、`SkyPass` | 4412–4626 | 3971–4190 |
| `AmbientOcclusion` | 5273 | 4846 |
| `ShadowDepths`（聚光、方向光） | 7835–7928、9317–9545 | 6590–6691、8175–8438 |
| `CustomDepth` | 9671–9727 | 8531–8582 |
| `LocalLights`、`ShadowProjection` | 9773、9783 | 8615、8625 |
| `DirectLighting`（舞台直射、角色聚光） | 9859、9909 | 8712、8762 |
| `CartoonOutline`、`CartoonBasePass` | 9968–10132、10169–10324 | 8839–8968、9005–9161 |
| `CartoonComposite`、`DeferredReflectionsAndSkyLighting` | 10336、10350 | 9173、9187 |
| `SingleLayerWater::CopySceneColor`、水面几何、`SingleLayerWater::ScreenSpaceReflections`、`SingleLayerWater::Composite` | 10363、10408、10444、10463 | 9200、9245、9281、9300 |
| `Fog`、`Translucency(Standard)` 起点 | 10507、10553 | 9344、9390 |
| `SeparateTranslucency`、`Distortion::Accumulate` 和 `Distortion::Apply` | 10961–11205、11232–11259 | 9731、无热扰动 |

原帧水面可识别 `WaterRefractionCopyPS`、`SingleLayerWater` 布局、`ScreenSpaceReflectionsPS` 和 `SingleLayerWaterCompositePS`。Miku 在计算反射后复制背景，透射与合成由一次水面绘制完成。原帧主几何组绑定六个目标。Miku 的五张 GBuffer 由 BasePass 输出，场景色由单独的 SkyPass 写入。Miku 将切线并入几何输出，共用阴影图集，舞台直射与角色聚光在同一次全屏绘制中按材质分类计算，面部锚点也在光照着色器中求值。

### 刘海透射与分层合成

两次刘海绘制分别是灰姑娘 E10317、E10324 和菲斯 E9154、E9161。主体与透射共用着色器、纹理和表面参数。两次绘制在 **独立的** D32S8 上测试模板。第一次在模板不等于 1 的位置写入 RGB，第二次在等于 1 的位置按源 Alpha 混合。描边写入主场景的模板 8 不会覆盖脸部在独立层写入的模板 1。额前投影仍由自定义深度与模板位 64 控制。

[RenderCartoonBasePass](../Source/MikuEngine/Source/Rendering/Renderer/Passes/CartoonBasePass.cpp) 在延迟局部光完成后，将独立颜色和深度模板分别清为 (0, 0, 0, 1) 与 (0, 0)。[合成着色器](../Source/MikuEngine/Shaders/ScreenPass/CartoonComposite.hlsl) 用整数像素坐标读颜色和深度，并输出 SV_Depth。灰姑娘 E10336、菲斯 E9173 对应的管线要求等深且主模板与 8 按位与的结果非零。RGB 相加，主场景 Alpha、深度和模板不变。

### 灰姑娘刘海的两处暖色

在 E10324 回放中单独关闭 [Bangs.hlsl](../Projects/HatsuneMiku/Content/Characters/Cinderella/Shaders/Generated/Bangs.hlsl) 的边缘光和发束亮纹，分别测量颜色变化。以下坐标以 1707 × 960 视口左上角为原点，数值是混合后线性红通道的增量。

- 鼻梁前的刘海在 (1097, 246)、(1100, 253) 的边缘光贡献分别为 0.1226、0.1069。两点的 `CoverageMap.a` 为零。主场景另有局部光照，其中环境探针分别贡献 0.0092、0.0093。固定投影和姿势切换五个深度采样相位时，两点的着色结果不变。
- 画面右侧眼角的发梢在 (1139, 265)、(1140, 269) 的亮纹贡献分别为 0.0466、0.0493，边缘光贡献为零。亮纹来自 `CoverageMap.a × StreakGradient.rgb × (8, 1.54, 0.4)`。这两点的亮纹在引擎和原帧中逐位一致。

用原帧 E11459 的输入逐项替换 [TemporalUpscalePS](../Source/MikuEngine/Shaders/PostProcess/TemporalAA.hlsl) 的同一项，保留其余输入及后处理。对比原帧 E11649 和引擎 E1763 的最终颜色，下表为 0–255 范围内的 sRGB 平均绝对误差。

| 诊断回放 | 鼻梁前刘海（1497 像素） | 眼角发梢（509 像素） |
| --- | ---: | ---: |
| 引擎原样 | 4.61 | 4.34 |
| 仅换 t0 本帧颜色 | 4.61 | 4.34 |
| 仅换 t2 运动向量 | 4.61 | 4.34 |
| 仅换 t4 历史颜色 | 0.45 | 0.49 |

这两处的主要偏差已存在于传入的历史颜色。运动测试将上一帧姿势保持 23 帧后切到当前姿势。单份截帧保留了历史颜色和相邻两帧的位置，无法据此还原更早的连续姿势和受光过程。历史替换只用于 RenderDoc 诊断。对比图和逐点数据见本机 `Build/Evidence/CharacterMigration/FringeColor/Compare.html` 和 `Results.json`。

### 发缘与头饰遮挡

[PortraitOutline.hlsli](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/PortraitOutline.hlsli) 按原顶点程序从外扩前的裁剪坐标 W 读取透视深度。正交视图从 Z 逆投影。切平面宽度先乘顶点权重，再按半视场角、距离与衰减缩放。引擎保留顶点工厂的预合成变换，把方向偏移以 W = 0 加到裁剪位置。两套材质共用这条路径。

灰姑娘 E10113、E10038 和菲斯 E8912、E8904 的 14,070 个描边像素全部命中，另多出 2 个。此计数在 1707 × 960 采样位置对齐后逐次绘制核对。更改宽度计算后，独立描边颜色与上一版逐位相同。灰姑娘刘海仍有一个像素在角色层合成时因深度相差一个 float32 间隔而未叠加透射颜色。保留原帧等深测试。

原聚光程序对阴影可见度为零的非面部片元提前结束。该条件在头饰模板限制和轮廓光计算之前。发丝的介质反射率按 GBuffer B.g 乘 0.64 计算，面部则单独使用锚点可见度。材质中没有额外加宽发丝，也没有用固定颜色补线。

`Build/Evidence/CharacterMigration/SilkPass/Compare.html` 可以切换独立描边、背景光合成后的单帧和正式场景 4K 输出。独立描边的灰底用于显示覆盖范围。单帧在匹配投影及采样序号后，从原始浮点纹理统计。灰姑娘、菲斯的头发描边与其周围一像素的线性 RGB 平均绝对误差分别从 0.002062、0.001758 降至 0.001108、0.000673。4K 下相同区域的 8 位误差分别从 12.200、11.083 降至 12.181、11.028。两者的采样位置和处理阶段不同。部分细发仍不连续，跨帧重建未改动。

- [PortraitSpot.hlsli](../Source/MikuEngine/Shaders/Lighting/Portrait/PortraitSpot.hlsli) 对应灰姑娘 CS9909 和菲斯 CS8762。头发、脸部两个子类型的聚光分支检查自定义模板值与 32 的按位与。命中时用主深度和当前片元的视距差限制可见度，20 到 21 厘米之间线性过渡。普通局部光不使用这个限制。脸部轮廓光用偏移位置的模板掩码 128 判断是否仍在脸内，再测深度差。
- 灰姑娘 E10979 的发光发束通过 `SV_IsFrontFace` 决定法线与观察方向点积的符号。[HairGlow.hlsl](../Projects/HatsuneMiku/Content/Characters/Cinderella/Shaders/HairGlow.hlsl) 保留短发和长发各自的滚动常量与遮挡衰减。水面深度抖动与角色裁切共同读取采样序号，水波流动仍取世界时间。
- 本地 `Build/Evidence/CharacterMigration/NightMatch/Compare.html` 可以查看原始捕获、上一版和当前结果。`OutlineMatch.json` 记录雾前独立描边绘制。灰姑娘和菲斯分别命中全部 5,590 和 8,480 个原始描边像素，各多出 1 个。此轮保留原顶点扩张和描边着色程序。
- `LinearError.json` 在有效视口 1707 × 960 比较背景光合成后的线性 RGB。仅验证副本采用原投影偏移，灰姑娘取第 23 个采样序号和 45 FPS，菲斯取第 17 个采样序号和 33.75 FPS。零起始的两个序号分别对应推进 24 步和 18 步，时间均为 32/60 秒。描边向外扩一像素后，灰姑娘的头发与刘海区域平均绝对误差从 0.003354、0.001979 降至 0.002390、0.000839，菲斯从 0.004055、0.001746 降至 0.001758、0.001317。
- 正式地图按默认时间步长渲染 32 帧。4K 头部矩形的 8 位 RGB 平均绝对误差从 4.029、3.924 降至 4.015、3.709。菲斯的刘海描边单独统计从 15.703 升至 15.715。此处保留既有跨帧处理，最终像素仍受重建和调色影响。

### 发缘背景光

灰姑娘 E11314 和菲斯 E9784 分别从场景色、主深度、独立层深度与材质分类生成半分辨率背景。原 GBuffer B 的 A 通道低四位为 12 时覆盖为 1，为 0 时取 R，其余为 0。引擎在预通道将覆盖与原 R 通道的抑制量输出到遮罩的 RG 通道。描边两个分量都为 1，保留柔和的背景光，同时抑制沿光源方向额外产生的亮线。覆盖要用点采样，半分辨率像素中心与全分辨率纹素边界重合时，取整后 Load 会改变选中的发丝。遮罩补齐到偶数尺寸时，项目通过 `pixelOffsets` 读取同一纹素的主深度和独立层深度，避免在强光边界把相邻背景误计为前景。

[双滤波](../Source/MikuEngine/Shaders/PostProcess/LightWrap.hlsl) 经过四次缩小和四次放大。最后一级保留半分辨率原值的 90%。[PortraitFilm.hlsl](../Projects/HatsuneMiku/Content/Shaders/PostProcess/PortraitFilm/PortraitFilm.hlsl) 的合成入口对应 E11399、E9869。它用实时方向光和相机求屏幕偏移，在更远的相邻表面测试覆盖差。强度、边缘增益和半径分别来自两帧合成程序的常量行 14，保存在地图后处理参数中。

两帧的透射合成都直接读取这一步的 HDR 结果。灰姑娘 E11259 和菲斯 E9699 的输出也分别与半分辨率准备阶段输入相同。两张地图已移除此前用于近似这一链路的远景景深设置。引擎仍可为其他场景启用远景景深。

## 发丝受光、投影与高度雾

| 原帧步骤 | 灰姑娘 EID | 菲斯 EID | 当前实现 |
| --- | --- | --- | --- |
| 发丝偏移深度 | 10169 | 9005 | [PortraitSurfaceInputs.hlsli](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/PortraitSurfaceInputs.hlsli) 对硬件深度用 Linear Clamp，再转视距做亮边判断。外描边的光照遮罩仍用 Point Clamp，自定义深度和模板不变。 |
| 方向光投影 | 9317、9339 | 8185、8189、8244、8438 | 主光按槽位剔除背面，脸部着色允许双面，投影只取正面。长发、刘海及菲斯头饰按完整几何投影。菲斯箱体在相机中被溶解，仍在第 2 层投射实体阴影。原帧 E8244 写入的 6191 个像素已逐点核对。 |
| 屏幕遮蔽与探针 | 5273、10350 | 4846、9187 | 复用 `AmbientOcclusion` 写入、`ShadowProjection` 保留的遮罩 G 通道。12 个半分辨率深度采样的 LOD 都落在首级。逐组读取 2×2 反向深度的最小值，转换到原深度表示，向下量化到 R16F。旋转纹理的 UV 步长为 (2.48, 7.52) / 64，采样序号模 8。主体材质的环境反射用屏幕遮蔽乘材质 AO，再计算镜面可见度。独立描边和透射绘制不重复计算。 |
| 水面深度与雾 | 10408、10463、10507、10513 | 9245、9300、9344、9350 | 水面在 `SingleLayerWater::Composite` 读取背景并写入波峰深度。[ScreenFogPSMain](../Projects/HatsuneMiku/Content/Shaders/PostProcess/PortraitFilm/PortraitFilm.hlsl) 用更新后的深度、当前相机与大气基准高度恢复射线，按原两层密度积分。天空使用穹顶距离，雾后半透明材质保留自身的雾计算。 |
| 背景光覆盖 | 11314、11399 | 9784、9869 | 有效区域为 1707×960，遮罩物理宽度为 1708。奇数宽度时为遮罩补齐半分辨率采样网格。偏移仍由场景方向光和相机计算。 |

灰姑娘金叶 E9530 和相同投影程序的裙装按当前阴影分区的局部像素计算五相位和蓝噪声，贴图采样偏移为 0。程序只执行一次材质覆盖测试。局部灯光保留既有裁剪。菲斯 E8220、E8224、E8228、E8232 没有像素程序，相应的躯干、裙摆和长袜以完整网格向方向光投影。

灰姑娘 E9783 和菲斯 E8625 先生成屏幕空间方向光阴影。独立描边从未扩张顶点的投影位置以点采样读取该图。轮廓的法线缓冲为零，此时检查所有角色投影分区，并保留过渡系数 500。有材质的位置继续按法线和方向光调整过渡。每个角色材质在深度预通道把 `directionalShadowMask` 低 16 位分到遮罩 B、A，两帧实际只用低四位。移动镜头后，遮罩随当前像素上可见的材质变化。此编码针对这组项目着色器，其他项目可以另定两通道含义。

原帧在 E10495 和 E9332 标记邻域深度或分类变化的像素，再分别绘制两组雾。两组的高度积分和颜色混合相同。第二组还有近端深度限制，两帧的最大反向深度分别为 0.013588 和 0.012935，均低于约 0.02453 的限制。本实现将这些像素合在一次全屏绘制中。更近的镜头尚未复现这项分支。

`Build/Evidence/CharacterMigration/SurfaceMatch/Compare.html` 同时提供两种核验。正式场景使用默认相机和第 32 帧的 4K 输出。验证副本单独匹配原采样序号与投影，在背景光合成后比较有效区的线性 RGB，尚未经过后续透明层、抗锯齿和调色。图中线性预览只做显示编码，数值统计来自原始浮点纹理。两种误差不能混用。此轮未更改跨帧重建。

## 舞台、水面和后处理

### 波峰、直射光和分层反射

[WaveField.hlsli](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/WaveField.hlsli) 在水面局部坐标中计算流向、三层波峰和泡沫。渐变纹理的 U 循环，V 钳位，使用 `linearMipPointWrapUClampV`。材质的 `PhaseSeconds` 是世界时间偏移，`WaveOrigin` 是局部平面的波场原点。深度偏移用视距换算到裁剪空间，反向 Z 只允许向远处移动。

[WaterLighting.hlsli](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/WaterLighting.hlsli) 用光源圆盘或球面上最接近镜面反射方向的位置计算高光。方向光组件的 `angularRadiusSine` 来自水面底色绘制的 cb3。局部光读取组件位置、半径、衰减、颜色及强度。灯光参数 `excludeWater` 同时控制直射和体散射，默认参与照明。改变投影灯不会切换水面受光范围。

[SurfaceEffects.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Passes/SurfaceEffects.cpp) 按 2 × 2 的最小反向深度生成三层 R16F，法线按通道存储 10 位，粗糙度为 8 位。射线最多走 16 步，按粗糙度选择第 2、3 层。普通远平面天空可以通过 `ReflectionSkyDepth` 提供射线距离。灰姑娘和菲斯采用无限远反向 Z，穹顶的实际距离已包含在主深度中。

两张地图的水面开启 `reflectTranslucency`。[TranslucencyPass.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Passes/TranslucencyPass.cpp) 先复制本帧不透明颜色，在副本上按视图设置执行 `ScreenSpaceReflections::Fog`，接着以只读深度执行 `ScreenSpaceReflections::Translucency`。屏幕空间反射在交点采样该副本。水体透射仍使用未经雾化的原场景。灰姑娘 E10463 与菲斯 E9300 的反射合成输入含历史颜色，本帧副本不能恢复屏外或上一帧可见的信息。

### 舞台深度与远景透明层

灰姑娘 E4541、菲斯 E4107 的岩脊与两侧岩石使用同一套 [Rocks.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/Rocks.hlsl)。各材质从像素着色器 b3 的前 3 个浮点数读取云纹缩放和偏移，按 `b3[24] / (b3[23] * 100)` 换算以米为单位的 `CloudFadeHeight`，这里按单个浮点数计索引。岩脊使用 0.192、(0.2112, 0.7328) 和 0.9 米。普通岩石及其镜像使用 0.488、(-0.0368, 0.7328) 和 1.2 米。

两帧相机裁剪矩阵的 Z 列为 (0, 0, 0, 2)，单位为厘米。场景相机以 0.02 米近裁剪面生成无限远反向 Z。半径约一千米的穹顶跟随场景深度参与雾和反射。E10553、E9390 的远海和后续云、粒子以及布景板按原帧顺序进入透明阶段，眼部透明层位于远海与云之间。

远海、云、眼部覆盖、发光发束和天空粒子的顶点着色器用 `StageHeightFog` 计算散射及透射，片元读取插值结果。B、E、F 的尺寸和中心来自原始实例缓冲，`ParticleAnchor`、`ParticleOriginCM` 在场景空间恢复厘米坐标运算的精度。镜像实例通过 `ReverseFan` 选择第二套 UV 和相应扇形顺序。屏幕纹理采样偏移随实际渲染尺寸变化。

[Backdrop.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/Backdrop.hlsl) 在颜色幂运算之前按 b4 第 4 行的 y 分量混入灰度。灰姑娘 E10800、E10823、E10855 及菲斯 E9632、E9655、E9687 依次为 0.6、0.2、0.1。亮度系数为 (0.3, 0.59, 0.11)，遮罩的 Alpha 参与溶解，红色通道控制透明度。

`Build/Evidence/CharacterMigration/Horizon/Compare.html` 可对照最终 4K、单帧受光及独立描边。单帧保持采样位置与时刻一致，水面漏绘分别为 4 和 0 个像素。正式项目使用默认相机和第 32 帧，跨帧重建保持原样。历史测量保存在 `WaterPass` 和 `SilkPass`。

[灰姑娘舞台](../Projects/HatsuneMiku/Content/Environments/CinderellaStage/Materials/)和[菲斯舞台](../Projects/HatsuneMiku/Content/Environments/FeisiStage/Materials/)的材质共享 [NightStage](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/) 内的着色程序。原帧的水面底色、屏幕空间反射和最终合成可以分别检查。

| 原帧步骤 | 灰姑娘 EID | 菲斯 EID | 关键输入或核验点 |
| --- | --- | --- | --- |
| 岸边、天空 | 4610、4626 | 4174、4190 | 分别查地面和天空的基础绘制。 |
| 水面底色 | 10408 | 9245 | t14 Water_ReflectionCube，t16 Water_EnvironmentBRDF，t17–t23 依次为 Water_VectorField、Water_ScalarField、Water_RippleNoise、Water_GradientField、Water_WaveVectorMask、Water_WaveNormalMask、Water_SurfaceMasks，t24 Shared_DitherNoise，t25 Water_FineGrain。 |
| 水面 SSR | 10444 | 9281 | t9 上一帧场景色，t10 分层深度。原程序沿投影射线搜索 16 步。 |
| 水面合成 | 10463 | 9300 | t0 Water_ReflectionCube，t1 Shared_ReflectionProbeArray，t9 Water_EnvironmentBRDF，t10 SSR，t11 深度，t12 直接光。 |
| 远处水面、地平线云层 | 10553、10660 | 9390、9492 | 依次查远景水面和云层。 |
| 透明层合成后的 HDR | 10882 | 9699 | `Build/Exports/NextPass/<角色>/E<EID>_0.raw` 按小端半精度 RGBA 读取。分配宽高为 1708×960，有效画面为 1707×960。 |
| FFT 泛光 CS | 11582、11588、11594、11602、11608 | 10051、10057、10063、10071、10077 | `Build/Exports/NextPass/<角色>/FFT<EID>.bin` 及同前缀的常量、输入和输出。灰姑娘的反译程序见 `Build/CharacterMigration/NextPass/C<EID>.hlsl`。 |
| 双边网格与连续降采样 | 11482、11500、11507、11517 | 9952、9970、9977、9987 | 以四分之一宽高的场景色构造网格。继续三次减半，写入 R11G11B10 浮点颜色。 |
| 局部曝光准备、水平与垂直模糊 | 11525、11538、11548 | 9994、10007、10017 | 准备阶段读取 t0 表面类别、t1 缩小后的颜色。后两步分别输出 60×68、120×68，使用线性过滤和镜像寻址。 |
| 色调映射 PS | 11649 | 10118 | t1 为 3840×2160 场景色，t2 为 960×540 泛光，t4 为 15×9×32 局部曝光网格，t5 为 120×68 模糊结果，t10 为 32³ RGBA16F 调色 LUT。反译入口为 `Build/CharacterMigration/NextPass/PS11649.hlsl`。 |

[LocalExposure.hlsl](../Source/MikuEngine/Shaders/PostProcess/LocalExposure.hlsl) 在四分之一宽高下按 4×4 方框平均颜色。后续每级在目标纹素中心两侧偏移半个目标纹素，作四次双线性采样。两次模糊各使用原程序的 25 组位置与权重。图形和计算调度切换时，D3D12 命令列表共用一个当前管线状态，避免在计算调度后跳过降采样图形管线的重新绑定。

[PortraitFilm.hlsl](../Projects/HatsuneMiku/Content/Shaders/PostProcess/PortraitFilm/PortraitFilm.hlsl) 的 `LocalExposurePSMain` 将 RGB 算术平均值限制在 1/1024 以上再取 log₂，写入 R。原程序对 t0.a 做 9 次 Gather，每次 4 个样点，低四位等于 12 的样点数除以 36，写入 G。项目从当前法线缓冲 A 通道的负号识别这类表面。两个通道使用 RG16F 一起过滤。色调映射从 t5.g 取得覆盖率，常量缓冲第 33 行（从 0 计）的 z 分量对应 `HighlightContrastOffset`，两帧分别为 0 和 −0.05。用原始输入独立复算时，菲斯垂直模糊后覆盖率的平均绝对差为 0.000133，最大差为 0.000977。

[Water.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/Water.hlsl) 用屏幕空间交点的置信度混合反射和局部探针。未命中时保留探针贡献。检查边缘和遮挡差异时，应分别核对原帧的历史重投影、分层深度及合成输入。

## 角色投影和透明特效的来源

| 内容 | 灰姑娘 EID | 菲斯 EID | 资源与项目去向 |
| --- | --- | --- | --- |
| 屏幕空间接触遮蔽 | 5273 | 4846 | [HorizonVisibility.hlsli](../Source/MikuEngine/Shaders/Lighting/ContactShadows/HorizonVisibility.hlsli) 由引擎的 [ContactShadows.hlsl](../Source/MikuEngine/Shaders/Lighting/ContactShadows/ContactShadows.hlsl) 调用。原旋转噪声保存在 `Textures/Lighting/HorizonRotation.dds`。运行时从当前反向深度求 2×2 远端深度，再按视图投影重建采样位置。 |
| 方向光深度与可见性 | 9317–9545、9783 | 8175–8438、8625 | 投影顶点程序按光向与法线夹角求偏移。可见性 CS 的 t5 为深度图，t6 为分区记录。[PortraitCaster.hlsli](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/PortraitCaster.hlsli) 在深度绘制阶段施加偏移，[DirectionalShadow.hlsli](../Source/MikuEngine/Shaders/Lighting/ContactShadows/DirectionalShadow.hlsli) 读取实时图集，按 4×4 样点与分数边界计算可见性。 |
| 角色自定义深度与模板 | 9671、9678、9686、9705、9713、9727 | 8531、8536、8542、8561、8568、8582 | 面部写入位 7，发丝写入位 6，头饰写入位 5。先后绘制的表面只替换自己的位，使用各自的裁剪入口。 |
| 模板遮挡与深度差 | 10169、10231、10240、10317 | 9005、9061、9068、9154 | 发丝使用 t10 深度与 t12.g 的 32 掩码。脸部和虹膜使用 t9 深度与 t10.g 的 96 掩码，四点求平均。脸部和发丝的深度阈值为 20 厘米，虹膜为 15 厘米，过渡宽度为 1 厘米。面部边界按偏移坐标采样位 7，另取 t8 场景深度。 |
| 岩石深度与水面 | 2213、2218、2222、4346 | 1739、1744、1748、3901 | [Rocks.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/Rocks.hlsl) 以水岸相对高度和抖动纹理裁剪。水面法线和颜色入口共用波峰深度偏移，按反向 Z 限制写出的深度。 |
| 发丝聚光投影 | 7883 | 6646 | [PortraitSpotShadow.hlsli](../Source/MikuEngine/Shaders/Lighting/Portrait/PortraitSpotShadow.hlsli) 从当前聚光投影恢复线性深度。灯光参数 `spotDepthBias` 取自投影 VS，`HairHeightRange` 使高度遮罩随网格移动。 |
| 配件箱聚光投影 | 无 | 6636、6674 | 与 4057、4064 的 12,630 和 26,082 个索引匹配。仅第一组改变阴影图，其中 785 个纹素保留到投影结束。不同于另外两组无接收像素的方向光绘制。 |
| 岩石和直射光 | 4531、4541、4550、9859 | 4097、4107、4116、8712 | 按岩石材质输入计算遮罩和表面响应。沙地高光取场景方向光的 `specularScale`，水面按当前水深和视角计算散射。 |
| 天空 B、E、F 层 | 10691、10723、10733 | 9523、9555、9565 | [SkySprite.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/SkySprite.hlsl) 读取 t2–t6 对应的扰动法线、渐变、形状、细胞噪声、细节噪声。按 b5 绑定色调、曲线和消隐参数。VS 的 TEXCOORD0 是实例色，TEXCOORD1.xy 是 UV，PARTICLE_DYNAMIC_PARAM0.x 控制消隐，TEXCOORD11.w 决定 V 方向。 |
| 独立前景透明层 | 10961–11205 | 9731 | 原帧分别输出到 1481653 和 3245722。引擎通过 `afterDepthOfField` 将发光发束、火焰和气泡送入独立的 `SeparateTranslucency`。眼部覆盖层仍在景深之前。 |
| 球形发光粒子与热扰动 | 11097、11232、11247、11259 | 无 | 发光体使用实例中心、衰减半径、颜色和当前场景深度、法线。热扰动只重采样先前的场景颜色。 |
| 火光、火星与火焰 | 11043、11083、11114、11171 | 无 | 原程序使用实例颜色中的透明度。前三次绘制的粒子颜色已有衰减，EmberHalo、RisingSpark 和 FlameSheet 取消重复乘 `ParticleState.z`。 |

材质时钟沿用夜空的播放起点，再加引擎时间。灰姑娘和菲斯在原始视图常量 `[155].z` 中的值分别为 56.065693 和 237.833878 秒。按地图起点加 32 次 1/60 秒后，两者差值均小于 0.000006 秒。灰姑娘的 Dress 和 DressTrain 用材质参数 `NoiseOrigin` 还原原场景的厘米坐标原点，噪声继续随相机和时间计算。

原始深度与遮蔽附件只用于验证。使用原帧分层深度输入单独复算接触遮蔽时，灰姑娘 73,730 个样点中 98.30% 与原始 8 位值完全一致，菲斯 82,081 个样点中为 98.47%。这是对计算公式的验证。运行时的深度由当前相机和场景重新生成，最终画面单独比较。

主光的三个分区分别来自灰姑娘 t6 的记录 0、4、1 和菲斯的 0、1、3。保留各分区的朝向、尺寸、采样密度与四像素边界。投影位置与灯光方向由当前场景更新。灰姑娘手持物与菲斯头饰使用各自的第三分区。菲斯箱体在第 2 层参与投影，附件 E8276 在该层没有有效深度写入。

原帧 CS9783、CS8625 从 GBufferE 蓝通道低七位读取接收组号，和分区中的投射组号比较。独立自定义模板的 32、64、128 只标记头发、头饰和面部。当前两张单角色地图使用材质槽的投射与接收掩码，核对的 637,607 个共同覆盖像素与原始组号规则一致。多角色同场的分区和接收组号仍需动态分配。验证记录在 `Build/CharacterMigration/GroupAudit/Summary.json`。

[SkyParticles.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/SkyParticles.hlsl) 处理 A、C、D 的顶点数据。B、E、F 实例通过 [SkySprite.hlsl](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/SkySprite.hlsl) 使用 `Effects` 下的 SkyFrame、SkyDisc、SkyFragment 网格，按原始 UV 边界裁出四点或八点轮廓。两条路径在 [SkyParticleShading.hlsli](../Projects/HatsuneMiku/Content/Shaders/Surfaces/NightStage/SkyParticleShading.hlsli) 共享五张贴图的扭曲、渐变、溶解与透明度计算。单帧核验按绘制前后的颜色改变量逐层比较。两场景十二次绘制的改写范围均与原帧相同，部分高亮仍有色差。原帧不包含完整的发射轨迹，保留既有速度和生命周期。

## 自定义深度中的发丝和头饰

[自定义深度绘制](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/MeshDrawList.cpp) 绑定独立的视图参数。材质仅在 `GetViewUniforms().customDepthPass` 为 1 时执行下表的偏移。正常颜色、普通深度和阴影图沿用各自的顶点路径，主光由灯光组件提供。

| 部位 | 灰姑娘 EID | 菲斯 EID | 原始输入与对应程序 |
| --- | --- | --- | --- |
| 头饰 | 9727 | 8582 | [PortraitAccessory.hlsli](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/PortraitAccessory.hlsli) 读取头部锚点、朝上轴、距锚点的衰减和当前主光，扩张后偏移裁剪空间坐标。原始顶点遮罩均为 1 × 1 白色。 |
| 长发、刘海 | 9705、9713 | 8568、8561 | [PortraitStrandDepth.hlsli](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/PortraitStrandDepth.hlsli) 从头部中心向外扩张，以观察方向和主光控制平移。灰姑娘读取 Hair_DepthVertexMask，菲斯的原贴图为 1 × 1 白色。 |
| 方向光阴影 | 9783 | 8625 | [PortraitHairInputs.hlsli](../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/PortraitHairInputs.hlsli) 使用扰动后按 RGB10 量化的法线接收投影，投影结果按 UNORM8 量化。菲斯刘海在 E4150、E4796 使用法线强度 1.3。 |

灰姑娘鞋面程序 [Shoes.hlsl](../Projects/HatsuneMiku/Content/Characters/Cinderella/Shaders/Generated/Shoes.hlsl) 对应深度 E2315、基础 E4566、着色 E10205。它复用 E10057 描边已有的两个顶点属性，3,847 个顶点的源数据逐位一致。捕获机位看不到鞋，检查可用全身和脚部特写。该部位缺少相同机位的原帧像素参照。

## 独立透明层与热扰动

原帧在独立的 RGBA16F 缓冲中绘制发束发光、粒子和气泡。灰姑娘清空事件为 E10933，菲斯为 E9704。颜色累加从 0 开始，剩余透过率从 1 开始。常规粒子的 RGB 因子为 SrcAlpha、OneMinusSrcAlpha，Alpha 因子为 Zero、OneMinusSrcAlpha。灰姑娘 E11097 叠加 RGB，输出 Alpha 为 0。E11002 的 198 个顶点均带有相同的 COLOR1，项目把它绑定成统一材质参数。该帧的 Alpha 为 0，皇冠光效不会额外增亮头部。

原帧灰姑娘 E11439、菲斯 E9909 对发缘背景光合成结果逐像素取值，线性采样透明层，再计算 `min(16376, background.rgb * layer.a + layer.rgb)`。项目中的 [TranslucencyCompositeCS](../Source/MikuEngine/Shaders/ScreenPass/Translucency.hlsl) 直接写入地图指定的 R11G11B10F 目标。两张地图的背景、普通透明、热扰动和发缘背景光中间结果使用 RGBA16F。独立透明层可提前绘制，在景深与发缘背景光处理完成后合成，普通透明材质的场景颜色快照仍按优先级隔离。

灰姑娘 E11232 将覆盖率加权的 UV 位移放大 4 倍，RG 记录正向分量，BA 记录负向分量的绝对值。E11247 使用 `(RG - BA) * 0.25` 还原偏移，越过有效像素中心范围时回退到原坐标。项目的 [DistortionApplyPS](../Source/MikuEngine/Shaders/ScreenPass/SurfaceEffects.hlsl) 直接输出完整场景颜色，零位移时采样原像素，对应原帧 E11259 回写后的结果。

## 核验依据

以下文件位于 `Build/Evidence/CharacterMigration/`。用原帧缓冲核验单个程序时，按相同输入和相同阶段对照。聚光贡献可直接取调度后减调度前的线性场景色。

| 复查对象 | 记录 |
| --- | --- |
| 独立透明层、头发、头饰与鞋面 | `Translucency/Compare.html`、`Translucency/Verification.json`、`BlendLookup/Composite.json`、`StrandAudit/Verification.json`、`ShoeTrace/Verification.json` |
| 人物几何描边与逐事件 shader 对照 | `MaterialTrace/Compare.html`、`MaterialTrace/Outlines.json`、`MaterialTrace/Projection.json` |
| 头发和局部灯 | `NextHair/HairVerification.json`、`NextHair/LocalLightVerification.json` |
| 皮肤、面部、虹膜和直接光 | `NextSkin/ShaderChecks.json`、`NextSkin/DirectChecks.json` |
| 面部锚点、聚光与环境探针 | `NextStage/FaceAnchorCheck.json`、`NextStage/LightingVerification.json` |
| 天空、岸边与水面 | `NextStage/Verification.json`、`NextStage/LightingVerification.json` |
| 局部曝光、聚光投影、面部锚点 | `FilmMatch/SourceExposure.json`、`FilmMatch/Spotlights.json`、`FilmMatch/FaceAnchors.json` |
| 菲斯珍珠的绘制、参数和局部对照 | `FilmMatch/Pearls.json` |
| 火焰、衣料与时钟 | `FilmMatch/ParticlesSource.json`、`FilmMatch/FabricIndependent.json`、`FilmMatch/Clock.json` |

局部曝光的 DXIL、HLSL、常量和输入输出保存在 `Build/CharacterMigration/FilmMatch/Raw/<角色>/`。以事件号查 `Pass<EID>`。正式资源哈希、分阶段渲染结果和单项关闭测试见 `FilmMatch/Published.json`、`FilmMatch/Verification.json`。打开 `FilmMatch/Compare.html` 可切换原帧、上一版和放大四倍的差异图。

分区投影一轮的两份截帧各选取 15 个事件，按事件号将 DXIL、翻译后的 HLSL、输入绑定和项目 Shader 对应到 `PartitionPass/ShaderSources.json`。分区输入、自定义模板核验、额外投影检查和水岸选区分别记录在 `PartitionPass/RegionInputs.json`、`PartitionPass/HairDetail.json`、`PartitionPass/ShadowExtras.json`、`PartitionPass/WaterDetail.json`。最终地图、渲染对照和灯光响应见 `PartitionPass/Verification.json`。`PartitionPass/Published.json` 列出更新的 Content 文件及 SHA-256。上一轮的遮蔽复算与天空面片回投结果见 `SurfacePass/AOCheck.json` 和 `SurfacePass/SkyProjection.json`。

整帧显示结果按[复查原机位](CharacterRendering.md#复查原机位)的流程比对 `Build/Exports/<角色>/Reference/<角色>_NoUI.png`。参考图排除了 UI。线性 HDR 中间结果和最终显示图分开核验。
