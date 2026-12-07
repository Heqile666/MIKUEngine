# Direct dependency checks for the runtime, scene renderer and editor.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$engine = Join-Path $root 'Source/MikuEngine/Source'
$editor = Join-Path $root 'Source/MikuEditor/Source'
$violations = [System.Collections.Generic.List[string]]::new()

function Check-Source($directory, $rule, $message, $skip) {
    foreach ($file in Get-ChildItem -LiteralPath $directory -File -Recurse) {
        if ($file.Extension -notin '.h', '.cpp', '.inl') { continue }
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
Check-Source (Join-Path $engine 'Engine/Scene') '\b(?:GetRenderBackend|GetRenderGraphResourcePool|GetShaderResourceIndex)\s*\(' 'World supplies scene data to the renderer; the renderer binds GPU resources.' ''
Check-Source (Join-Path $engine 'Rendering') ($include + '(?:Engine/|[^">]*MikuEditor/|(?:[^">]*/)?imgui(?:_internal)?\.h[>"])') 'Rendering cannot depend on runtime world or editor state.' ''
foreach ($layer in 'Renderer', 'RenderGraph') {
    Check-Source (Join-Path $engine "Rendering/$layer") ($include + '(?:' + $dxBackend + '|' + $native + ')') 'Use the backend-independent RHI.' ''
}
Check-Source (Join-Path $engine 'Rendering/RenderBackend') ($include + 'Rendering/(?:Renderer|RenderGraph|ShaderCompiler)/') 'The RHI cannot depend on its rendering clients.' ''

if ($violations.Count) {
    $violations | ForEach-Object { [Console]::Error.WriteLine($_) }
    exit 1
}
Write-Host 'Renderer and editor dependency checks passed.'
exit 0
