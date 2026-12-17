# RenderGraph 移植与当前渲染路径

`Source/MikuEngine/Source/Rendering/RenderGraph/` 提供 Pass 声明、资源依赖、持久资源导入导出和单图执行。`Renderer/SceneRenderer.cpp` 组织单个视图的图构建。原始 Horizon 接口和示例见[外部参考](References/HorizonRenderGraph.md)。

## 阅读顺序

| 源文件 | 作用 |
| --- | --- |
| `RenderGraphTypes.h`、`RenderGraphHandles.h`、`RenderGraphNode.h` | 图资源类型、安全句柄和内部依赖节点 |
| `RenderGraphResourcePool.*`、`RenderGraphResources.h` | 底层资源租用、持久资源、逐帧上传暂存及内部图资源 |
| `RenderGraphBlackboard.*` | 按类型在 Pass 间传递数据，管理构造、对齐与析构 |
| `RenderGraphBuilder.*`、`RenderGraphPass.*` | 登记资源读写、附件和执行回调 |
| `RenderGraphResourceRegistry.*` | 执行时解析资源句柄与 bindless 描述符索引 |
| `RenderGraph.*`、`RenderGraphModule.h` | 创建图资源、上传数据、安排屏障、执行 Pass、导入导出和清理 |

## 一次视图绘制

1. [World::SyncScene()](../Source/MikuEngine/Source/Engine/World/World.cpp) 将图元、变换、网格分段与灯光同步到 `Scene`。多个实例可共享几何和材质，各自保留变换、可见性和组件设置。骨骼姿势变化时，[RenderResources::UpdateDynamicGeometry](../Source/MikuEngine/Source/Rendering/Renderer/Resources/RenderResources.cpp) 负责首次上传和后续的局部更新。
2. `SceneRenderer::InitView` 准备 `SceneTextures`、阴影和网格绘制列表，每个视图拥有自己的图资源句柄。视图历史由 `SceneViewState` 持有。
3. 按需生成阴影和深度预通道。屏幕空间光照、阴影、基础绘制和透明绘制使用声明的依赖。网格按分段读取顶点、材质和灯光。CPU 和 HLSL 的数据布局共同定义在 [Shared/SceneDrawData.h](../Source/MikuEngine/Shaders/Shared/SceneDrawData.h)。
4. HDR 路径由 [PostProcessing.cpp](../Source/MikuEngine/Source/Rendering/Renderer/Passes/PostProcess/PostProcessing.cpp) 组织景深、描边、时域抗锯齿、Bloom 和最终颜色处理。`ResolveSceneColor` 写入显示目标。渲染图按声明顺序设置屏障并执行，`Renderer` 提交命令。
5. `--capture` 读回场景，`--capture-ui` 读回编辑器工作区。GPU 读回用于截图和验证。正常帧在 Present 后登记队列完成值。

显示目标使用 RGBA8。HDR 颜色使用 R11G11B10 或 RGBA16F，深度使用 D32 或带模板的 D32S8。具体选择见 [SceneTextures.cpp](../Source/MikuEngine/Source/Rendering/Renderer/View/SceneTextures.cpp)。

## 资源寿命和同步

- 图对象、命令记录和需要立即复制的 CPU 上传数据属于当前帧 arena。`ValidUntilExecution` 输入必须活到图执行，执行时其内容会复制到同槽的 staging buffer。
- 引擎为配置的每个在途帧维护独立 arena、staging 分配位置和完成值。BeginFrame 等待即将回收的槽。其他槽的暂存资源保持租用。交换链缓冲数量与在途帧数分别配置。
- GPU 专用临时纹理和缓冲可在同一 Direct 队列上按提交顺序复用。物理资源保留上一轮真实终态；下一张图据此安排转换。CPU 映射、上传和读回资源在对应帧槽完成后才能重新使用。
- 导出的资源在持有者归还前保持租用。图内纹理可在同一 Direct 队列上按原尺寸复用。已归还的纹理闲置超过一个帧槽轮次，并确认最后使用它的槽已完成后，池会释放纹理及其视图。反复调整编辑器视口尺寸时，旧尺寸纹理由此回收。
- [图编译](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraph.cpp#L364) 从导出结果、写入导入资源的 Pass 和标记为 NeverGetCulled 的 Pass 逆向追踪依赖，剔除没有消费者的分支。保留的 Pass 按声明顺序在同一 Direct 队列上执行。

## 输入资产和验证

`ProjectDescriptor` 读取 `Projects/HatsuneMiku/HatsuneMiku.project` 的 `editorStartupMap`。示例地图 `Scenes/BreathYou.map` 的骨骼网格组件引用 `Characters/BreathYou/BreathYou-Skeletal.gltf`。导入器按扩展名选择 glTF/GLB 或 FBX 路径。

| 测试目标 | 实际检查 |
| --- | --- |
| `RenderGraphTests` | Blackboard、图命令、资源导出和复用、跨帧历史、帧槽与暂存隔离 |
| `SceneAssetTests` | 独立项目发现、ECS 增删、场景存档、程序生成的 glTF 三角形和嵌入 PNG，以及输入场景的 Section、材质引用、有限顶点和包围盒 |
| `EditorScenePanelsTests` | 停靠布局，实体选择、显隐、增删及组件编辑 |
| `EditorSceneDocumentTests` | 在真实项目副本中导入、保存、重开和搬动多模型场景，比较 GPU 回读像素 |
| `RenderSmokeTests` | 真实队列上传、窗口尺寸和恢复、像素稳定性、可见性、网格登记、实体变换、光照、活动相机、失败后重试及 D3D12 InfoQueue |

GPU 测试保存首帧、连续帧和编辑后的 PNG。移除所有绘制对象得到基准背景，组件状态恢复后与首帧逐像素比较。验证与当前项目的角色名称、固定三角数和材质颜色数量无关。可运行命令见[仓库说明](../README.md)。
