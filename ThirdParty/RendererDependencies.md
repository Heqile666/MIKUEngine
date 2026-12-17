# Renderer and editor dependencies

The engine and editor use C++17. Runtime asset licenses belong to the content project. The library licenses listed here cover their respective implementations.

| Dependency | Version or pin | Used for | License |
| --- | --- | --- | --- |
| cgltf | 1.15 | Static glTF 2.0 and GLB parsing, accessors, node transforms, materials and embedded image data | [cgltf license](cgltf/LICENSE) |
| tinyddsloader | commit `a2ce2fdcef9c6c3687d1def2c8bb07ba27f4d1ba` | DDS textures with native formats, mip chains, cube faces and volume slices | [MIT license](tinyddsloader/LICENSE) |
| DirectX Shader Compiler | v1.9.2609, SHA-256 pinned in [ShaderCompiler.json](../Tools/Shaders/ShaderCompiler.json) | Build and runtime HLSL compilation and reflection, targeting Shader Model 6.6 | [Upstream licenses](https://github.com/microsoft/DirectXShaderCompiler/tree/v1.9.2609) |
| ufbx | v0.17.1, commit `6ca5309972f03625e6990f3084ff4c1cc55a09b6` | FBX manifest import, triangulation and coordinate conversion | [ufbx license](ufbx/LICENSE) |
| EnTT | v3.13.2 | Versioned entity identifiers, component storage and scene registry | [EnTT license](entt/LICENSE) |
| ozz-animation | 0.16.0 | Compile editable bone tracks and sample poses independently for each playing character | [MIT license](ozz-animation/LICENSE.md), [vendored source list](ozz-animation/UPSTREAM.md) |
| GLFW | 3.4 Win64, Visual C++ 2022 | Debug uses the bundled DLL. Release and Dist link the static library. | [GLFW license](glfw/glfw-3.4.bin.WIN64/LICENSE.md) |
| Dear ImGui | Docking submodule, commit `c189c75` | Editor workspace, inspector, asset browser and GLFW/DX12 integration | [Dear ImGui license](imgui/LICENSE.txt) |
| Lucide | lucide-static 0.468.0 | Scalable editor toolbar, entity and file icons. The vendored paths are generated from the release SVGs. | [Lucide license](lucide/LICENSE), [Feather license](lucide/LICENSE-Feather) |
| Godot editor icons | 4.3-stable | The skeletal mesh entity uses the geometry of Godot’s [MeshInstance3D.svg](https://github.com/godotengine/godot/blob/4.3-stable/editor/icons/MeshInstance3D.svg), drawn in the editor theme color. | [Godot MIT license](godot-icons/LICENSE.txt) |
| nlohmann/json | v3.11.3 | Project descriptors, scene edit files and FBX import manifests | [JSON license](nlohmann/LICENSE.MIT) |
| stb | commit `2c980bb59875b0d32144a71867fbdebb2f77cd20` | Decode PNG, JPEG and TGA, including images held in memory. Write PNG captures. | [stb license](stb/LICENSE) |
| D3D12 Memory Allocator | 2.1.0-development | D3D12 heap allocation and suballocation | [MIT](D3D12MemoryAllocator/LICENSE.txt) |
| Microsoft.Direct3D.D3D12 | NuGet 1.614.1, Agility SDK version 614 | Direct3D 12 runtime and debug layer | [SDK license](D3D12SDK/LICENSE.txt), [code license](D3D12SDK/LICENSE-CODE.txt) |
| RenderDocBread | [v1.46.145](https://github.com/Straw1997/renderdocBread/releases/tag/v1.46.145), source submodule and matching Windows x64 portable release | Capture and inspect the editor’s D3D12 frames | [RenderDocBread license](RenderDocBread/LICENSE.md) and the notices in the portable package |

Run `powershell -File Tools/Setup/SetupDX12Runtime.ps1` from the repository root to restore the pinned Agility SDK. The script verifies the package SHA-256. The launcher stages the runtime DLLs beside the executable under `D3D12/`. `Tools/Shaders/SetupShaderCompiler.ps1` restores the pinned DXC archive into `Build/Dependencies/` and checks its SHA-256. `Tools/Shaders/CompileShaders.ps1` and the editor use its matching compiler/validator pair, independently of the installed SDK compiler.

The included character project is located under [Projects/HatsuneMiku](../Projects/HatsuneMiku/). Project geometry, textures and attribution travel with the project content. Its `.project` descriptor selects the startup scene.

The optional [MMD motion importer](../Tools/MmdMotion) builds Saba's MMD reader and solver at commit `29b8efa8` with Bullet 3.24. The build pins both source archives by SHA-256 and packages their notices alongside the importer. These dependencies are used by the conversion executable. The editor and engine play the resulting clips with ozz-animation.

Premake applies [the DX12 viewport patch](patches/imgui-dx12-viewports.patch) to a build copy of the pinned Dear ImGui backend. Detached editor windows share the engine graphics queue and wait on the frame slot they reuse.

The editor uses Dear ImGui docking. Lucide supplies the toolbar, file and visibility icons. The toolbar groups, neutral panels and selection accents follow the Unreal Editor interface. [Lucide design guidelines](https://lucide.dev/guide/design/icon-design-guide) · [Unreal Editor interface](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-editor-interface)
