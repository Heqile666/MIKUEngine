# GPU 捕获归档

本目录保存需要长期保留的原始 GPU 捕获、回放参考图和校验清单。大文件由 Git LFS 管理；资源导出、诊断日志及临时比较结果继续放在被忽略的 `Build/`。

- [终末地莱万汀，2026-12-07](Endfield/20261207/README.md)：两份 Vulkan 捕获，角色研究以 frame6532 为准。
- 引擎可直接使用的导入资源位于 `Projects/HatsuneMiku/Content/Characters/Laevatein*` 和 `Content/Environments/Studio*`。
- [回放、导出和重新导入流程](../Docs/GraphicsCapture.md)。

取得完整文件：

```powershell
git lfs install
git lfs pull
git lfs fsck
```

Git 页面显示的是 LFS 指针，不能把这份文本当成 RDC、DDS 或网格缓冲使用。捕获不是引擎运行依赖；只运行研究场景时，可仅下载项目内容：

```powershell
git lfs pull --include="Projects/HatsuneMiku/Content/**"
```
