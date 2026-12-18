# 角色网格与材质

输入是用户提供的 `CharacterResources` 导出包。三份角色 `manifest.json` 标记的客户端版本均为 `1.0.0.25`。脚本读取各自的 `Client` 目录，保留 `Project` 下的原始截帧资源。客户端内部名 Ashley 对应灰姑娘，Faessy 对应菲斯。

## 生成与复核

在仓库根目录使用 Python 3.10 或以上版本和 NumPy。参数指向同时包含 Alf、Cinderella、Feisi 的目录。

```powershell
python Tools/CharacterResources/ImportModels.py ../sandlance/Build/CharacterResources
python Tools/CharacterResources/ImportModels.py ../sandlance/Build/CharacterResources --verify
```

用 `--character Alf` 可单独重建一位角色。`--content` 可指定输出的 Content 根目录。重建会覆盖对应的生成文件，内容相同的文件保持不变。`--verify` 在内存中重新生成并逐字节比对，不写文件。校验包括清单中的文件数和大小、蒙皮权重、有效关节的逆绑定矩阵、网格覆盖及贴图引用。

| 角色 | 输入 GLB | 输出 glTF | 输出骨架 | 默认骨数 | 材质 | PNG |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Alf | 10 | 7 | 6 | 433 | 38 | 91 |
| Cinderella | 33 | 21 | 20 | 511 | 69 | 193 |
| Feisi | 13 | 10 | 9 | 511 | 24 | 68 |

## 模型与骨架

- 默认入口为 `Characters/<角色>/Client/Default/<角色>.gltf`。Body、Face、Hair、Hat 按源坐标组合，单位为米，Y 向上，面朝 +Z。身体提供主骨架，各部件的关节索引按骨名重映射，顶点权重、UV 和原始稀疏表情目标随几何数据保留。
- `Show` 版仅替换脸部，公用默认骨架与未改变部件。灰姑娘另有 Assistant、World、WorldNoAC 和 PlotC。PlotC 使用自己的身体和绑定姿势，共用 World 的脸、发、头饰几何。武器和道具保留各自的坐标与骨架，单独加载。
- `skins[].extras.mikuSkeleton` 指向同目录的 `.skeleton`。以 GLB 的实际蒙皮关节为准。核对过 28 份同名 UEMODEL 参考骨架，三个默认角色的骨名集合忽略大小写后相符。PumpkinCar01 的额外喷射附件骨、菲斯四个 02 版本武器的无前缀副本、挂点和虚拟骨没有写入蒙皮骨架。表情目标需要运行时驱动才能播放。

## 材质与贴图

`materials[].extras.mikuMaterial` 指向独立的 `.mat`，其中 `shader` 指向 HLSL 入口。阿芙使用 `Characters/Alf/Shaders` 和共享的 `Shaders/Surfaces/Portrait`。其他角色还使用 `Shaders/Surfaces/Client`，灰姑娘的发梢复用角色目录中的 `HairGlow.hlsl`。原始 PNG 按字节复制，贴图路径相对于 Content。导入时按[客户端像素程序集合](Shaders.md)选择实现，并读取材质实例的参数和贴图。

| 着色器 | 主要参数对应 |
| --- | --- |
| Character | BaseMap 为颜色，NormalMap 为切线空间法线，MRA Map 或 Skin Mask 的 RGB 为金属度、粗糙度和遮蔽。另支持里衬、细节法线、湿润、清漆反射、各向异性高光和丝织物。 |
| Face | SDF Shadow Map 控制面部明暗过渡，DynamicallyAO 与 SDF Specular Map 控制遮蔽和高光。ExpressionMask 的 RGB 对应三组可调颜色权重。 |
| Iris | 虹膜和角膜使用 Pupil 颜色与高光贴图。高光图 R 通道控制亮点，G 通道控制焦散，角膜另采样 MatcapMap。 |
| Hair、Bangs | SpecularMask、JitterMap、Jitter2Map 和两组 Kajiya 参数控制发丝高光。 |
| Embers | Emissive Fire Mask、Distortion Map、EmissiveFlow Map 及三组火焰色控制局部动态发光。 |
| Crystal、Iridescence | 分别使用水晶法线、深度及闪光遮罩，或虹彩渐变及反射遮罩。 |
| EyeSparkle、EyeMultiply | 眼圈高光使用加法混合，睫毛投影使用乘法混合。 |
| Weapon | WeaponDissolveTex 控制溶解，FlowMap 和 Refraction Map 控制流动效果。步枪镜片还使用切线空间视差和旋转采样。 |
| Colloid、Glass | 导管使用两层滚动法线和流动噪声。玻璃用厚度、法线、边缘反射和水滴控制透明度和高光。角色玻璃读取 `T_Rainy_Mask`，武器玻璃从母材质继承 `/Game/MasterMaterial/Temp_Resource/Texture/BaseMap/T_RainyFur_Mask`，原贴图为 1×1 红色通道遮罩。 |

