-- ============================================================
--  MikuEngine —— 引擎静态库
--  Logical layers share one static library; native includes stay implementation-local.
-- ============================================================
project "MikuEngine"
    kind "StaticLib"
    language "C++"
    cppdialect "C++17"
    staticruntime "Off"
    location "%{wks.location}/Build/%{prj.name}"
    targetdir "%{wks.location}/Build/Bin/%{cfg.buildcfg}"
    objdir    "%{wks.location}/Build/Obj/%{cfg.buildcfg}/%{prj.name}"

    buildoptions { "/utf-8" }
    linkoptions  { "/ignore:4006" }

    pchheader "mikupch.h"
    pchsource "Source/mikupch.cpp"

    -- 引擎自身源码
    sourcedirs { "Source" }
    files { "Source/Rendering/Renderer/BuiltinShaders.inc", "Shaders/**.hlsl", "Shaders/**.hlsli", "Shaders/**.h" }
    filter "files:Shaders/**"
        buildaction "None" -- Compiled with DXC using the built-in shader registry.
    filter {}

    -- Embed the pinned clip builder and sampler; clients only link MikuEngine.
    files { thirdpartypath("ozz-animation/src/**.cc") }
    filter "files:**.cc"
        flags { "NoPCH" }
    filter {}

    includedirs {
        "Source",
        "Shaders",
        "%{IncludeDir.spdlog}",
        "%{IncludeDir.DX12}",
        "%{IncludeDir.glm}",
        thirdpartypath("ufbx"),
        thirdpartypath("stb"),
        thirdpartypath("ozz-animation/include"),
        thirdpartypath("ozz-animation/src"),
        thirdpartydir,
    }

    defines {
        "_CRT_SECURE_NO_WARNINGS",
    }

    links {
        "ufbx",
        "d3dcompiler.lib",
        "D3D12.lib",
        "dxgi.lib",
    }

    filter "files:Source/Rendering/RenderBackend/Direct3D12RenderBackend/D3D12MemoryAllocator/**.cpp"
        flags { "NoPCH" }
    -- Keep CPU deformation interactive when debugging the editor; symbols remain enabled.
    filter { "configurations:Debug", "files:Source/Engine/Scene/MeshSkinning.cpp" }
        optimize "Speed"
        flags { "NoRuntimeChecks" }
    filter "system:windows"
        systemversion "latest"
        defines {
            "MIKU_PLATFORM_WINDOWS",
        }
    filter {}
