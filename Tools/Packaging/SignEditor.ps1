[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release', 'Dist')]
    [string]$Configuration = 'Dist',
    [string]$CertificateThumbprint,
    [uri]$TimestampUrl
)
$ErrorActionPreference = 'Stop'
$thumbprint = ($CertificateThumbprint -replace '\s', '').ToUpperInvariant()
if ($thumbprint -notmatch '^[0-9A-F]{40}$') {
    Write-Error 'Pass -CertificateThumbprint with the 40 hexadecimal digits of your publishing certificate.'
}
if (!$TimestampUrl -or !$TimestampUrl.IsAbsoluteUri -or $TimestampUrl.Scheme -notin @('http', 'https')) {
    Write-Error 'Pass -TimestampUrl with the HTTP(S) address of your RFC 3161 timestamp service.'
}

$certificatePath = "Cert:\CurrentUser\My\$thumbprint"
if (!(Test-Path -LiteralPath $certificatePath)) {
    Write-Error "Publishing certificate $thumbprint was not found in CurrentUser\My."
}
$certificate = Get-Item -LiteralPath $certificatePath
$codeSigningOid = '1.3.6.1.5.5.7.3.3'
$usage = $certificate.Extensions['2.5.29.37']
if (!$usage -or $codeSigningOid -notin @($usage.EnhancedKeyUsages | ForEach-Object { $_.Value })) {
    Write-Error 'The selected certificate must explicitly allow Code Signing.'
}
if (!$certificate.HasPrivateKey) { Write-Error 'The selected certificate has no associated private key.' }
$now = [DateTime]::Now
if ($now -lt $certificate.NotBefore -or $now -gt $certificate.NotAfter) {
    Write-Error "The selected certificate is outside its validity period ($($certificate.NotBefore) to $($certificate.NotAfter))."
}

$launcher = (Get-Item -LiteralPath (Join-Path $PSScriptRoot '../..')).FullName
foreach ($part in @('Build', 'Bin', $Configuration, 'MikuEditorLauncher.exe')) {
    $launcher = Join-Path $launcher $part
    $item = Get-Item -LiteralPath $launcher
    if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
        Write-Error "Signing requires a local build output; a build path component is a reparse point: $launcher"
    }
}

$sdkRoot = (Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots').KitsRoot10
$signTool = Get-ChildItem -LiteralPath (Join-Path $sdkRoot 'bin') -Directory |
    Where-Object { $_.Name -match '^\d+(\.\d+)+$' } |
    Sort-Object { [version]$_.Name } -Descending |
    ForEach-Object { Join-Path $_.FullName 'x64\signtool.exe' } |
    Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } |
    Select-Object -First 1
if (!$signTool) { Write-Error 'Install the Windows SDK Signing Tools for Desktop Apps.' }

$directory = Split-Path -Parent $launcher
$staged = Join-Path $directory ("MikuEditorLauncher.signing." + [guid]::NewGuid().ToString('N') + ".exe")
[IO.File]::Copy($launcher, $staged, $false)
try {
    $originalHash = (Get-FileHash -LiteralPath $staged -Algorithm SHA256).Hash
    & $signTool sign /s My /sha1 $thumbprint /u $codeSigningOid /fd SHA256 /tr $TimestampUrl.AbsoluteUri /td SHA256 $staged
    if ($LASTEXITCODE -ne 0) { Write-Error "SignTool signing or timestamping failed (exit $LASTEXITCODE)." }

    & $signTool verify /pa /all /tw /v $staged
    if ($LASTEXITCODE -ne 0) { Write-Error "Authenticode verification failed (exit $LASTEXITCODE)." }
    $signature = Get-AuthenticodeSignature -LiteralPath $staged
    if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Thumbprint -ne $thumbprint -or !$signature.TimeStamperCertificate) {
        Write-Error 'The signed copy must have the requested publisher, a trusted Authenticode signature and a timestamp.'
    }
    if ((Get-FileHash -LiteralPath $launcher -Algorithm SHA256).Hash -ne $originalHash) {
        Write-Error 'The launcher changed during signing. Finish the build and sign its new output.'
    }
    [IO.File]::Replace($staged, $launcher, [System.Management.Automation.Language.NullString]::Value)
    Write-Output "Signed and verified $launcher ($thumbprint)."
} finally {
    if ([IO.File]::Exists($staged)) { [IO.File]::Delete($staged) }
}