### 阿芙的展示材质

- **脸和皮肤**。战斗脸和展示脸各自读取对应的材质实例。脸部阴影的 24 个采样点来自 `SK_AlfDefault_U_Face01` 的 `ComponentPreSettings.CartoonFaceSamplePoint`，见 [AlfPortrait.json](AlfPortrait.json)。[AlfPortrait.py](AlfPortrait.py) 把坐标转换到头骨绑定空间对应的模型位置，按上部 17 点、下部 7 点归一化权重，写入 `Face_ShadowAnchors.dds`。头部动画的输入见[动作说明](Animations.md)。
- **头发**。[Hair.hlsl](../../Projects/HatsuneMiku/Content/Characters/Alf/Shaders/Hair.hlsl) 调用 [PortAlfHair.py](PortAlfHair.py) 从后发 `B270E406` 和刘海 `39C22E9C` 两个 SM6 像素程序生成的函数。保留整束几何，由透射程序使用底色 Alpha。独立消隐遮罩的 `0.3333` 阈值不用于裁剪底色。共用的 `Hair_StripeMasks.dds` 与客户端发丝扰动图各级 mip 的 BC7 数据相同。
- **刘海与描边**。刘海和 `BangsTransmission` 使用同一组顶点和索引。预通道以模板参考值 138、写掩码 254 写入，主体在模板值不等于 1 时绘制，透射层在等于 1 时按源 Alpha 混合。`CustomDepth` 单独写入模板位 64。`CartoonOutline` 使用反向绕序，人物 10 个描边图元、步枪 3 个，复用各自的蒙皮和表情目标。
- **丝袜**。[C_Body01_B02.mat](../../Projects/HatsuneMiku/Content/Characters/Alf/Materials/C_Body01_B02.mat) 绑定独立的 [Stockings.hlsl](../../Projects/HatsuneMiku/Content/Characters/Alf/Shaders/Generated/Stockings.hlsl)。实例的 `SilkTint` 线性 RGB 约为 `(0.494, 0.518, 0.644)`。明暗两侧分别计算织物覆盖和高光，最终颜色还受底图、视角与灯光影响。

### 灰姑娘的特殊材质

灰姑娘的 Sword04、Sword06 通过短槽名匹配 Sword01 和 SwordChain01 材质。未被实例显式引用的 `T_AshleyDefault_Sword01_A_E` 按同名关联至 Sword01_A_SFX。源数据将 Hair01_B、Hair01_BS 标记为空。根据 ShaderOwner、顶点数、两套 UV 和顶点颜色核对，分别复用截帧的 HairGlowLong 和 HairGlowShort 材质。

灰姑娘的缰绳特效 `PumpkinCar01_I_SFX` 也标记为空。其 `M_FX_SekletalMesh` 程序在 SM5 变体中使用三路采样、旋转或极坐标 UV、120 秒循环平移和顶点色 Alpha 裁剪。[FlowEffect.hlsl](../../Projects/HatsuneMiku/Content/Shaders/Surfaces/Client/FlowEffect.hlsl) 沿用这套计算。实例没有给出原始的三个纹理绑定和颜色，当前用同包的 `T_Noise_22`、`T_Lava_Noise`、`T_FX_noise_A001` 和暖色发光近似。可在 [缰绳材质](../../Projects/HatsuneMiku/Content/Characters/Cinderella/Client/Materials/MI_AshleyDefault_C_PumpkinCar01_I_SFX.mat) 中更换。

## 验证范围

[CheckScenes.py](CheckScenes.py) 的 `--all-models` 选项分批检查 38 个模型、131 份客户端材质及其中 18 份非默认变体。与 `--render` 一起使用时，脚本通过 Dist 编辑器实际渲染，并从日志核对网格、着色器管线和贴图，结果写入输出目录下的 `AllModels/coverage.json`。阿芙展示模型另用 `--alf-views` 检查。材质被加载和编译仅表示绑定成功，具体外观仍需对照画面。
