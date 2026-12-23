# 舞台文件

| 项目 | TevyArena | Grab3DConcert |
| --- | --- | --- |
| GLB 原件 | [下载地址](https://tevy.dev/models/concert-stage/v1/lod0.glb) | [下载地址](https://grab3d.com/dl/concert-stage/concert-stage.glb) |
| 顶点 / 三角面 | 70,876 / 46,122 | 74,661 / 71,332 |
| 原 GLB 台面高度 | 1.6 m | 1.0 m |
| PMX 骨骼 | 根骨骼 + 10 对灯光方向骨骼 | 根骨骼 |
| 贴图 | BaseColor、Normal、ORM | BaseColor、Normal、MetallicRoughness |

保留原始 GLB 供 PBR 渲染。Tevy 使用 Meshopt 与 KTX2 压缩，解码后将最高分辨率纹理另存为 PNG。Grab3D 的 JPEG 从 GLB 原样提取。按 glTF 通道约定，粗糙度在 G，金属度在 B。灯罩发光、金属反射和屏幕在基础 PMX 材质中只做近似。

转换时合并各节点的世界变换，位置换算为 `10 × (x, y − 台面高度, −z)`，同步变换法线并反转三角形绕序。大舞台的 Lights 控制组中，Pan 控制水平旋转，Tilt 控制俯仰，二者保留源节点层级。它们只控制灯具网格，不产生实时光源。原 GLB 未作修改。
