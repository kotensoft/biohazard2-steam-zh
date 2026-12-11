[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('Install','Restore')][string]$Action,
    [Parameter(Mandatory)][string]$SteamGame,
    [Parameter(Mandatory)][ValidatePattern('\A[0-9a-fA-F]{64}\z')][string]$ShimSha256,
    [string]$Shim
)

$ErrorActionPreference = 'Stop'
$StockSha256 = '72f14437d79367bef6ec88a9c35bc0c2d796097ac527fcda6a40a104644f758b'

function PlainPath([string]$path, [bool]$directory) {
    $p = Get-Item -LiteralPath $path -Force
    if ($p.PSIsContainer -ne $directory) { throw 'Unexpected file type.' }
    for ($entry = $p; $null -ne $entry; ) {
        if ($entry.Attributes -band [IO.FileAttributes]::ReparsePoint) {
            throw 'Linked directories or files are not supported.'
        }
        if ($entry -is [IO.DirectoryInfo]) { $entry = $entry.Parent }
        else { $entry = $entry.Directory }
    }
    return $p.FullName
}

function Digest([string]$path) {
    $p = PlainPath $path $false
    return (Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash.ToLowerInvariant()
}

if ($ShimSha256 -eq $StockSha256) { throw 'The replacement and original hashes must differ.' }
$root = PlainPath $SteamGame $true
$live = Join-Path $root '4249110_Launcher.exe'
$backup = Join-Path $root '4249110_Launcher.re2zh-stock.exe'
$staged = Join-Path $root ('.re2zh-stage-' + [guid]::NewGuid().ToString('N') + '.exe')
$retired = Join-Path $root ('.re2zh-restore-' + [guid]::NewGuid().ToString('N') + '.exe')

if (Get-Process -Name '4249110_Launcher','4249110_Launcher.re2zh-stock','LeonJ','ClaireJ' -ErrorAction SilentlyContinue) {
    throw 'Close the game and its launcher before continuing.'
}
if ($Action -eq 'Install') {
    if (!$Shim) { throw 'The built launcher is required.' }
    $payload = PlainPath $Shim $false
    if ((Digest $payload) -ne $ShimSha256) { throw 'Replacement launcher does not match the build hash.' }
    if ((Digest $live) -ne $StockSha256) { throw 'Steam launcher is not a supported original. Nothing changed.' }
    if (Test-Path -LiteralPath $backup) { throw 'A launcher backup already exists. Nothing changed.' }
} else {
    if ((Digest $live) -ne $ShimSha256) { throw 'Installed launcher is not this build. Nothing changed.' }
    if ((Digest $backup) -ne $StockSha256) { throw 'Original launcher backup is not valid. Nothing changed.' }
    $payload = $backup
}

try {
    [IO.File]::Copy($payload, $staged, $false)
    if ($Action -eq 'Install') {
        if ((Digest $staged) -ne $ShimSha256 -or (Digest $live) -ne $StockSha256 -or
                (Test-Path -LiteralPath $backup)) { throw 'Launcher changed during preparation.' }
        [IO.File]::Replace($staged, $live, $backup)
        if ((Digest $live) -ne $ShimSha256 -or (Digest $backup) -ne $StockSha256) {
            throw 'Installation could not be verified. The previous launcher is retained as a backup.'
        }
        Write-Output 'INSTALLED'
    } else {
        if ((Digest $staged) -ne $StockSha256 -or (Digest $live) -ne $ShimSha256 -or
                (Digest $backup) -ne $StockSha256) { throw 'Launcher changed during preparation.' }
        [IO.File]::Replace($staged, $live, $retired)
        if ((Digest $live) -ne $StockSha256 -or (Digest $retired) -ne $ShimSha256) {
            throw 'Restore could not be verified. Both previous files have been retained.'
        }
        # Both names contain only hash-verified launcher files, not user data.
        Remove-Item -LiteralPath $retired,$backup
        Write-Output 'RESTORED'
    }
} finally {
    if (Test-Path -LiteralPath $staged) { Remove-Item -LiteralPath $staged }
}
