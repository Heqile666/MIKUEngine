# MIKUEngine 的 RHI 与场景渲染

本文按引擎源码的实际调用链介绍图形后端、渲染图与场景绘制。资源和命令对象的复用细节见 [D3D12Device 复用机制](D3D12ReuseWalkthrough.md)。

## 1. 先建立整体模型

项目中的 RHI 接口位于 [Rendering/RenderBackend](../Source/MikuEngine/Source/Rendering/RenderBackend/)。上层分工如下。

1. `World` 同步场景代理，`SceneViewFamily` 组织相机和输出目标。`Renderer` 对每个视图创建 `SceneRenderer`，后者根据视图设置选择 Pass。
2. `RenderGraph` 检查读写依赖，剔除无用 Pass，分配资源并插入屏障。Pass 回调录制引擎命令。
3. `RenderBackend` 提供 GPU 资源创建和提交接口。`D3D12RenderBackend` 把命令包翻译成 D3D12 调用并提交队列。

下图的箭头表示调用或数据传递。

```mermaid
flowchart TB
    S["World → Scene / SceneViewFamily<br/>网格、资源、相机、目标"] --> R["SceneRenderer<br/>确定 Pass 与绘制参数"]
    E["MikuEditor / EditorPresentation<br/>准备视图、截图、Present"] --> RS["Renderer<br/>提交视图、复制离屏图像"]
    RS --> R
    R --> G["RenderGraph<br/>资源状态与 Pass 执行"]
    G --> P["ResourcePool / Registry<br/>资源复用与句柄解析"]
    G --> C["RenderBackendCommandList<br/>CPU 命令包"]
    P --> I["RenderBackend<br/>资源创建与提交接口"]
    C -->|"由 Renderer 调用 SubmitCommandLists"| I
    RS --> I
    E -->|"PresentSwapChain"| I
    E --> U["ImGuiRenderer<br/>绘制 UI 和场景视口"]
    U -->|"Direct 队列绘制"| B
    I --> B["D3D12RenderBackend<br/>实现 RHI 接口"]
    B --> D["D3D12Device<br/>资源、描述符、PSO<br/>队列与复用池"]
    B --> X["CommandListContext<br/>命令包翻译与录制状态"]
    X --> D
    D --> M["ThirdParty/D3D12MemoryAllocator<br/>D3D12MA 显存分配"]
    D --> A["D3D12 / DXGI<br/>Resource、Heap、PSO<br/>CommandList、Fence<br/>SwapChain"]
    X --> A
    M --> A
    A --> GPU["驱动与 GPU"]
```

**资源创建路线与命令执行路线并不相同。** `CreateTexture()` 会立即进入后端创建对象；`commands.Draw()` 只写 CPU 数据，要到 `SubmitCommandLists()` 才调用 D3D12 的绘制接口。

