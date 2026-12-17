[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$workspace = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../..')).Path
$dist = Join-Path $workspace 'Build\Bin\Dist'
$launcher = 'MikuEditorLauncher.exe'
$versions = Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'Programs\MIKUEngine\Versions'
$startMenu = [Environment]::GetFolderPath('Programs')
$shortcut = Join-Path $startMenu 'MikuEditor.lnk'
$shortcutDescription = 'MIKUEngine editor (local build)'

function Get-PackageDigest([string]$directory, [string[]]$paths) {
    $manifest = foreach ($relative in $paths) {
        $file = Join-Path $directory $relative
        $hash = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
        $zone = Get-Item -LiteralPath $file -Stream Zone.Identifier -ErrorAction SilentlyContinue
        $origin = if ($zone) { (Get-FileHash -LiteralPath ($file + ':Zone.Identifier') -Algorithm SHA256).Hash } else { '-' }
        "$relative|$hash|$origin"
    }
    $sha = [Security.Cryptography.SHA256]::Create()
    try {
        $bytes = [Text.Encoding]::UTF8.GetBytes(($manifest -join "`n"))
        return [BitConverter]::ToString($sha.ComputeHash($bytes)).Replace('-', '').ToLowerInvariant()
    } finally { $sha.Dispose() }
}

# The Dist build owns the resource manifest. Install its staged directories and any root runtime DLLs.
$files = @((Get-Item -LiteralPath (Join-Path $dist $launcher))) + @(Get-ChildItem -LiteralPath $dist -File -Filter '*.dll')
foreach ($directory in 'D3D12', 'Shaders', 'EditorContent') {
    $resources = @(Get-ChildItem -LiteralPath (Join-Path $dist $directory) -File -Recurse)
    if (!$resources.Count) { Write-Error "Empty Dist directory '$directory'. Rebuild the editor before installing." }
    $files += $resources
}
$toolDirectory = Join-Path $dist 'Tools'
if (Test-Path -LiteralPath $toolDirectory -PathType Container) {
    if ((Test-Path -LiteralPath (Join-Path $toolDirectory 'MmdMotionImporter.exe')) -and
        !(Test-Path -LiteralPath (Join-Path $toolDirectory 'MmdMotionImporter-Licenses.txt') -PathType Leaf)) {
        Write-Error 'The packaged MMD importer is missing its license notice.'
    }
    $files += @(Get-ChildItem -LiteralPath $toolDirectory -File -Recurse)
}
$paths = @($files | ForEach-Object { $_.FullName.Substring($dist.Length + 1) } | Sort-Object -Unique)
$digest = Get-PackageDigest $dist $paths
$release = Join-Path $versions $digest
$target = Join-Path $release $launcher
$shell = New-Object -ComObject WScript.Shell
if (Test-Path -LiteralPath $shortcut) {
    $existing = $shell.CreateShortcut($shortcut)
    if ($existing.Description -ne $shortcutDescription -or
        !$existing.TargetPath.StartsWith(($versions + '\'), [StringComparison]::OrdinalIgnoreCase)) {
        Write-Error "A different shortcut already exists at '$shortcut'."
    }
}

[void][IO.Directory]::CreateDirectory($versions)
if (!(Test-Path -LiteralPath $release)) {
    $staging = Join-Path $versions ('.install-' + [guid]::NewGuid().ToString('N'))
    [void][IO.Directory]::CreateDirectory($staging)
    try {
        foreach ($relative in $paths) {
            $copy = Join-Path $staging $relative
            [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($copy))
            # Windows copies the NTFS streams together with the file.
            [IO.File]::Copy((Join-Path $dist $relative), $copy, $false)
        }
        if ((Get-PackageDigest $staging $paths) -ne $digest) {
            Write-Error 'The copied files or their origin information changed during installation.'
        }
        [IO.Directory]::Move($staging, $release)
    } finally {
        if (Test-Path -LiteralPath $staging) {
            $temporary = Get-Item -LiteralPath $staging
            if ($temporary.Parent.FullName -eq $versions -and $temporary.Name -match '^\.install-[0-9a-f]{32}$' -and
                !($temporary.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
                Remove-Item -LiteralPath $temporary.FullName -Recurse -Force
            }
        }
    }
} elseif ((Get-PackageDigest $release $paths) -ne $digest) {
    Write-Error "The installed package at '$release' differs from this build. The existing shortcut was retained."
}

# Switching the shortcut last leaves the previous release usable even while its editor is open.
if (!$existing -or $existing.TargetPath -ne $target -or $existing.WorkingDirectory -ne $workspace) {
    [void][IO.Directory]::CreateDirectory($startMenu)
    $pending = Join-Path $startMenu ('.MikuEditor-' + [guid]::NewGuid().ToString('N') + '.lnk')
    try {
        if ($existing) { [IO.File]::Copy($shortcut, $pending, $false) }
        $link = $shell.CreateShortcut($pending)
        $link.TargetPath = $target
        $link.WorkingDirectory = $workspace
        $link.Description = $shortcutDescription
        $link.IconLocation = "$target,0"
        $link.Save()
        if ($existing) { [IO.File]::Replace($pending, $shortcut, [Management.Automation.Language.NullString]::Value) }
        else { [IO.File]::Move($pending, $shortcut) }
    } finally { if ([IO.File]::Exists($pending)) { [IO.File]::Delete($pending) } }
}
[pscustomobject]@{ Launcher = $target; Shortcut = $shortcut; WorkingDirectory = $workspace; Files = $paths.Count }
