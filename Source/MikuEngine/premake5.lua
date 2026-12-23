-- Keep the dependency direction explicit even when the host renders on its calling thread.
local function runtimeLibrary(name, directory)
    project(name)
        kind "StaticLib"
        language "C++"
        cppdialect "C++17"
        staticruntime "Off"
        location(vsprojectdir)
        buildoptions { "/utf-8" }
        defines { "_CRT_SECURE_NO_WARNINGS" }
        includedirs { "Source", "%{IncludeDir.spdlog}", "%{IncludeDir.glm}" }
        sourcedirs("Source/" .. directory)
        files { "Source/mikupch.h", "Source/mikupch.cpp" }
        pchheader "mikupch.h"
        pchsource "Source/mikupch.cpp"
        filter "system:windows"
            systemversion "latest"
            defines { "MIKU_PLATFORM_WINDOWS" }
        filter {}
end

runtimeLibrary("MikuFoundation", "Foundation")

runtimeLibrary("MikuRendering", "Rendering")
    includedirs { "Shaders", "%{IncludeDir.DX12}", thirdpartydir }
    links { "MikuFoundation" }
    files { "Source/Rendering/Shader/BuiltinShaders.inc", "Shaders/**.hlsl", "Shaders/**.hlsli", "Shaders/**.h", "Shaders/**.inc" }
    filter "files:Shaders/**"
        buildaction "None"
    filter {}
    files { thirdpartypath("D3D12MemoryAllocator/D3D12MemAlloc.cpp"), thirdpartypath("D3D12MemoryAllocator/D3D12MemAlloc.h") }
    filter "files:**/D3D12MemAlloc.cpp"
        flags { "NoPCH" }
    filter {}

runtimeLibrary("MikuEngine", "Engine")
    files { "Source/Miku.h", thirdpartypath("ozz-animation/src/**.cc") }
    includedirs {
        thirdpartypath("ufbx"), thirdpartypath("stb"), IncludeDir.Bullet,
        thirdpartypath("ozz-animation/include"), thirdpartypath("ozz-animation/src"), thirdpartydir,
    }
    links { "MikuFoundation", "MikuRendering", "ufbx", "Bullet" }
    filter "files:**.cc"
        flags { "NoPCH" }
    filter { "configurations:Debug", "files:Source/Engine/Animation/MeshSkinning.cpp" }
        optimize "Speed"
        flags { "NoRuntimeChecks", "NoPCH" }
    filter {}
