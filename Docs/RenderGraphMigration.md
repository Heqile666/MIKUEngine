# RenderGraph 移植与当前渲染路径

`Source/MikuEngine/Source/Rendering/RenderGraph/` 保留 Horizon 的 Pass 声明、资源依赖、持久资源导入导出和单图执行接口。当前静态场景来自内容项目。渲染图只接收可绘制网格、相机、光源和显示目标。

## 阅读顺序

| 源文件 | 作用 |
| --- | --- |
| `RenderGraphTypes.h`、`RenderGraphHandles.h`、`Private/RenderGraphNode.h` | 图资源类型、安全句柄和内部依赖节点 |
| `RenderGraphResourcePool.*`、`Private/RenderGraphResources.h` | 底层资源租用、持久资源、逐帧上传暂存及内部图资源 |
| `RenderGraphBlackboard.*` | 按类型在 Pass 间传递数据，管理构造、对齐与析构 |
| `RenderGraphBuilder.*`、`Private/RenderGraphPass.*` | 登记资源读写、附件和执行回调 |
| `RenderGraphResourceRegistry.*` | 执行时解析资源句柄与 bindless 描述符索引 |
| `RenderGraph.*`、`RenderGraphModule.h` | 创建图资源、上传数据、安排屏障、执行 Pass、导入导出和清理 |

## 一次视图绘制

1. `SceneAssets` 经 `RenderResources` 共享静态顶点的持久缓冲。绘制前，`World::SyncScene()` 将 ECS 的可见性、实体变换、网格 Section 和方向光同步到 Scene。Scene 为每个网格实例持有一个代理，各实例共享源资产的 GPU 资源。导入 glTF 的基础颜色因子与纹理一起传给网格。
2. `SceneRenderer::Render` 导入显示纹理、顶点缓冲及材质纹理，组装逐绘制的变换，并创建 SceneColor、SceneDepth。ViewProjection 和实体变换共同决定裁剪空间位置，法线使用对应的法线矩阵。
3. BasePass 清理颜色与深度附件，按 Section 读取结构化顶点缓冲、基础颜色、视图灯光以及当前实例 Shader 声明的色阶或球面贴图。Lit 视图为每条绘制命令选择该实例的像素着色器。Shader 通过 `firstVertex + SV_VertexID` 寻址顶点，使用 bindless 描述符访问资源。CPU 和 HLSL 的数据布局共同定义在 `Source/MikuEngine/Shaders/Shared/SceneDrawData.h`。
4. OutputToDisplay 将 SceneColor 复制到离屏显示目标。图按资源版本裁剪无用 Pass，为存活 Pass 分配资源并回填参数，再按声明顺序插入屏障并执行，Renderer 提交命令。编辑器将结果用于交互视口、纯场景截图或交换链复制。
5. `--capture` 读回场景，`--capture-ui` 读回编辑器工作区。GPU 读回用于截图和验证。正常帧在 Present 后登记队列完成值。

SceneColor 使用 RGBA8，SceneDepth 使用 D32。基础颜色纹理按 sRGB 读取，着色器处理方向光、环境项及输出编码。渲染的是静态场景，glTF 的完整金属度/粗糙度着色和骨骼动画尚未接入。

## 资源寿命和同步

- 图对象、命令记录和需要立即复制的 CPU 上传数据属于当前帧 arena。`ValidUntilExecution` 输入必须活到图执行，执行时其内容会复制到同槽的 staging buffer。
- 引擎为配置的每个在途帧维护独立 arena、staging 分配位置和完成值。BeginFrame 等待即将回收的槽。其他槽的暂存资源保持租用。交换链缓冲数量与在途帧数分别配置。
- GPU 专用临时纹理和缓冲可在同一 Direct 队列上按提交顺序复用。物理资源保留上一轮真实终态；下一张图据此安排转换。CPU 映射、上传和读回资源在对应帧槽完成后才能重新使用。
- 导出的资源在持有者归还前保持租用。图内纹理可在同一 Direct 队列上按原尺寸复用。已归还的纹理闲置超过一个帧槽轮次，并确认最后使用它的槽已完成后，池会释放纹理及其视图。反复调整编辑器视口尺寸时，旧尺寸纹理由此回收。
- 图按声明顺序执行。自动剔除、异步计算队列调度和跨队列资源转移均不在当前执行路径中。

## 输入资产和验证

`ProjectDescriptor` 找到启动场景。示例描述文件在 `Projects/HatsuneMiku/HatsuneMiku.project`，启动场景相对其内容目录为 `Scenes/BreathYou.map`，网格组件引用 `Characters/BreathYou/BreathYou-Skeletal.gltf`。导入器根据扩展名分发到 cgltf 的 glTF/GLB 路径或 ufbx 的 FBX 清单路径。外部贴图与嵌入图像在 CPU 端解码，材质无图像时使用白色纹理。

| 测试目标 | 实际检查 |
| --- | --- |
| `RenderGraphTests` | Blackboard、图命令、资源导出和复用、跨帧历史、帧槽与暂存隔离 |
| `SceneAssetTests` | 独立项目发现、ECS 增删、场景存档、程序生成的 glTF 三角形和嵌入 PNG，以及输入场景的 Section、材质引用、有限顶点和包围盒 |
| `EditorScenePanelsTests` | 停靠布局，实体选择、显隐、增删及组件编辑 |
| `EditorSceneDocumentTests` | 在真实项目副本中导入、保存、重开和搬动多模型场景，比较 GPU 回读像素 |
| `RenderSmokeTests` | 真实队列上传、窗口尺寸和恢复、像素稳定性、可见性、网格登记、实体变换、光照、活动相机、失败后重试及 D3D12 InfoQueue |

GPU 测试保存首帧、连续帧和编辑后的 PNG。移除所有绘制对象得到基准背景，组件状态恢复后与首帧逐像素比较。验证与当前项目的角色名称、固定三角数和材质颜色数量无关。可运行命令见[仓库说明](../README.md)。
