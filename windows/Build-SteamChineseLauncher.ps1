[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$NativeRuntime,
    [Parameter(Mandatory)][string]$Output
)
$ErrorActionPreference = 'Stop'
$runtime = Get-Item -LiteralPath $NativeRuntime
if ($runtime.PSIsContainer -or $runtime.Name -ne 'd3d9.dll') { throw 'Supply the native Windows d3d9.dll build.' }
$dst = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
if (Test-Path -LiteralPath $dst) { throw 'Output already exists.' }
$sourcePath = Join-Path $PSScriptRoot 'SteamChineseLauncher.cs'
$source = [IO.File]::ReadAllText($sourcePath)
$runtimeHash = (Get-FileHash -LiteralPath $runtime.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
# Pin the supported Steam Japanese executable pair. The marker is ASCII with one LF.
$source += @"

internal static class PayloadHashes
{
    internal const string Leon = "6ab6c2d25f3aeba4296d5857735b39c835eff664fadc515abb27668aa241c919";
    internal const string Claire = "b09516b97d9217971733cc02ea88e556c2dfd5b8655db93700e1cfa45be29080";
    internal const string Marker = "MARKER_HASH";
    internal const string Runtime = "$runtimeHash";
}
"@
$sha = [Security.Cryptography.SHA256]::Create()
try {
    $marker = [Text.Encoding]::ASCII.GetBytes("RE2ZH-WINDOWS-V1" + [char]10)
    $hash = [BitConverter]::ToString($sha.ComputeHash($marker)).Replace('-','').ToLowerInvariant()
} finally { $sha.Dispose() }
$source = $source.Replace('MARKER_HASH', $hash)
Add-Type -TypeDefinition $source -ReferencedAssemblies @('System.Windows.Forms','System.Drawing','System.Core') -OutputAssembly $dst -OutputType WindowsApplication
Get-FileHash -LiteralPath $dst -Algorithm SHA256
