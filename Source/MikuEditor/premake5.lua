-- ============================================================
--  MikuEditor —— 编辑器窗口、场景工具和资产浏览
-- ============================================================
local renderDocBreadSource = "Plugins/DevelopmentTools/RenderDocBread/Source"

project "MikuEditor"
    kind "StaticLib"
    language "C++"
    cppdialect "C++17"
    staticruntime "Off"
    location(vsprojectdir)

    buildoptions { "/utf-8" }

    sourcedirs { "Source", renderDocBreadSource }
    files { thirdpartypath("ImGuizmo/ImGuizmo.cpp"), thirdpartypath("ImGuizmo/ImGuizmo.h") }

    includedirs {
        "Source",
        renderDocBreadSource,
        thirdpartypath("RenderDocBread/renderdoc/api/app"),
        sourcepath("MikuEngine/Source"),
        "%{IncludeDir.spdlog}",
        "%{IncludeDir.glm}",
        "%{IncludeDir.GLFW}",
        "%{IncludeDir.ImGui}",
        "%{IncludeDir.EnTT}",
        thirdpartypath("ImGuizmo"),
        thirdpartypath("ufbx"),
        thirdpartypath("stb"),
        thirdpartypath("."),
    }

    links {
        "MikuEngine",
        "MikuRendering",
        "MikuFoundation",
        "imgui",
        "%{Lib.GLFW}",
        "gdi32",
    }

    filter "system:windows"
        systemversion "latest"
        defines {
            "MIKU_PLATFORM_WINDOWS",
        }
    filter {}
