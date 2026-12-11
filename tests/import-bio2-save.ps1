$ErrorActionPreference='Stop'
$root=Join-Path ([IO.Path]::GetTempPath()) ('RE2SaveImportTest-'+[Guid]::NewGuid().ToString('N'))
$source=Join-Path $root 'source'
$game=Join-Path $root 're2zh'
$jp=Join-Path $game 'japanese'
$dst=Join-Path $jp 'zh-saves'
[void](New-Item -ItemType Directory -Path $dst,$source)
try {
    if ([Text.Encoding]::Default.CodePage -notin @(932,936)) {
        throw 'Run this filename fixture in Windows PowerShell with a tested Japanese or Chinese ANSI locale.'
    }
    $base=('レオン１＿０２＿研究所モニタ－室.BIOHAZARD2')
    $marker=[Text.Encoding]::ASCII.GetBytes("RE2ZH-WINDOWS-V1" + [char]10)
    [IO.File]::WriteAllBytes((Join-Path $jp 're2zh-windows.v1'),$marker)
    $inputFile=Join-Path $source $base
    $bytes=New-Object byte[] 2048
    $bytes[0]=0x53; $bytes[1]=0x43
    [IO.File]::WriteAllBytes($inputFile,$bytes)
    $tool=Join-Path (Split-Path -Parent $PSScriptRoot) 'windows\Import-Bio2Save.ps1'
    if ((& $tool -Source $inputFile -ChineseGame $game) -notlike 'PREVIEW*') { throw 'Preview failed.' }
    if (@(Get-ChildItem -LiteralPath $dst -Force).Count -ne 0) { throw 'Preview wrote a file.' }
    if ((& $tool -Source $inputFile -ChineseGame $game -Apply) -ne 'COPIED') { throw 'Copy failed.' }
    if ((& $tool -Source $inputFile -ChineseGame $game -Apply) -ne 'ALREADY-PRESENT') { throw 'Not idempotent.' }
    $saved=@(Get-ChildItem -LiteralPath $dst -File)
    if ($saved.Count -ne 1 -or (Get-FileHash -LiteralPath $saved[0].FullName).Hash -ne (Get-FileHash -LiteralPath $inputFile).Hash) {
        throw 'Byte-identical copy check failed.'
    }
    $prior=(Get-FileHash -LiteralPath $saved[0].FullName).Hash
    $bytes[30]=1
    [IO.File]::WriteAllBytes($inputFile,$bytes)
    $refused=$false
    try { & $tool -Source $inputFile -ChineseGame $game -Apply }
    catch { if ($_.Exception.Message -like '*nothing overwritten*') { $refused=$true } else { throw } }
    if (!$refused -or (Get-FileHash -LiteralPath $saved[0].FullName).Hash -ne $prior) { throw 'Conflict did not fail closed.' }
    Write-Output 'SAVE IMPORT FIXTURES PASS'
} finally { Remove-Item -LiteralPath $root -Recurse }
