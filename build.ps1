[CmdletBinding()]
param([switch]$Test,[switch]$TestPointer,[switch]$Stage)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $null = New-Item -ItemType Directory -Force -Path 'build','release'
    $flags = @('-std=c++17','-municode','-DUNICODE','-D_UNICODE','-DNOMINMAX','-D_WIN32_WINNT=0x0A00',
               '-DWINVER=0x0A00','-finput-charset=UTF-8','-Wall','-Wextra','-Wno-missing-field-initializers',
               '-O3','-ffast-math','-ffunction-sections','-fdata-sections','-static','-s',
               '-Wl,--gc-sections,--no-insert-timestamp,--dynamicbase,--nxcompat,--high-entropy-va')
    & g++ -std=c++17 -O2 -static -s tools/icon.cpp -o build/icon.exe
    if ($LASTEXITCODE) { throw 'Icon build failed' }
    & .\build\icon.exe
    if ($LASTEXITCODE) { throw 'Icon generation failed' }
    & windres -c 65001 -I . -O coff -i src/inkpaw.rc -o build/resources.o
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
    $libs = @('-lgdiplus','-lgdi32','-luser32','-lshell32','-lshcore','-lole32','-luuid','-lwinmm','-ldwmapi','-ladvapi32')
    $exe = 'release/InkPaw.exe'
    if ($Stage) {
        $null = New-Item -ItemType Directory -Force -Path 'build/candidate'
        $exe = 'build/candidate/InkPaw.exe'
    }
    & g++ @flags -mwindows src/main.cpp build/resources.o -o $exe @libs
    if ($LASTEXITCODE) { throw 'Application build failed' }
    if ($Test -or $TestPointer) {
        & g++ -O3 -ffast-math -Wall -Wextra -std=c++17 -static -s tests/art.cpp -o build/art.exe
        if ($LASTEXITCODE) { throw 'Diagnostic renderer build failed' }
        & g++ -O3 -ffast-math -Wall -Wextra -std=c++17 -static -s tests/check.cpp -o build/check.exe
        if ($LASTEXITCODE) { throw 'Test build failed' }
        & .\build\check.exe
        if ($LASTEXITCODE) { throw 'Motion and drawing tests failed' }
        & .\build\art.exe bench
        if ($LASTEXITCODE) { throw 'Renderer benchmark failed' }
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
        if ($LASTEXITCODE -eq 77) { Write-Warning 'Native EDIT fixture skipped (private desktop unavailable).' }
        elseif ($LASTEXITCODE) { throw 'Native EDIT interaction test failed' }
    }
    Get-Item -LiteralPath $exe | Select-Object FullName,Length
    Write-Output (Get-FileHash -Algorithm SHA256 -LiteralPath $exe).Hash
} finally {
    Pop-Location
}
