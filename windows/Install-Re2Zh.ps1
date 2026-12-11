[CmdletBinding()]
param(
    [ValidateSet('Install','Restore')][string]$Action='Install',
    [string]$SteamGame
)
$ErrorActionPreference='Stop'
$stockName='4249110_Launcher.exe'
$stockHash='72f14437d79367bef6ec88a9c35bc0c2d796097ac527fcda6a40a104644f758b'
$releaseFile=Join-Path $PSScriptRoot 'release.json'
$release=Get-Content -LiteralPath $releaseFile -Raw | ConvertFrom-Json
if ($release.format -ne 1 -or $release.native -cnotmatch '\A[0-9a-f]{64}\z' -or
    $release.shim -cnotmatch '\A[0-9a-f]{64}\z' -or $release.manifest -cnotmatch '\A[0-9a-f]{64}\z') {
    throw 'Invalid installer manifest.'
}
if (!$SteamGame) {
    Add-Type -AssemblyName System.Windows.Forms
    $dialog=New-Object Windows.Forms.FolderBrowserDialog
    try {
        $dialog.Description='Select the Steam game folder containing 4249110_Launcher.exe'
        $dialog.ShowNewFolderButton=$false
        $steam=(Get-ItemProperty -LiteralPath 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue).SteamPath
        if ($steam) {
            $guess=Join-Path $steam 'steamapps\common\4249110_Biohazard2'
            if (Test-Path -LiteralPath $guess -PathType Container) { $dialog.SelectedPath=$guess }
        }
        if ($dialog.ShowDialog() -ne [Windows.Forms.DialogResult]::OK) { return }
        $SteamGame=$dialog.SelectedPath
    } finally { $dialog.Dispose() }
}
$root=(Get-Item -LiteralPath $SteamGame).FullName
$shim=Join-Path $PSScriptRoot 'launcher.exe'
$transaction=Join-Path $PSScriptRoot 'Update-SteamLauncher.ps1'
if ($Action -eq 'Restore') {
    & $transaction -Action Restore -SteamGame $root -ShimSha256 $release.shim
    Write-Host 'Original Steam launcher restored. The separate Chinese directory and save files were kept.'
    return
}
if (Get-Process LeonJ,ClaireJ,4249110_Launcher,4249110_Launcher.re2zh-stock -ErrorAction SilentlyContinue) {
    throw 'Close Resident Evil 2 and its launcher before installing.'
}
function CheckHash([string]$file, [string]$expected) {
    $p=Get-Item -LiteralPath $file -Force
    if ($p.PSIsContainer -or $p.Attributes -band [IO.FileAttributes]::ReparsePoint -or
        (Get-FileHash -LiteralPath $p.FullName -Algorithm SHA256).Hash -ne $expected) {
        throw ('Unsupported or changed file: ' + $p.Name)
    }
}
CheckHash (Join-Path $root $stockName) $stockHash
CheckHash $shim $release.shim
$runtime=Join-Path $PSScriptRoot 'd3d9.dll'
CheckHash $runtime $release.native
$base=Join-Path $PSScriptRoot 'base'
CheckHash (Join-Path $base 'manifest.json') $release.manifest
$dest=Join-Path $root 're2zh'
if ((Test-Path -LiteralPath $dest) -or
    (Test-Path -LiteralPath (Join-Path $root '4249110_Launcher.re2zh-stock.exe'))) {
    throw 'An existing Chinese copy or launcher backup is present. Nothing was replaced.'
}
$python=Join-Path $PSScriptRoot 'python\python.exe'
$core=Join-Path $PSScriptRoot 'python\rebuild.py'
& $python -I -B $core --stock $root --base-pack $base --dest $dest --native $runtime --native-sha $release.native
if ($LASTEXITCODE -ne 0) { throw 'Chinese copy was not verified; launcher unchanged.' }
try {
    & $transaction -Action Install -SteamGame $root -ShimSha256 $release.shim -Shim $shim
} catch {
    # Never delete the rebuilt game or any saves in failure handling.
    throw ('Launcher installation did not finish. The separate Chinese copy was left intact. ' + $_.Exception.Message)
}
Write-Host 'Ready. Start the game from Steam, then select Simplified Chinese.'
