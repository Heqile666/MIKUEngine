# D3D12Device 的资源复用机制

本文沿着 [RHI 架构文档](RHIArchitecture.md) 中的资源、描述符、PSO 和队列，追踪每类对象的申请与归还。源码链接从本文件所在目录解析。

代码块为便于阅读而简化了错误处理和日志，完整实现以对应链接为准。示例中的编号、容量和 Fence 值用于说明执行顺序。

阅读时先区分对象身份，再追踪申请与归还，最后核对 GPU 完成条件。

| 章节 | 要解决的问题 |
| --- | --- |
| [1. 管理槽位](#slots) | 为什么相同 Handle 或数组下标不代表同一个 GPU 资源？ |
| [2. D3D12MA](#memory) | 资源销毁以后，Heap 中的空间如何重新分配？ |
| [3. RenderGraph 资源池](#resources) | 怎样跳过整个资源创建过程？谁决定资源可以再次借出？ |
| [4. 描述符](#descriptors) | CPU 槽位、Bindless 下标、Shader 访问如何连接？ |
| [5. PSO](#pso) | 缓存键如何组成？命中后省掉哪些调用？ |
| [6. 命令与队列](#commands) | 一批命令的列表和 allocator 何时归池？ |
| [7. 上传池](#uploads) | Upload Buffer 何时能覆盖？两套上传池有什么区别？ |
| [8. 连续两帧](#frames) | 一次完整渲染中，各类复用按什么顺序发生？ |

<a id="identities"></a>

## 先区分同一个 Buffer 的六种身份

假设创建一个用于 Shader 读取的 Buffer A：

| 身份 | 示例 | 保存位置 | 用途 |
| --- | --- | --- | --- |
| RHI Handle 的编号 | `h = 41` | `RenderBackendBufferHandle` | 上层传递资源引用 |
| 设备内部数组下标 | `i = 7` | `handleRepresentations[41] = 7` | 找到 `buffers[7]` |
| C++ 包装对象 | `B_A` | `buffers[7]` | 保存资源、分配、视图等关联信息 |
| 原生资源对象 | `R_A` | `B_A->resource` | 传给 D3D12 的 `ID3D12Resource` |
| CPU 描述符位置 | `C_A` | `B_A->descriptor` 等字段 | 让 CPU 指定“把视图写到哪个槽位” |
| Shader 可见描述符下标 | `j = 23` | `bindlessResourceDescriptorIndexSRV` | Shader 访问 `ResourceDescriptorHeap[23]` |

另外，`allocation` 表示内存分配所有权，`gpuAddress` 是 GPU 虚拟地址，`mappedData` 是 CPU 可访问的映射地址。它们不能互相替代。

`h`、`i`、`j` 来自三个不同的分配器，不要求相等。CPU 描述符 handle 也是不透明位置标识，不能把它当成普通指针去读写描述符字节。

源码：[Buffer 字段](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L163)、[Handle 定义](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendHandles.h#L8)。

<a id="slots"></a>

## 1. 管理槽位：编号返回空闲表，资源重新创建

### 1.1 从上层创建入口进入

[D3D12RenderBackend::CreateBuffer](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Resources.cpp#L6) 的核心代码：

```cpp
RenderBackendBufferHandle handle = handleManager.Allocate<RenderBackendBufferHandle>();
D3D12Device* device = devices[0];
uint32 index = device->CreateD3D12Buffer(desc, data, name);
device->SetRenderBackendHandleRepresentation(handle.GetIndex(), index);
return handle;
```

这里依次取得对外编号、创建设备内部资源、记录二者的映射，最后才把 Handle 返回上层。`devices[0]` 表明这条实际路径使用第一个设备。

[HandleManager::Allocate](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L453) 分配的是整数：

```cpp
uint32 index = 0;
if (!freeIndices.empty()) {
    index = freeIndices.back();
    freeIndices.pop_back();
} else {
    nextIndex++;
    index = nextIndex;
}
HandleType handle = HandleType(index, deviceMask);
return handle;
```

这一步只有 CPU 容器操作，没有 D3D12 调用，也没有显存分配。`back()/pop_back()` 使它按后进先出顺序取出空闲编号。

### 1.2 设备内部取一个数组位置

[AllocateBuffer](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L844)：

```cpp
uint32 bufferIndex = 0;
if (!freeBuffers.empty()) {
    bufferIndex = freeBuffers.back();
    freeBuffers.pop_back();
    buffers[bufferIndex] = new D3D12Buffer();
} else {
    bufferIndex = (uint32)(buffers.size());
    buffers.emplace_back(new D3D12Buffer());
}
return bufferIndex;
```

`freeBuffers` 保存可重新占用的下标，例如 7。即使命中，也会执行 `new D3D12Buffer()`；这里没有保留旧包装对象。

接着 [CreateD3D12Buffer](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L884) 构造资源描述，调用 `allocator->CreateResource3(...)`，创建 `R_A` 和 Allocation。`new D3D12Buffer()` 分配的是 CPU 管理对象，`CreateResource3()` 才进入 GPU 资源创建路线。

### 1.3 使用 Handle 时怎样找到原生资源

[GetBuffer](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L726)：

```cpp
uint32 index = GetRenderBackendHandleRepresentation(handle.GetIndex());
return buffers[index];
```

示例查找顺序是 `Handle(41) -> handleRepresentations[41] -> 7 -> buffers[7] -> R_A`。这只是 CPU 查表；Shader 的 `ResourceDescriptorHeap[23]` 走另一套索引。

### 1.4 销毁时，分别归还什么

[DestroyBuffer](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Resources.cpp#L108)：

```cpp
if (!handle || !numDevices) { return; }
auto* device = devices[0];
if (!device->WaitIdle()) { return; }
device->ReleaseBuffer(device->handleRepresentations.at(handle.GetIndex()));
device->handleRepresentations.erase(handle.GetIndex());
handleManager.Free(handle);
```

[ReleaseBuffer](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Resources.cpp#L454)：

```cpp
auto* buffer = buffers[index];
if (!buffer) { return; }
for (int descriptor : {buffer->bindlessResourceDescriptorIndexCBV,
                       buffer->bindlessResourceDescriptorIndexSRV,
                       buffer->bindlessResourceDescriptorIndexUAV}) {
    if (descriptor >= 0) { freeResourceDescriptorIndices.push_back(descriptor); }
}
for (auto descriptor : buffer->descriptors) {
    resourceDescriptorAllocator.Release(descriptor);
}
buffer->resource.Reset();
buffer->allocation.Reset();
delete buffer;
buffers[index] = nullptr;
freeBuffers.push_back(index);
```

执行顺序与效果：

1. `WaitIdle()` 等待已提交工作完成，使旧 GPU 引用不再使用这些对象。
2. 把 Bindless 下标 23 和各 CPU 描述符位置分别归还各自的空闲表。
3. 两次 `ComPtr::Reset()` 释放本对象持有的原生资源引用和分配引用；内存如何归还见第 2 节。
4. 删除 CPU 包装对象，把数组下标 7 放回 `freeBuffers`。
5. 删除 `41 -> 7` 映射，`handleManager.Free()` 把对外编号 41 放回 `freeIndices`。

内部 `ReleaseBuffer()` 自身不等待；它的调用者负责完成条件。设备退出路径也是先 `WaitIdle()` 再调用它。

### 1.5 再次创建会发生什么

若中间没有其他分配，新资源 B 可以取得同样的 41、7、23，但包装对象、原生资源和 Allocation 会重新创建。编号相同只说明管理位置被再利用。

这样可以控制管理容器的增长，同时允许新的资源具有不同大小和用途；它不能消除 `CreateResource3()` 的成本。

Texture 采用相同的下标策略，销毁时额外归还每个 mip/视图对应的 SRV/UAV/RTV/DSV。源码：[AllocateTexture](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L1257)、[ReleaseTexture](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Resources.cpp#L470)。

当前 Handle 只保存 `index` 与 `deviceMask`，没有代际编号。资源销毁后必须停止使用旧 Handle；`IsValid()` 只检查编号不是无效值，不能证明该编号仍属于原资源。

<a id="memory"></a>

## 2. D3D12MA：原生资源重建，Heap 区间可以保留

### 2.1 `resource` 和 `allocation` 分别管理什么

项目调用 [D3D12MA::Allocator::CreateResource3](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L925)：

```cpp
D3D12_CHECK(allocator->CreateResource3(
    &allocationDesc,
    &resourceDesc,
    initialLayout,
    nullptr,
    0,
    nullptr,
    &buffer->allocation,
    IID_PPV_ARGS(&buffer->resource)));
```

参数对应关系由 [D3D12MA 的真实签名](../ThirdParty/D3D12MemoryAllocator/D3D12MemAlloc.cpp#L9630) 确定：

| 实参 | 含义 |
| --- | --- |
| `allocationDesc` | Heap 类型、分配策略标志、自定义池等内存要求 |
| `resourceDesc` | Buffer/Texture 的尺寸、格式、用途等资源要求 |
| `initialLayout` | 使用 Enhanced Barriers 的初始布局参数 |
| 第一个 `nullptr` | 不提供 optimized clear value |
| `0, nullptr` | `NumCastableFormats` 为 0，不提供可转换格式数组 |
| `&buffer->allocation` | 输出 D3D12MA 分配对象，记录资源属于哪次分配 |
| `IID_PPV_ARGS(&buffer->resource)` | 输出指定 COM 接口的资源引用 |

原调用附近把 `0, nullptr` 注释为创建 Flags 和保护会话，和此函数签名不一致。理解参数应以签名为准。

### 2.2 如何决定放进已有 Heap，还是独立创建

```mermaid
flowchart TD
    A["D3D12MA CreateResource3"] --> B["计算 SizeInBytes 和 Alignment"]
    B --> C["CalcAllocationParams"]
    C --> D["Placed 路径"]
    C --> E["Committed 路径"]
    D --> F{"已有 Heap 能容纳？"}
    F -->|是| G["登记空闲区间的占用"]
    F -->|否| H["CreateHeap1 / CreateHeap"]
    H --> G
    G --> I["CreatePlacedResource2"]
    E --> J["CreateCommittedResource3"]
```

图中两条路径的尝试顺序由策略决定：优先 Committed 时先尝试独立分配；否则先尝试 Placed，允许时再回退到 Committed。

实际调用链：

```text
D3D12MA::Allocator::CreateResource3
  -> AllocatorPimpl::CreateResource
     -> GetResourceAllocationInfo
     -> CalcAllocationParams
     -> BlockVector::CreateResource              [Placed]
        -> Allocate -> AllocatePage
        -> AllocateFromBlock -> CommitAllocationRequest
        -> CreatePlacedResourceWrap
        -> ID3D12Device10::CreatePlacedResource2
     或 AllocateCommittedResource                [Committed]
        -> ID3D12Device10::CreateCommittedResource3
```

`SizeInBytes` 是分配所需容量，`Alignment` 是资源起始偏移必须满足的对齐。例如此版本对默认对齐 Buffer 直接按 64 KiB 向上取整计算分配要求；纹理等路径再使用原生 `GetResourceAllocationInfo2()`。资源逻辑大小与分配占用大小可能不同。[大小与对齐计算](../ThirdParty/D3D12MemoryAllocator/D3D12MemAlloc.cpp#L7639)

项目没有指定 `PreferredBlockSize`，该版本默认值为 64 MiB，但早期 Heap 可按策略创建得更小。大于首选块一半的分配倾向 Committed；小 Buffer 在相应策略启用时也倾向 Committed；项目启用的 `MSAA_TEXTURES_ALWAYS_COMMITTED` 使 MSAA 纹理走独立分配。因此不能将每次资源创建都解释成共享 Heap 子分配。[策略选择](../ThirdParty/D3D12MemoryAllocator/D3D12MemAlloc.cpp#L7407)、[设备初始化配置](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Device.cpp#L502)

### 2.3 已有 Heap 中怎样选空位

[BlockVector::AllocatePage](../ThirdParty/D3D12MemoryAllocator/D3D12MemAlloc.cpp#L8259) 先遍历已有块：

```cpp
for (size_t blockIndex = 0; blockIndex < m_Blocks.size(); ++blockIndex) {
    NormalBlock* const pCurrBlock = m_Blocks[blockIndex];
    HRESULT hr = AllocateFromBlock(
        pCurrBlock, size, alignment, allocDesc.Flags,
        allocDesc.pPrivateData,
        allocDesc.Flags & ALLOCATION_FLAG_STRATEGY_MASK,
        pAllocation);
    if (SUCCEEDED(hr)) {
        return hr;
    }
}
```

`AllocateFromBlock()` 让块的元数据检查是否存在满足容量和对齐的区间。成功后，`CommitAllocationRequest()` 创建 Allocation 管理对象、把该区间记为已占用，并记录它所属的块。[区间申请与登记](../ThirdParty/D3D12MemoryAllocator/D3D12MemAlloc.cpp#L8386)

```cpp
*pAllocation = m_hAllocator->GetAllocationObjectAllocator().Allocate(
    m_hAllocator, size, alignment);
pBlock->m_pMetadata->Alloc(allocRequest, size, *pAllocation);
(*pAllocation)->InitPlaced(allocRequest.allocHandle, pBlock);
```

此时只完成了内存区间登记。随后才把 Heap 和偏移传给 D3D12：

```cpp
hr = m_hAllocator->CreatePlacedResourceWrap(
    (*ppAllocation)->m_Placed.block->GetHeap(),
    (*ppAllocation)->GetOffset(),
    createParams,
    D3D12MA_IID_PPV_ARGS(&res));
```

[CreatePlacedResourceWrap](../ThirdParty/D3D12MemoryAllocator/D3D12MemAlloc.cpp#L6320) 在当前 `CreateResource3` 路线最终调用 `ID3D12Device10::CreatePlacedResource2()`。如果已有 Heap 没有合适区间，会先经 `MemoryBlock::Init()` 调用 `CreateHeap1()`，或在对应旧接口分支使用 `CreateHeap()`。[Heap 创建](../ThirdParty/D3D12MemoryAllocator/D3D12MemAlloc.cpp#L7773)

### 2.4 `ComPtr::Reset()` 怎样走到内存归还

Placed 资源创建后，D3D12MA 把原生引用保存在 Allocation 中，并通过 `QueryInterface()` 给调用者输出另一份引用。[引用建立](../ThirdParty/D3D12MemoryAllocator/D3D12MemAlloc.cpp#L8129)

因此，当前销毁代码中 `buffer->resource.Reset()` 释放外部资源引用；`buffer->allocation.Reset()` 释放分配引用，引用计数归零后进入：

```cpp
void Allocation::ReleaseThis() {
    SAFE_RELEASE(m_Resource);
    switch (m_PackedData.GetType()) {
    case TYPE_COMMITTED:
        m_Allocator->FreeCommittedMemory(this);
        break;
    case TYPE_PLACED:
        m_Allocator->FreePlacedMemory(this);
        break;
    case TYPE_HEAP:
        m_Allocator->FreeHeapMemory(this);
        break;
    }
    FreeName();
    m_Allocator->GetAllocationObjectAllocator().Free(this);
}
```

这是实际的 [Allocation::ReleaseThis](../ThirdParty/D3D12MemoryAllocator/D3D12MemAlloc.cpp#L9333)。`ComPtr::Reset()` 表示释放引用，不天然等同于对象当场消失；是否销毁取决于是否还有其他引用。

Placed 分配继续执行：

```text
FreePlacedMemory
  -> allocation->m_Placed.block->GetBlockVector()
  -> BlockVector::Free(allocation)
  -> pBlock->m_pMetadata->Free(allocation->GetAllocHandle())
  -> TLSF 将区间变为空闲，并尝试合并相邻空闲区间
```

[TLSF::Free](../ThirdParty/D3D12MemoryAllocator/D3D12MemAlloc.cpp#L4897) 会检查前后相邻区间。合并只改变分配元数据的 `offset`、`size` 和链表，不移动仍在使用的其他资源，也不执行 GPU 数据复制。

例如 `[8,12) MiB` 被 A 使用，`[12,16) MiB` 已空闲；释放 A 后可合并成 `[8,16) MiB`，之后满足对齐要求的 6 MiB 资源可以在其中分配。没有合并时，两个独立的 4 MiB 空闲记录不能直接满足一个连续 6 MiB 请求。

整个 Heap 变空后，D3D12MA 可能保留一个空块供后续使用，也可能根据已有空块、预算等条件删除它。[空块保留与释放](../ThirdParty/D3D12MemoryAllocator/D3D12MemAlloc.cpp#L8045)

### 2.5 这一层省掉的工作

在已有 Heap 上创建 B，能省掉新 Heap 的创建，但仍须创建新的 `ID3D12Resource` 和视图。B 不保证获得 A 原来的偏移、GPU 地址或数据。

D3D12MA 的空闲元数据不查询渲染队列 Fence；调用者必须先保证 GPU 不再使用被释放的分配。项目在普通销毁入口通过 `WaitIdle()` 满足这一条件。

<a id="resources"></a>

## 3. RenderGraph 资源池：完整保留资源，按描述再次借出

### 3.1 Graph 资源和池资源是两层对象

`RenderGraphTexture` 是本次图执行中的资源节点，保存该图内的使用关系和状态；`RenderGraphPersistentTexture` 是跨图存在的池对象，保存 RHI Handle、资源描述、租用标志和上次记录的状态。

图节点可以销毁，池对象和它引用的 D3D12 资源继续存在。这是本层能够跨帧复用的前提。[池对象字段](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphResourcePool.h#L8)

```mermaid
flowchart LR
    A["图 1 的纹理节点"] --> P["PersistentTexture<br/>active / state / handle"]
    B["图 2 的纹理节点"] -.->|"归还后再次借出"| P
    P --> H["同一个 RHI Handle"]
    H --> R["同一个 D3D12Texture"]
    R --> M["原生资源 + Allocation"]
    R --> D["已有 SRV / RTV 等视图"]
```

两个图节点的箭头表示先后使用；同一池对象在 `active == true` 时不能同时借给另一个独立资源请求。

### 3.2 什么时候申请真实资源

[RenderGraph::Execute](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraph.cpp#L465) 先执行 `Compile()`，用资源的读写依赖确定需要保留的 Pass 和资源。对仍然有效、未导入且尚无内部资源的纹理，执行下面的分配步骤。

```cpp
RenderGraphPersistentTexture* newTexture =
    resourcePool->AllocateTexture(texture->GetDesc(), texture->GetName());
renderBackend->SetObjectName(newTexture->GetHandle(), newTexture->GetName());
texture->SetInternalTexture(newTexture, newTexture->state);
texture->finalState = RenderBackendResourceState::ShaderResource;
```

注意 `newTexture` 这个变量名不意味着新建；它可能是上一次图留下的池对象。`SetObjectName()` 仍可能更新调试名称，但资源池命中时不再创建资源或视图。

[资源池 AllocateTexture](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphResourcePool.cpp#L97)：

```cpp
for (RenderGraphPersistentTexture* texture : allocatedTextures) {
    const auto cpuFlags = RenderBackendTextureCreateFlags::Dynamic | RenderBackendTextureCreateFlags::Readback;
    if (texture->active || (texture->lastReleaseSlot &&
        (texture->desc.flags & cpuFlags) != RenderBackendTextureCreateFlags::None)) {
        continue;
    }
    if (texture->desc == desc) {
        texture->active = true;
        texture->name = name;
        return texture;
    }
}

RenderBackendTextureHandle textureHandle = backend->CreateTexture(&desc, nullptr, name);
if (!textureHandle) { return nullptr; }
RenderGraphPersistentTexture* persistentTexture =
    new RenderGraphPersistentTexture(name, backend, desc, textureHandle);
persistentTexture->state = desc.initialState;
persistentTexture->active = true;
allocatedTextures.push_back(persistentTexture);
return persistentTexture;
```

命中分支在 `return texture` 处结束，不会执行 `CreateTexture()`，所以第 1、2 节的资源创建流程整体被跳过。

### 3.3 “描述相等”具体比较哪些字段

[Texture 描述比较](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendTypes.h#L742) 比较 `width/height/depth`、`mipLevelCount`、`arrayLayerCount`、`sampleCount`、`type`、`format`、`flags`、`clearValue` 和 `initialState`。

[Buffer 描述比较](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendTypes.h#L258) 比较 `size`、`elementSize`、`elementCount` 和 `flags`。

名称不参与比较。两张同尺寸纹理也可能因格式、用途、清除值或初始状态不同而无法命中。这个策略保守且容易保证资源兼容；代价是某些实际可兼容的请求也不会共享对象。

例如一个图同时需要 T1、T2，两者描述完全相同：申请 T1 后它已 `active=true`，申请 T2 时会跳过 T1，因此需要第二个池对象。当前实现在图执行前统一申请，不能据此推断它已经实现 Pass 生命周期分析和图内瞬时显存别名。

### 3.4 归还租用与再次借出

`ReleaseTexture()` 记录 `lastReleaseSlot` 和 `lastReleaseFrame`。`ReleaseBuffer()` 为 CPU 可访问的缓冲记录 `reusableAfterSlot`。两者都清除 `active` 标记。GPU 专用的 SceneColor 和深度纹理可依赖 Direct 队列顺序和屏障继续复用。对于 Dynamic 或 Readback 纹理以及 CPU 可访问的缓冲，`BeginFrame(slot)` 在对应帧槽完成后解除复用限制。见 [纹理归还](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphResourcePool.cpp#L167) 和 [缓冲归还](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphResourcePool.cpp#L182)。

[RenderGraph::Clear](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraph.cpp#L426) 对自己创建且仍持有的资源进行归还：

```cpp
for (auto& texture : textures) {
    if (!texture->IsImported() && texture->internalTexture) {
        resourcePool->ReleaseTexture(texture->internalTexture);
    }
    std::destroy_at(texture);
}
```

`Renderer::ExecuteViewFamily()` 为每个视图构建图，`SubmitGraph()` 录制并提交命令。局部 Graph 析构时执行 `Clear()`，GPU 可能仍在执行已提交的命令。`active=false` 表示租用结束，CPU 仍须等待对应帧槽完成才能覆盖正在使用的数据。

资源池每帧检查闲置纹理。纹理归还后，只有释放槽已完成且闲置帧数超过槽位总数时，`BeginFrame()` 才调用 `DestroyCompletedTexture()` 释放底层对象。`RetireTexture()` 登记的外部纹理则随帧槽延后销毁。退出时还会释放池里剩余的对象。见 [帧槽回收](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphResourcePool.cpp#L51) 和 [资源池析构](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphResourcePool.cpp#L18)。

### 3.5 资源状态为什么也必须保留

图执行结束前，代码录制必要的结束 Barrier，然后保存：

```cpp
if (texture->live) { texture->internalTexture->state = texture->intermediateState; }
if (buffer->live) { buffer->internalBuffer->state = buffer->intermediateState; }
```

下一次借出时，`SetInternalTexture(newTexture, newTexture->state)` 把这个状态作为下一次图的起点。例如上次结束于 ShaderResource，下次作为颜色附件写入，就需要从 ShaderResource 转到 RenderTarget。资源被重新命名或借出不会自动重置 GPU 状态。[结束状态记录](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraph.cpp#L678)

这些字段记录的是已录制命令建立的状态约定，不是通过 GPU 查询得到的实时状态。Barrier 解决 GPU 访问顺序、可见性和布局问题，Fence 解决 CPU 判断某批 GPU 工作是否完成的问题。

### 3.6 导出历史资源为什么不会立即归还

[导出处理](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraph.cpp#L681)：

```cpp
if (*textureToExport.target != nullptr) {
    resourcePool->ReleaseTexture(*textureToExport.target);
}
*textureToExport.target = textureToExport.source->internalTexture;
textureToExport.source->internalTexture = nullptr;
```

`target` 指向外部保存历史资源的变量。先释放该变量原先持有的池资源，再把新池资源交给它；把源节点的 `internalTexture` 置空，使后续 `Clear()` 跳过新导出的资源。新池资源仍保持 `active=true`。

下一帧导入这个历史资源只是在图内引用它，不改变它仍被外部租用的事实。`BeginFrame(slot)` 保留所有仍被外部持有的租用，避免历史内容在消费者使用前被其他请求覆盖。

<a id="descriptors"></a>

## 4. 描述符：先在 CPU 侧写视图，再让 Shader 按下标读取

### 4.1 CPU 描述符池按类型分开

[设备初始化](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Device.cpp#L373) 指定每次扩容的槽位数：

```cpp
resourceDescriptorAllocator.Init(this, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 8192);
samplerDescriptorAllocator.Init(this, D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, 256);
rtvDescriptorAllocator.Init(this, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1024);
dsvDescriptorAllocator.Init(this, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 128);
```

分开是因为 D3D12 Descriptor Heap 的类型固定，RTV、DSV、Sampler 不能作为同一种槽位混用。这里全部使用 `D3D12_DESCRIPTOR_HEAP_FLAG_NONE`，即非 Shader 可见 Heap。

[AllocateBlock](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L527) 创建一整块 Heap，然后拆成可分配的位置：

```cpp
descriptorHeaps.emplace_back();
D3D12_CHECK(device->GetID3D12Device()->CreateDescriptorHeap(
    &desc, IID_PPV_ARGS(&descriptorHeaps.back())));
D3D12_CPU_DESCRIPTOR_HANDLE heapStart =
    descriptorHeaps.back()->GetCPUDescriptorHandleForHeapStart();
for (UINT descriptorIndex = 0; descriptorIndex < desc.NumDescriptors; descriptorIndex++) {
    D3D12_CPU_DESCRIPTOR_HANDLE descriptorHandle = heapStart;
    descriptorHandle.ptr += descriptorIndex * descriptorHandleIncrementSize;
    freeList.push_back(descriptorHandle);
}
```

`descriptorHandleIncrementSize` 来自 `GetDescriptorHandleIncrementSize(type)`，不能硬编码。地址计算只在当前 Heap 内定位槽位；不要将它解释为资源数据的地址。

[Allocate/Release](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L541) 的核心分别是：

```cpp
// Allocate
if (freeList.empty()) {
    AllocateBlock();
}
D3D12_CPU_DESCRIPTOR_HANDLE handle = freeList.back();
freeList.pop_back();
return handle;
```

```cpp
// Release
freeList.push_back(index);
```

只有空闲表耗尽才创建新 Heap。归还一个槽位不销毁 Heap，也不清除槽位里的旧描述；下一次分配后由视图创建 API 覆盖它。

### 4.2 创建 SRV 的完整数据流

[Buffer SRV 创建](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L1060)：

```cpp
buffer->descriptor = resourceDescriptorAllocator.Allocate();
buffer->descriptors.push_back(buffer->descriptor);
device->CreateShaderResourceView(
    buffer->GetID3D12Resource(), &srvDesc, buffer->descriptor);

buffer->bindlessResourceDescriptorIndexSRV = AllocateResourceDescriptorIndex();
if (buffer->bindlessResourceDescriptorIndexSRV >= 0) {
    // ... capacity assertion
    D3D12_CPU_DESCRIPTOR_HANDLE rangeStart = resourceDescriptorHeap->cpuDescriptorHandle;
    rangeStart.ptr += buffer->bindlessResourceDescriptorIndexSRV *
        device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    device->CopyDescriptorsSimple(
        1, rangeStart, buffer->descriptor, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
}
```

逐步对应示例：

1. CPU 池给出 `C_A`，它是一处可以写入 SRV 的位置。
2. `CreateShaderResourceView(R_A, &srvDesc, C_A)` 描述如何读取 A，例如结构化元素的数量和步长。它不创建另一份 Buffer 数据。
3. `AllocateResourceDescriptorIndex()` 从 `freeResourceDescriptorIndices` 取出 23；空表返回 `-1`。
4. 用 Shader 可见 Heap 的 CPU 起点加 `23 * increment` 定位目标槽位。
5. `CopyDescriptorsSimple()` 在 CPU 调用阶段复制描述符记录。它不录制 `CopyBufferRegion()`，也不复制 Buffer 内容。

`descriptor` 只保留最近写入的一个 CPU handle；一个 Buffer 可同时有 CBV/SRV/UAV，所以 `descriptors` 保存全部槽位，保证销毁时逐一归还。

```mermaid
flowchart LR
    R["资源 A 的数据"] -->|"由视图描述访问方式"| C["CPU Heap 的 SRV"]
    C -->|"CopyDescriptorsSimple"| H["Shader 可见 Heap<br/>槽位 23"]
    I["Root constants<br/>vertexBufferIndex = 23"] --> S["Shader 执行"]
    H --> S
    S -->|"根据描述符访问"| R
```

### 4.3 下标 23 如何真正传到 Shader

Shader 可见资源 Heap 在设备初始化时创建，当前代码请求 1,000,000 个槽位，并用整数空闲表管理可用下标；Sampler Heap 请求 2048 个槽位。[全局 Heap 创建](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Device.cpp#L384)

每次原生命令录制开始时，后端调用：

```cpp
graphicsCommandList6->SetDescriptorHeaps(_countof(descriptorHeaps), descriptorHeaps);
commandList->GetID3D12GraphicsCommandList6()->SetGraphicsRootSignature(
    device->GetID3D12RootSignature());
```

Root Signature 带有 `CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED` 标志，使 SM 6.6 Shader 可以直接索引当前绑定的资源 Heap。[绑定代码](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L961)、[Root Signature 标志](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Device.cpp#L437)

网格渲染在 [DrawData](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/MeshViewData.cpp) 中登记顶点缓冲，在 [AppendShaderParameters](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ShaderArguments.cpp) 中按材质参数偏移登记纹理。图执行时，[ResolveParameterBuffers](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraph.cpp#L192) 将图资源解析成真实描述符下标，再上传记录。

[Renderer](../Source/MikuEngine/Source/Rendering/Renderer/Mesh/MeshDrawCommand.cpp#L16) 调用 [ShaderArguments::Resolve](../Source/MikuEngine/Source/Rendering/Renderer/Resources/ShaderArguments.cpp#L43) 填写 `ShaderRoot`。这九个 DWORD 指定视图、Pass、绘制记录、材质参数缓冲以及各自的下标或偏移。后端在 `PrepareForDraw()` 中调用 `SetGraphicsRoot32BitConstants()`。见 [Root constants 录制](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L738)。

Renderer 将 [ShaderRoot](../Source/MikuEngine/Shaders/Shared/ShaderRoot.h) 放入根常量。DWORD 4、5 指定绘制缓冲的 SRV 和元素下标。`DrawData` 保存顶点缓冲的 SRV 下标。DWORD 6、7 定位材质参数缓冲和像素阶段使用的字节偏移。DWORD 8 保存顶点修改程序所需的参数块起点。下面的 `draw` 由 [GetDrawData](../Source/MikuEngine/Shaders/MeshSurface.hlsli) 读取。

```hlsl
StructuredBuffer<Vertex> vertices = ResourceDescriptorHeap[draw.vertexBufferIndex];
Vertex vertex = vertices[draw.firstVertex + vertexID];
```

```hlsl
StructuredBuffer<DrawData> records = ResourceDescriptorHeap[bindings.drawBuffer];
DrawData draw = records[bindings.drawIndex];
// Example layout with BaseColorMap as its first parameter.
Texture2D<float4> albedo = ResourceDescriptorHeap[LoadSurfaceWord(0u)];
float4 color = albedo.Sample(linearWrap, input.uv) * draw.baseColorFactor;
```

示例材质的第一个参数为 `BaseColorMap`，所以字节偏移为 0。实际偏移由编译器根据参数声明计算。当 `LoadSurfaceWord(0u)` 为 23 时，GPU 读取当前可见堆的第 23 号资源描述符。CPU 维护的 `freeList`、`buffers` 和 `handleRepresentations` 仅用于管理对象。见 [绘制记录](../Source/MikuEngine/Shaders/MeshSurface.hlsli#L8) 和 [材质参数读取函数](../Source/MikuEngine/Shaders/MeshSurface.hlsli)。

此场景 Shader 的 `linearWrap` 是 `s103` 静态采样器；不能从资源使用 Bindless 推导出这一次采样也使用了动态 Sampler 下标。

### 4.4 下标归还与再次使用

```text
A 存活：槽位 23 描述 A，使用 A 的 Draw 传入 23
DestroyBuffer(A)：WaitIdle -> 将 23 放回空闲表
CreateBuffer(B)：取得 23 -> 写入 B 的 CPU SRV -> 复制到 Shader 可见槽位 23
B 存活：后续 Draw 传入 23 时访问 B
```

已经录制的命令中保存下标，并不等于保存了一份 Shader 可见描述符内容。若 GPU 执行旧 Draw 时槽位 23 已被覆盖，它可能访问新资源。因此必须让旧 GPU 使用结束，且 CPU 不再提交仍引用旧资源的命令，才能重新分配该槽位。

CPU-only 的 SRV 源槽位和 Shader 可见目标槽位具有不同的 API 生命周期要求；本项目统一保留源槽位到资源销毁，采用更简单的资源所有权管理。RTV/DSV 留在各自 CPU Heap 中，经相应渲染 API 使用，不复制到 CBV/SRV/UAV Bindless Heap。

当前 Bindless 整数空闲表耗尽时直接返回 `-1`，没有自动迁移或扩容。`DestroySampler()` 仍为空，因此不能认为 `freeSamplers` 和 Sampler 描述符已经具备 Buffer/Texture 那样的归还闭环。[Sampler 销毁入口](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Resources.cpp#L394)

<a id="pso"></a>

## 5. PSO：根据管线配置找到已有对象

### 5.1 从 Draw 进入缓存

```text
RHI Draw 命令包
  -> CompileRenderBackendCommand(RenderBackendCommandDraw)
  -> PrepareForDraw
  -> FindOrCreateGraphicsPipelineState
  -> 命中缓存：返回原 PSO
     未命中：CreateGraphicsPipelineState / CreatePipelineState
  -> 必要时 SetPipelineState
  -> DrawInstanced / DrawIndexedInstanced
```

`FindOrCreate` 发生在 CPU 翻译 RHI 命令、录制原生命令列表的过程中。PSO 尚未创建时，这一 CPU 路径需要承担创建成本；调用 `DrawIndexedInstanced()` 只是录制绘制命令，GPU 真正执行发生在提交以后。[Draw 翻译](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L749)

### 5.2 Graphics PSO 的 key 怎样组成

[FindOrCreateGraphicsPipelineState](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L2178) 先把引擎状态转换成 D3D12 状态：

```cpp
D3D12GraphicsPipelineStateDesc pipelineStateDesc = {};
InitD3D12RasterizerDesc(pipelineState.rasterizationState, pipelineStateDesc.rasterizerState);
InitD3D12DepthStencilDesc(pipelineState.depthStencilState, pipelineStateDesc.depthStencilState);
InitD3D12BlendDesc(pipelineState.colorBlendState, renderPass->numRenderTargets,
                 pipelineStateDesc.blendState);

uint64 pipelineStateDescHash = CRC32(&pipelineStateDesc, sizeof(pipelineStateDesc));
uint32 renderPassHash = CRC32(renderPass, sizeof(D3D12RenderPass));
```

然后把各阶段 Shader 的哈希、拓扑、状态哈希组合起来：

```cpp
uint32 vertexShaderHash = vertexShader ? vertexShader->hash : 0;
uint32 pixelShaderHash = pixelShader ? pixelShader->hash : 0;
uint32 amplificationShaderHash = amplificationShader ? amplificationShader->hash : 0;
uint32 meshShaderHash = meshShader ? meshShader->hash : 0;

uint64 values[] = {
    uint64(vertexShaderHash), uint64(pixelShaderHash),
    uint64(amplificationShaderHash), uint64(meshShaderHash),
    uint64(topology), pipelineStateDescHash
};
uint32 psoHash = CRC32(values, ArraySize(values) * sizeof(UINT64));
uint64 pipelineStateHash = (uint64(psoHash) << 32) | uint64(renderPassHash);

if (graphicsPipelineStateMap.find(pipelineStateHash) != graphicsPipelineStateMap.end()) {
    return graphicsPipelineStateMap[pipelineStateHash];
}
```

这里的 `D3D12RenderPass` 只保存是否有深度、颜色目标数量、颜色格式数组和深度格式，不保存具体纹理 Handle。因此将颜色目标换成另一张同格式纹理，并不会仅因纹理身份变化而要求新 PSO。

| 数据变化 | 是否进入当前 Graphics PSO key | 原因 |
| --- | --- | --- |
| Shader 字节码 | 是 | 各 Shader 的 `hash` 来自其字节码 CRC32 |
| 混合、深度、模板、光栅化状态 | 是 | 参与转换后的状态结构哈希 |
| 图元拓扑 | 是 | `values` 明确包含 `topology` |
| 颜色目标数量、颜色/深度格式 | 是 | 参与 `renderPassHash` |
| 矩阵、纹理下标、Buffer 下标 | 否 | 每次 Draw 的资源与常量数据 |
| RenderTarget 的具体对象、分辨率 | 否 | 本结构不保存资源身份和尺寸 |
| Root Signature | 未单独进入 key | 设备当前统一使用同一个 Root Signature |

当前创建路径将采样数固定为 1、输入布局设为空；当前 Shader 直接从 Bindless StructuredBuffer 取顶点。将来允许这些配置变化时，必须同步考虑 PSO 描述与 key，不能只扩展上层参数。[Shader 哈希](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L2075)、[RenderPass key 字段](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L287)

### 5.3 缓存未命中才进入原生创建

常规 VS/PS 分支构造 `D3D12_GRAPHICS_PIPELINE_STATE_DESC`，填入 Root Signature、Shader bytecode、固定功能状态与输出格式，再调用 [D3D12PipelineCache::CreateGraphicsPipeline](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12PipelineCache.cpp#L100)。启用磁盘缓存时，它将匹配的 `.pso` 数据传给 `CachedPSO`。驱动拒绝缓存时会清空该字段并重试，成功后保存新的缓存数据。

```cpp
const HRESULT result = pipelineCache.CreateGraphicsPipeline(
    *device.Get(), graphicsPipelineStateDesc, newGraphicsPipelineState->stateObject);
if (FAILED(result)) {
    delete newGraphicsPipelineState;
    return nullptr;
}
graphicsPipelineStateMap.emplace(pipelineStateHash, newGraphicsPipelineState);
```

Mesh Shader 分支使用 pipeline state stream，最终调用 `ID3D12Device2::CreatePipelineState()`。两条分支都将最终对象存入同一个 Graphics Map。[原生创建](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L2303)

Compute PSO 的逻辑更短：`pipelineStateHash = shader->hash`，查 `computePipelineStateMap`，未命中才调用 `CreateComputePipelineState()`。它比较的是字节码哈希，并不比较 Shader 对象指针。[Compute PSO](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L2151)

这些 API 将一组 Shader 和状态交给驱动建立可执行的管线对象。缓存命中省掉重复创建及其可能涉及的驱动验证、编译和组合工作；项目源码不能证明某个驱动每一步具体采用了什么内部算法。

### 5.4 对象缓存和绑定缓存分别省什么

[PrepareForDraw](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L708) 在取得 PSO 后还做一次指针比较：

```cpp
if (pipelineState->GetID3D12PipelineState() != activeGraphicsPipeline) {
    // ... local rootSignature pointer
    commandList->GetID3D12GraphicsCommandList6()->SetPipelineState(
        pipelineState->GetID3D12PipelineState());
    D3D_PRIMITIVE_TOPOLOGY primitiveTopology = ConvertToD3D12PrimitiveTopology(topology);
    commandList->GetID3D12GraphicsCommandList6()->IASetPrimitiveTopology(primitiveTopology);
    activeGraphicsPipeline = pipelineState->GetID3D12PipelineState();
}
```

假设 Draw 1、Draw 2 使用相同管线，只是纹理下标不同：Draw 1 创建或命中 PSO 并绑定；Draw 2 命中同一对象，若同一 context 中它仍为 active，就省掉重复的 `SetPipelineState()`。新的命令录制 context 仍需建立自己的绑定状态。

PSO 使用期间不修改，因而可以被多个已录制 Draw 共享，不需要 `active` 租用标记，也没有“Draw 完了放回空闲表”这一步。

### 5.5 缓存何时结束

`D3D12Device::Exit()` 等待 GPU 完成后删除 Graphics 和 Compute Map 中的 PSO 包装对象，成员 `ComPtr` 随之释放原生对象。进程内的对象缓存与磁盘缓存分别管理，磁盘中可保留常规图形管线的驱动缓存数据。见 [设备退出](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Device.cpp#L532)。

当前 Map 只比较哈希 key，没有命中后的完整描述比较。CRC32 存在碰撞可能，因此当前实现不能提供“不同配置绝不会错误命中”的保证；理解缓存原理时必须把这种实现限制与理想的配置相等判断区分开。

<a id="commands"></a>

## 6. 队列与命令对象：录制接口和命令存储分别复用

### 6.1 先区分四个对象

| 对象 | 保存什么 | 生命周期 |
| --- | --- | --- |
| `RenderBackendCommandList` | 引擎自己的 CPU 命令包 | 本次图录制与提交期间 |
| `D3D12CommandList` | 原生命令录制接口及其多个版本接口 | 提交后由批次持有，Fence 完成后回到命令列表池 |
| `D3D12CommandAllocator` | 原生命令录制所需的存储 | 提交后保持在 pending workload，完成后回池 |
| `D3D12CommandQueue` | 原生提交队列、递增 Fence 进度 | 设备初始化后持续存在 |

原生列表包装里保存 `ID3D12GraphicsCommandList4/6/7` 等接口。这些通过 `QueryInterface()` 获取，不表示创建了多个独立的 GPU 工作批次。

### 6.2 队列和它自己的 Fence 在初始化时创建

[Direct 队列创建](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Device.cpp#L243) 的关键调用：

```cpp
D3D12_CHECK(device->CreateCommandQueue(
    &commandQueueDesc, IID_PPV_ARGS(&commandQueue->queue)));
// ... SetName
D3D12_CHECK(device->CreateFence(
    0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&commandQueue->fence)));
// ... SetName
commandQueue->lastSignaledValue = 0;
commandQueues[(uint32)queueType] = commandQueue;
```

Compute、Copy 队列也初始化，但当前普通 `SubmitCommandLists()` 与初始化上传均选 Direct 队列。创建了三类队列不代表渲染工作已经并行分配到三类队列。

队列不按 Draw 借出和归还。复用它的含义是持续向同一个原生队列追加工作，而无需反复 `CreateCommandQueue()`。

### 6.3 借出一个可用 CommandAllocator

[AllocateCommandAllocator](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L765)：

```cpp
D3D12CommandAllocator* commandAllocator = nullptr;
auto& commandAllocatorPool = commandAllocators[(uint32)queueType];
if (commandAllocatorPool.empty()) {
    commandAllocator = new D3D12CommandAllocator();
    D3D12_CHECK(device->CreateCommandAllocator(
        GetD3D12CommandListType(queueType), IID_PPV_ARGS(&commandAllocator->allocator)));
    commandAllocator->queueType = queueType;
} else {
    commandAllocator = commandAllocatorPool.back();
    commandAllocatorPool.pop_back();
}
// ... assertion
return commandAllocator;
```

池按队列类型分开，因为分配器类型必须匹配命令列表类型。池里只存放已经安全 Reset 的分配器；仍被 GPU 使用的对象由 `workloads` 保存，不在这个空闲 vector 中。

### 6.4 借出命令列表，用分配器开始录制

空池时调用 `CreateCommandList(..., commandAllocator, ...)`。命中 [列表池](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L807) 时执行：

```cpp
commandList = commandListPool.back();
commandListPool.pop_back();
commandList->GetID3D12GraphicsCommandList()->Reset(
    commandAllocator->GetID3D12CommandAllocator(), nullptr);
```

`CommandList::Reset(A, nullptr)` 让列表回到录制状态，并选择 A 为新命令提供存储；第二个参数为空，表示此时未指定初始 PSO，后面 Draw 会设置。

它不会替代 `CommandAllocator::Reset()`。前者重新开始一次录制，后者允许回收 allocator 内以前录制内容占用的存储。

### 6.5 从 RHI 命令到一次队列提交

`SubmitCommandLists()` 借出一对原生对象，依次翻译传入的 RHI 命令，把 Draw、Copy、Barrier 录制到同一个命令列表。列表关闭成功后，后端先在待完成队列登记这对对象，再 Execute 并追加队列 Signal。即使 Signal 报错，已提交的对象仍由设备持有到清理。[提交实现](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L935)

```cpp
auto* nativeList = work.commandList->GetID3D12CommandList();
auto* queue = device.GetCommandQueue(D3D12CommandQueueType::Direct);
device.workloads.push_back(std::move(work));
queue->GetID3D12CommandQueue()->ExecuteCommandLists(1, &nativeList);
device.workloads.back().completionFenceValue = queue->SignalFence();
```

### 6.6 原生命令对象由哪个完成值保护

队列 Signal 的值单调递增。假设本次提交得到 42，`ExecuteCommandLists()` 返回表示 CPU 已提交，`GetCompletedValue() >= 42` 才表示 GPU 到达该批末尾。`Tick()` 查询一次 Direct 队列进度，按提交顺序取出已完成批次，将列表归池并 Reset、归还 allocator。其余批次继续持有自己的对象。[SignalFence](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L991)、[完成后归池](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L1020)

D3D12 允许在 GPU 仍执行旧工作时，用另一可用的 allocator 调用 CommandList 的 Reset。本后端选择把录制的一对对象一起保留到提交完成。CPU 可用池中的另一对准备下一批；池为空就创建新对象。allocator 中的存储始终在 GPU 完成后重置。[CommandList Reset](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12graphicscommandlist-reset)、[CommandAllocator Reset](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12commandallocator-reset)

### 6.7 一帧包含多个提交时如何标记

`Renderer::SubmitGraph()` 提交场景图，后端为这批工作记录完成值。开启 UI 时，下一个批次在后缓冲绘制面板，并通过共享堆中的 SRV 采样场景。无界面时，由 `CopyDisplayToSwapChain()` 提交显示复制。Editor 可输出纯场景图像或合成后的界面截图。调用 `PresentSwapChain()` 后，再调用 `EndFrame()`，在同一 Direct 队列追加属于帧槽的 Signal。它保护整帧的 CPU 帧资源；设备按各批值回收命令对象，可以更早回收已经完成的批次。DXGI 的 Present 排在创建交换链使用的图形队列上，后端在 Present 末尾直接返回结果。[编辑器帧尾](../Source/MikuEditor/Source/Editor/EditorApplication.cpp#L469)、[帧完成值](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackend.cpp#L340)、[DXGI 交换链](https://learn.microsoft.com/en-us/windows/win32/direct3d12/swap-chains)

```mermaid
sequenceDiagram
    participant C as CPU
    participant P as 命令对象池
    participant Q as Direct队列
    C->>P: 借用列表 L 和 allocator A
    C->>Q: Execute，然后 Signal 42
    Note over C: 批次持有 L、A 和完成值 42
    C->>Q: 合成界面或复制场景，然后 Present
    C->>Q: EndFrame 追加帧尾信号
    C->>Q: Tick 查询进度
    Q-->>C: 批次 42 已完成
    C->>P: 归还 L，Reset 并归还 A
```

### 6.8 何时只等一个值，何时等待设备

重用帧槽前，调度器先比较它上次的帧尾值。首次使用的槽值为 0。已经完成的槽立即可用，仍在途的槽只等待自己的目标值。DX12 的 `SetEventOnCompletion(value, nullptr)` 阻塞调用线程直至该值达到，设备移除也会唤醒等待，后端检查该错误。[帧槽检查](../Source/MikuEngine/Source/Rendering/Renderer/FrameScheduler.cpp#L12)、[等待实现](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L1009)、[原生等待语义](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/nf-d3d12-id3d12fence-seteventoncompletion)

`WaitIdle()` 用于同步初始化上传、截图读回、resize 以及资源释放。它为每个已创建的队列追加 Signal，分别等待各队列自己的 Fence。日常帧槽回收仅检查 Direct 队列的值。[设备等待](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Device.cpp#L515)

<a id="uploads"></a>

## 7. 上传池：CPU 写入可映射内存，GPU 读取后才允许覆盖

### 7.1 项目实际有两套上传复用

| 路线 | 入口 | 复用条件 | GPU 提交 | 归还条件 |
| --- | --- | --- | --- | --- |
| 后端初始化上传 | `CreateD3D12Buffer/Texture(desc, data)` | Upload Buffer 容量 `>=` 请求大小 | 单独提交 Direct 队列 | `WaitIdle()` 返回 |
| RenderGraph 上传 | `ExecuteBufferUploadJobs()` | 当前槽的可用 Buffer 容量与请求所属的容量级别相同 | 随图的 RHI 命令提交 | 帧槽的完成值达到后执行 `BeginFrame(slot)` |

两者都保留 Upload Buffer 对象，后续上传直接改写其中的数据。大小匹配只是容量条件，GPU 已读完旧数据才是覆盖条件。

### 7.2 `CopyWorkload` 保存一整套上传工具

[定义](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L606)：

```cpp
struct CopyWorkload {
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocator;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList7> commandList7;
    Microsoft::WRL::ComPtr<ID3D12Fence> fence;
    D3D12Buffer* uploadBuffer;
};
std::vector<CopyWorkload> copyWorkLoadFreeList;
```

`uploadBuffer` 指向设备 `buffers` 数组管理的 Buffer；其原生资源和 Allocation 的所有权仍由 Buffer 包装管理。`ComPtr` 移动或复制只转移、增加对象引用，不复制 GPU Buffer 内容。

### 7.3 先找容量够用的空闲项

[AllocateCopyWorkload](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L2099) 的命中分支：

```cpp
CopyWorkload workload;
for (uint32 i = 0; i < copyWorkLoadFreeList.size(); i++) {
    if ((copyWorkLoadFreeList[i].uploadBuffer != nullptr) &&
        (copyWorkLoadFreeList[i].uploadBuffer->size >= bufferSize)) {
        D3D12_CHECK(copyWorkLoadFreeList[i].fence->Signal(0));
        workload = std::move(copyWorkLoadFreeList[i]);
        std::swap(copyWorkLoadFreeList[i], copyWorkLoadFreeList.back());
        copyWorkLoadFreeList.pop_back();
        return workload;
    }
}
```

它按 vector 顺序选择第一个容量够用的对象，不是最小容量匹配。末尾交换加 `pop_back()` 避免删除中间元素时搬移后续所有元素，但会改变空闲表的顺序。

假设空闲项的 Upload Buffer 为 8 MiB，新请求为 3 MiB：直接借出这套对象，只使用前 3 MiB；剩余 5 MiB 保留，下次仍可服务较大请求。如果所有空闲项都小于请求，则创建新的一套：

```cpp
D3D12_CHECK(device->CreateCommandAllocator(
    D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&workload.commandAllocator)));
D3D12_CHECK(device->CreateCommandList(
    0, D3D12_COMMAND_LIST_TYPE_DIRECT, workload.commandAllocator.Get(),
    nullptr, IID_PPV_ARGS(&workload.commandList)));
D3D12_CHECK(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&workload.fence)));
D3D12_CHECK(workload.commandList->QueryInterface(IID_PPV_ARGS(&workload.commandList7)));
D3D12_CHECK(workload.commandList->Close());

RenderBackendBufferDescription uploadBufferDesc =
    RenderBackendBufferDescription::CreateUpload(bufferSize);
uint32 uploadBufferIndex = CreateD3D12Buffer(&uploadBufferDesc, nullptr, "CopyWorkload_UploadBuffer");
workload.uploadBuffer = buffers[uploadBufferIndex];
```

创建后的列表先 `Close()`，是为了让后续统一通过 `Reset()` 进入录制状态。内部创建 Upload Buffer 时 `data == nullptr`，所以不会再次递归申请上传任务。

### 7.4 CPU 写入与 GPU 复制是两个动作

创建 Upload Buffer 时，`GetD3D12HeapType(flags)` 选择 UPLOAD Heap，后端执行：

```cpp
D3D12_RANGE readRange = { 0,0 };
D3D12_CHECK(buffer->resource->Map(0, &readRange, &buffer->mappedData));
```

`Map()` 返回 CPU 可访问的地址，`{0,0}` 表示 CPU 不打算读取任何字节，是访问范围提示，不是 CPU/GPU 同步操作。项目保存 `mappedData`，后续初始化上传直接写这块映射内存。[映射路径](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L956)

目标是 DEFAULT Buffer 时，[初始化上传](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L981) 依次执行：

```cpp
CopyWorkload copyWorkload = AllocateCopyWorkload(buffer->size);
memcpy(copyWorkload.uploadBuffer->mappedData, data, buffer->size);
copyWorkload.commandList->Reset(copyWorkload.commandAllocator.Get(), nullptr);
// ... record the destination buffer barrier to COPY_DEST
copyWorkload.commandList->CopyBufferRegion(
    buffer->GetID3D12Resource(), 0,
    copyWorkload.uploadBuffer->GetID3D12Resource(), 0,
    buffer->size);
SubmitCopyWorkload(copyWorkload);
```

`memcpy()` 完成时只保证 CPU 已把字节写到 Upload Buffer；目标 DEFAULT Buffer 仍需 GPU 执行复制。`CopyBufferRegion()` 调用时也只是录制命令；必须提交且执行完成，目标资源才拥有上传结果。

```mermaid
sequenceDiagram
    participant C as CPU
    participant U as Upload Buffer
    participant Q as DirectQueue
    participant R as 目标 DEFAULT 资源
    C->>U: memcpy 新数据
    Note over C: 录制 Barrier 和 Copy，随后 Close
    C->>Q: ExecuteCommandLists
    Q->>U: GPU 读取上传数据
    Q->>R: GPU 写入目标资源
    C->>Q: WaitIdle 等待完成
    Q-->>C: 等待返回
    Note over C,U: 此后可以覆盖 Upload Buffer
```

### 7.5 回池的安全依据是 `WaitIdle()`

[SubmitCopyWorkload](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L2138)：

```cpp
if (FAILED(workload.commandList->Close())) { return false; }
ID3D12CommandList* commandlists[] = { workload.commandList.Get() };
GetCommandQueue(D3D12CommandQueueType::Direct)->GetID3D12CommandQueue()->ExecuteCommandLists(
    1, commandlists);
if (!WaitIdle()) { return false; }
copyWorkLoadFreeList.push_back(workload);
return true;
```

结构中虽然有 `fence`，这条代码并没有用它的 GPU Signal 完成值判断回收；真正的保证来自第 6.8 节的 `WaitIdle()`，它使用各队列自己的 Fence 等待已提交工作完成。

所以此池是同步上传后的对象保留。它减少创建 Upload Buffer、命令列表等对象的成本，但每次上传仍会阻塞 CPU，且等待范围覆盖设备的各条队列。

当前调用方只 Reset `commandList`，没有 Reset 这套工具自己的 `commandAllocator`。这允许继续录制，却没有让 allocator 的旧命令存储按完成批次重新使用；重复上传可能令其命令存储持续增长。不能把它描述为与第 6 节相同的完整 allocator 存储回收流程。

### 7.6 Texture 上传为什么还需要 footprint

Buffer 按字节区间复制；Texture 的复制还需要子资源编号、行距、行数、层距等布局信息。当前代码先调用 `GetCopyableFootprints1()`，获取 `footprints`、`numRows`、`rowSizesInBytes` 与所需上传容量。[复制布局查询](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L1368)

```cpp
D3D12_MEMCPY_DEST memcpyDest = {
    (void*)((UINT64)mappedData + texture->footprints[subresourceIndex].Offset),
    (SIZE_T)texture->footprints[subresourceIndex].Footprint.RowPitch,
    (SIZE_T)texture->footprints[subresourceIndex].Footprint.RowPitch *
        (SIZE_T)texture->numRows[subresourceIndex]
};
MemcpySubresource(&memcpyDest, &subresourceData[subresourceIndex],
    (SIZE_T)texture->rowSizesInBytes[subresourceIndex],
    texture->numRows[subresourceIndex],
    texture->footprints[subresourceIndex].Footprint.Depth);
```

CPU 按返回的目标行距写入 Upload Buffer，再用 `D3D12_TEXTURE_COPY_LOCATION` 描述上传布局，调用 `CopyTextureRegion()` 写入 DEFAULT Texture。这个 footprint 描述复制所需的线性布局，不能据此推断 DEFAULT Texture 内部的物理平铺方式。

例如一行实际有 12 字节像素，返回的上传 `RowPitch` 却可能是 256 字节；下一行应写到前一行起点加 256 的位置。紧密排列的源数据与对齐后的目标数据需要逐行复制。

初始化时，代码按 `arrayLayerCount * max(1, mipLevelCount)` 计算子资源数，依据每个子资源的行宽、行数和深度推进源数据指针。每轮循环把一个子资源写入上传缓冲，并录制对应的 `CopyTextureRegion()`。见 [Texture 上传循环](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/Direct3D12RenderBackendPrivate.h#L1431)。

### 7.7 RenderGraph Staging 池：上传随图一起执行

`AllocateStagingBuffer()` 从 4 字节起逐级翻倍，直到容量满足请求或达到 `MaxStagingBytes`。它在当前槽 `usedCount` 之后的空闲区间内查找相同容量的缓冲。未命中时创建新的 Upload Buffer。取出的对象移到已用区并推进 `usedCount`，后续申请会得到独立的写入空间。见 [Staging 分配](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphResourcePool.cpp#L208)。

[ExecuteBufferUploadJobs](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraph.cpp#L99) 会合并相邻且目标相同、合计大小在上限内的上传任务。每组共享一次映射和一块 staging 空间。

```text
AllocateStagingBuffer(packedBytes)
  -> MapBuffer(staging)
  -> 按需将目标状态切换到 CopyDst
  -> 逐项 memcpy 到 staging，再录制 CopyBuffer 到各自的目标偏移
  -> UnmapBuffer(staging)
  -> 按需恢复目标的 finalState
  -> 随图提交 SubmitCommandLists
     -> CompileRenderBackendCommand(RenderBackendCommandCopyBuffer)
     -> ID3D12GraphicsCommandList::CopyBufferRegion
```

CPU 在映射期间写入数据，GPU 根据提交的复制命令读取该缓冲。图上传路径直接调用 `MapBuffer()` 和 `UnmapBuffer()`，RHI 也提供了单独的 [UpdateBuffer](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendInterface.h#L259) 便捷接口。另见 [RHI CopyBuffer 录制](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendCommandList.cpp#L8) 和 [原生 CopyBuffer 翻译](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Commands.cpp#L107)。

### 7.8 各槽在什么时候重新开放

`RenderGraphResourcePool` 按配置建立与帧槽数量相同的 staging 容器。帧调度器确认当前槽的 GPU 工作已完成，才调用 `BeginFrame(slot)` 重置该槽的 `usedCount`。其它槽中的内存继续保留给各自在途的帧。GPU 专用临时资源可以依赖同队列顺序和屏障复用；有 CPU 读写用途的池资源还要等记录的释放槽完成。[池的槽位切换](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphResourcePool.cpp#L51)

### 7.9 非四字节倍数的请求如何分配

`CreateUpload()` 使用四字节元素描述缓冲。Staging 的分级容量确保每次分配满足这个要求。例如，6 字节请求使用 8 字节容量，9 字节请求使用 16 字节容量。图只写入和复制各项任务的实际字节数。见 [缓冲描述](../Source/MikuEngine/Source/Rendering/RenderBackend/RenderBackendTypes.h#L277) 和 [实际分配](../Source/MikuEngine/Source/Rendering/RenderGraph/RenderGraphResourcePool.cpp#L208)。

<a id="frames"></a>

## 8. 连续两帧：把所有复用放到同一条时间线上

以 3 个帧槽、GPU 仍在执行第一帧为例。`DecodedImage` 负责图像解码，`RenderResources` 通过 `ResourceUpload` 准备纹理和网格。下表中的 staging 用于随图提交的动态上传。

| 时刻 | CPU 操作 | 资源状态 |
| --- | --- | --- |
| 第一帧取得槽 0 | 首次使用，初始化该槽的 Arena 和 staging 游标 | 可以借用该槽上传内存 |
| 第一帧提交 | 渲染场景，合成界面或复制，再 Present，帧尾记录槽 0 的完成值 | 每批次持有原生 list 与 allocator，槽 0 的 CPU 可写内存受到保护 |
| 第二帧取得槽 1 | 槽 1 可用，直接录制；按需要借用另一对原生命令对象 | 槽 0 仍在途。GPU 专用 SceneColor 可按同队列顺序复用，staging 使用槽 1 |
| 后端 Tick 发现某批已完成 | 将该批列表和 allocator 归池 | 下次提交可借用相同对象 |
| 第四帧轮回槽 0 | 如起初保存的帧尾值已到达，直接复用；否则只等这个值 | 重置槽 0 的 Arena 和 staging 游标，再次允许 CPU 写入 |

默认帧槽数为 3，Editor 的 `--frames-in-flight N` 可独立于交换链后缓冲数调整。请从 [帧入口](../Source/MikuEngine/Source/Engine/Core/MikuEngine.cpp#L43)、[帧槽复用](../Source/MikuEngine/Source/Rendering/Renderer/Renderer.cpp#L155) 和 [帧尾](../Source/MikuEngine/Source/Rendering/Renderer/FrameScheduler.cpp#L24) 跟踪实际调用。

资源池命中时，原有资源仍然存在，分配路径会跳过 `freeTextures` 和 D3D12MA。普通 `DestroyTexture()` 先确认 GPU 空闲，再调用 [DestroyCompletedTexture](../Source/MikuEngine/Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12Resources.cpp#L135)。资源池在确认对应帧槽完成后也能直接调用后者，归还下标、描述符和分配区间。

### 调试时观察哪些值

| 断点 | 观察内容 | 能确认的复用 |
| --- | --- | --- |
| `RenderGraphResourcePool::AllocateTexture` 命中返回处 | persistent 指针、Handle 与上一轮是否相同 | 完整资源对象复用 |
| `D3D12Device::AllocateBuffer` | 下标相同，但之后仍进入 `CreateResource3` | 只复用管理槽位 |
| `BlockVector::AllocateFromBlock` | Heap 对象、分配 offset、size、alignment | 已有 Heap 区间分配 |
| `resourceDescriptorAllocator.Allocate` / `CopyDescriptorsSimple` | CPU handle、目标 Bindless 下标与新 Resource | 槽位归还后重写 |
| `FindOrCreateGraphicsPipelineState` 命中分支 | key 与原生 PSO 指针 | 管线对象缓存命中 |
| `D3D12Device::Tick` | completed value 与 workload completion value | 该批列表及 allocator 是否达到回收条件 |
| `AllocateCopyWorkload` | uploadBuffer 指针与容量 | 初始化上传工具复用 |

本文讨论源码中的复用条件。实际帧率、显存消耗与等待时间需要在目标设备上测量。
