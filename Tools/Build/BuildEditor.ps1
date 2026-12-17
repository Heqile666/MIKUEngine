[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release', 'Dist')]
    [string]$Configuration = 'Dist',
    [switch]$GenerateOnly,
    [switch]$WithTests,
    [switch]$Run
)

$ErrorActionPreference = 'Stop'

function Find-BuildTools {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (!(Test-Path -LiteralPath $vswhere)) {
        Write-Error 'Install Visual Studio or Build Tools 2022 with the Desktop development with C++ workload.'
    }
    $installations = & $vswhere -version '[17.0,18.0)' -products '*' -requires Microsoft.Component.MSBuild Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    foreach ($installation in $installations) {
        $msbuild = Join-Path $installation 'MSBuild\Current\Bin\amd64\MSBuild.exe'
        $toolsets = Join-Path $installation 'VC\Tools\MSVC'
        if (!(Test-Path -LiteralPath $msbuild) -or !(Test-Path -LiteralPath $toolsets)) { continue }

        # Some side-by-side toolsets contain headers only. Select one complete x64 toolset.
        $versions = Get-ChildItem -LiteralPath $toolsets -Directory |
            Where-Object { $_.Name -match '^14\.[34]\d\.\d+$' } |
            Sort-Object { [version]$_.Name } -Descending
        foreach ($version in $versions) {
            $missing = @('bin\Hostx64\x64\cl.exe', 'bin\Hostx64\x64\link.exe', 'include\vector', 'lib\x64\msvcprt.lib') |
                Where-Object { !(Test-Path -LiteralPath (Join-Path $version.FullName $_) -PathType Leaf) }
            if (!$missing) {
                return @{ MSBuild = $msbuild; Version = $version.Name }
            }
        }
    }
    Write-Error 'No complete VS 2022 x64 MSVC v143 toolset was found. Install MSVC v143 and MSBuild in Visual Studio Installer.'
}

function Get-ProjectGenerator {
    # Premake opens Lua files with UTF-8 paths through the Windows CRT.
    $vendor = Get-Item -LiteralPath 'ThirdParty\premake\premake5.exe'
    $manifest = Get-Item -LiteralPath (Join-Path $PSScriptRoot 'WindowsUtf8.manifest')
    $directory = New-Item -ItemType Directory -Force -Path 'Build\Tools\Premake'
    $generator = Join-Path $directory.FullName 'premake5.exe'
    if ((Test-Path -LiteralPath $generator -PathType Leaf) -and
        (Get-Item -LiteralPath $generator).LastWriteTimeUtc -gt $vendor.LastWriteTimeUtc -and
        (Get-Item -LiteralPath $generator).LastWriteTimeUtc -gt $manifest.LastWriteTimeUtc) { return $generator }

    $kits = (Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots').KitsRoot10
    $mt = Get-ChildItem -Path (Join-Path $kits 'bin\10.*\x64\mt.exe') -File |
        Sort-Object { [version]$_.Directory.Parent.Name } -Descending | Select-Object -First 1
    if (!$mt) { throw 'Windows SDK x64 manifest tool (mt.exe) is required to prepare Premake.' }
    Copy-Item -LiteralPath $vendor.FullName -Destination $generator -Force
    & $mt.FullName -nologo "-inputresource:$($vendor.FullName);#1" -manifest $manifest.FullName "-outputresource:$generator;#1"
    if ($LASTEXITCODE) { throw 'Cannot set the UTF-8 code page for Premake.' }
    return $generator
}

if ($GenerateOnly -and ($WithTests -or $Run)) {
    Write-Error '-GenerateOnly cannot be combined with -WithTests or -Run.'
}

$repoRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
Push-Location -LiteralPath $repoRoot
try {
    $buildTools = Find-BuildTools
    Write-Host 'Preparing submodules and DirectX 12 runtime...'
    & git submodule update --init --recursive
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    & "$PSScriptRoot\..\Setup\SetupDX12Runtime.ps1"
    & "$PSScriptRoot\..\Shaders\SetupShaderCompiler.ps1" | Out-Null

    $generator = Get-ProjectGenerator
    & $generator vs2022
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    if ($GenerateOnly) { return }

    if ($WithTests) {
        & "$repoRoot\Tests\CheckRenderingBoundaries.ps1"
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }

    $project = if ($WithTests) { 'MIKUEngine.sln' } else { 'Build\VS\MikuEditorLauncher.vcxproj' }
    # MSBuild parallelizes projects and cl.exe parallelizes translation units inside each project.
    $compilerJobs = [Math]::Min(6, [Environment]::ProcessorCount)
    Write-Host "Building $project ($Configuration, x64, MSVC $($buildTools.Version))..."
    & $buildTools.MSBuild $project '/t:Build' "/p:Configuration=$Configuration" '/p:Platform=x64' `
        "/p:VCToolsVersion=$($buildTools.Version)" '/p:PreferredToolArchitecture=x64' "/p:CL_MPCount=$compilerJobs" '/m:2' '/nologo' '/v:minimal'
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    $editor = Get-Item -LiteralPath "Build\Bin\$Configuration\MikuEditorLauncher.exe"
    Write-Host "Editor: $($editor.FullName)"
    if ($Run) { Start-Process -FilePath $editor.FullName -WorkingDirectory $repoRoot }
} finally {
    Pop-Location
}
