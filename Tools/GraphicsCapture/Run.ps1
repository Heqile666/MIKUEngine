[CmdletBinding()]
param(
    [Parameter(Mandatory)]
    [ValidateSet('Inspect', 'Probe', 'Export', 'Verify', 'Package', 'Catalog')]
    [string]$Action,
    [string]$Capture,
    [Parameter(Mandatory)]
    [string]$OutputDirectory,
    [string]$SelectionFile,
    [string]$Events,
    [string]$PythonPath,
    [string]$ToolRoot,
    [ValidateSet('Debug', 'Release', 'Dist')]
    [string]$Configuration = 'Dist'
)

$ErrorActionPreference = 'Stop'
$repository = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$output = [IO.Path]::GetFullPath($OutputDirectory)

if ($Action -in 'Package', 'Catalog') {
    $script = if ($Action -eq 'Package') { 'BuildMeshPackage.py' } else { 'CreateCatalog.py' }
    $arguments = @('-3.12', (Join-Path $PSScriptRoot $script), $output)
    if ($Action -eq 'Package') { $arguments += @('--bread-source', (Join-Path $repository 'ThirdParty/RenderDocBread')) }
    & py @arguments
    exit $LASTEXITCODE
}

if (!$Capture -or ![IO.File]::Exists($Capture)) {
    Write-Error 'Specify an existing .rdc with -Capture.'
    exit 1
}
if ($Action -eq 'Export' -and (!$SelectionFile -or ![IO.File]::Exists($SelectionFile))) {
    Write-Error 'Export requires a capture-hash-bound -SelectionFile.'
    exit 1
}
if ($Action -eq 'Probe' -and !$Events) {
    Write-Error 'Probe requires -Events, for example 602,621.'
    exit 1
}
if (!$ToolRoot) { $ToolRoot = Join-Path $repository "Build/Bin/$Configuration/Tools/RenderDocBread" }
if (!$PythonPath) {
    $PythonPath = & py -3.6 -c 'import sys; print(sys.executable)'
    if ($LASTEXITCODE -ne 0) {
        Write-Error 'RenderDocBread v1.46.145 requires Python 3.6 for its replay binding. Use -PythonPath to select it.'
        exit 1
    }
}
$arguments = @((Join-Path $PSScriptRoot 'CaptureResources.py'), $Action.ToLowerInvariant(),
    [IO.Path]::GetFullPath($Capture), '--tool-root', [IO.Path]::GetFullPath($ToolRoot), '--output', $output)
if ($Action -eq 'Export') { $arguments += @('--selection', [IO.Path]::GetFullPath($SelectionFile)) }
if ($Action -eq 'Probe') { $arguments += @('--events', $Events) }
$previousEncoding = $env:PYTHONIOENCODING
try {
    $env:PYTHONIOENCODING = 'utf-8'
    & $PythonPath @arguments
    $result = $LASTEXITCODE
}
finally {
    $env:PYTHONIOENCODING = $previousEncoding
}
exit $result
