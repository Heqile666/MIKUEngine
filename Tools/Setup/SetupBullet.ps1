param()
$ErrorActionPreference = 'Stop'

# Same unmodified Bullet source archive as Tools/MmdMotion/CMakeLists.txt.
$archive = 'bullet_3.24+dfsg.orig.tar.xz'
$sha256 = '43c1edae2024ba18bb5d7bfd3bb2394b066a79151a29789504a2d8efcdc333d7'
$cache = New-Item -ItemType Directory -Force -Path (Join-Path $PSScriptRoot '../../Build/Dependencies')
Push-Location -LiteralPath $cache.FullName
try {
    if (!(Test-Path -LiteralPath $archive -PathType Leaf) -or
        (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $sha256) {
        $download = "$archive.$([guid]::NewGuid()).tmp"
        try {
            Invoke-WebRequest -UseBasicParsing -Uri "https://deb.debian.org/debian/pool/main/b/bullet/$archive" -OutFile $download
            if ((Get-FileHash -LiteralPath $download -Algorithm SHA256).Hash -ne $sha256) {
                throw 'Bullet 3.24 source checksum mismatch.'
            }
            Move-Item -LiteralPath $download -Destination $archive -Force
        } finally {
            if (Test-Path -LiteralPath $download) { Remove-Item -LiteralPath $download }
        }
    }
    # Extract only the rigid-body modules and their license. Archive timestamps
    # are stable, so regenerating projects does not invalidate all object files.
    # Premake runs under WOW64. Its redirected 32-bit tar rejects this XZ stream.
    $tar = if ([Environment]::Is64BitProcess) { "$env:windir\System32\tar.exe" } else { "$env:windir\Sysnative\tar.exe" }
    & $tar -xf $archive bullet3-3.24/LICENSE.txt `
        bullet3-3.24/src/btBulletCollisionCommon.h bullet3-3.24/src/btBulletDynamicsCommon.h `
        bullet3-3.24/src/LinearMath bullet3-3.24/src/BulletCollision bullet3-3.24/src/BulletDynamics
    if ($LASTEXITCODE) { throw 'Cannot extract Bullet 3.24 using tar.exe.' }
} finally {
    Pop-Location
}
