[CmdletBinding()]
param([switch]$Original,[switch]$Test,[switch]$StageRelease)
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $compiler = (Get-Command g++.exe -CommandType Application | Select-Object -First 1).Source
    $bin = Split-Path -Parent $compiler
    $package = Join-Path (Split-Path -Parent $bin) 'version_info.txt'
    $version = 'winlibs personal build version gcc-16.2.0-mingw-w64ucrt-14.0.0-r3'
    if (!(Test-Path -LiteralPath $package) -or (Get-Content -LiteralPath $package -TotalCount 1) -ne $version -or
        (& g++ -dumpmachine) -ne 'x86_64-w64-mingw32' -or (& g++ -dumpfullversion) -ne '16.2.0') {
        throw "Expected WinLibs x64 POSIX UCRT 16.2.0-14.0.0-r3. See docs/distribution.md."
    }
    foreach ($command in 'ld.exe','windres.exe') {
        $path = (Get-Command $command -CommandType Application | Select-Object -First 1).Source
        if ((Split-Path -Parent $path) -ne $bin -or ((& $path --version)[0] -notmatch ' 2\.47\.20260726$')) {
            throw "Wrong binutils for $command"
        }
    }
    Write-Host $version
    $edition = if ($Original) { 'asset-check/InkPaw.exe' } else { 'candidate/InkPaw.exe' }
    $out = Join-Path $PWD ('build/repro/' + [Guid]::NewGuid().ToString('N').Substring(0,12))
    $copies = @((Join-Path $out 'a'),(Join-Path $out 'b'))
    # Start each pass with source inputs only. Do not reuse icons, objects or EXEs.
    foreach ($copy in $copies) {
        foreach ($dir in 'src','tools','assets','docs') {
            $null = New-Item -ItemType Directory -Path (Join-Path $copy $dir)
        }
        Copy-Item -LiteralPath build.ps1,LICENSE -Destination $copy
        Copy-Item -LiteralPath tools/icon.cpp -Destination "$copy/tools"
        Get-ChildItem src -File | Where-Object {
            !$Original -or $_.Name -notin 'xiaohei.hpp','xiaoface.hpp'
        } | Copy-Item -Destination "$copy/src"
        if ($Original) {
            Copy-Item -LiteralPath docs/original-notice.txt -Destination "$copy/docs"
        } else {
            Copy-Item -LiteralPath NOTICE.md -Destination $copy
            Copy-Item -LiteralPath assets/call.wav,assets/purr.wav,assets/bark.wav,assets/squeak.wav -Destination "$copy/assets"
        }
    }
    # Only the tested copy gets the test harness. The second build must stand alone.
    Copy-Item -LiteralPath tests -Destination $copies[0] -Recurse
    if ($Test) { Copy-Item -LiteralPath tools/validate-pulls.cpp -Destination "$($copies[0])/tools" }
    & (Join-Path $copies[0] 'build.ps1') -Stage -Original:$Original -Quick -Test:$Test -Extended:$Test
    & (Join-Path $copies[1] 'build.ps1') -Stage -Original:$Original
    $first = Join-Path $copies[0] "build/$edition"
    $second = Join-Path $copies[1] "build/$edition"
    $sha = (Get-FileHash -Algorithm SHA256 -LiteralPath $first).Hash
    if ($sha -ne (Get-FileHash -Algorithm SHA256 -LiteralPath $second).Hash) {
        throw "Different SHA-256 for the two unsigned builds in $out"
    }
    Write-Host "Matched unsigned binaries: $sha  $edition"
    Write-Host "Verified copy: $first"
    if ($StageRelease) {
        if ($Original -or !$Test) { throw 'Only the fully tested public build can be staged.' }
        $version = (Get-Item -LiteralPath $first).VersionInfo.ProductVersion
        if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Invalid EXE version' }
        $tag = "v$version"
        if ($env:GITHUB_REF_TYPE -eq 'tag' -and $env:GITHUB_REF_NAME -cne $tag) {
            throw "Tag does not match the tested EXE ($tag)"
        }
        $notes = "docs/releases/$tag.md"
        $text = Get-Content -LiteralPath $notes -Raw -Encoding UTF8
        if (!$text.StartsWith('# ') -or !$text.Contains($sha.ToLowerInvariant())) {
            throw "Check the release title and SHA-256 in $notes"
        }
        $stage = New-Item -ItemType Directory -Force -Path build/verified
        Copy-Item -LiteralPath $first -Destination "$stage/InkPaw.exe"
        Copy-Item -LiteralPath $notes -Destination "$stage/release.md"
    }
} finally {
    Pop-Location
}
