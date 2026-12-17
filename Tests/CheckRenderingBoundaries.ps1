# Enforce the same module boundaries for compilation units and their public headers.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$engine = Join-Path $root 'Source/MikuEngine/Source'
$editor = Join-Path $root 'Source/MikuEditor/Source'
$violations = [System.Collections.Generic.List[string]]::new()

function Check-Source($directory, $rule, $message, $skip) {
    foreach ($file in Get-ChildItem -LiteralPath $directory -File -Recurse) {
        if ($file.Extension -notin '.h', '.hpp', '.cpp', '.inl', '.inc') { continue }
        $relative = $file.FullName.Substring($directory.Length + 1).Replace('\', '/')
        if ($skip -and $relative -match $skip) { continue }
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
$internalRenderer = 'Rendering/(?:RenderingModule\.h|Renderer/(?:RendererModule\.h|SceneRenderer\.h|Raster/|Passes/|PostProcess/|Resources/(?:ResourceUpload|ShaderArguments)\.h|Scene/SceneTextures\.h))'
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
Check-Source (Join-Path $engine 'Engine/AssetManagement') ($include + '(?:Engine/(?:Scene|Animation)/|Rendering/Renderer/(?:Scene|Passes|Raster)/)') 'Keep per-world registration in Scene/Assets.' ''
Check-Source (Join-Path $engine 'Engine/Animation') ($include + 'Engine/Scene/') 'Skinning and clip evaluation must work without a level.' ''
$editorUI = 'Framework/|(?:[^">]*/)?imgui[^/">]*\.h[>"]'
Check-Source (Join-Path $editor 'Editor/Content') ($include + '(?:Editor/(?!Content/)|' + $editorUI + ')') 'Content operations must be independent of documents and UI.' ''
Check-Source (Join-Path $editor 'Editor/Document') ($include + '(?:Editor/(?!Content/|Document/)|' + $editorUI + ')') 'Document operations cannot depend on panels, workspaces or UI.' ''
Check-Source (Join-Path $editor 'Editor/Scene') ($include + 'Editor/(?:Animation|ContentBrowser|Workspace|Private)/') 'Scene panels use asset selections and document commands.' ''
foreach ($layer in 'Scene', 'AssetManagement', 'Animation', 'Project') {
    $directory = Join-Path $engine "Engine/$layer"
    Check-Source $directory ($include + '(?:Engine/Core/(?:MikuEngine|CoreModule)|Rendering/Renderer)\.h[>"]') 'Pass render resources through World instead of including the engine host.' ''
    Check-Source $directory '\bMikuEngine\s*::\s*GetInstance\s*\(' 'Scene and asset code cannot acquire the global engine.' ''
}
Check-Source (Join-Path $engine 'Engine/Scene') '\b(?:GetRenderBackend|GetRenderGraphResourcePool|GetShaderResourceIndex)\s*\(' 'World supplies scene data to the renderer; the renderer binds GPU resources.' ''
Check-Source (Join-Path $engine 'Rendering/Shader') ($include + 'Rendering/(?:Renderer|RenderGraph|ShaderCompiler)/') 'Shared shader definitions and the shader library cannot depend on rendering clients.' ''
foreach ($layer in 'Renderer', 'RenderGraph', 'Shader') {
    Check-Source (Join-Path $engine "Rendering/$layer") ($include + '(?:' + $dxBackend + '|' + $native + ')') 'Use the backend-independent RHI.' ''
}
Check-Source (Join-Path $engine 'Rendering/RenderBackend') ($include + 'Rendering/(?:Renderer|RenderGraph|ShaderCompiler)/') 'The RHI cannot depend on its rendering clients.' ''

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
            if ($key -eq 'Engine/Core/MikuEngine.cpp' -and $ref -eq 'Rendering/Renderer.h') { continue }
            if (-not $paths.ContainsKey($ref) -or $origin.ContainsKey($ref)) { continue }
            $origin[$ref] = "$($origin[$key]) -> $ref"
            if ($ref -match ('^(?:Rendering/(?:RenderBackend/|RenderGraph/|Renderer\.h|Shader/ShaderLibrary\.h)|' + $internalRenderer + ')')) {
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
