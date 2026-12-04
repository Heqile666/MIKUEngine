-- ============================================================
--  MikuEditor —— 编辑器窗口、场景工具和资产浏览
-- ============================================================
project "MikuEditor"
    kind "StaticLib"
    language "C++"
    cppdialect "C++17"
    staticruntime "Off"
    location "%{wks.location}/Build/%{prj.name}"
    targetdir "%{wks.location}/Build/Bin/%{cfg.buildcfg}"
    objdir    "%{wks.location}/Build/Obj/%{cfg.buildcfg}/%{prj.name}"

    buildoptions { "/utf-8" }

    sourcedirs { "Source" }
    files { thirdpartypath("ImGuizmo/ImGuizmo.cpp"), thirdpartypath("ImGuizmo/ImGuizmo.h") }

    includedirs {
        "Source",
        sourcepath("MikuEngine/Source"),
        "%{IncludeDir.spdlog}",
        "%{IncludeDir.glm}",
        "%{IncludeDir.GLFW}",
        "%{IncludeDir.ImGui}",
        "%{IncludeDir.EnTT}",
        "%{IncludeDir.DX12}",
        thirdpartypath("ImGuizmo"),
        thirdpartypath("ufbx"),
        thirdpartypath("stb"),
        thirdpartypath("."),
    }

    links {
        "MikuEngine",
        "imgui",
        "%{Lib.GLFW}",
    }

    filter "system:windows"
        systemversion "latest"
        defines {
            "MIKU_PLATFORM_WINDOWS",
        }
    filter {}
