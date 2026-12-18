---
name: miku-renderdoc-bread
description: 在 MIKUEngine 中使用 RenderDocBread 抓帧、排查连接和离线回放，分析指定 RDC、像素、EID、Pass、Shader 或 CBuffer，检查资源导出。适用于 Bread 工具使用和截帧取证。需要把角色或效果移植到 Miku 地图时使用 miku-frame-match。
---

# RenderDocBread 截帧与分析

先分清用户要抓新帧、查当前回放，还是分析磁盘上的文件。指定文件优先于当前窗口。只问用法时，直接查[版本、窗口和工具索引](../../../Docs/RenderDocBread.md)。从仓库根目录执行命令。

## 选择现有入口

- **抓 MikuEditor**。按[连接和保存步骤](../../../Docs/RenderDocBread.md#连接编辑器并保存-rdc)检查 `--renderdoc`、配置目录及运行库。区分连接编辑器、独立打开工具、抓取并保存 RDC、输出截图。用实际保存的文件确认捕获结果。
- **已有回放会话**。使用本次实际暴露的工具。先核对当前捕获和目标，避免重载同一文件或切换其他任务的帧。需要接口签名时查当前会话的工具定义或 `ThirdParty/RenderDocBread/replaylab/mcp_host/src/server.py` 中的注册项。Bread AI 按需用 `load_bread_skill` 加载[对应 Skill](../../../Docs/RenderDocBread.md#bread-ai-的五个内置-skill)。没有这项能力时可读 `ThirdParty/RenderDocBread/.agents/skills/<名称>/SKILL.md`，只展开相关引用。
- **磁盘 RDC**。用[离线脚本](../../../Docs/GraphicsCapture.md#离线工具用法)处理，无需重启原程序。检查文件大小、LFS 指针、SHA-256 和配套绑定。`Verify` 看最终呈现，`Inspect` 建事件表，`Probe` 查指定绘制的 VS/PS 和常量。缺少回放条件时复用同帧的清单、绑定和参考图，标明静态分析范围。

## 按问题取证

| 请求 | 优先检查 |
| --- | --- |
| 画面有异常、物体消失或描边缺失 | 记录目标附件、像素坐标、分辨率和 EID。沿像素历史或事件前后附件找到首次差异。遇到全屏合成继续追输入，区分几何覆盖、剔除、深度模板、丢弃和混合。 |
| 梳理整帧或一个 Pass | 从实际写入和采样建立生产者与消费者关系，区分 mip、切片、资源覆写、拷贝及历史输入。标记名称和相邻顺序仅用于定位。 |
| 解释或调试 Shader | 用捕获、API、程序字节、阶段、入口和本次绑定定位程序。按指令核对纹理通道及常量偏移。用户只要求分析时保持源码和回放不变。若要求替换，分别核实源码保存、编译、回放生效和像素差异。 |
| 导出网格或贴图 | 先选[导出路径](../../../Docs/RenderDocBread.md#两条导出路径)，核对实例、顶点阶段、坐标空间和纹理版本。Miku 的 Vulkan 打包样例要求单实例网格及颜色混合、光栅化状态。D3D12 单独核对管线和程序容器。 |

回答时给出结论、能复查的关键事件或文件、尚缺的证据。没有运行 GPU 回放时说明判断来自哪些记录。用户要求把结果接入 Miku 时，将帧哈希、目标事件、资源和已验证范围交给[截帧复刻流程](../miku-frame-match/SKILL.md)，复用已有证据。
