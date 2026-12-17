[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release', 'Dist')]
    [string]$Configuration = 'Dist'
)

$ErrorActionPreference = 'Stop'
$version = '1.46.145'
$expectedHash = '7a63c340d03b0e44a6edfc24999aaffc1c59a5b1620527bb6a3f33251c6e89df'
$name = "RenderDocBread-$version-win-x64.zip"
$url = "https://github.com/Straw1997/renderdocBread/releases/download/v$version/$name"
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$cache = Join-Path $root 'Build/Dependencies'
$archive = Join-Path $cache $name
$tools = Join-Path $root "Build/Bin/$Configuration/Tools"
$bundle = Join-Path $tools 'RenderDocBread'
$receipt = Join-Path $bundle '.miku-release'
$requiredFiles = 'renderdoc.dll', 'RenderDocBread.exe', 'RenderDocBread.portable', 'RenderDocBread.manifest.json'

function Test-BundleFiles([string]$directory) {
    foreach ($file in $requiredFiles) {
        if (![IO.File]::Exists((Join-Path $directory $file))) { return $false }
    }
    return $true
}

# Parallel builds of different configurations share one verified download.
$lock = [Threading.Mutex]::new($false, 'Local\MIKUEngine.RenderDocBread.Setup')
try { [void]$lock.WaitOne() } catch [Threading.AbandonedMutexException] { }
try {
    if ([IO.File]::Exists($receipt) -and [IO.File]::ReadAllText($receipt).Trim() -eq $expectedHash -and (Test-BundleFiles $bundle)) {
        return
    }
    [void][IO.Directory]::CreateDirectory($cache)
    if (![IO.File]::Exists($archive) -or (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $expectedHash) {
        $download = "$archive.download"
        Write-Host "Downloading RenderDocBread $version (Windows x64)..."
        & curl.exe --fail --location --retry 2 --connect-timeout 20 --silent --show-error --output $download $url
        if ($LASTEXITCODE -ne 0) { throw "Could not download $url (curl exit $LASTEXITCODE)." }
        if ((Get-FileHash -LiteralPath $download -Algorithm SHA256).Hash -ne $expectedHash) { throw "SHA-256 mismatch for $name." }
        Move-Item -LiteralPath $download -Destination $archive -Force
    }

    # Extract completely before publishing. Keep a previous installation in the build cache when replacing it.
    $staging = Join-Path $cache ('.unpack-bread-' + [guid]::NewGuid().ToString('N'))
    $stagedBundle = Join-Path $staging 'RenderDocBread'
    [void][IO.Directory]::CreateDirectory($tools)
    try {
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        [IO.Compression.ZipFile]::ExtractToDirectory($archive, $staging)
        if (!(Test-BundleFiles $stagedBundle)) { throw "Incomplete RenderDocBread package: $archive" }
        [IO.File]::WriteAllText((Join-Path $stagedBundle '.miku-release'), $expectedHash)
        # These files are also MSBuild outputs. Preserve their contents while recording this installation time.
        foreach ($file in $requiredFiles) { [IO.File]::SetLastWriteTimeUtc((Join-Path $stagedBundle $file), [DateTime]::UtcNow) }
        $previous = $null
        if ([IO.Directory]::Exists($bundle)) {
            $previous = Join-Path $cache ('previous-RenderDocBread-' + [guid]::NewGuid().ToString('N'))
            [IO.Directory]::Move($bundle, $previous)
        }
        try { [IO.Directory]::Move($stagedBundle, $bundle) }
        catch {
            if ($previous) { [IO.Directory]::Move($previous, $bundle) }
            throw
        }
        Write-Host "RenderDocBread $version is ready at $bundle"
    } finally {
        if ([IO.Directory]::Exists($staging)) {
            $temp = Get-Item -LiteralPath $staging
            if ($temp.Parent.FullName -eq [IO.Path]::GetFullPath($cache) -and $temp.Name -match '^\.unpack-bread-[0-9a-f]{32}$' -and
                !($temp.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
                Remove-Item -LiteralPath $temp.FullName -Recurse -Force
            }
        }
    }
} finally {
    $lock.ReleaseMutex()
    $lock.Dispose()
}
