param(
    [string]$OutputDirectory = (Join-Path $PSScriptRoot '..\Build\Shaders'),
    [string]$CompilerPath,
    [switch]$PrintCompilerPath,
    [string]$EditorBytecodeDirectory
)
$ErrorActionPreference = 'Stop'
if (!$CompilerPath) {
    $sdkRoot = (Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots').KitsRoot10
    $CompilerPath = Get-ChildItem (Join-Path $sdkRoot 'bin') -Directory |
        Where-Object { $_.Name -match '^\d+(\.\d+)+$' } |
        Sort-Object { [version]$_.Name } -Descending |
        ForEach-Object { Join-Path $_.FullName 'x64\dxc.exe' } |
        Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } |
        Select-Object -First 1
}
if (!$CompilerPath) { Write-Error 'DXC not found. Install a Windows SDK with Shader Model 6.6 support.' }
if ($PrintCompilerPath) { Write-Output $CompilerPath; return }
New-Item -ItemType Directory -Force -Path $OutputDirectory | Out-Null
$shaderDirectory = (Get-Item -LiteralPath (Join-Path $PSScriptRoot '..\Source\MikuEngine\Shaders')).FullName
if ($EditorBytecodeDirectory) {
    # The launcher project stages SDK libraries and public headers through their own copy rules.
    New-Item -ItemType Directory -Force -Path $EditorBytecodeDirectory | Out-Null
} else {
    $libraryDirectory = Join-Path $OutputDirectory 'Compiler'
    $includeDirectory = Join-Path $OutputDirectory 'Include'
    New-Item -ItemType Directory -Force -Path $libraryDirectory, $includeDirectory | Out-Null
    foreach ($library in @('dxcompiler.dll', 'dxil.dll')) {
        Copy-Item -LiteralPath (Join-Path (Split-Path $CompilerPath) $library) -Destination $libraryDirectory -Force
    }
    foreach ($include in Get-ChildItem -LiteralPath $shaderDirectory -Recurse -File) {
        if ($include.Extension -notin @('.hlsli', '.h')) { continue }
        $relative = $include.FullName.Substring($shaderDirectory.Length + 1)
        $destination = Join-Path $includeDirectory $relative
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $destination) | Out-Null
        Copy-Item -LiteralPath $include.FullName -Destination $destination -Force
    }
}

$registry = Join-Path $PSScriptRoot '../Source/MikuEngine/Source/Rendering/Renderer/BuiltinShaders.inc'
$declaration = '^MIKU_BUILTIN_SHADER\(\s*(?<id>\w+)\s*,\s*(?<stage>\w+)\s*,\s*"(?<source>[^"]+\.hlsl)"\s*,\s*(?<entry>\w+)\s*\)$'
$profiles = @{ Vertex = 'vs_6_6'; Pixel = 'ps_6_6' }
foreach ($line in Get-Content -LiteralPath $registry) {
    $line = $line.Trim()
    if (!$line -or $line.StartsWith('//')) { continue }
    if ($line -cnotmatch $declaration) { Write-Error "Invalid built-in shader declaration: $line" }
    $profile = $profiles[$Matches.stage]
    if (!$profile) { Write-Error "Unknown built-in shader stage in $line" }
    $source = Join-Path $shaderDirectory $Matches.source
    $output = Join-Path $OutputDirectory ($Matches.id + '.dxil')
    & $CompilerPath -T $profile -E $Matches.entry -HV 2021 -WX -O3 -Fo $output $source
    if ($LASTEXITCODE -ne 0) { Write-Error "Cannot compile $line" }
    if ($EditorBytecodeDirectory) { Copy-Item -LiteralPath $output -Destination $EditorBytecodeDirectory -Force }
}
