[CmdletBinding()]
param([switch]$Test,[switch]$TestPointer,[switch]$Stage,[switch]$Original,[switch]$Quick,[switch]$Extended)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if ($Original -and $TestPointer) { throw 'Use -Original -Test for the original edition, or -TestPointer for the full personal test suite.' }
    $null = New-Item -ItemType Directory -Force -Path 'build'
    $defines = @()
    $file = 'InkPaw.exe'
    if ($Original) {
        $defines += '-DINKPAW_ORIGINAL'
        # Internal rights check only. Never place a second executable in release.
    }
    $flags = @('-std=c++17','-municode','-DUNICODE','-D_UNICODE','-DNOMINMAX','-D_WIN32_WINNT=0x0A00',
               '-DWINVER=0x0A00','-finput-charset=UTF-8','-Wall','-Wextra','-Wno-missing-field-initializers',
               '-O3','-ffast-math','-ffunction-sections','-fdata-sections','-static','-s',
               '-Wl,--gc-sections,--no-insert-timestamp,--dynamicbase,--nxcompat,--high-entropy-va')
    & g++ -std=c++17 -O2 -static -s tools/icon.cpp -o build/icon.exe
    if ($LASTEXITCODE) { throw 'Icon build failed' }
    & .\build\icon.exe
    if ($LASTEXITCODE) { throw 'Icon generation failed' }
    $flags += $defines
    & windres @defines -c 65001 -I . -O coff -i src/inkpaw.rc -o build/resources.o
    if ($LASTEXITCODE) { throw 'Windows resource generation failed' }
    # Some MinGW distributions inject a second RT_MANIFEST in the endfile specs.
    # Drop only the optional default, keeping all startup/termination objects.
    $specs = (& g++ -dumpspecs) -join [Environment]::NewLine
    $entry = [regex]::Match($specs, '(?m)^\*endfile:\r?\n([^\r\n]+)')
    $injected = '%{!shared:%:if-exists(default-manifest.o%s)}'
    if ($entry.Success -and $entry.Groups[1].Value.Contains($injected)) {
        $endfile = $entry.Groups[1].Value.Replace($injected,'')
        $spec = "*endfile:" + [char]10 + $endfile + [char]10 + [char]10
        [System.IO.File]::WriteAllText((Join-Path $PSScriptRoot 'build/nomanifest.specs'),$spec,[System.Text.Encoding]::ASCII)
        $flags += '-specs=build/nomanifest.specs'
    }
    $libs = @('-lgdiplus','-lgdi32','-luser32','-lshell32','-lshcore','-lole32','-luuid','-lwinmm','-ldwmapi','-ladvapi32','-lversion','-lcomdlg32')
    $dir = if ($Original) { 'build/asset-check' } elseif ($Stage) { 'build/candidate' } else { 'release' }
    $null = New-Item -ItemType Directory -Force -Path $dir
    $exe = Join-Path $dir $file
    & g++ @flags -mwindows src/main.cpp build/resources.o -o $exe @libs
    if ($LASTEXITCODE) { throw 'Application build failed' }
    if ($Quick -or $Test -or $TestPointer) {
        & g++ @defines -O3 -ffast-math -Wall -Wextra -std=c++17 -static -s tests/check.cpp -o build/check.exe
        if ($LASTEXITCODE) { throw 'Test build failed' }
        & .\build\check.exe
        if ($LASTEXITCODE) { throw 'Motion and drawing tests failed' }
    }
    if ($Quick -or $Test -or $TestPointer) {
        & g++ @flags tests/candidate.cpp build/resources.o -o build/candidate-check.exe @libs
        if ($LASTEXITCODE) { throw 'Candidate verifier build failed' }
        if ($Original -and $Test) { & .\build\candidate-check.exe $exe --full }
        else { & .\build\candidate-check.exe $exe }
        if ($LASTEXITCODE) { throw 'Candidate verification failed' }
    }
    if (!$Original -and ($Test -or $TestPointer)) {
        # Only the compiled test fixture crosses this native boundary.
        & g++ -std=c++17 -O3 -ffast-math -finput-charset=UTF-8 -static -s -shared tests/sample-plugin.cpp -o build/fixture.dll
        if ($LASTEXITCODE) { throw 'Test renderer build failed' }
        & g++ @flags tests/renderer117.cpp -o build/renderer-test.exe @libs
        if ($LASTEXITCODE) { throw 'Renderer host test build failed' }
        & .\build\renderer-test.exe (Resolve-Path -LiteralPath 'build/fixture.dll').Path
        if ($LASTEXITCODE) { throw 'Renderer, panel or plugin fallback test failed' }
        & g++ -O3 -ffast-math -Wall -Wextra -std=c++17 -static -s tests/art.cpp -o build/art.exe
        if ($LASTEXITCODE) { throw 'Diagnostic renderer build failed' }
        & .\build\art.exe bench
        if ($LASTEXITCODE) { throw 'Renderer benchmark failed' }
        & g++ -O3 -ffast-math -Wall -Wextra -std=c++17 -static -s tests/canvas120.cpp -o build/canvas-check.exe
        if ($LASTEXITCODE) { throw 'Canvas comparison build failed' }
        & .\build\canvas-check.exe
        if ($LASTEXITCODE) { throw 'Generic and accelerated rendering differ' }
        & g++ @flags tests/wincheck.cpp build/resources.o -o build/wincheck.exe @libs
        if ($LASTEXITCODE) { throw 'Windows test build failed' }
        if ($TestPointer) { & .\build\wincheck.exe --pointer }
        else { & .\build\wincheck.exe }
        if ($LASTEXITCODE) { throw 'Windows integration tests failed' }
        & g++ @flags tests/typing.cpp build/resources.o -o build/typing.exe @libs
        if ($LASTEXITCODE) { throw 'Keyboard fixture build failed' }
        & g++ @flags tests/editor.cpp build/resources.o -o build/editor.exe @libs
        if ($LASTEXITCODE) { throw 'Editor fixture build failed' }
        & g++ @flags tests/editor-session.cpp build/resources.o -o build/editor-session.exe @libs
        if ($LASTEXITCODE) { throw 'Editor session fixture build failed' }
        & .\build\editor-session.exe
        if ($LASTEXITCODE -eq 77 -and $Extended) { throw 'Native editor test was skipped in full validation' }
        if ($LASTEXITCODE -eq 77) { Write-Warning 'Native EDIT fixture skipped (private desktop unavailable).' }
        elseif ($LASTEXITCODE) { throw 'Native EDIT interaction test failed' }
    }
    if ($Extended) {
        & g++ @defines -std=c++17 -O3 -ffast-math -static -DUNICODE -D_UNICODE -DNOMINMAX -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -Isrc tools/validate-pulls.cpp -o build/validate-pulls.exe @libs
        if ($LASTEXITCODE) { throw 'Extended motion verifier build failed' }
        & .\build\validate-pulls.exe all
        if ($LASTEXITCODE) { throw 'Extended motion tests failed' }
    }
    Get-Item -LiteralPath $exe | Select-Object FullName,Length
    Write-Output (Get-FileHash -Algorithm SHA256 -LiteralPath $exe).Hash
} finally {
    Pop-Location
}
