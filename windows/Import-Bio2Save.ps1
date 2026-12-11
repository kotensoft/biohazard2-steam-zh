[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Source,
    [Parameter(Mandatory)][string]$ChineseGame,
    [switch]$Apply
)

$ErrorActionPreference = 'Stop'
$Pattern = '\A(?:\u30ec\u30aa\u30f3|\u30af\u30ec\u30a2)[\uff11\uff12]\uff3f[\uff10-\uff19]{2}\uff3f[^/\\:*?"<>|\x00-\x1f]{1,70}\.BIOHAZARD2\z'
$BadName = '[/\\:*?"<>|\x00-\x1f]'

function StrictEncoding([int]$page) {
    [Text.Encoding]::GetEncoding($page,[Text.EncoderFallback]::ExceptionFallback,[Text.DecoderFallback]::ExceptionFallback)
}
function SameBytes([byte[]]$a, [byte[]]$b) {
    [Convert]::ToBase64String($a) -ceq [Convert]::ToBase64String($b)
}
function Ordinary([string]$path, [bool]$dir) {
    $item = Get-Item -LiteralPath $path -Force
    if ($item.PSIsContainer -ne $dir) { throw 'Unexpected file or folder type.' }
    if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Linked files and folders are not supported.' }
    $parent = if ($dir) { $item.Parent } else { $item.Directory }
    while ($null -ne $parent) {
        if ($parent.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Linked files and folders are not supported.' }
        $parent = $parent.Parent
    }
    $item.FullName
}
function KnownSave([string]$path) {
    $full = Ordinary $path $false
    $f = [IO.File]::Open($full,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
    try {
        if ($f.Length -ne 2048) { throw 'Expected a 2048-byte classic Steam Japanese save.' }
        $data = New-Object byte[] 2048
        $pos = 0
        while ($pos -lt $data.Length) {
            $n = $f.Read($data,$pos,$data.Length-$pos)
            if (!$n) { throw 'Unexpected end of save file.' }
            $pos += $n
        }
        if ($data[0] -ne 0x53 -or $data[1] -ne 0x43) { throw 'Unrecognized classic Steam save header.' }
        return ,$data
    } finally { $f.Dispose() }
}

$Source = Ordinary $Source $false
$root = Ordinary $ChineseGame $true
$jp = Ordinary (Join-Path $root 'japanese') $true
$dest = Ordinary (Join-Path $jp 'zh-saves') $true
$marker = Ordinary (Join-Path $jp 're2zh-windows.v1') $false
if ([IO.FileInfo]::new($marker).Length -ne 17 -or
    !(SameBytes ([IO.File]::ReadAllBytes($marker)) ([Text.Encoding]::ASCII.GetBytes("RE2ZH-WINDOWS-V1" + [char]10)))) {
    throw 'Not the independent Windows Chinese edition.'
}
if ([IO.Path]::GetDirectoryName($Source) -ieq $dest) { throw 'Select a save outside this Chinese save folder.' }
if (Get-Process LeonJ,ClaireJ -ErrorAction SilentlyContinue) { throw 'Close the game before importing.' }

$jpCode = StrictEncoding 932
# The classic native engine opens saves through the active Windows ANSI page.
$nativeCode = StrictEncoding ([Text.Encoding]::Default.CodePage)
$leaf = [IO.Path]::GetFileName($Source)
if ($leaf -match $Pattern) {
    $raw = $jpCode.GetBytes($leaf)
} else {
    $raw = $null
    foreach ($enc in @($nativeCode,(StrictEncoding 936))) {
        try {
            $candidate = $enc.GetBytes($leaf)
            $decoded = $jpCode.GetString($candidate)
            if ($decoded -match $Pattern -and $enc.GetString($candidate) -ceq $leaf -and
                (SameBytes ($jpCode.GetBytes($decoded)) $candidate)) { $raw = $candidate; break }
        } catch [Text.EncoderFallbackException] {} catch [Text.DecoderFallbackException] {}
    }
    if ($null -eq $raw) { throw 'Unrecognized classic Steam Japanese save filename.' }
}
try { $targetName = $nativeCode.GetString($raw) }
catch { throw 'This Windows ANSI code page cannot represent the game save filename without loss.' }
if ($targetName -match $BadName -or !($targetName.EndsWith('.BIOHAZARD2',[StringComparison]::OrdinalIgnoreCase)) -or
    !(SameBytes ($nativeCode.GetBytes($targetName)) $raw)) { throw 'The Windows save filename would not round-trip safely.' }
$target = Join-Path $dest $targetName
$data = KnownSave $Source
if (Test-Path -LiteralPath $target) {
    if (!(SameBytes (KnownSave $target) $data)) { throw 'An existing save in this slot differs; nothing overwritten.' }
    Write-Output 'ALREADY-PRESENT'
    return
}
if (!$Apply) { Write-Output 'PREVIEW: valid save; no file copied.'; return }
$stage = Join-Path $dest ('.re2zh-import-' + [Guid]::NewGuid().ToString('N') + '.tmp')
try {
    $f = [IO.File]::Open($stage,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try { $f.Write($data,0,$data.Length); $f.Flush($true) } finally { $f.Dispose() }
    [IO.File]::Move($stage,$target)
    Write-Output 'COPIED'
} finally {
    if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage }
}
