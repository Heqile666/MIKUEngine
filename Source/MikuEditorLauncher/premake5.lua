-- ============================================================
--  MikuEditorLauncher —— 可执行程序（对齐 Horizon 的 HorizonEditorLauncher）
-- ============================================================
local dx12Runtime = path.join(_MAIN_SCRIPT_DIR, "ThirdParty/D3D12SDK/bin/x64")
local compiledShaders = path.join(_MAIN_SCRIPT_DIR, "Build/Shaders")
local packagedShaders = "%{cfg.targetdir}/Shaders"
local shaderDirectory = path.join(_MAIN_SCRIPT_DIR, "Source/MikuEngine/Shaders")
local templateDirectory = path.join(_MAIN_SCRIPT_DIR, "Source/MikuEditor/Content/Shaders")
local launcherDirectory = path.join(_MAIN_SCRIPT_DIR, "Source/MikuEditorLauncher")
local applicationResources = path.join(launcherDirectory, "Resources")
local registry = path.join(_MAIN_SCRIPT_DIR, "Source/MikuEngine/Source/Rendering/Shader/BuiltinShaders.inc")
local compilerScript = path.join(_MAIN_SCRIPT_DIR, "Tools/Shaders/CompileShaders.ps1")
local renderDocBreadSetup = path.join(_MAIN_SCRIPT_DIR, "Tools/Setup/SetupRenderDocBread.ps1")
local renderDocBreadBundle = "%{cfg.targetdir}/Tools/RenderDocBread"
local bytecodeInputs = { compilerScript }
local powerShell = '"' .. path.join(os.getenv("SystemRoot") or "C:/Windows", "System32/WindowsPowerShell/v1.0/powershell.exe") .. '"'
local bytecodeOutputs = {}
local stagedFiles = {}
local function stageFile(sourceRoot, name, destinations, filePattern)
    local outputs = {}
    for _, directory in ipairs(destinations) do
        table.insert(outputs, directory .. "/" .. name)
    end
    table.insert(stagedFiles, {
        source = path.join(sourceRoot, name),
        pattern = filePattern or ("files:**/" .. path.getname(path.getdirectory(sourceRoot)) .. "/" .. path.getname(sourceRoot) .. "/" .. name),
        outputs = outputs,
    })
end
stageFile(applicationResources, "NOTICE.md", { "%{cfg.targetdir}/EditorContent/Icons/Editor" }, "files:Resources/NOTICE.md")
stageFile(path.join(_MAIN_SCRIPT_DIR, "ThirdParty/RenderDocBread/docs/imgs"), "logo.png",
          { "%{cfg.targetdir}/EditorContent/Icons/RenderDoc" })
-- Motion import is an editor tool. Projects can play saved clips without installing it.
local motionToolDirectory = path.join(_MAIN_SCRIPT_DIR, "Build/Tools")
for _, name in ipairs({ "MmdMotionImporter.exe", "MmdMotionImporter-Licenses.txt" }) do
    if os.isfile(path.join(motionToolDirectory, name)) then
        stageFile(motionToolDirectory, name, { "%{cfg.targetdir}/Tools" })
    end
end
for line in io.lines(registry) do
    local id = line:match("^MIKU_BUILTIN_SHADER%(%s*([%w_]+)")
    if id then
        table.insert(bytecodeOutputs, path.join(compiledShaders, id .. ".dxil"))
        table.insert(bytecodeOutputs, packagedShaders .. "/" .. id .. ".dxil")
    end
end
for _, file in ipairs(os.matchfiles(shaderDirectory .. "/**")) do
    table.insert(bytecodeInputs, file)
    local extension = path.getextension(file)
    local relative = path.getrelative(shaderDirectory, file)
    -- Engine lighting programs use the same runtime compiler as project shaders.
    if ((not relative:find("/") or relative:match("^Shared/")) and (extension == ".h" or extension == ".hlsli" or extension == ".inc"))
        or (relative:match("^Lighting/") and (extension == ".hlsl" or extension == ".hlsli")) then
        stageFile(shaderDirectory, relative,
                  { compiledShaders .. "/Include", packagedShaders .. "/Include" })
    end
end
local compilerPath
if os.host() == "windows" then
    local compilerManifest = path.join(_MAIN_SCRIPT_DIR, "Tools/Shaders/ShaderCompiler.json")
    local version = io.readfile(compilerManifest):match('"version"%s*:%s*"([%d.]+)"')
    if not version then error("ShaderCompiler.json requires a pinned version") end
    compilerPath = path.join(_MAIN_SCRIPT_DIR, "Build/Dependencies/DirectXShaderCompiler", version, "bin/x64/dxc.exe")
    if not os.isfile(compilerPath) then
        os.execute(powerShell .. ' -NoProfile -ExecutionPolicy Bypass -File "' .. path.join(_MAIN_SCRIPT_DIR, "Tools/Shaders/SetupShaderCompiler.ps1") .. '"')
        if not os.isfile(compilerPath) then error("Cannot prepare the pinned shader compiler") end
    end
    table.insert(bytecodeInputs, compilerManifest)
    table.insert(bytecodeInputs, path.join(_MAIN_SCRIPT_DIR, "Tools/Shaders/SetupShaderCompiler.ps1"))
    table.insert(bytecodeInputs, compilerPath)
    for _, name in ipairs({ "dxcompiler.dll", "dxil.dll" }) do
        local source = path.join(path.getdirectory(compilerPath), name)
        table.insert(bytecodeInputs, source)
        stageFile(path.getdirectory(compilerPath), name,
                  { compiledShaders .. "/Compiler", packagedShaders .. "/Compiler" })
    end
    local compilerRoot = path.getdirectory(path.getdirectory(path.getdirectory(compilerPath)))
    for _, name in ipairs({ "LICENCE-MIT.txt", "LICENSE-LLVM.txt", "LICENSE-MS.txt" }) do
        stageFile(compilerRoot, name, { compiledShaders .. "/Compiler", packagedShaders .. "/Compiler" })
    end
