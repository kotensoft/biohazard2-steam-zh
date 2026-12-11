[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$BasePack,
    [Parameter(Mandatory)][string]$NativeRuntime,
    [Parameter(Mandatory)][string]$EmbeddedPythonZip,
    [Parameter(Mandatory)][string]$Output
)
$ErrorActionPreference='Stop'
# Official CPython 3.14.11 x64 embeddable archive (python.org release SHA-256).
$pythonHash='52b9775fe08eb7344068fb2ea161482cd78fdccbbe921603271cd60aaaec5964'
$stockLinuxRuntime='game/japanese/d3d9.dll'
$repo=Split-Path -Parent $PSScriptRoot
$base=(Get-Item -LiteralPath $BasePack).FullName
$zip=(Get-Item -LiteralPath $EmbeddedPythonZip).FullName
$native=(Get-Item -LiteralPath $NativeRuntime).FullName
$out=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
if (Test-Path -LiteralPath $out) { throw 'Bundle output must not exist.' }
if ((Get-FileHash -LiteralPath $zip).Hash -ne $pythonHash) { throw 'Unsupported or modified Python embed archive.' }
$manifest=Get-Content -LiteralPath (Join-Path $base 'manifest.json') -Raw | ConvertFrom-Json
$old=$manifest.jobs.PSObject.Properties[$stockLinuxRuntime]
if ($null -eq $old -or $old.Value.kind -ne 'new') { throw 'Expected the known Proton baseline manifest.' }
$oldPayload=$old.Value.payload
if ($oldPayload -cnotmatch '\Apayload/[0-9]+\.dll\z') { throw 'Unexpected legacy runtime blob.' }
# The native runtime has its own manifest pin. Do not put the prior Proton DLL
# or any Linux-specific executables/scripts in the Windows download.
$manifest.jobs.PSObject.Properties.Remove($stockLinuxRuntime)
$obsolete=@($oldPayload,'README.md','adt_codec.py','install.py','launch.sh','watch-playtest.py')
foreach($key in $obsolete) { $manifest.pack.PSObject.Properties.Remove($key) }
$parent=Split-Path -Parent $out
$tmp=Join-Path $parent ('.re2zh-bundle-' + [Guid]::NewGuid().ToString('N'))
[void](New-Item -ItemType Directory -Path $tmp)
try {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $py=Join-Path $tmp 'python'
    [IO.Compression.ZipFile]::ExtractToDirectory($zip,$py)
    foreach ($f in @('Install.cmd','Restore-Original.cmd','Import-Bio2Save.ps1')) {
        Copy-Item -LiteralPath (Join-Path $PSScriptRoot $f) -Destination $tmp
    }
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'rebuild.py'),(Join-Path $PSScriptRoot 'setup.py'),(Join-Path $repo 'linux\adt_codec.py') -Destination $py
    Copy-Item -LiteralPath $native -Destination (Join-Path $tmp 'd3d9.dll')
    $launcher=Join-Path $tmp 'launcher.exe'
    & (Join-Path $PSScriptRoot 'Build-SteamChineseLauncher.ps1') -NativeRuntime $native -Output $launcher | Out-Null
    $pack=Join-Path $tmp 'base'
    [void](New-Item -ItemType Directory -Path $pack)
    foreach ($entry in $manifest.pack.PSObject.Properties) {
        $key=$entry.Name
        if ($key -cnotmatch '\A(?:payload/(?:[A-Za-z0-9_-]+/)*[A-Za-z0-9_.-]+\.zst|payload/release-064-[12]\.bin|OFL-Noto-CJK\.txt|room-index-[01]\.json)\z') {
            throw ('Unexpected bundled input: '+$key)
        }
        $src=Join-Path $base $key
        if ((Get-FileHash -LiteralPath $src).Hash -ne $entry.Value) { throw ('Modified patch input: '+$key) }
        $dst=Join-Path $pack $key
        [void][IO.Directory]::CreateDirectory((Split-Path -Parent $dst))
        Copy-Item -LiteralPath $src -Destination $dst
    }
    $mf=Join-Path $pack 'manifest.json'
    [IO.File]::WriteAllText($mf,($manifest | ConvertTo-Json -Depth 12),[Text.UTF8Encoding]::new($false))
    $pins=[ordered]@{
        format=1
        native=(Get-FileHash -LiteralPath (Join-Path $tmp 'd3d9.dll')).Hash.ToLowerInvariant()
        shim=(Get-FileHash -LiteralPath $launcher).Hash.ToLowerInvariant()
        manifest=(Get-FileHash -LiteralPath $mf).Hash.ToLowerInvariant()
    }
    [IO.File]::WriteAllText((Join-Path $tmp 'release.json'),($pins | ConvertTo-Json),[Text.UTF8Encoding]::new($false))
    [IO.Directory]::Move($tmp,$out)
    Write-Host 'WINDOWS BUNDLE BUILT; NOT INSTALLED'
} finally {
    if (Test-Path -LiteralPath $tmp) { Remove-Item -LiteralPath $tmp -Recurse }
}
