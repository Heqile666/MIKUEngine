-- Third-party implementation units, independent of editor and renderer code.
project "ufbx"
    kind "StaticLib"
    language "C"
    location(vsprojectdir)
    files { "ufbx/ufbx.c", "ufbx/ufbx.h" }

-- Restore before Premake expands source globs, including direct vs2022 generation.
local restore = os.execute('powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "../Tools/Setup/SetupBullet.ps1"')
if restore ~= 0 and restore ~= true then error("Cannot prepare Bullet 3.24") end
project "Bullet"
    kind "StaticLib"
    language "C++"
    location(vsprojectdir)
    includedirs { IncludeDir.Bullet }
    files { IncludeDir.Bullet .. "/**.cpp", IncludeDir.Bullet .. "/**.h", IncludeDir.Bullet .. "/../LICENSE.txt" }
    buildoptions { "/utf-8" }
    defines { "_CRT_SECURE_NO_WARNINGS" }

-- Keep the pinned submodule pristine. Apply the editor's multi-window DX12 changes
-- to a build copy, so a fresh checkout compiles the same backend.
local function prepareImGuiDx12()
    local source = path.join(_MAIN_SCRIPT_DIR, "ThirdParty/imgui/backends/imgui_impl_dx12.cpp")
    local patch = path.join(_MAIN_SCRIPT_DIR, "ThirdParty/patches/imgui-dx12-viewports.patch")
    local directory = path.join(builddir, "Intermediate/Generated/imgui")
    local filename = path.join(directory, "imgui_impl_dx12.cpp")
    os.mkdir(directory)
    if not os.copyfile(source, filename) then error("Cannot prepare " .. filename) end
    local previousDirectory = os.getcwd()
    os.chdir(_MAIN_SCRIPT_DIR)
    local applied = os.execute('git apply --no-index --directory="' .. path.getrelative(_MAIN_SCRIPT_DIR, directory) .. '" -p2 "' .. patch .. '"')
    os.chdir(previousDirectory)
    if applied ~= 0 and applied ~= true then error("Cannot apply the editor DX12 patch to the pinned Dear ImGui backend") end
    return filename
end
local editorDx12Backend = prepareImGuiDx12()

project "imgui"
    kind "StaticLib"
    language "C++"
    location(vsprojectdir)
    files {
        "imgui/imgui.cpp", "imgui/imgui_draw.cpp", "imgui/imgui_tables.cpp", "imgui/imgui_widgets.cpp",
        "imgui/backends/imgui_impl_glfw.cpp", editorDx12Backend,
        "imgui/misc/cpp/imgui_stdlib.cpp",
    }
    includedirs { "%{IncludeDir.ImGui}", "imgui/backends", "%{IncludeDir.GLFW}" }
    defines { "GLFW_INCLUDE_NONE" }
    filter "configurations:Debug"
        defines { "GLFW_DLL" }
    filter {}
