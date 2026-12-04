project "RenderGraphTests"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++17"
    location "%{wks.location}/Build/%{prj.name}"
    targetdir "%{wks.location}/Build/Bin/%{cfg.buildcfg}"
    objdir "%{wks.location}/Build/Obj/%{cfg.buildcfg}/%{prj.name}"
    files { "RenderGraphTests.cpp" }
    includedirs {
        sourcepath("MikuEngine/Source"),
        "%{IncludeDir.spdlog}",
        "%{IncludeDir.glm}",
        "%{IncludeDir.DX12}",
    }
    defines { "MIKU_PLATFORM_WINDOWS", "_CRT_SECURE_NO_WARNINGS" }
    buildoptions { "/utf-8" }
    links { "MikuEngine", "d3d12", "dxgi", "d3dcompiler" }

project "SceneAssetTests"
    kind "ConsoleApp"
    language "C++"
    location "%{wks.location}/Build/%{prj.name}"
    targetdir "%{wks.location}/Build/Bin/%{cfg.buildcfg}"
    objdir "%{wks.location}/Build/Obj/%{cfg.buildcfg}/%{prj.name}"
    files { "SceneAssetTests.cpp", "AnimationClipTests.cpp" }
    includedirs {
        sourcepath("MikuEngine/Source"),
        "%{IncludeDir.spdlog}",
        "%{IncludeDir.glm}",
        "%{IncludeDir.EnTT}",
    }
    defines { "MIKU_PLATFORM_WINDOWS" }
    buildoptions { "/utf-8" }
    links { "MikuEngine", "ufbx" }

project "RenderSmokeTests"
    kind "ConsoleApp"
    language "C++"
    location "%{wks.location}/Build/%{prj.name}"
    targetdir "%{wks.location}/Build/Bin/%{cfg.buildcfg}"
    objdir "%{wks.location}/Build/Obj/%{cfg.buildcfg}/%{prj.name}"
    files { "RenderSmokeTests.cpp" }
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
    links { "MikuEditor", "MikuEngine", "ufbx", "imgui", "%{Lib.GLFW}", "d3d12", "dxgi", "d3dcompiler" }
    -- Launcher builds the shared shaders and stages the Agility DLLs in the same output directory.
    dependson { "MikuEditorLauncher" }

project "EditorScenePanelsTests"
    kind "ConsoleApp"
    language "C++"
    location "%{wks.location}/Build/%{prj.name}"
    targetdir "%{wks.location}/Build/Bin/%{cfg.buildcfg}"
    objdir "%{wks.location}/Build/Obj/%{cfg.buildcfg}/%{prj.name}"
    files { "EditorScenePanelsTests.cpp", "AnimationEditorPanelTests.cpp", "EditorPlatformWindowTests.cpp", "EditorRecoveryDialogTests.cpp", "ViewportTests.cpp", "EditorHistoryTests.cpp" }
    includedirs {
        sourcepath("MikuEditor/Source"), sourcepath("MikuEngine/Source"),
        "%{IncludeDir.ImGui}", "%{IncludeDir.GLFW}", "%{IncludeDir.EnTT}", "%{IncludeDir.glm}", "%{IncludeDir.spdlog}",
    }
    buildoptions { "/utf-8" }
    defines { "MIKU_PLATFORM_WINDOWS" }
    links { "MikuEditor", "MikuEngine", "ufbx", "imgui", "%{Lib.GLFW}", "d3d12", "dxgi", "d3dcompiler" }
    dependson { "MikuEditorLauncher" }

project "EditorSceneDocumentTests"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++17"
    location "%{wks.location}/Build/%{prj.name}"
    targetdir "%{wks.location}/Build/Bin/%{cfg.buildcfg}"
    objdir "%{wks.location}/Build/Obj/%{cfg.buildcfg}/%{prj.name}"
    files { "EditorRecoveryTests.cpp", "EditorSceneDocumentTests.cpp" }
    includedirs {
        sourcepath("MikuEditor/Source"), sourcepath("MikuEngine/Source"),
        "%{IncludeDir.ImGui}",
        "%{IncludeDir.EnTT}", "%{IncludeDir.glm}", "%{IncludeDir.spdlog}", "%{IncludeDir.DX12}",
        thirdpartypath("stb"), thirdpartydir,
    }
    buildoptions { "/utf-8" }
    defines { "MIKU_PLATFORM_WINDOWS" }
    links { "MikuEditor", "MikuEngine", "ufbx", "imgui", "d3d12", "dxgi", "d3dcompiler" }
    dependson { "MikuEditorLauncher" }
