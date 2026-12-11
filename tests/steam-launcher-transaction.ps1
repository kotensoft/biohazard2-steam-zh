[CmdletBinding()]
param([Parameter(Mandatory)][string]$OriginalLauncher)
$ErrorActionPreference = 'Stop'
$stockSha = '72f14437d79367bef6ec88a9c35bc0c2d796097ac527fcda6a40a104644f758b'
$tool = Join-Path (Split-Path -Parent $PSScriptRoot) 'windows\Update-SteamLauncher.ps1'
function Hash($p) { (Get-FileHash -LiteralPath $p).Hash.ToLowerInvariant() }
function Assert($condition, [string]$label) {
    if (!$condition) { throw "FAIL: $label" }
    Write-Output "PASS: $label"
}
function Reject([scriptblock]$operation) {
    try { & $operation | Out-Null } catch { return $true }
    return $false
}
if ((Hash $OriginalLauncher) -ne $stockSha) { throw 'Unsupported test input.' }
$root = Join-Path ([IO.Path]::GetTempPath()) ('re2-launcher-test-' + [guid]::NewGuid().ToString('N'))
[IO.Directory]::CreateDirectory($root) | Out-Null
try {
    $live = Join-Path $root '4249110_Launcher.exe'
    $backup = Join-Path $root '4249110_Launcher.re2zh-stock.exe'
    $shim = Join-Path $root 'not-a-real-executable.fixture'
    $save = Join-Path $root 'synthetic-save.fixture'
    [IO.File]::WriteAllText($shim,'placeholder replacement; never executed')
    [IO.File]::WriteAllText($save,'synthetic save, keep this unchanged')
    $shimSha = Hash $shim
    $saveSha = Hash $save
    [IO.File]::WriteAllText($live,'modified original')
    $modifiedSha = Hash $live
    Assert (Reject { & $tool Install $root $shimSha $shim }) 'unsupported original rejected'
    Assert ((Hash $live) -eq $modifiedSha -and !(Test-Path -LiteralPath $backup)) 'unsupported original untouched'
    [IO.File]::Copy($OriginalLauncher, $live, $true)
    Assert (Reject { & $tool Install $root ('1' * 64) $shim }) 'wrong replacement digest rejected'
    Assert ((& $tool Install $root $shimSha $shim) -eq 'INSTALLED') 'verified replacement installed'
    Assert ((Hash $live) -eq $shimSha -and (Hash $backup) -eq $stockSha) 'backup and live digests correct'
    Assert (Reject { & $tool Install $root $shimSha $shim }) 'duplicate install rejected'
    [IO.File]::WriteAllText($backup,'corrupt backup')
    Assert (Reject { & $tool Restore $root $shimSha }) 'corrupt backup rejected'
    Assert ((Hash $live) -eq $shimSha) 'corrupt backup cannot overwrite live'
    [IO.File]::Copy($OriginalLauncher, $backup, $true)
    [IO.File]::WriteAllText($live,'Steam or another tool replaced the launcher')
    $updatedSha = Hash $live
    Assert (Reject { & $tool Restore $root $shimSha }) 'unrecognized current launcher rejected'
    Assert ((Hash $live) -eq $updatedSha -and (Hash $backup) -eq $stockSha) 'unrecognized current launcher and backup untouched'
    [IO.File]::Copy($shim,$live,$true)
    Assert ((& $tool Restore $root $shimSha) -eq 'RESTORED') 'restore succeeded'
    Assert ((Hash $live) -eq $stockSha -and !(Test-Path -LiteralPath $backup)) 'byte-identical original recovered'
    Assert ((Hash $save) -eq $saveSha -and (Hash $OriginalLauncher) -eq $stockSha) 'stock input and synthetic save unchanged'
    Assert (@(Get-ChildItem -LiteralPath $root -Force).Count -eq 3) 'no temporary launcher files remain'
} finally {
    Remove-Item -LiteralPath $root -Force -Recurse
}