当前工厂仅实现 Direct3D12。渲染器在 `Init()` 中指定后端并创建一个设备。见 [后端工厂](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackend.cpp#L10) 和 [渲染入口](../Source/MikuEngine/Source/Rendering/Renderer/Renderer.cpp#L99)。

## 2. 最底层：Device 把 API 对象组织成可管理的系统

`D3D12RenderBackend` 实现外部接口；`D3D12Device` 集中保存一个设备上的资源、队列、描述符分配器、Root Signature 和 PSO 缓存。

| 对象 | 实际负责的事情 | 单独封装的原因 |
| --- | --- | --- |
| `D3D12Adapter` | 保存 DXGI 适配器与硬件信息 | 区分“哪块硬件”和“为它创建的逻辑设备” |
| `D3D12Device` | 创建资源、管理设备内的池与缓存 | 这些对象依赖同一设备，集中销毁和复用更容易保证顺序 |
| `D3D12CommandQueue` | 保存原生队列、Fence 和递增提交值 | 提交完成进度属于队列，不能由某个 Draw 自己管理 |
| `D3D12CommandList` | 保存不同版本的原生命令列表接口 | 将普通绘制、RenderPass、Enhanced Barriers 所需接口收在一处 |
| `D3D12SwapChain` | 保存 DXGI 交换链、后备缓冲区和当前索引 | 窗口缓冲区由 DXGI 管理，生命周期不同于普通纹理 |

上层只依赖 `RenderBackend*`，因此不需要包含 `ID3D12Device`，也不需要处理 COM 引用计数。后端内部使用 `ComPtr` 管理 COM 引用，但 **COM 对象仍被引用，不等于 GPU 已完成使用**；GPU 生命周期还需要 Fence。

当前设备初始化强制要求 SM 6.6、Resource Binding Tier 3 和 Enhanced Barriers。这来自后续的 bindless 与屏障实现选择，因此“显卡支持 DX12”不足以保证本项目能够启动。

设备数组与 `deviceMask` 提供了扩展位置，但 `CreateRenderDevices()` 明确只允许一个设备，资源操作主要访问 `devices[0]`。

源码：[设备容器](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L479)、[单设备限制](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackend.cpp#L291)、[能力要求](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Device.cpp#L62)。

## 3. 资源与内存：为什么需要 D3D12Buffer、D3D12Texture 和 D3D12MA

`ID3D12Resource` 是底层资源对象，但引擎还需要知道它的名称、创建用途、尺寸、视图、描述符索引和分配来源。因此项目用 `D3D12Buffer` / `D3D12Texture` 把这些关联信息放在一起。

两者都保存 `ID3D12Resource` 与 `D3D12MA::Allocation`：前者供 GPU 操作引用，后者管理该资源占用的分配。纹理还保存 mip、数组层、复制 footprint、RTV/DSV/SRV/UAV 等信息。

创建 Buffer 的实际过程是：

```text
RenderBackendBufferDescription
  -> 选择 DEFAULT / UPLOAD / READBACK heap
  -> 构造 D3D12_RESOURCE_DESC1
  -> D3D12MA::Allocator::CreateResource3
  -> 保存 Resource、Allocation、GPU 地址
  -> 按创建标志生成 CBV / SRV / UAV
```

**D3D12MA 解决内存分配问题，RenderGraph 资源池解决整个资源对象的复用问题。** 前者处理底层 heap 分配策略；后者可能直接把上一帧的同尺寸纹理交给这一帧使用，连 `CreateResource3()` 都不再调用。不能把这两种“池化”混为一谈。

| 内存用途 | 当前映射 | 数据流 |
| --- | --- | --- |
| GPU 常规资源 | DEFAULT heap | 通常通过 GPU copy 接收 CPU 准备的数据 |
| 上传暂存 | UPLOAD heap | CPU `Map` 后写入，GPU 读取并复制到目标资源 |
| 读回暂存 | READBACK heap | GPU 写入，CPU 等待完成后 `Map` 读取 |

`Map` 返回 CPU 可访问地址，`memcpy` 只写入这块映射内存；它不会代替把数据复制到 DEFAULT 资源的 GPU 命令，也不会自动等待 GPU。

纹理上传不能假设 GPU copy 使用的行距就是 `width * bytesPerPixel`。项目通过 `GetCopyableFootprints1()` 得到复制所需的偏移和对齐行距，再逐行写上传 Buffer；这里得到的是**复制布局**，不是 DEFAULT 纹理内部的物理平铺布局。

纹理初始化通过 `CreateTexture(desc, data)` 上传。代码为每个数组层和 mip 计算源数据跨度及复制布局，逐个写入上传缓冲并录制复制，随后同步等待。独立的 `UploadTexture()` 接口仍为空。见 [子资源循环](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L1431)。

源码：[Buffer 包装](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L163)、[Buffer 创建](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L884)、[纹理创建与复制布局](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L1275)、[上传提交](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L2138)。

## 4. 资源、视图、描述符：三个不同的概念

资源保存数据；视图说明如何解释、访问这些数据；描述符是 D3D12 表达这个视图的记录。

| 视图 | 使用者与用途 | 本项目的例子 |
| --- | --- | --- |
| SRV | Shader 只读访问 | 顶点 StructuredBuffer、BaseColorMap 纹理 |
| UAV | Shader 读写访问 | 计算结果或可写纹理，主场景路线暂未使用 |
| CBV | Shader 读取常量 Buffer | 后端提供创建能力，当前 Draw 小参数走 root constants |
| RTV | 输出合并阶段写颜色 | BasePass 写 SceneColor |
| DSV | 深度和模板测试 | BasePass 按视图配置读取深度预处理结果或写入深度 |
| Sampler | 定义过滤、寻址等采样行为 | `s103` 的线性 Wrap 采样器 |

同一份纹理数据可以被不同视图解释。例如同时申请深度和 Shader 读取用途的 `D32_FLOAT` 纹理会用 `R32_TYPELESS` 创建资源，深度视图使用 `D32_FLOAT`，采样视图使用 `R32_FLOAT`。[SceneTextures](../Source/MikuEngine/Source/Rendering/Renderer/View/SceneTextures.cpp#L37) 根据是否需要模板与独立深度纹理选择实际配置。

后端有两类描述符存储：

1. `D3D12DescriptorAllocator` 分配 CPU 描述符槽；空闲槽用完后创建新 block，释放时回收到 free list。
2. shader-visible 的资源/采样器 heap 供 Shader 索引；SRV/UAV/CBV 先创建在 CPU 槽，再通过 `CopyDescriptorsSimple()` 复制到可见 heap。

复制描述符只复制访问元数据，不复制 Buffer 或纹理内容。RTV/DSV 通过原生 RenderPass 接口使用 CPU descriptor，不通过 Shader 的资源索引读取。

这种组织把“创建视图”和“让 Shader 找到视图”分开，也保留了某些原生 API 所需的 CPU descriptor。代价是需要同时管理 CPU 槽与可见 heap 索引，且不能在 GPU 仍引用旧 descriptor 时复用槽位。

源码：[描述符分配器](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L509)、[Buffer SRV 与描述符复制](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L1060)、[深度资源格式处理](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L1294)。

## 5. 公共 RHI：描述、句柄、接口各解决什么

### 5.1 Description 是请求，Handle 是身份

`RenderBackendTypes.h` 定义格式、用途、尺寸、状态、Pipeline 参数、附件和屏障；`RenderBackendHandles.h` 定义不暴露原生对象的身份；`RenderBackendInterface.h` 定义创建、销毁、上传、提交和呈现服务。

这样，上层能表达“需要可采样的 RGBA8 二维纹理”，后端再把它转换成 DXGI 格式、D3D12 flags 和内存分配参数。跨 API 隔离发生在这些语义类型与转换函数之间，而不只是把函数改名。

**创建用途与当前状态必须分开。** `ShaderResource | RenderTarget` 表示纹理允许哪些用途；`RenderTarget -> ShaderResource` 表示这一次执行要从写颜色切换到 Shader 读取。创建了 SRV 不会自动完成状态转换。

### 5.2 为什么使用带类型的整数句柄

Buffer 与 Texture 使用不同的 `RenderBackendHandle<T>` 类型；普通参数传递能在编译时区分它们。句柄包含 `index + deviceMask`，而不是 `ID3D12Resource*`。

后端通过 `handleRepresentations` 把公共 index 映射到设备容器的槽位，再取出 `D3D12Buffer*` 或 `D3D12Texture*`。因此公共身份不必等于某个内部数组下标；设备层可以维护自己的存储与复用策略。

| 名称 | 身份所属范围 | 由谁使用 |
| --- | --- | --- |
| `RenderGraphTextureHandle` | 当前图中的逻辑资源 | Builder、Pass、Registry |
| `RenderBackendTextureHandle` | 后端中的资源身份 | RHI 创建、复制、屏障等接口 |
| bindless descriptor index | 可见 heap 中的某个视图槽 | CPU 写入常量，Shader 用来选资源 |
| `ID3D12Resource*` | 原生 D3D12 对象 | 后端调用 D3D12 API |

这四者即使都是“指向同一张纹理”，也不能互相代替。一个 Texture 可以有多个 SRV/UAV，因此一个 RHI handle 也不等于一个 descriptor index。

句柄本身不拥有资源；复制句柄不会延长资源寿命。当前 RHI 句柄没有 generation，释放后旧副本仍可能通过 `IsValid()`，且槽位复用后可能误指新资源，所以使用者必须遵守所有权和有效期。

`TextureViewHandle` / `BufferViewHandle` 仍是 opaque 指针，是这套整数句柄方案的例外。`deviceMask` 也不应与 D3D12 的原生 NodeMask 直接等同。

源码：[公共句柄](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendHandles.h#L8)、[句柄分配和回收](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L447)、[内部映射](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L656)。

## 6. Bindless：把“选择资源”变成小整数参数

当前绑定链路是：创建资源时准备 descriptor；提交时绑定全局 heap；每次 Draw 传入 descriptor index；Shader 根据该整数选择资源。

```mermaid
flowchart TB
    G["RenderGraph handle"] --> L["图中的逻辑资源"]
    L --> P["PersistentTexture / PersistentBuffer"]
    P --> H["RenderBackend handle"]
    H --> M["handleRepresentations<br/>公共 index 到设备槽位"]
    M --> R["D3D12Texture / D3D12Buffer"]
    R --> O["ID3D12Resource<br/>实际数据"]
    R --> V["SRV 视图的 bindless index"]
    V --> C["DrawData 中的材质索引"]
    C --> S["ShaderRoot 定位记录，Shader 读取 index"]
    S --> DH["ResourceDescriptorHeap 中的 SRV"]
    DH -->|"解释并访问"| O
```

对网格材质，[AppendShaderParameters](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ShaderArguments.cpp) 把当前入口使用的贴图导入图中，在材质参数块中按声明偏移登记资源。图执行时，[ResolveParameterBuffers](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraph.cpp#L192) 将其解析为真实 SRV 下标并写入上传记录。`MeshDrawCommand` 调用 `ShaderArguments::Resolve()`，把 `ShaderRoot` 复制到 `RenderBackendPushConstantValues`。

[ShaderRoot](../Source/MikuEngine/Shaders/Shared/ShaderRoot.h#L14) 由 C++ 与 HLSL 共用，网格绘制使用前九个 DWORD。

| DWORD | 字段 | 用途 |
| --- | --- | --- |
| 0、1 | `viewBuffer`、`viewIndex` | 当前视图参数与记录下标 |
| 2、3 | `passBuffer`、`passIndex` | 当前 Pass 数据与记录下标 |
| 4、5 | `drawBuffer`、`drawIndex` | `DrawData` 缓冲和记录下标 |
| 6、7 | `materialBuffer`、`materialOffset` | 材质参数缓冲与像素入口使用的字节偏移 |
| 8 | `vertexMaterialOffset` | 顶点修改程序使用的材质参数块起始字节偏移 |

HLSL 根据 `bindings.drawBuffer` 和 `bindings.drawIndex` 取得绘制记录，通过 `LoadSurfaceWord` 从材质参数块中读取纹理的 SRV 下标，再用 `ResourceDescriptorHeap` 选择纹理。变换矩阵也放在独立缓冲中，绘制记录保存其描述符下标和变换下标。见 [共享常量定义](../Source/MikuEngine/Shaders/Shared/SceneDrawData.h#L45)、[填写绘制记录](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/MeshViewData.cpp#L103) 和 [读取材质纹理](../Source/MikuEngine/Shaders/MeshSurface.hlsli)。

后端统一 Root Signature 的 root parameter 0 映射到 `b999`，容量为 32 DWORD，即 128 字节；每次 Draw 当前都设置完整的 128 字节。`b999` 是 Shader 绑定位置，不表示创建了 999 个常量 Buffer。

Root Signature 同时开启资源与采样器 heap 的直接索引标志，并包含静态采样器；当前 Scene Shader 使用固定 `s103`，不是通过动态 sampler index 取采样器。

这样设计可以让不同 Draw 共享全局资源 heap，通过很小的参数块选择不同材质资源，减少逐 Draw 组装资源表的工作。代价是依赖 SM 6.6 等能力、需要严格维护 descriptor 生命周期，而且 CPU 与 HLSL 必须共同遵守参数布局。

项目通过 `static_assert` 检查共享根常量的大小和字段偏移。资源类型与下标仍须保持对应关系，错误地写入 RHI handle index 会让 Shader 选错描述符。

源码：[常量结构](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendTypes.h#L1512)、[Root Signature](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Device.cpp#L431)、[填写根常量](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ShaderArguments.cpp#L43)、[读取绘制记录](../Source/MikuEngine/Shaders/MeshSurface.hlsli#L8)。

## 7. Shader、PSO、RenderPass：分别封装代码、规则和目标

### 7.1 内置和项目 Shader 的加载入口

[内置 Shader 清单](../Source/MikuEngine/Source/Rendering/Shader/BuiltinShaders.inc#L2) 记录 ID、阶段、源文件与入口点。例如 `SceneVS` 来自 `BasePass/Scene.hlsl`，`ScenePS` 来自 `BasePass/Lit.hlsl`。`Tools/Shaders/CompileShaders.ps1` 读取清单并调用 DXC 生成 DXIL，`ShaderLibrary::GetOrLoadShader()` 按 ID 加载需要的字节码。

项目中的 `.shader` 文件描述 HLSL 源码、入口和参数。资产层通过 `ShaderAssetCompiler` 准备程序，渲染器的 [RenderResources::CreateShader](../Source/MikuEngine/Source/Rendering/Renderer/Resources/RenderResources.cpp#L17) 调用 `ShaderLibrary` 加载编译结果。

`CreateD3D12Shader()` 复制字节码、保存 `D3D12_SHADER_BYTECODE` 并计算哈希。创建 PSO 时，后端再读取这些字节码。

### 7.2 PSO 将相互约束的绘制规则组合起来

Graphics PSO 的创建需要 Shader、混合、光栅化、深度模板、拓扑类别及目标格式等信息。只有 VS/PS 不足以确定一个 PSO：同样的 Shader 写入不同格式附件，或使用不同深度测试，可能需要不同 PSO。

本项目没有要求 Renderer 预先持有显式 PSO handle；Draw 命令携带 Shader handle 和 Pipeline description。翻译到 Draw 时，`PrepareForDraw()` 结合当前 RenderPass 格式调用 `FindOrCreateGraphicsPipelineState()`。

缓存命中就复用 `ID3D12PipelineState`；未命中才创建并放入设备的 map。Context 还保存当前 PSO，连续 Draw 使用相同 PSO 时避免重复 `SetPipelineState()`。

进程内缓存以哈希作为键，命中时没有再做完整描述比较。常规图形管线还可以使用 [D3D12PipelineCache](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12PipelineCache.cpp#L100) 保存驱动生成的 `.pso` 数据。若驱动拒绝缓存，后端会清空 `CachedPSO` 并重试。

常规图形 PSO 使用空 Input Layout。顶点 Shader 依据 `SV_VertexID` 从 StructuredBuffer 读取顶点，`DrawData::firstVertex` 指定 Section 的起点。

### 7.3 RenderPass 封装附件与内容保留规则

`RenderBackendRenderPassInfo` 指定颜色/深度附件及 Load/Store；后端将其转换为 D3D12 的 `BeginRenderPass()` / `EndRenderPass()`。当前 `D3D12_RENDER_BACKEND_USE_RENDER_PASS` 为 1。

`Clear` 表示开始时清空，`Load` 表示保留已有内容，`Store` 表示结束后保留结果；这些操作描述附件内容如何进入和离开 Pass，不负责代替资源状态转换。

资源创建时传入的 optimized clear value 只是优化信息，不会执行清屏；本项目 BasePass 的实际清屏由附件的 `Clear` load operation 触发。

PSO 决定“怎样测试与写入”，RenderPass 决定“写到哪里、是否保留原内容”，Barrier 决定“前后访问如何有序”。例如开启深度写入、绑定 DSV、把资源切到深度写状态，分别属于这三类工作。

源码：[Shader 加载](../Source/MikuEngine/Source/Rendering/Shader/ShaderLibrary.cpp#L99)、[DXC 构建](../Tools/Shaders/CompileShaders.ps1#L36)、[Shader 字节码](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L2075)、[PSO 缓存](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L2178)、[RenderPass 翻译](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L540)。

## 8. 命令封装：CPU 命令包为什么不是原生命令列表

`RenderBackendCommands.h` 定义命令类型和参数结构；`RenderBackendCommandList` 负责填充这些结构；`D3D12RenderBackendCommandListContext` 才负责解释它们。

一次 `Draw()` 会从 Arena 分配 `RenderBackendCommandDraw`，把 Shader、Pipeline、常量和绘制数量复制进去，再向容器追加命令类型和地址。这里的“录制”仅发生在 CPU 内存中。

采用数据命令包有三个直接收益：上层不依赖 D3D12 命令列表；录制参数保留了当时的快照；后端能集中处理 PSO、资源解析与状态绑定。代价是额外的参数复制、内存占用和一次逐命令解释。

这不是完全无状态的命令流。Draw 自带 Shader/Pipeline/常量，但 Viewport、Scissor、RenderPass 仍依赖之前的命令；`PrepareForDraw()` 会断言当前位于 RenderPass 内。

```mermaid
sequenceDiagram
    participant S as Renderer
    participant R as SceneRenderer
    participant G as RenderGraph
    participant C as CPU命令列表
    participant B as D3D12后端
    participant Q as GPU队列
    S->>R: Render(graph)
    R->>G: AddPass(setup)
    G->>G: 立即运行 setup，保存 execute 回调
    R-->>S: 建图完成
    S->>G: Execute(commands)
    G->>G: Compile 检查依赖并剔除无用 Pass
    G->>G: 分配资源，计算当前 Pass 的屏障
    G->>C: Barriers / BeginRenderPass
    G->>C: execute 回调录制 Draw
    G->>C: EndRenderPass / 终态屏障
    G-->>S: CPU 命令录制完成
    S->>B: SubmitCommandLists(commands)
    B->>C: 遍历命令类型与参数
    B->>B: 录制原生 Barrier、PSO、常量、Draw
    B->>Q: ExecuteCommandLists + Signal
    B-->>S: CPU 提交返回
    Q->>Q: 执行渲染并推进 Fence
```

`CompileRenderBackendCommands()` 这里的 Compile 是**命令翻译**，不是 HLSL 编译。`RenderGraph::Execute()` 执行的是 CPU Pass 回调，也不是让 GPU 此刻完成所有 Pass。

多个 RHI command list 在当前一次 `SubmitCommandLists()` 中被翻译到同一个原生命令列表；当前没有独立 RHI 工作线程，也没有自动并行录制。

Arena 用来降低大量短命对象逐个分配/释放的成本。Graph 对含 `vector`、`string`、回调等成员的对象显式执行析构，再由帧槽的 `FrameArenaPool::BeginFrame()` 在槽位完成后重置该 Arena；仅清空保存指针的 vector 不会析构它们。

CPU 命令参数至少要活到后端翻译完成；被命令引用的 GPU 资源至少要活到 GPU 使用完成。这是两个不同的有效期。

源码：[命令分配](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendCommandList.h#L28)、[Draw 参数快照](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendCommandList.cpp#L239)、[命令解释](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L41)、[原生 Draw](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L749)。

## 9. 队列、Fence 与屏障：不要把三种同步混在一起

| 机制 | 解决的问题 | 本项目的落点 |
| --- | --- | --- |
| Resource Barrier | 前后 GPU 访问的顺序、可见性以及纹理布局 | RHI 状态转换为 Enhanced Barriers |
| Queue Fence | 某批 GPU 工作是否已经执行完成；也可表达跨队列依赖 | 每次提交记录 completion fence value |
| CPU 等待 Fence | CPU 何时可以读回、覆盖或回收 GPU 使用中的内容 | 复用占用中的帧槽、同步读回、资源销毁 |

屏障被录入命令列表后由 GPU 执行，不等于 CPU 在调用 `Barriers()` 时停下来等待。Bindless index 只解决资源定位，也不能代替屏障或 Fence。

### 9.1 提交批次怎样回收

每次 `SubmitCommandLists()` 将传入的 RHI 命令录制到一个原生 CommandList。提交前，后端把这个列表和提供命令存储的 CommandAllocator 移交给同一个 `D3D12SubmissionWorkload`。在 Direct 队列中执行列表后追加 Signal，记录批次的完成值。

```mermaid
flowchart LR
    A["借出 CommandList 和 Allocator"] --> B["录制、Close、Execute"]
    B --> C["队列 Signal<br/>批次持有两个对象"]
    C --> D{"Tick 查询到批次完成？"}
    D -->|"否"| C
    D -->|"是"| E["列表归池<br/>Allocator Reset 后归池"]
```

D3D12 允许用另一个可用 allocator 提前 Reset 命令列表。这里选择将两个原生对象都保留至提交完成，分别返回各自的池。这样 CPU 在 GPU 执行期间仍可从池取另一对对象继续录制。[CommandList Reset 语义](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12graphicscommandlist-reset)

### 9.2 帧槽和批次的完成值

Editor 在场景渲染、后缓冲绘制或复制、Present 完成提交后调用 `MikuEngine::EndFrame()`。帧调度器把 Direct 队列的新 Signal 值记在当前槽。同一帧可以包含多个提交批次，帧尾值覆盖此前排入队列的工作。DXGI 在创建交换链使用的 Direct 队列上呈现；`PresentSwapChain()` 自身不再为下一帧执行额外的 CPU Fence 等待。[DXGI 交换链的队列顺序](https://learn.microsoft.com/en-us/windows/win32/direct3d12/swap-chains)

下一次 `BeginFrame()` 只检查当前槽上次的完成值。首次使用或已完成的槽可直接复用。若未完成，调度器只等到该槽的目标值，再释放保留的资源版本。`Renderer` 随后重置对应 Arena 和 staging，并调用后端 `Tick()` 回收已完成的原生提交对象。默认使用 3 个槽，编辑器支持 `--frames-in-flight N`，交换链后缓冲数量独立配置。

初始化上传、同步读回、交换链重建和显式资源销毁仍可调用 `WaitIdle()`。它沿 Direct、Compute、Copy 各自的时间线发出并等待标记。普通帧使用 Direct 队列的完成值。

源码见 [队列提交](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L935)、[原生命令回收](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L1020)、[取得帧槽](../Source/MikuEngine/Source/Rendering/Renderer/FrameScheduler.cpp#L12) 和 [提交帧尾标记](../Source/MikuEngine/Source/Rendering/Renderer/FrameScheduler.cpp#L24)。

## 10. RenderGraph：把资源使用规则从各个 Pass 中集中出来

只使用 RHI 时，每个 Pass 都要自己判断资源当前处于什么状态、是否需要分配、哪些资源要保存到下一帧。RenderGraph 将这些共同问题集中处理，让 Pass 主要描述输入、输出与计算。

### 10.1 每个子模块的职责

| 模块 | 保存或执行什么 | 为什么要存在 |
| --- | --- | --- |
| `RenderGraph` | 当前图的 Pass、逻辑资源、上传与导出任务；执行和清理 | 只有统筹者能看到跨 Pass 使用顺序 |
| `RenderGraphNode` | Pass 与资源节点的存活标记 | 编译阶段沿生产者关系确定哪些操作需要执行 |
| `RenderGraphPass` | 资源状态、附件、常量绑定及 execute 回调 | 把一个渲染阶段的声明和实现收在一起 |
| `RenderGraphBuilder` | setup 时登记读写、附件、状态 | 在执行具体命令前先获得资源使用需求 |
| `RenderGraphResourceRegistry` | 执行时将图句柄解析成 RHI handle 或 descriptor index | setup 时资源可能尚未分配，解析必须延后 |
| `RenderGraphResources` | 图内逻辑资源、初态、过程态、终态、导入导出标记 | 区分“本图怎样用资源”和“实际 GPU 资源是什么” |
| `RenderGraphResourcePool` | 跨图保留实际资源、租用状态与 staging Buffer | 复用昂贵 GPU 对象，防止仍被持有的资源被重新分配 |
| `RenderGraphBlackboard` | 以 C++ 类型为键保存图内共享数据 | 让拆开的 Pass 函数交换一组句柄，避免不断扩展函数参数 |
| `RenderGraphHandles` | 图内带类型的资源标识 | 让 Builder 使用逻辑身份，不依赖资源分配时机 |

`RenderGraphModule.h` 和 `RenderBackendModule.h` 提供聚合头文件。`RenderBackendConfig.h` 定义后端配置常量，例如根常量区的字节数。

Blackboard 只保存 CPU 数据。即使从 Blackboard 取得纹理句柄，Pass 仍须通过 Builder 声明 `ReadTexture()` 或 `WriteTexture()`。场景渲染的视图目标由 `SceneTextures` 保存，Pass 还会捕获执行时需要的数据。

### 10.2 为什么 AddPass 分为 setup 和 execute

`AddPass()` 当场调用 setup，取得 execute 回调并保存。setup 声明“我要读哪些资源、写哪些附件”；之后 `graph.Execute()` 分配实际资源，再调用 execute 录制具体命令。

这样可以在执行前知道资源需求，不必在每个 Draw 内临时分配纹理和猜测前一个 Pass 的状态。相应地，execute 回调可能晚于 setup 返回才执行，捕获局部变量时必须保证它们的有效期；当前 Renderer 主要使用值捕获。

### 10.3 屏障究竟由谁决定、由谁实现

**Renderer 声明用途，Graph 决定转换，后端翻译成 API。**

例如，`ForwardOpaque` 将场景色用作 RenderTarget。[ResolveSceneColor](../Source/MikuEngine/Source/Rendering/Renderer/Passes/SceneResolvePass.cpp#L7) 直接采样该颜色时，Graph 比较当前状态和所需状态，按需录制 `RenderTarget → ShaderResource` 屏障。最终的全屏绘制写入导入的显示纹理。

后端再把这对状态转换为 `SyncBefore/After`、`AccessBefore/After`、`LayoutBefore/After`，最终调用 `ID3D12GraphicsCommandList7::Barrier()`。纹理有 layout 转换，Buffer barrier 没有纹理 layout。

Graph 还会给连续的 UAV 使用插入 `UnorderedAccess -> UnorderedAccess` 屏障：状态名称没变，不代表前后读写之间没有数据依赖。

当前 Graph 以整个资源为单位跟踪状态，发出 `All` / `Whole` 范围；RHI 类型虽然可以表达子资源范围，图并未实现精细的逐 mip 状态分析。后端的同步范围大量使用 `SYNC_ALL`，实现简单但可能限制本可重叠的 GPU 工作。

[Compile](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraph.cpp#L364) 按添加顺序记录各资源的生产者，检查先读后写错误。写入导入资源、产生最终导出值或具有 `NeverGetCulled` 标记的 Pass 会被保留。反向遍历再标记这些 Pass 的依赖。`Execute()` 跳过被剔除的节点，仍按原始顺序执行保留的 Pass。

源码：[AddPass 两阶段](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraph.h#L204)、[Builder 声明](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphBuilder.cpp#L21)、[Graph 执行与屏障](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraph.cpp#L465)、[原生屏障翻译](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L258)、[Blackboard](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphBlackboard.h#L34)。

## 11. 资源池与持久资源：图结束为什么不等于释放显存

`graph.CreateTexture()` 首先创建逻辑节点；到 `Execute()` 时才向资源池借实际 Texture。池寻找描述相等、已归还且满足当前复用条件的对象，找不到才调用 RHI 创建。

图清理时，尚由图持有的非导入资源会归还池。`ReleaseTexture()` 记录帧槽和帧号，`ReleaseBuffer()` 为 CPU 可访问的缓冲记录复用限制。[BeginFrame](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphResourcePool.cpp#L51) 在帧槽完成后解除限制，并回收已确认完成且闲置帧数超过槽位总数的纹理。

池保存资源上次执行后的状态；重新借出时从这个状态继续，而不是把已用过的资源假装成 Undefined。否则可能错误地丢弃需要保留的数据，或给屏障提供错误的起始状态。

### 11.1 RenderGraph 可以创建跨帧资源

项目现有场景顶点 Buffer 就走下面这条路线：

```mermaid
flowchart TB
    A["RenderResources::UploadGeometry"] --> U["ResourceUpload::WriteVertices"]
    U --> B["graph.CreateBuffer<br/>建立逻辑节点"]
    B --> C["UploadBufferDeferred<br/>登记上传数据"]
    C --> D["ExportBufferDeferred<br/>登记导出目标"]
    D --> E["graph.Execute<br/>借出实际 Buffer，录制上传与屏障"]
    E --> F["导出同一资源<br/>ResourceUpload 保持租用<br/>图清除持有指针"]
    F --> G["后续每帧 ImportExternalBuffer<br/>获得当前图的新 handle"]
    G --> H["BasePass 读取"]
    H --> G
    F --> I["ResourceUpload 析构时归还池"]
    I --> J["允许兼容请求再次借用"]
```

导出不会复制顶点数据，也不是 GPU 下载；它把同一个持久包装对象交给外部持有者，并保留租用。外部释放前，Pool 会持续保留这份租用。

导入则把已有实际资源注册为当前图的逻辑节点，让图跟踪此次使用；它不接管外部资源的销毁责任。不要跨图保存旧 `RenderGraphHandle`；应保存持久对象，在新图中重新导入。

导入纹理时必须说明实际初态和约定终态。默认重载使用持久对象记录的初态，终态为 ShaderResource。使用其他图外访问方式时，调用方须维护正确的状态交接。

### 11.2 Persistent 名称不等于所有权

| 当前资源 | 实际管理方式 | 使用者如何释放 |
| --- | --- | --- |
| SceneVertices | `ResourceUpload` 在图中创建并导出顶点缓冲 | `ResourceUpload` 析构时归还池 |
| BaseColorMap | `RenderResources` 缓存纹理版本，通过 `ResourceUpload` 创建后端纹理 | `ResourceUpload` 析构时调用 `RetireTexture()`，池在安全的帧槽回收 |
| SceneColor / SceneDepthStencil | 每个视图的图借用池资源 | 图清理时归还，后续 Direct 队列上的图可复用 |
| EditorDisplay | `RenderTarget` 向池借用 RGBA8 纹理并管理视图历史 | 调整尺寸或退出时通过 `Reset()` 归还 |
| SwapChain back buffer | DXGI 提供，后端包装成 Texture handle | 跟随交换链 resize / 销毁处理 |

`RenderGraphPersistentTexture` 自身并没有自动销毁 RHI Texture 的析构逻辑。判断所有权要看对象由谁登记、谁调用 Release/Destroy，不能只看类名或指针类型。

图清理后，纯 GPU 临时资源可以在同一 Direct 队列上按提交顺序继续使用，下一次图以保存的状态录制屏障。CPU 可访问的池资源还记录释放槽，待槽位完成后才允许再次借出。上传 staging 独属于各帧槽，CPU 只重用已完成槽中的内存。

源码：[分配与归还](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphResourcePool.cpp#L97)、[纹理归还](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphResourcePool.cpp#L167)、[导出交接](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraph.cpp#L681)、[网格准备](../Source/MikuEngine/Source/Engine/AssetManagement/MeshAssetLoader.cpp)、[纹理加载](../Source/MikuEngine/Source/Engine/AssetManagement/TextureAssetLoader.cpp)、[材质纹理上传](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ResourceUpload.cpp#L32)、[顶点上传](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ResourceUpload.cpp#L91)、[GPU 资源释放](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ResourceUpload.cpp#L11)。

## 12. World、Scene、Renderer 与编辑器的分工

| 模块 | 当前职责 |
| --- | --- |
| `Engine/World` | 管理 Level、实体和注册表，校验关卡资产引用。`World.cpp` 同步场景并构建视图，`WorldPostProcess.cpp` 按相机位置混合后处理设置 |
| `Engine/SceneManagement.cpp` | 收集组件和资产变化，构建网格批次与灯光代理，生成 `SceneUpdateBatch` |
| `Engine/AssetManagement` | 每个世界的 `AssetManager` 分别注册网格、纹理和 Shader，记录资产变更 |
| `Engine/Animation` | 绑定和采样动画，计算实例姿势、变形顶点与包围盒 |
| `Engine/Materials` | `MaterialBindings` 解析网格材质、环境和后处理引用，生成渲染器使用的绑定数据 |
| `Renderer/Resources` | `ShaderBindings` 按布局绑定参数，`RenderResources` 复用 GPU 资源版本，`ResourceUpload` 管理上传与释放 |
| `Renderer/Scene` | `Scene` 保存可跨视图共享的图元、灯光、环境与相应的资源引用 |
| `Renderer/View` | `SceneView` 描述单次观察，`SceneViewFamily` 组织多个视图，`SceneViewState` 保存历史 |
| `Renderer/Mesh` | 收集网格及当前视图数据，构建绘制列表与命令 |
| `Renderer/Passes` | `SceneRenderer` 调度具体绘制阶段，后处理链位于 `Passes/PostProcess` |
| `Rendering/Shader` | `ShaderLibrary` 管理内置 Shader 和项目编译结果的加载 |
| `Renderer` | 管理后端、Shader 库、资源池和帧调度，为每个视图建图并提交 |
| `MikuEngine` | 初始化子系统并通过 `BeginFrame()` 和 `EndFrame()` 驱动渲染器 |
| `MikuEditor` | 管理窗口、相机和编辑器视口，通过 `EditorPresentation` 截图与呈现 |

[Scene::ApplyUpdates](../Source/MikuEngine/Source/Rendering/Renderer/Scene/Scene.h#L57) 接收场景变化。渲染每个视图时，`Renderer` 将场景和后处理使用的资源版本交给 `FrameScheduler` 保留，直到对应帧槽完成。

编辑器通过 [EditorViewport::Draw](../Source/MikuEditor/Source/Editor/Viewport/EditorViewport.cpp#L7) 构造视图。开启界面时，ImGui 采样 RGBA8 显示纹理并合成窗口后缓冲。无界面模式下，`Renderer::CopyDisplayToSwapChain()` 录制图外复制和前后屏障。

交换链将 DXGI 的后缓冲包装为 RHI Texture 句柄。窗口尺寸变化时，后端等待已提交工作完成并释放旧后缓冲引用，调用 `ResizeBuffers()`、取得新资源并重建 RTV。视口的场景输出尺寸由 Editor 管理。

源码：[Scene](../Source/MikuEngine/Source/Rendering/Renderer/Scene/Scene.h#L50)、[SceneView](../Source/MikuEngine/Source/Rendering/Renderer/View/SceneView.h#L41)、[Renderer](../Source/MikuEngine/Source/Rendering/Renderer/Renderer.cpp#L237)、[交换链调整尺寸](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12SwapChain.cpp#L168)、[Editor 呈现](../Source/MikuEditor/Source/Framework/Presentation/EditorPresentation.cpp#L85)。

## 13. 用现有 BasePass 串起一整帧

### 13.1 图内数据流

```mermaid
flowchart TB
    V["顶点与材质"] --> P0["PrePass"]
    P0 --> B["BasePass → GBuffer"]
    P0 --> S["SkyPass"]
    B --> L["屏幕光照、阴影与延迟光照"]
    S --> L
    L --> C["角色描边、主体与合成"]
    C --> R["DeferredReflectionsAndSkyLighting"]
    R --> F["ForwardOpaque"]
    V -->|"纯前向视图"| F
    F --> A["编辑器图元、水面、雾与透明物体"]
    A --> H["景深、前景合成与后处理"]
    H --> O["ResolveSceneColor 或 SelectionOutline"]
    O --> D["EditorDisplay"]
    D -->|"开启 UI，采样已有 SRV"| U["ImGui 场景视口和面板"]
    D -->|"关闭 UI"| E["CopyDisplayToSwapChain"]
    U --> BB["SwapChain back buffer"]
    E --> BB
    BB --> P["Present"]

```

`SceneRenderer::Render()` 按视图和可见材质构图。[BasePass](../Source/MikuEngine/Source/Rendering/Renderer/Passes/BasePass.cpp#L12) 输出五张 GBuffer，`SkyPass` 单独写场景色。纯前向视图省略 GBuffer 和延迟光照。[后处理链](../Source/MikuEngine/Source/Rendering/Renderer/Passes/PostProcess/PostProcessing.cpp#L212) 组织屏幕描边、时域抗锯齿、泛光、色调映射和可选的 FXAA。各事件的条件与顺序见[混合渲染管线](Architecture.md#混合渲染管线)。

### 13.2 CPU 的实际执行顺序

1. `MikuEngine::BeginFrame()` 驱动帧槽回收。编辑器更新 World 和呈现目标。
2. `EditorViewport::Draw()` 根据相机、输出目标和视图选项构建 `SceneViewFamily`。
3. `Renderer::ExecuteViewFamily()` 逐个视图创建 `RenderGraph` 和 `SceneRenderer`，并保留帧内使用的资源版本。
4. `SceneRenderer` 设置视图纹理、构建网格绘制列表并向图添加各阶段的 Pass。
5. `Renderer::SubmitGraph()` 调用 `graph.Execute()`，完成依赖检查、剔除、资源分配、参数解析、屏障和命令录制。
6. `SubmitCommandLists()` 绑定 heap 与 Root Signature，翻译命令，查找或创建 PSO，录制原生 Draw，再提交 Direct queue。
7. Graph 析构清理逻辑对象，并归还未导出的池资源；已提交 GPU 工作可以仍在执行。
8. 开启 UI 时，`ImGuiRenderer` 采样 EditorDisplay，在 Direct 队列上绘制视口和面板。无界面时由 `Renderer::CopyDisplayToSwapChain()` 将场景复制到后缓冲。
9. `--capture` 保存场景图像，`--capture-ui` 保存 UI 绘制后的后缓冲。Editor 调用 `PresentSwapChain()` 后，用 `MikuEngine::EndFrame()` 标记本帧的完成值。

### 13.3 每张纹理的状态变化

| 资源 | 进入本次图时 | 图内使用 | 离开图时 | 离开图后的使用 |
| --- | --- | --- | --- | --- |
| SceneColor | 新建时使用描述中的初态，池复用时沿用保存状态 | RenderTarget → ShaderResource | ShaderResource | 归还资源池 |
| SceneDepthStencil | 由视图配置决定深度格式 | 深度预处理、BasePass、后续深度读取 | ShaderResource | 归还资源池 |
| BaseColorMap | ShaderResource | ShaderResource | ShaderResource | 当前材质资源版本继续持有 |
| EditorDisplay | ShaderResource | ResolveSceneColor 或 SelectionOutline 绑定为 RenderTarget | ShaderResource | UI 采样，或图外复制时 CopySrc → ShaderResource |
| Back buffer | 图外取得 | 无 | 无 | UI 合成时 Present → RenderTarget → Present，显示复制时 Present → CopyDst → Present |

视图可根据材质深度和模板需求创建单独的 `SceneDepth`。屏幕空间效果和后处理按需读取深度，具体资源见 `SceneTextures::Initialize()`。

顶点数据在这条渲染路线中是 StructuredBuffer SRV，所以 Builder 声明 `ShaderResource`；它虽然“存的是顶点”，却没有通过传统 IA vertex-buffer 读取方式使用。

### 13.4 一次 Draw 最终变成什么

当前非索引 Draw 的主干可简化为以下伪代码；DescriptorHeap 和 Root Signature 在本次提交开始时设置，Begin/EndRenderPass 包围多个 Draw：

```cpp
// Conceptual sequence; not a standalone compilable snippet.
nativeList->SetDescriptorHeaps(...);
nativeList->SetGraphicsRootSignature(...);
nativeList->Barrier(...);
nativeList->BeginRenderPass(...);

nativeList->RSSetViewports(...);
nativeList->RSSetScissorRects(...);
nativeList->SetPipelineState(cachedOrNewPSO); // when the active PSO changes
nativeList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
nativeList->SetGraphicsRoot32BitConstants(0, 32, constants.data, 0);
nativeList->DrawInstanced(vertexCount, instanceCount, 0, 0);

nativeList->EndRenderPass();
// Further barriers and copies follow before Close and queue submission.
```

这个调用序列解释了各层存在的必要性：Renderer 给出 Section 和材质；Graph 保证访问状态；RHI 命令保存绘制意图；Context 补齐原生状态；Queue 才将工作交给 GPU。

源码：[视图 Pass 顺序](../Source/MikuEngine/Source/Rendering/Renderer/SceneRenderer.cpp#L32)、[Draw 准备](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L708)、[图外复制](../Source/MikuEngine/Source/Rendering/Renderer/Renderer.cpp#L292)、[编辑器调用](../Source/MikuEditor/Source/Editor/EditorApplication.cpp#L469)。

编辑器面板通过 EditorImages 获取可显示的场景图像或缩略图。`ImGuiRenderer.cpp` 负责把句柄适配给 ImGui 的 DX12 后端。初始化时，它从 `D3D12GraphicsInterop` 借用引擎的设备、Direct 队列和可见描述符堆。显示纹理时，互操作层通过 RHI 查询该纹理的默认 SRV 下标，再换算成 ImGui 需要的 GPU 描述符地址。替换的预览纹理保留到最后一次使用它的 UI 提交完成。[ImGui 适配器](../Source/MikuEditor/Source/Framework/Presentation/ImGuiRenderer.cpp#L21) · [DX12 原生互操作](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12GraphicsInterop.cpp#L14)

场景与缩略图由引擎用 `RenderBackendCommandList` 录制并提交。项目资源的扫描、导入和引用查询属于编辑器。扫描 Shader 的包含文件只需要 Shader 工具目录，可在图形设备初始化之前执行。[引擎命令提交](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L935) · [项目资源操作](../Source/MikuEditor/Source/Editor/AssetTools/ProjectContent.cpp#L224)

## 14. 配套模块与当前实现边界

### 14.1 调试、计时和转换辅助

`RenderBackendTextureFormat` 提供引擎格式及格式属性；`Direct3D12RenderBackendUtility` 集中把引擎枚举转换为 DXGI/D3D12 枚举。这样 Renderer 不必处理原生格式和屏障字段，但每种新增 RHI 状态都必须补全对应转换，不能只加一个 enum 值。

`BeginDebugLabel/EndDebugLabel` 在后端落到 PIX 标记，使 GPU 抓帧中的工作能对应回 Pass 名称；`SetObjectName()` 给原生资源命名，帮助把错误信息定位到 SceneColor 等引擎对象。

`RenderBackendGPUProfiler` 的设计是为一个区域写入两个 GPU timestamp，再 resolve 到 readback Buffer，延后由 CPU 计算差值。它测的是 GPU 时间，不能用 CPU 侧 `Draw()` 的耗时代替。

`Renderer::ExecuteViewFamily()` 给 Graph 传入空的区域 profiler。视图级计时另走 [Renderer::SubmitGraph](../Source/MikuEngine/Source/Rendering/Renderer/Renderer.cpp#L265) 中的时间戳查询路径，启用后会按帧槽记录并回读数据。

`RenderBackend::GetNativeDevice()` 保留给已有的原生集成，返回指针的生命周期由后端管理。当前编辑器适配器和 DX12 调试测试使用带有明确类型的 `D3D12GraphicsInterop`。超采样回调是另一处原生扩展，调用方负责遵守其资源状态约定。

源码：[格式描述](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendTextureFormat.h#L8)、[状态转换](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendUtility.h#L793)、[Profiler](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendGPUProfiler.cpp#L19)、[原生扩展回调](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L856)。

### 14.2 当前实现的限制

| 源码事实 | 理解架构时应得出的结论 |
| --- | --- |
| 工厂仅创建 DX12，设备创建仅允许 1 个设备 | API 抽象存在，但当前不是多后端、多 GPU 引擎 |
| 普通提交固定 Direct，Graph 按添加顺序执行 | 队列枚举、DAG、async 字段不等于已实现调度器 |
| 资源池按完成槽回收闲置纹理 | 调整尺寸后，旧纹理可能继续占用显存若干帧 |
| `UploadTexture()`、`DestroySampler()`、`DestroyTimingQueryHeap()` 为空 | 接口声明不能证明对应资源操作完整可用 |
| 分离式 `SetComputePipelineState()`、`SetComputePipelineConstants()`、`Dispatch(x,y,z)` 为空 | 应区分这些占位接口和已录制命令的 `Dispatch(shader, constants, x,y,z)` 重载 |
| Mesh Dispatch 命令编译函数返回成功，但未调用实际派发 | 有命令结构与 PSO 分支仍不足以证明 Mesh Shader 路线可用 |
| DXR 后端已实现加速结构、管线和 [DispatchRays](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12RayTracing.cpp#L364) | 常规视图渲染仍按 `SceneRenderer::Render()` 的 Pass 顺序执行 |
| RHI Handle 以 index 与 deviceMask 共同判断相等，释放后没有代次校验 | 跨帧使用资源时必须保留有效的所有权 |
| Global Barrier 分支为空；普通索引缓冲访问的屏障映射也不完整 | 当前 StructuredBuffer 绘制路线不能证明全部 RHI 同步用法都正确 |
| `D3D12_CHECK` 目前只记录失败日志 | 不能假定失败必然抛出异常、回滚或阻止后续访问 |

这些边界应与封装思路分开判断：设备资源集中管理、命令数据化和图内声明式资源使用有明确作用，但完整工程还需要补齐错误传播、能力检查和生命周期保障。

源码：[空操作接口](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Resources.cpp#L136)、[Compute 占位重载](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendCommandList.cpp#L124)、[Mesh 派发占位](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L801)、[句柄比较](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendHandles.h#L16)、[错误处理](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendUtility.h#L11)。

### 光线追踪 RHI

通过 [RenderBackend](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendInterface.h) 的 `GetRayTracingTier()` 查询设备。默认允许仅支持光栅化的设备启动。如果应用必须使用光追，创建后端时将 `HardwareRayTracing` 加入 `RenderBackendDesc::features` 并设置 `featureCount`，不支持该功能的设备会在初始化时报错。

| 返回值 | 可用功能 |
| --- | --- |
| `Unsupported` | 创建光追对象返回空句柄，获取 TLAS 描述符返回 -1 |
| `Tier1_0` | 构建或更新 BLAS、TLAS，创建光追管线和着色器绑定表，调用 `DispatchRays` |
| `Tier1_1` | 还可在 Shader 内使用 `RayQuery`，以及通过 `DispatchRaysIndirect` 使用 GPU 生成的派发尺寸。更高硬件等级按当前接口支持的上限报告 |

#### 从几何到派发

1. 从 [资源描述](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendTypes.h) 创建底层加速结构（BLAS）。每段几何提供缓冲区、字节偏移、步长和数量。三角形使用 `float3` 位置和可选的 16 位或 32 位索引。程序化图元使用最小、最大坐标组成的包围盒，并在命中组中指定相交着色器。
2. 用 BLAS 句柄和行主序的 3×4 局部到世界变换创建顶层加速结构（TLAS）。实例可指定掩码、实例 ID 和命中组偏移。只有 TLAS 公开 Bindless SRV，将 `GetAccelerationStructureSRVBindlessResourceDescriptorIndex` 的结果交给 `BindAccelerationStructure`，Shader 通过 `ResourceDescriptorHeap` 读取。
3. 在 [命令列表](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendCommandList.h) 的绘制通道外，先录制 BLAS 构建，再录制 TLAS 构建。[D3D12RayTracing.cpp](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12RayTracing.cpp) 查询预构建大小、分配结果和临时缓冲，处理加速结构的读写屏障。调用方负责几何输入、输出 UAV 和间接参数的状态转换。
4. 使用 `lib_6_6` 编译程序库。每个 `CreateShader` 指定一个入口名称与阶段，管线的着色器组通过数组下标引用这些入口。[D3D12RayTracingPipeline.cpp](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12RayTracingPipeline.cpp) 创建状态对象并提取各组标识。全局常量沿用 `b999`。可选记录常量使用 `b0, space1`，其容量以 32 位字为单位。
5. `CreateRayTracingShaderBindingTable` 返回普通缓冲区句柄。表内有且仅有一条光线生成记录，未命中和命中记录按各自的输入次序排列。表只能交给创建它的管线。直接派发传入宽、高、深。间接派发传入处于 `IndirectArgument` 状态的缓冲区与字节偏移，内容为三个 `uint32`。后端在 GPU 上补齐原生派发描述。布局及对齐规则见 [Microsoft DXR 规范](https://microsoft.github.io/DirectX-Specs/d3d/Raytracing.html)。

#### 更新和释放

动态几何与实例在创建时指定 `AllowUpdate`。BLAS 更新保留索引拓扑和图元数量。TLAS 更新保留实例数量，可以传入新的实例数组，命令列表会复制该数组。省略数组时使用目标结构创建时的实例。几何变形后先更新 BLAS，再更新引用它的 TLAS。临时 GPU 缓冲随提交围栏回收。

调用方须在相关命令提交前保持所有句柄有效，并在使用 TLAS 期间保持关联的 BLAS 有效。使用 `DestroyBuffer` 释放绑定表，使用 `DestroyRayTracingPipelineState` 释放管线，使用 `DestroyRayTracingAccelerationStructure` 先释放 TLAS 再释放 BLAS。当前销毁路径等待设备空闲，连续帧应复用对象。

[RayTracingTests.cpp](../Tests/RayTracingTests.cpp) 和 [RayTracing.hlsl](../Tests/Shaders/RayTracing.hlsl) 提供完整用例。按 [README 的验证步骤](../README.md#截图和验证) 运行 `RenderSmokeTests`，测试会把 GPU 的命中结果读回 CPU 逐项核对。

## 15. 给场景添加一个屏幕空间效果

项目内的全屏调色等效果可使用[后处理材质](ShaderBindingDesign.md#后处理材质的执行顺序)。要新增需要独立渲染资源的引擎效果，可沿现有 [ScreenPass](../Source/MikuEngine/Source/Rendering/Renderer/Passes/ScreenPass.cpp) 和后处理流程组织代码。

1. 在 `Shaders/PostProcess/` 编写 HLSL，并在 `Rendering/Shader/BuiltinShaders.inc` 登记所用入口。
2. 在 `Renderer/Passes/PostProcess/` 创建输出纹理，用 `AddScreenPass()` 声明输入与目标。
3. 在 `PostProcessing.cpp` 中把上一个效果的输出传给该 Pass，再把新纹理传到下一阶段。效果关闭时继续使用此前的输入。
4. 由 `ResolveSceneColor` 将最终颜色绘制到视图的显示目标。图编译器依据这些资源关系保留实际参与输出的 Pass。

判断自己是否理解，可以用下面六个问题检查数据流：

| 问题 | 应能直接给出的答案 |
| --- | --- |
| `graph.CreateTexture()` 返回时一定已有显存分配吗？ | 没有；当前先建逻辑节点，Execute 时从池取得实际资源 |
| `BindTextureSRV(17, n)` 为什么没有 D3D12 调用？ | 它只写 CPU 参数；提交翻译时才设置 root constants |
| Shader 为什么不能直接使用 RHI handle index？ | RHI 对象表与 descriptor heap 是不同的索引空间 |
| 两个 Pass 都是 UAV 状态，为什么仍可能要 Barrier？ | 状态相同不消除前后读写的数据依赖 |
| Scene 顶点 Buffer 为什么能跨帧存在？ | Graph 导出的是持久资源租用，下一帧重新导入逻辑身份 |
| 三个 back buffer 为什么不代表三帧并行？ | CPU 可同时使用多少帧槽由 framesInFlight 配置，交换链缓冲数由 DXGI 描述决定，实际重叠还依赖 GPU 进度 |

建议按一条真实调用链阅读源码：`SceneRenderer::Render` → `RenderGraph::AddPass/Execute` → `RenderBackendCommandList::Draw` → `D3D12RenderBackend::SubmitCommandLists` → `PrepareForDraw` → `FindOrCreateGraphicsPipelineState` → `DrawInstanced`。再沿 Registry 反向追踪某个资源，分别确认它的图身份、RHI 身份、descriptor index 和原生资源。
