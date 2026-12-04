[CmdletBinding()]
param(
    [string]$ToolsetVersion,
    [string]$SabaSource,
    [string]$BulletSource
)

$ErrorActionPreference = 'Stop'
$projectRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$buildDir = Join-Path $projectRoot 'Build/Intermediate/Tools/MmdMotionImporter'
$arguments = @('-S', $PSScriptRoot, '-B', $buildDir, '-G', 'Visual Studio 17 2022', '-A', 'x64')
if (-not $ToolsetVersion) {
    $compiler = Get-Command cl.exe -ErrorAction SilentlyContinue
    if ($compiler -and $compiler.Source -match '[\\/]MSVC[\\/]([\d.]+)[\\/]') {
        $ToolsetVersion = $Matches[1]
    }
}
if ($ToolsetVersion) { $arguments += @('-T', "version=$ToolsetVersion") }
if ($SabaSource) { $arguments += "-DFETCHCONTENT_SOURCE_DIR_SABA=$((Resolve-Path -LiteralPath $SabaSource).Path)" }
if ($BulletSource) { $arguments += "-DFETCHCONTENT_SOURCE_DIR_BULLET=$((Resolve-Path -LiteralPath $BulletSource).Path)" }
& cmake @arguments
if ($LASTEXITCODE) { exit $LASTEXITCODE }
& cmake --build $buildDir --config Release --target MmdMotionImporter --parallel 3
exit $LASTEXITCODE
