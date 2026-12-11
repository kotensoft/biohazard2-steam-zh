[CmdletBinding()]
param([Parameter(Mandatory)][string]$NativeRuntime)

$ErrorActionPreference='Stop'
$root=Join-Path ([IO.Path]::GetTempPath()) ('RE2LauncherVerify-'+[Guid]::NewGuid().ToString('N'))
[void](New-Item -ItemType Directory -Path $root)
try {
    $exe=Join-Path $root 'Launcher.exe'
    $build=Join-Path (Split-Path -Parent $PSScriptRoot) 'windows\Build-SteamChineseLauncher.ps1'
    & $build -NativeRuntime $NativeRuntime -Output $exe | Out-Host
    $a=[Reflection.Assembly]::Load([IO.File]::ReadAllBytes($exe))
    $type=$a.GetType('SteamChineseLauncher',$true)
    $flags=[Reflection.BindingFlags]'Static,NonPublic'
    $type.GetMethod('ValidateGamePath',$flags).Invoke($null,@('C:\Games\RE2\re2zh\japanese\LeonJ.exe'))
    foreach($p in @('\\server\share\LeonJ.exe','C:\Games\bad.\japanese\LeonJ.exe',('C:\'+('A'*245)+'\LeonJ.exe'))) {
        $refused=$false
        try { $type.GetMethod('ValidateGamePath',$flags).Invoke($null,@($p)) }
        catch { if ($_.Exception.GetBaseException() -is [IO.InvalidDataException]) { $refused=$true } else { throw } }
        if (!$refused) { throw ('Path unexpectedly accepted: '+$p) }
    }
    $pins=$a.GetType('PayloadHashes',$true)
    $hash=(Get-FileHash -LiteralPath $NativeRuntime -Algorithm SHA256).Hash
    if ($hash -ne $pins.GetField('Runtime',$flags).GetRawConstantValue()) { throw 'Run-time digest mismatch.' }
    $type.GetField('steamRoot',$flags).SetValue($null,$root)
    foreach ($claire in @($false,$true)) {
        $refused=$false
        try { $type.GetMethod('StartVerifiedGame',$flags).Invoke($null,@($claire)) }
        catch { if ($_.Exception.GetBaseException() -is [IO.DirectoryNotFoundException] -or $_.Exception.GetBaseException() -is [IO.FileNotFoundException]) { $refused=$true } else { throw } }
        if (!$refused) { throw 'Missing Chinese copy unexpectedly launched.' }
    }
    Write-Host 'RE2 LAUNCHER COMPILE AND GUARDS PASS' -ForegroundColor Green
} catch { Write-Host $_ -ForegroundColor Red; throw }
finally { Remove-Item -LiteralPath $root -Recurse }
