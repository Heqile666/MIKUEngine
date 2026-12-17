param()
$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$sdkRoot = Join-Path $projectRoot 'ThirdParty/D3D12SDK'
$version = '1.614.1'
$packageHash = '9880AA91602DD51DD6CF7911A2BCA7A2323513B15338573CDE014B3356EEAFF2'
# SHA-256 values of the unmodified files in the pinned NuGet package.
$files = @(
    @{ Path = 'bin/x64/D3D12Core.dll'; Entry = 'build/native/bin/x64/D3D12Core.dll'; Hash = '8A23D826B25B4329522FF451CB52B7F2B34D7F2913CFEB878371CE8BD765FE2D' }
    @{ Path = 'bin/x64/d3d12SDKLayers.dll'; Entry = 'build/native/bin/x64/d3d12SDKLayers.dll'; Hash = '10A1BB05C914FF8DCEA45B50166759EDB970677E9458C34A1A99F7E0AEE7BE87' }
    @{ Path = 'LICENSE.txt'; Entry = 'LICENSE.txt'; Hash = '5239850894610071566F7ECEE0B751FDE43C862032D92B99D7D0F596B3433EBD' }
    @{ Path = 'LICENSE-CODE.txt'; Entry = 'LICENSE-CODE.txt'; Hash = '903DF5512F7D02609FED0C780A9B704F5A3EEB6E4D84EBE42A29845C81899A3C' }
)

function Test-FileHash([string]$Path, [string]$ExpectedHash) {
    return (Test-Path -LiteralPath $Path -PathType Leaf) -and
           ((Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -eq $ExpectedHash)
}

$missing = @($files | Where-Object { !(Test-FileHash (Join-Path $sdkRoot $_.Path) $_.Hash) })
if ($missing.Count -eq 0) {
    Write-Output "Microsoft.Direct3D.D3D12 $version is ready."
    return
}

$cache = Join-Path $projectRoot 'Build/Dependencies'
New-Item -ItemType Directory -Force -Path $cache | Out-Null
$packageName = "microsoft.direct3d.d3d12.$version.nupkg"
$package = Join-Path $cache $packageName
if (!(Test-FileHash $package $packageHash)) {
    $url = "https://api.nuget.org/v3-flatcontainer/microsoft.direct3d.d3d12/$version/$packageName"
    $download = "$package.$([guid]::NewGuid()).tmp"
    for ($attempt = 1; $attempt -le 2; $attempt++) {
        try {
            Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $download
            if (!(Test-FileHash $download $packageHash)) { Write-Error 'Agility SDK download checksum mismatch.' }
            Move-Item -LiteralPath $download -Destination $package -Force
            break
        } catch {
            if ($attempt -eq 2) { Write-Error "Could not restore $packageName from $url. $_" }
            Write-Warning "Agility SDK download failed. Retrying. $_"
        } finally {
            if (Test-Path -LiteralPath $download) { Remove-Item -LiteralPath $download }
        }
    }
}

Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive = [System.IO.Compression.ZipFile]::OpenRead($package)
try {
    foreach ($file in $missing) {
        $entry = $archive.GetEntry($file.Entry)
        if (!$entry) { Write-Error "Package entry missing: $($file.Entry)" }
        $destination = Join-Path $sdkRoot $file.Path
        New-Item -ItemType Directory -Force -Path (Split-Path $destination) | Out-Null
        $temporary = "$destination.$([guid]::NewGuid()).tmp"
        try {
            [System.IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $temporary)
            Move-Item -LiteralPath $temporary -Destination $destination -Force
        } finally {
            if (Test-Path -LiteralPath $temporary) { Remove-Item -LiteralPath $temporary }
        }
    }
} finally { $archive.Dispose() }
Write-Output "Restored Microsoft.Direct3D.D3D12 $version (SDK version 614)."
