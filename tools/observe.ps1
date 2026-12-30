[CmdletBinding()]
param(
    [Parameter(Mandatory)][int]$ProcessId,
    [ValidateRange(1,86400)][int]$Seconds=28800,
    [ValidateRange(1,600)][int]$Interval=30,
    [ValidateSet('mixed','active','idle','sleep')][string]$Activity='mixed',
    [string]$OutputRoot=(Join-Path $PSScriptRoot '..\build\perf117')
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
function Get-InkPawCounters([Diagnostics.Process]$Target) {
    [ordered]@{
        workingKiB=[math]::Round($Target.WorkingSet64/1024)
        privateKiB=[math]::Round($Target.PrivateMemorySize64/1024)
        handles=$Target.HandleCount
        gdi=[InkPawGuiCounters]::GetGuiResources($Target.Handle,0)
        userObjects=[InkPawGuiCounters]::GetGuiResources($Target.Handle,1)
    }
}
$target = Get-Process -Id $ProcessId
$report=$null
try {
    if ($target.MainModule.FileVersionInfo.InternalName -ne 'InkPaw') {
        throw 'Choose the running InkPaw process.'
    }
    $id='observe-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '-' + $PID
    $dir=(New-Item -ItemType Directory -Path (Join-Path $OutputRoot $id)).FullName
    $csv=Join-Path $dir 'samples.csv'
    $start=Get-InkPawCounters $target
    $peak=[ordered]@{}
    foreach ($key in $start.Keys) { $peak[$key]=$start[$key] }
    $summary=[ordered]@{
        State='incomplete'; Version=$target.MainModule.FileVersionInfo.ProductVersion
        ActivityLabel=$Activity; RequestedSeconds=$Seconds; IntervalSeconds=$Interval
        Samples=0; ObservedSeconds=0; LongestGapSeconds=0; MeanOneCorePercent=$null
        Start=$start; Peak=$peak; Last=$null
    }
    $report=Join-Path $dir 'summary.json'
    Write-Host "Observation reports: $dir"
    $summary | ConvertTo-Json | Set-Content -LiteralPath $report -Encoding utf8
    $header='elapsedSeconds,oneCorePercent,workingKiB,privateKiB,handles,gdi,userObjects'
    Set-Content -LiteralPath $csv -Encoding ascii -Value $header
    $header
    $initialCpu=$previous=$target.TotalProcessorTime.TotalSeconds
    $elapsed = 0.0
    $watch = [Diagnostics.Stopwatch]::StartNew()
    while ($elapsed -lt $Seconds) {
        $ms = [Math]::Max(1, [Math]::Ceiling(1000 * [Math]::Min([double]$Interval, $Seconds-$elapsed)))
        if ($target.WaitForExit([int]$ms)) {
            $summary.State='interrupted'
            throw 'Trial exited before the observation window closed.'
        }
        $target.Refresh()
        $time = $watch.Elapsed.TotalSeconds
        $cpu = $target.TotalProcessorTime.TotalSeconds
        $gap=$time-$elapsed
        $percent = 100.0 * ($cpu-$previous) / $gap
        $elapsed = $time
        $previous = $cpu
        $sample=Get-InkPawCounters $target
        if ($target.HasExited) {
            $summary.State='interrupted'
            throw 'Trial exited while reading counters.'
        }
        $values=@($elapsed,$percent,$sample.workingKiB,$sample.privateKiB,$sample.handles,$sample.gdi,$sample.userObjects)
        $line=[string]::Format([Globalization.CultureInfo]::InvariantCulture,'{0:F2},{1:F3},{2:F0},{3:F0},{4},{5},{6}',[object[]]$values)
        Add-Content -LiteralPath $csv -Value $line -Encoding ascii
        foreach ($key in $sample.Keys) {
            if ($sample[$key] -gt $peak[$key]) { $peak[$key]=$sample[$key] }
        }
        $summary.Samples++
        $summary.Last=$sample
        $summary.ObservedSeconds=[math]::Round($elapsed,3)
        $summary.LongestGapSeconds=[math]::Max([double]$summary.LongestGapSeconds,[math]::Round($gap,3))
        $summary.MeanOneCorePercent=[math]::Round(100.0*($cpu-$initialCpu)/$elapsed,3)
        $line
    }
    if (!$summary.Samples -or !$peak.gdi -or !$peak.userObjects) {
        $summary.State='invalid'
        throw 'No usable GUI counters. Check that the main InkPaw process was selected.'
    }
    if ($summary.LongestGapSeconds -gt 2*$Interval) {
        $summary.State='gap'
        throw 'Sampling gap exceeded twice the selected interval. Review samples.csv.'
    }
    $summary.State=if ($Seconds -ge 28800) { 'complete' } else { 'short' }
} finally {
    $target.Dispose()
    if ($report) { $summary | ConvertTo-Json | Set-Content -LiteralPath $report -Encoding utf8 }
}
