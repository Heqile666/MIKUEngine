# 终末地莱万汀人物界面捕获

捕获日期：2026-12-07。图形 API：Vulkan。原始捕获、参考图片通过 Git LFS 保存；未修改或重新压缩 RDC。

| 文件 | 用途 | 字节数 |
| --- | --- | ---: |
| `Endfield_2026.12.07_19.40_frame6532.rdc` | 角色渲染研究和资源导出的主捕获 | 685,126,551 |
| `Endfield_2026.12.07_19.40_frame6369.rdc` | 对照捕获，不混用姿势和资源 ID | 662,625,284 |

同名前缀的 `.png` 是捕获内的参考缩略图，`.replayed.png` 是此前离线 GPU 回放输出的 3840 × 2160 图像。`CaptureFiles.json` 与 `manifest.json` 保存文件大小和 SHA-256，`ReplayVerification.json` 及每帧的 `.replay.json` 保存此前的回放结果；文件路径已改为可迁移的相对路径。这些回放报告是已有证据，本次归档重新检查文件哈希，没有重新运行游戏或捕获。

`manifest.json` 还记录项目中角色和环境运行资源的哈希。`Selections/` 保存各组导出所需的绘制选择，`Conversion/` 保存离线适配规则及坐标变换。导出、绑定报告和着色器转换中间文件位于 `Build/`。编辑器只需项目运行资产，实体与渲染设置以 `Content/Scenes/Laevatein.map` 为准。

第 6532 帧中，头发预通道、主体与后层（EID 420、641、741）的裁剪空间顶点和索引一致。后层使用严格的 `greater` 深度测试，单独反投影会引入深度误差，导致近景闪烁。`Conversion/CharacterLayersPort.json` 指定 EID 741 直接读取 `_output1`，与主体共用相同的参考空间变换。外扩轮廓和前层（EID 688、746）仍使用各自的外扩位置。

```powershell
git lfs install
git lfs pull
git lfs fsck
.\Build\Bin\Dist\MikuEditorLauncher.exe --project Projects/HatsuneMiku/HatsuneMiku.project --map Scenes/Laevatein.map
```

使用匹配的 RenderDocBread v1.46.145 离线回放。当前游戏人物是固定帧姿势导入的静态网格，归档不代表完整骨架、动画或原始游戏工程。[完整流程](../../../Docs/GraphicsCapture.md) · [角色渲染实现](../../../Docs/CharacterRendering.md)。

本目录及项目捕获资源的角色、网格、纹理和 Shader 权利归各自原权利人所有；引擎源码许可不覆盖这些研究素材。来源见项目内的 `MODEL-NOTICE.md` 和 `SOURCE-NOTICE.md`。
