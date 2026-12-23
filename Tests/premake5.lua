project "RenderGraphTests"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++17"
    location(vsprojectdir)
    files { "RenderGraphTests.cpp" }
    includedirs {
        sourcepath("MikuEngine/Source"),
        "%{IncludeDir.spdlog}",
        "%{IncludeDir.glm}",
        "%{IncludeDir.DX12}",
    }
    defines { "MIKU_PLATFORM_WINDOWS", "_CRT_SECURE_NO_WARNINGS" }
    buildoptions { "/utf-8" }
    links { "MikuRendering", "MikuFoundation", "d3d12", "dxgi", "d3dcompiler" }

project "SceneAssetTests"
    kind "ConsoleApp"
    language "C++"
    location(vsprojectdir)
    files { "SceneAssetTests.cpp", "AnimationClipTests.cpp" }
    includedirs {
        sourcepath("MikuEngine/Source"),
        "%{IncludeDir.spdlog}",
        "%{IncludeDir.glm}",
        "%{IncludeDir.EnTT}",
    }
    defines { "MIKU_PLATFORM_WINDOWS" }
    buildoptions { "/utf-8" }
    linkMikuRuntime()
    links { "d3d12", "dxgi", "d3dcompiler" }

project "SecondaryMotionTests"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++17"
    location(vsprojectdir)
    files { "SecondaryMotionTests.cpp" }
    includedirs {
        sourcepath("MikuEngine/Source"),
        "%{IncludeDir.spdlog}", "%{IncludeDir.glm}", "%{IncludeDir.EnTT}", "%{IncludeDir.DX12}",
    }
    defines { "MIKU_PLATFORM_WINDOWS" }
    buildoptions { "/utf-8" }
    linkMikuRuntime()
    links { "d3d12", "dxgi", "d3dcompiler" }
    dependson { "MikuEditorLauncher" }

project "RenderSmokeTests"
    kind "ConsoleApp"
    language "C++"
    location(vsprojectdir)
    files { "RenderSmokeTests.cpp", "RayTracingTests.cpp" }
    includedirs {
        sourcepath("MikuEditor/Source"),
        sourcepath("MikuEngine/Source"),
        "%{IncludeDir.spdlog}",
        "%{IncludeDir.glm}",
        "%{IncludeDir.EnTT}",
        "%{IncludeDir.GLFW}",
        "%{IncludeDir.DX12}",
        thirdpartypath("stb"),
    }
    defines { "MIKU_PLATFORM_WINDOWS", "GLFW_INCLUDE_NONE" }
    buildoptions { "/utf-8" }
    linkGLFW()
    linkMikuRuntime()
    links { "MikuEditor", "imgui", "d3d12", "dxgi", "d3dcompiler" }
    -- Launcher builds the shared shaders and stages the Agility DLLs in the same output directory.
    dependson { "MikuEditorLauncher" }

project "EditorScenePanelsTests"
    kind "ConsoleApp"
    language "C++"
    location(vsprojectdir)
    files { "EditorScenePanelsTests.cpp", "AnimationEditorPanelTests.cpp", "EditorPlatformWindowTests.cpp", "EditorRecoveryDialogTests.cpp", "ViewportTests.cpp", "EditorHistoryTests.cpp" }
    includedirs {
        sourcepath("MikuEditor/Source"), sourcepath("MikuEngine/Source"),
        "%{IncludeDir.ImGui}", "%{IncludeDir.GLFW}", "%{IncludeDir.EnTT}", "%{IncludeDir.glm}", "%{IncludeDir.spdlog}",
    }
    buildoptions { "/utf-8" }
    defines { "MIKU_PLATFORM_WINDOWS" }
    linkGLFW()
    linkMikuRuntime()
    links { "MikuEditor", "imgui", "d3d12", "dxgi", "d3dcompiler" }
    dependson { "MikuEditorLauncher" }

project "EditorSceneDocumentTests"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++17"
    location(vsprojectdir)
    files { "EditorRecoveryTests.cpp", "EditorSceneDocumentTests.cpp" }
    includedirs {
        sourcepath("MikuEditor/Source"), sourcepath("MikuEngine/Source"),
        "%{IncludeDir.ImGui}",
        "%{IncludeDir.EnTT}", "%{IncludeDir.glm}", "%{IncludeDir.spdlog}", "%{IncludeDir.DX12}",
        thirdpartypath("stb"), thirdpartydir,
    }
    buildoptions { "/utf-8" }
    defines { "MIKU_PLATFORM_WINDOWS" }
    linkMikuRuntime()
    links { "MikuEditor", "imgui", "d3d12", "dxgi", "d3dcompiler" }
    dependson { "MikuEditorLauncher" }
