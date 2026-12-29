[CmdletBinding()]
param(
    [Parameter(Mandatory)][int]$ProcessId,
    [ValidateRange(1,86400)][int]$Seconds=28800,
    [ValidateRange(1,600)][int]$Interval=30
)
# Run with the PID of an already running trial. Emit anonymous CSV to stdout.
# The sampler never launches, controls or closes the desktop application.
$ErrorActionPreference='Stop'
if (-not ('InkPawGuiCounters' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class InkPawGuiCounters {
    [DllImport("user32.dll")]
    public static extern uint GetGuiResources(IntPtr process, uint flags);
}
'@
}
$target = Get-Process -Id $ProcessId
try {
    if ($target.MainModule.FileVersionInfo.InternalName -ne 'InkPaw') {
        throw 'Choose the running InkPaw process.'
    }
    $previous = $target.TotalProcessorTime.TotalSeconds
    $elapsed = 0.0
    $watch = [Diagnostics.Stopwatch]::StartNew()
    'elapsedSeconds,oneCorePercent,workingKiB,privateKiB,handles,gdi,userObjects'
    while ($elapsed -lt $Seconds) {
        $ms = [Math]::Max(1, [Math]::Ceiling(1000 * [Math]::Min([double]$Interval, $Seconds-$elapsed)))
        if ($target.WaitForExit([int]$ms)) { throw 'Trial exited before the observation window closed.' }
        $target.Refresh()
        $time = $watch.Elapsed.TotalSeconds
        $cpu = $target.TotalProcessorTime.TotalSeconds
        $percent = 100.0 * ($cpu-$previous) / ($time-$elapsed)
        $elapsed = $time
        $previous = $cpu
        $gdi = [InkPawGuiCounters]::GetGuiResources($target.Handle,0)
        $objects = [InkPawGuiCounters]::GetGuiResources($target.Handle,1)
        $values = @($elapsed,$percent,($target.WorkingSet64/1024),($target.PrivateMemorySize64/1024),$target.HandleCount,$gdi,$objects)
        [string]::Format([Globalization.CultureInfo]::InvariantCulture,'{0:F2},{1:F3},{2:F0},{3:F0},{4},{5},{6}',[object[]]$values)
    }
} finally {
    $target.Dispose()
}
