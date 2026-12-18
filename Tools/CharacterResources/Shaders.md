# 从客户端着色程序到项目材质

在 `Content/Scenes/Alf.map` 的 **Mesh Sections** 查看材质槽。展示脸 `MI_AlfDefault_U_Face01_A` 由模型直接绑定 [Face.mat](../../Projects/HatsuneMiku/Content/Characters/Alf/Materials/Face.mat)，入口是 [Portrait/Face.hlsl](../../Projects/HatsuneMiku/Content/Shaders/Surfaces/Portrait/Face.hlsl)。用原始槽名在 [ShaderBindings.csv](ShaderBindings.csv) 查客户端程序。刘海透射和描边的附加槽位见[展示材质](Materials.md#阿芙的展示材质)。

## 导入与运行

三套 `Client/Shaders` 提供编译后的 DXBC 和 DXIL 及其材质关联。原始材质图、HLSL 源码和完整的常量布局未随包提供。原程序依赖特定的顶点输入、描述符、常量缓冲区和渲染目标。运行时使用项目的表面接口、骨骼蒙皮和光照，与现有材质一样编译项目 HLSL。程序字节码用于离线匹配与还原采样计算，无须把原客户端的管线或着色程序库带到运行时。

| 角色 | 材质 | 原始绑定 | Shader Maps | DXBC | DXIL | Pass 引用 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 阿芙 | 38 | 148 | 78 | 575 | 780 | 2,865 |
| 灰姑娘 | 69 | 264 | 112 | 952 | 1,252 | 3,876 |
| 菲斯 | 24 | 90 | 52 | 470 | 624 | 1,804 |
| 合计 | 131 | 502 | 242 | 1,997 | 2,656 | 8,545 |

同一个程序可以出现在多个角色的导出包中。表格按包统计。Pass 引用包含程序变体，不能当作一帧的绘制次数。

1. [ShaderArchive.py](ShaderArchive.py) 核对程序文件、平台、着色阶段、库、MapHash、Pass 索引和材质关联。容器检查参考 [LLVM DXContainer](https://llvm.org/docs/DirectX/DXContainer.html) 及 [DXC 的 RDAT 定义](https://github.com/microsoft/DirectXShaderCompiler/blob/main/include/dxc/DxilContainer/DxilRuntimeReflection.h)。
2. 对每份材质，在它的所有 SM6 映射中取像素程序，对每个完整文件计算 SHA-256。将这些二进制摘要去重、排序、拼接，再计算 SHA-256。两平台合计得到 262 行核对记录。列 `SM6PixelSignature` 共用同一选择依据，列 `BytecodeSHA256` 分平台核对各阶段程序。
3. [ShaderProfiles.json](ShaderProfiles.json) 将 47 种签名分到 18 类。未知签名会中断导入。[ImportModels.py](ImportModels.py) 提取实例值和混合状态，处理发梢和缰绳的空实例。阿芙使用对应程序的生成文件和 [AlfMaterials.py](AlfMaterials.py) 选择最终入口。瞳孔和角膜分别使用 `Generated/Iris.hlsl` 和 `Generated/Cornea.hlsl`。
4. 运行时从 glTF 的 `mikuMaterial` 找到材质，叠加场景中的槽位覆盖。更换贴图或调整实例值不影响其他共享程序的材质。[材质表](Materials.md) 说明各通道用途与空材质处理。

## 截帧对照和精度

[CapturePrograms.csv](CapturePrograms.csv) 按截帧、事件、槽位、阶段记录实际字节码的 SHA-256。灰姑娘 129/169 行、菲斯 89/117 行与各自客户端程序完全相同。其余 68 行没有取得同角色的字节级匹配。阿芙没有对应截帧，使用自身实例和灯光序列，参照另两位角色的截帧确定管线状态。

- 三位角色的脸、瞳孔和角膜有共同的像素程序。实现包括 UV1 镜像脸部阴影、嘴唇高光、虹膜视差和角膜反射。眼部高光与阴影分别复用 Portrait 中加法与乘法混合的程序。
- 发丝使用两层扰动与 Kajiya 高光。服装和皮肤使用实例提供的法线、遮罩、粗糙度与各向异性参数。阿芙的流体导管、玻璃和武器镜片分别处理滚动法线、厚度和折射采样。
- 亮度、散射、部分缺失的默认值和高光宽度按目前引擎校准。字节匹配能够确认原程序的复用关系，无法保证不同渲染器的最终像素完全一致。

## 从阿芙的 PC 程序重新生成

常规模型导入直接读取项目中的生成文件。重新移植程序时要准备两类离线输入。

- 客户端 `Alf/Client/Shaders` 的程序和清单。[DecompileShaders.py](DecompileShaders.py) 使用 `dxil-spirv`、SPIRV-Tools 和 SPIRV-Cross 反编译顶点、像素和计算程序，再用 DXC 编译校验。可用 `--tools` 指定工具目录。输出中的 `Materials.csv` 按槽位列出程序，`Programs.json` 记录摘要和校验结果。
- 用 CUE4Parse 导出的实例继承链 `Build/CharacterTools/AlfUniforms/Source/Bindings.json` 及同目录的 `<MapHash>.json` 表达式表。[AlfUniforms.py](AlfUniforms.py) 按实例值及父级默认值计算 78 个 Shader Map 的 148 份材质常量缓冲区，输出到 `AlfUniforms/Evaluated`。视图和灯光由引擎实时提供。

在仓库根目录运行以下命令。要只读复核已有结果，跳过反编译，给 `AlfUniforms.py`、各 `PortAlf*.py` 和 `ImportModels.py` 命令分别追加 `--verify`。

```powershell
$resources = "../sandlance/Build/CharacterResources"
$tools = "Tools/CharacterResources"
$dumps = "Build/CharacterTools/AlfShaders"
python "$tools/DecompileShaders.py" "$resources/Alf" --output $dumps
python "$tools/AlfUniforms.py"
python "$tools/PortAlfIris.py" $dumps
python "$tools/PortAlfOutlines.py" $dumps
python "$tools/PortAlfHair.py" $dumps
python "$tools/PortAlfSurfaces.py" $resources
python "$tools/PortAlfLens.py" $resources
python "$tools/PortAlfEffects.py" $resources
python "$tools/ImportModels.py" $resources --character Alf
```

[PortAlfSurfaces.py](PortAlfSurfaces.py) 核对脸部、皮肤和丝袜的像素程序与菲斯对应截帧的字节码，分别读取阿芙的材质常量。脸和皮肤复用 Portrait 入口，丝袜有独立入口。可用 `python Tools/CharacterResources/AlfUniforms.py --material MI_AlfDefault_C_Body01_B02 --program 07D23275` 查看丝袜实例的缓冲区。玻璃反射使用模型静态包围球近似动态边界，未提供雨滴遮罩的武器玻璃按干燥状态处理。

## 复核

在仓库根目录运行以下命令。第一条只读地核对绑定表。第二条仅用于有两份原始截帧导出时重建截帧对照，最后一个参数指向本机的导出目录。重建项目资源和实际渲染检查见[操作说明](README.md)。

```powershell
$resources = "../sandlance/Build/CharacterResources"
python Tools/CharacterResources/ShaderArchive.py $resources --check
python Tools/CharacterResources/MatchCaptures.py $resources E:/MIKUEngine/Build/Exports
```