end
for _, file in ipairs(os.matchfiles(templateDirectory .. "/**")) do
    stageFile(templateDirectory, path.getrelative(templateDirectory, file), { "%{cfg.targetdir}/EditorContent/Shaders" })
end
project "MikuEditorLauncher"
    kind "WindowedApp"
    language "C++"
    cppdialect "C++17"
    staticruntime "Off"
    location(vsprojectdir)
    debugdir  "%{cfg.targetdir}"

    buildoptions { "/utf-8" }

    files {
        "**.h",
        "**.cpp",
        "Resources/**.rc",
        "Resources/**.ico",
        "Resources/**.jpg",
        registry,
        renderDocBreadSetup,
    }

    includedirs {
        sourcepath("MikuEditor/Source"),
    }
    resincludedirs { "Resources" }

    -- exe 需显式链接所有外部库
    linkGLFW()
    links {
        "MikuEngine",
        "MikuRendering",
        "MikuFoundation",
        "MikuEditor",
        "imgui",
        "d3dcompiler.lib",
        "D3D12.lib",
        "dxgi.lib",
    }

    filter { "system:windows", "files:**/SetupRenderDocBread.ps1" }
        buildmessage "Preparing RenderDocBread portable runtime"
        buildcommands {
            powerShell .. ' -NoProfile -ExecutionPolicy Bypass -File "' .. renderDocBreadSetup .. '" -Configuration "%{cfg.buildcfg}" || exit /b 1',
        }
        buildoutputs {
            renderDocBreadBundle .. "/.miku-release", renderDocBreadBundle .. "/renderdoc.dll",
            renderDocBreadBundle .. "/RenderDocBread.exe", renderDocBreadBundle .. "/RenderDocBread.portable",
        }
    filter {}

    if compilerPath then
        filter { "system:windows", "files:**BuiltinShaders.inc" }
            buildmessage "Compiling built-in HLSL shaders"
            buildinputs(bytecodeInputs)
            buildoutputs(bytecodeOutputs)
            buildcommands {
                powerShell .. ' -NoProfile -ExecutionPolicy Bypass -File "' .. compilerScript .. '" -CompilerPath "' .. compilerPath .. '" -EditorBytecodeDirectory "%{cfg.targetdir}/Shaders" || exit /b 1',
            }
        filter {}
    end
    -- Each unchanged copy keeps its own source timestamp, including the SDK DLLs used by the runtime cache.
    for _, resource in ipairs(stagedFiles) do
        local commands = {}
        for _, output in ipairs(resource.outputs) do
            table.insert(commands, 'robocopy "' .. path.translate(path.getdirectory(resource.source), "\\") ..
                '" "' .. path.translate(path.getdirectory(output), "\\") .. '" "' .. path.getname(resource.source) ..
                '" /R:1 /W:0 /NJH /NJS /NP /NFL /NDL')
            table.insert(commands, 'if errorlevel 8 exit /b 1')
        end
        table.insert(commands, 'ver >nul')
        files { resource.source }
        filter { "system:windows", resource.pattern }
            buildmessage ("Staging " .. path.getname(resource.source))
            buildoutputs(resource.outputs)
            buildcommands(commands)
        filter {}
    end
    filter { "system:windows", "configurations:Debug" }
        postbuildcommands {
            '{COPYFILE} "' .. GLFWDir .. '/lib-vc2022/glfw3.dll" "%{cfg.targetdir}"',
            'if errorlevel 1 exit /b 1',
        }
    filter "system:windows"
        -- Use the CRT's Unicode argv parser for project paths and command-line captures.
        entrypoint "wmainCRTStartup"
        postbuildcommands {
            '{MKDIR} "%{cfg.targetdir}/EditorContent/BasicShapes"',
            '{COPYDIR} "' .. path.join(_MAIN_SCRIPT_DIR, "Source/MikuEditor/Content/BasicShapes") .. '" "%{cfg.targetdir}/EditorContent/BasicShapes"',
            'if errorlevel 1 exit /b 1',
            -- Keep the packaged project template identical to the source tree when a shader is renamed.
            'robocopy "' .. path.translate(templateDirectory, "\\") .. '" "%{cfg.targetdir}\\EditorContent\\Shaders" /MIR /XJ /R:2 /W:1 /NJH /NJS /NP',
            'if errorlevel 8 exit /b 1',
            'ver >nul',
            '{MKDIR} "%{cfg.targetdir}/D3D12"',
            '{COPYFILE} "' .. dx12Runtime .. '/D3D12Core.dll" "%{cfg.targetdir}/D3D12"',
            '{COPYFILE} "' .. dx12Runtime .. '/d3d12SDKLayers.dll" "%{cfg.targetdir}/D3D12"',
        }
        systemversion "latest"
        defines {
            "MIKU_PLATFORM_WINDOWS",
        }
    filter {}
