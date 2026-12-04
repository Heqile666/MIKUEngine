param()
$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$version = '1.614.1'
$expectedHash = '9880AA91602DD51DD6CF7911A2BCA7A2323513B15338573CDE014B3356EEAFF2'
$cache = Join-Path $projectRoot 'Build\Dependencies'
New-Item -ItemType Directory -Force $cache | Out-Null
$package = Join-Path $cache "microsoft.direct3d.d3d12.$version.nupkg"
if (!(Test-Path -LiteralPath $package)) {
    Invoke-WebRequest "https://api.nuget.org/v3-flatcontainer/microsoft.direct3d.d3d12/$version/microsoft.direct3d.d3d12.$version.nupkg" -OutFile $package
}
if ((Get-FileHash -LiteralPath $package -Algorithm SHA256).Hash -ne $expectedHash) { throw 'Agility SDK package checksum mismatch' }
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive = [System.IO.Compression.ZipFile]::OpenRead($package)
try {
    $entries = @{
        'build/native/bin/x64/D3D12Core.dll' = 'bin/x64/D3D12Core.dll'
        'build/native/bin/x64/d3d12SDKLayers.dll' = 'bin/x64/d3d12SDKLayers.dll'
        'LICENSE.txt' = 'LICENSE.txt'
        'LICENSE-CODE.txt' = 'LICENSE-CODE.txt'
    }
    foreach ($name in $entries.Keys) {
        $entry = $archive.GetEntry($name)
        if (!$entry) { throw "Package entry missing: $name" }
        $destination = Join-Path $projectRoot ('ThirdParty/D3D12SDK/' + $entries[$name])
        New-Item -ItemType Directory -Force (Split-Path $destination) | Out-Null
        [System.IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $destination, $true)
    }
} finally { $archive.Dispose() }
Write-Output "Restored Microsoft.Direct3D.D3D12 $version (SDK version 614)"
