param(
    [string]$Folder = "Build/Evidence/PhysicsPaint",
    [string]$Soft = "FittedFinal.csv",
    [string]$Hair = "HairFinal.csv",
    [string]$Chain = "ChainFinal.csv"
)
$ErrorActionPreference = 'Stop'
$directory = (Resolve-Path -LiteralPath $Folder).Path
$softRows = Import-Csv -LiteralPath (Join-Path $directory $Soft)
$hairRows = Import-Csv -LiteralPath (Join-Path $directory $Hair)
$waist = Import-Csv -LiteralPath (Join-Path $directory $Chain) | Where-Object { $_.clip -eq 'jump' -and $_.group -eq 'waist' }
if ($softRows.Count -ne 128 -or $hairRows.Count -ne 127 -or $waist.Count -ne 120) { throw 'Incomplete JumpStudy traces' }
$data = @(
    ,([double[]]$softRows.VBD_skin_y_mm)
    ,([double[]]$hairRows.dftl_mm)
    ,([double[]]$waist.max_joint_extension_mm)
    ,([double[]]$waist.source_extension_mm)
)
$template = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'JumpPhysicsComparison.html'))
$video = [Convert]::ToBase64String([IO.File]::ReadAllBytes((Join-Path $directory 'Sync.mp4')))
$json = ConvertTo-Json -InputObject $data -Depth 3 -Compress
$html = $template.Replace('/*DATA*/null', $json).Replace('__MOVIE__', $video)
[IO.File]::WriteAllText((Join-Path $directory 'JumpStudy.html'), $html, [Text.UTF8Encoding]::new($false))
