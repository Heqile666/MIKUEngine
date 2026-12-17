# Enforce the same module boundaries for compilation units and their public headers.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$engine = Join-Path $root 'Source/MikuEngine/Source'
$editor = Join-Path $root 'Source/MikuEditor/Source'
$violations = [System.Collections.Generic.List[string]]::new()

function Check-Source($path, $rule, $message, $skip) {
    foreach ($file in Get-ChildItem -LiteralPath $path -File -Recurse) {
        if ($file.Extension -notin '.h', '.hpp', '.cpp', '.inl', '.inc') { continue }
        if ($skip -and $file.FullName.Substring($path.Length + 1).Replace('\', '/') -match $skip) { continue }
        foreach ($hit in Select-String -LiteralPath $file.FullName -Pattern $rule) {
            $violations.Add("$($file.FullName):$($hit.LineNumber) $message")
        }
    }
}

$include = '^\s*#\s*include\s*[<"]'
$native = '(?:[^">]*/)?(?:d3d12[^/">]*|dxgi[^/">]*|dxcapi|imgui_impl_dx12)\.h[>"]'
$dxBackend = 'Rendering/RenderBackend/(?:Direct3D12RenderBackend|Interop)/'
Check-Source (Join-Path $editor 'Framework') ($include + '(?:Editor/|(?:\.\./)+Editor/)') 'Framework support services cannot depend on editor features or the editor application.' ''
Check-Source $editor ($include + '(?:Rendering/(?:RenderBackend/|RenderGraph/|RenderingModule\.h)|(?:[^">]*/)?ImGuiRenderer\.h[>"]|' + $native + ')') 'Use the editor presentation or scene rendering interface.' '^Framework/Presentation/'
Check-Source $editor '\bGetRenderBackend\s*\(' 'Only the presentation adapter acquires the RHI in the editor.' '^Framework/Presentation/'
Check-Source $editor ($include + 'Rendering/RenderBackend/Direct3D12RenderBackend/') 'Use the public native interop contract.' ''
Check-Source $editor ($include + '(?:Rendering/RenderBackend/Interop/|' + $native + ')') 'Native graphics belongs in the ImGui backend adapter.' '^Framework/Presentation/ImGuiRenderer\.cpp$'
# Static libraries build in this order. Also reject source-level back edges hidden by a common include root.
$game = Join-Path $engine 'Engine'
$rendering = Join-Path $engine 'Rendering'
$internalRenderer = 'Rendering/(?:RenderingModule\.h|Renderer/(?:RendererModule\.h|SceneRenderer\.h|Mesh/(?:MeshDraw|MeshPass|MeshView)|Passes/|Resources/(?:ResourceUpload|ShaderArguments)\.h|View/SceneTextures\.h))'
$editorHeaders = '(?:Editor/|Framework/|[^">]*MikuEditor/|(?:[^">]*/)?imgui(?:_internal)?\.h[>"])'
foreach ($tree in $engine, $editor) {
    Check-Source $tree ($include + '(?:[^">]*[/\\])?\.\.[/\\]') 'Include headers from their module root or the current folder.' ''
}
Check-Source (Join-Path $engine 'Foundation') ($include + '(?:Engine/|Rendering/|Miku\.h|' + $editorHeaders + ')') 'Foundation must build without the game, renderer or editor.' ''
Check-Source $game ($include + '(?:Miku\.h|Rendering/(?:RenderGraph|RenderBackend)/|' + $internalRenderer + '|' + $native + '|' + $editorHeaders + ')') 'Game code uses public rendering types and resources, never backend, graph or pass implementation headers.' ''
Check-Source $game '(?-i)\b(?:RenderBackend\w*|RenderGraph\w*|ResourceUpload|ResourceDescriptorHeap|LoadSurfaceWord|CompiledShader|ShaderLibrary)\b|\.(?:byteOffset|words)\b' 'GPU packing, shader programs and command submission belong to MikuRendering.' ''
Check-Source $rendering ($include + '(?:Miku\.h|Engine/|entt/|' + $editorHeaders + ')') 'Rendering consumes proxies, view values and resource versions, never game or editor types.' ''
Check-Source $rendering '(?-i)\b(?:EntityRegistry|SceneEntity|PostProcessVolumeComponent|RenderPostProcessVolume|WorldEnvironmentSettings|PostProcessSettings|postProcessParameters|postProcessShader)\b' 'Only resolved environment and per-view inputs belong to the renderer.' ''
Check-Source $editor ($include + $internalRenderer) 'Editor tools submit views through the renderer.' ''
Check-Source $editor '\b(?:SceneUpdateBatch|PrimitiveSceneInfo|RenderLightType)\b|\.ApplyUpdates\s*\(' 'Use World or PreviewScene to publish scene updates.' ''
Check-Source (Join-Path $root 'Source/MikuEditorLauncher') ($include + '(?:Engine/|Rendering/|Miku\.h|Framework/)') 'The launcher depends on the editor entry point only.' ''
Check-Source (Join-Path $root 'Source/MikuEditor/Plugins') ($include + '(?:Rendering/(?:RenderBackend|RenderGraph)/|' + $internalRenderer + ')') 'Development plugins must use the editor or the public render API.' ''
Check-Source (Join-Path $root 'Tools') ($include + '(?:Rendering/(?:RenderBackend|RenderGraph)/|' + $internalRenderer + ')') 'Offline tools cannot call runtime render internals.' ''
# Project files and CPU importers must be usable without an active level or editor.
Check-Source (Join-Path $engine 'Engine/Project') ($include + '(?:Engine/(?!Project/)|Rendering/|Editor/)') 'Project descriptors cannot depend on asset loading or a scene.' ''
Check-Source (Join-Path $engine 'Engine/AssetManagement') ($include + '(?:Engine/(?:World|Serialization|Components)/|Rendering/Renderer/(?:Scene|Passes)/)') 'Asset management must not depend on a live world or its data model.' ''
# These three implementation files define World's animation methods. Clip evaluation and all headers stay independent.
Check-Source (Join-Path $engine 'Engine/Animation') ($include + 'Engine/World/') 'Skinning and clip evaluation must work without a level.' '^(?:AnimationBinding|AnimationPlayback|SkeletalMeshPose)\.cpp$'
$editorUI = 'Framework/|(?:[^">]*/)?imgui[^/">]*\.h[>"]'
Check-Source (Join-Path $editor 'Editor/AssetTools') ($include + '(?:Editor/(?!AssetTools/)|' + $editorUI + ')') 'Content operations must be independent of documents and UI.' ''
# Commands and recovery dialogs implement the editor UI. Documents and history only use import and asset services.
Check-Source (Join-Path $editor 'Editor/Document') ($include + '(?:Editor/(?!AssetTools/|Import/|Document/)|' + $editorUI + ')') 'Document operations cannot depend on panels, workspaces or UI.' '^(?:EditorDocumentCommands|EditorSceneRecovery)\.cpp$'
Check-Source (Join-Path $editor 'Editor/Details') ($include + 'Editor/(?:Animation|ContentBrowser|Workspace)/') 'Details receive assets and document commands through the scene panels.' ''
Check-Source (Join-Path $editor 'Editor/Scene') ($include + 'Editor/(?:Animation|ContentBrowser|Workspace)/') 'Scene panels use asset selections and document commands.' ''
foreach ($layer in 'World', 'Components', 'Materials', 'Serialization', 'AssetManagement', 'Animation', 'Project') {
    $directory = Join-Path $engine "Engine/$layer"
    Check-Source $directory ($include + '(?:Engine/Core/(?:MikuEngine|CoreModule)|Rendering/Renderer/Renderer)\.h[>"]') 'Pass render resources through World instead of including the engine host.' ''
    Check-Source $directory '\bMikuEngine\s*::\s*GetInstance\s*\(' 'Scene and asset code cannot acquire the global engine.' ''
}
Check-Source $game '\b(?:GetRenderBackend|GetRenderGraphResourcePool|GetShaderResourceIndex)\s*\(' 'World supplies scene data to the renderer; the renderer binds GPU resources.' ''
Check-Source (Join-Path $engine 'Rendering/Shader') ($include + 'Rendering/(?:Renderer|RenderGraph|ShaderCompiler)/') 'Shared shader definitions and the shader library cannot depend on rendering clients.' ''
foreach ($layer in 'Renderer', 'RenderGraph', 'Shader') {
    Check-Source (Join-Path $engine "Rendering/$layer") ($include + '(?:' + $dxBackend + '|' + $native + ')') 'Use the backend-independent RHI.' ''
}
Check-Source (Join-Path $engine 'Rendering/RenderBackend') ($include + 'Rendering/(?:Renderer|RenderGraph|ShaderCompiler)/') 'The RHI cannot depend on its rendering clients.' ''

# Every project-root include in a test must point at an existing source header.
foreach ($file in Get-ChildItem -LiteralPath $PSScriptRoot -Recurse -File -Filter '*.cpp') {
    foreach ($hit in Select-String -LiteralPath $file.FullName -Pattern ($include + '((?:Foundation|Engine|Rendering|Editor|Framework)/[^">]+)[">]')) {
        $path = $hit.Matches[0].Groups[1].Value
        $source = if ($path -match '^(Editor|Framework)/') { $editor } else { $engine }
        if (-not (Test-Path -LiteralPath (Join-Path $source $path) -PathType Leaf)) {
            $violations.Add("$($file.FullName):$($hit.LineNumber) Missing project header $path")
        }
    }
}
# Check the full include chain as well. Only the engine host implementation wires up Renderer.
function Check-GameIncludes {
    $paths = @{}
    $origin = @{}
    $queue = [System.Collections.Generic.Queue[string]]::new()
    foreach ($file in Get-ChildItem -LiteralPath $engine -File -Recurse) {
        if ($file.Extension -notin '.h', '.hpp', '.cpp', '.inl', '.inc') { continue }
        $key = $file.FullName.Substring($engine.Length + 1).Replace('\', '/')
        $paths[$key] = $file.FullName
        if ($key -like 'Engine/*' -or $key -eq 'mikupch.h') {
            $origin[$key] = $key
            $queue.Enqueue($key)
        }
    }
    while ($queue.Count) {
        $key = $queue.Dequeue()
        $folder = $key.Substring(0, $key.LastIndexOf('/') + 1)
        $source = [IO.File]::ReadAllText($paths[$key])
        foreach ($hit in [regex]::Matches($source, '(?m)^\s*#\s*include\s*[<"]([^">]+)[">]')) {
            $ref = $hit.Groups[1].Value.Replace('\', '/') -replace '^\./', ''
            if ($paths.ContainsKey($folder + $ref)) { $ref = $folder + $ref }
            if ($key -eq 'Engine/Core/MikuEngine.cpp' -and $ref -eq 'Rendering/Renderer/Renderer.h') { continue }
            if (-not $paths.ContainsKey($ref) -or $origin.ContainsKey($ref)) { continue }
            $origin[$ref] = "$($origin[$key]) -> $ref"
            if ($ref -match ('^(?:Rendering/(?:RenderBackend/|RenderGraph/|Renderer/Renderer\.h|Shader/ShaderLibrary\.h)|' + $internalRenderer + ')')) {
                $violations.Add("Game code reaches a render implementation header via $($origin[$ref])")
                continue
            }
            $queue.Enqueue($ref)
        }
    }
}
Check-GameIncludes

if ($violations.Count) {
    $violations | ForEach-Object { [Console]::Error.WriteLine($_) }
    exit 1
}
Write-Host 'Renderer and editor dependency checks passed.'
exit 0
