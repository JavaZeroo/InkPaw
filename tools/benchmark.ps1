[CmdletBinding()]
param(
    [string]$Exe=(Join-Path $PSScriptRoot '..\build\candidate\InkPaw.exe'),
    [ValidateRange(1,600)][int]$Seconds=600,
    [ValidateRange(1,10)][int]$Rounds=1,
    [ValidateSet('system','dot','paw','all')][string]$Marker='paw',
    [ValidateRange(30,540)][int]$Hz=120,
    [switch]$RequireRun,
    [ValidateRange(32,432)][int]$Pixels=84,
    [ValidateRange(100,500)][int]$ScalePercent=100,
    [string]$OutputRoot=(Join-Path $PSScriptRoot '..\build\perf117')
)
# A round is one continuous child process per selected pointer mode.
# The native driver has no fallback to the user's visible desktop.
$ErrorActionPreference='Stop'
$binary=Get-Item -LiteralPath $Exe
if ($binary.VersionInfo.InternalName -ne 'InkPaw') { throw 'Expected a built InkPaw.exe.' }
$id='bench-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + '-' + $PID
$dir=(New-Item -ItemType Directory -Path (Join-Path $OutputRoot $id)).FullName
$driver=Join-Path $dir 'bench-desktop.exe'
$log=Join-Path $dir 'benchmark.log'
$csv=Join-Path $dir 'rounds.csv'
$csvOptions=@{}
if ($PSVersionTable.PSVersion.Major -le 5) { $csvOptions.NoTypeInformation=$true }
$report=Join-Path $dir 'summary.json'
$mode=@{system=0;dot=1;paw=2;all=-1}[$Marker]
$count=if ($mode -eq -1) {3*$Rounds} else {$Rounds}
$summary=[ordered]@{
    State='incomplete'; Version=$binary.VersionInfo.ProductVersion
    SHA256=(Get-FileHash -Algorithm SHA256 -LiteralPath $binary.FullName).Hash
    SecondsPerRun=$Seconds; ExpectedRuns=$count; ValidRuns=0; CoveredRuns=0; RequireRun=[bool]$RequireRun
    TargetHz=$Hz; Pixels=$Pixels; SimulatedScalePercent=$ScalePercent; Mode=$Marker
}
Write-Host "Private benchmark reports: $dir"
$summary | ConvertTo-Json | Set-Content -Encoding utf8 -LiteralPath $report
try {
    $src=Join-Path $PSScriptRoot '..\tests\bench-desktop.cpp'
    & g++ -std=c++17 -O2 -static -s -municode $src -o $driver -luser32
    if ($LASTEXITCODE) { throw 'Desktop benchmark driver build failed.' }
    $values=[ordered]@{}
    $sustained=[int][bool]$RequireRun
    & $driver $binary.FullName $Seconds $Rounds $Hz $Pixels $ScalePercent $mode $sustained | ForEach-Object {
        $line=$_
        Write-Host $line
        Add-Content -LiteralPath $log -Value $line -Encoding ascii
        foreach ($pair in ($line -split ' ')) {
            $fields=$pair -split '=',2
            if ($fields.Length -eq 2) { $values[$fields[0]]=$fields[1] }
        }
        # The driver emits valid=1 only after checking duration, frame
        # submissions, support samples, marker, resolution and foot slip.
        if ($line -match '^valid=') {
            if ($values.valid -eq '1') {
                [pscustomobject]$values | Export-Csv @csvOptions -Append -LiteralPath $csv -Encoding utf8
                $summary.ValidRuns++
                if ($values.runCoverage -eq 'covered' -and [int]$values.runCycles -ge 2) { $summary.CoveredRuns++ }
            }
            $values.Clear()
        }
    }
    if ($LASTEXITCODE -eq 77) { throw 'Private desktop unavailable. Benchmark skipped.' }
    if ($LASTEXITCODE -ne 0 -or $summary.ValidRuns -ne $count) { throw 'Missing or invalid benchmark runs.' }
    if ($summary.SHA256 -ne (Get-FileHash -LiteralPath $binary.FullName -Algorithm SHA256).Hash) {
        throw 'The tested program changed during the benchmark.'
    }
    if ($RequireRun -and $summary.CoveredRuns -ne $count) {
        throw 'Insufficient consecutive gait cycles or paw contacts. See rounds.csv for coverage.'
    }
    if ($summary.CoveredRuns -ne $count) {
        Write-Warning 'Some samples did not demonstrate two consecutive gait cycles. Use -RequireRun for the virtual straightaway.'
    }
    $summary.State=if ($Seconds -eq 600) { 'complete' } else { 'short' }
} catch {
    $summary.State='failed'
    throw
} finally {
    $summary | ConvertTo-Json | Set-Content -Encoding utf8 -LiteralPath $report
}
[pscustomobject]$summary
