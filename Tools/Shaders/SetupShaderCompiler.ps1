[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$specification = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'ShaderCompiler.json') -Raw | ConvertFrom-Json
$dependencyRoot = Join-Path $PSScriptRoot '../../Build/Dependencies/DirectXShaderCompiler'
$package = Join-Path $dependencyRoot ($specification.version + '.zip')
$directory = Join-Path $dependencyRoot $specification.version
New-Item -ItemType Directory -Force -Path $dependencyRoot | Out-Null
if (!(Test-Path -LiteralPath $package -PathType Leaf)) {
    Invoke-WebRequest -UseBasicParsing -Uri $specification.url -OutFile $package
}
if ((Get-FileHash -LiteralPath $package -Algorithm SHA256).Hash -ne $specification.sha256) {
    Write-Error "DXC archive verification failed: $package"
}
$files = @('dxc.exe', 'dxcompiler.dll', 'dxil.dll')
$receiptFile = Join-Path $directory 'verified-binaries.json'
$valid = Test-Path -LiteralPath $receiptFile
if ($valid) {
    $receipt = Get-Content -LiteralPath $receiptFile -Raw | ConvertFrom-Json
    foreach ($file in $files) {
        $path = Join-Path $directory "bin/x64/$file"
        if (!(Test-Path -LiteralPath $path -PathType Leaf) -or
            (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $receipt.$file) { $valid = $false; break }
    }
}
if (!$valid) {
    Expand-Archive -LiteralPath $package -DestinationPath $directory -Force
    $hashes = @{}
    foreach ($file in $files) {
        $hashes[$file] = (Get-FileHash -LiteralPath (Join-Path $directory "bin/x64/$file") -Algorithm SHA256).Hash
    }
    $hashes | ConvertTo-Json | Set-Content -LiteralPath $receiptFile -Encoding UTF8
}
# This script is also queried by Premake. Standard output contains only the executable path.
(Get-Item -LiteralPath (Join-Path $directory 'bin/x64/dxc.exe')).FullName
