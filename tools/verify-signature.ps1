# Verify an already signed Windows executable. Never execute the file.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][Alias('LiteralPath')][string]$Path,
    [Parameter(Mandatory)][string]$ExpectedThumbprint,
    [ValidatePattern('^[a-fA-F0-9]{64}$')][string]$ExpectedSHA256,
    [switch]$RequireSignTool
)
$ErrorActionPreference='Stop'
$pin=($ExpectedThumbprint -replace '[\s:]','').ToUpperInvariant()
if ($pin -notmatch '^([0-9A-F]{40}|[0-9A-F]{64})$') {
    throw 'Expected the signer certificate thumbprint (40 hex digits) or SHA-256 of its DER bytes (64 hex digits).'
}
$file=Get-Item -LiteralPath $Path
if ($file -isnot [System.IO.FileInfo] -or $file.Extension -ne '.exe') {
    throw 'Expected a Windows executable (.exe).'
}
# Keep the same file locked for reading through both checks and hashing.
$stream=[System.IO.File]::Open($file.FullName,'Open','Read','Read')
try {
    $reader=[System.IO.BinaryReader]::new($stream)
    if ($stream.Length -lt 64 -or $reader.ReadUInt16() -ne 0x5a4d) { throw 'Missing DOS header.' }
    $stream.Position=60
    $peOffset=$reader.ReadUInt32()
    if ($peOffset -lt 64 -or $peOffset -gt $stream.Length-24) { throw 'Invalid PE header offset.' }
    $stream.Position=$peOffset
    if ($reader.ReadUInt32() -ne 0x4550) { throw 'Missing PE signature.' }

    $signature=Get-AuthenticodeSignature -LiteralPath $file.FullName
    if ($signature.Status -ne 'Valid' -or $signature.SignatureType -ne 'Authenticode' -or !$signature.SignerCertificate) {
        throw "Expected a valid embedded Authenticode signature. Status=$($signature.Status), type=$($signature.SignatureType)."
    }
    if (!$signature.TimeStamperCertificate) { throw 'Missing signature timestamp.' }
    $cert=$signature.SignerCertificate
    $hasher=[Security.Cryptography.SHA256]::Create()
    try {
        $certSHA256=[BitConverter]::ToString($hasher.ComputeHash($cert.RawData)).Replace('-','')
    } finally {
        $hasher.Dispose()
    }
    $actual=if ($pin.Length -eq 64) { $certSHA256 } else { $cert.Thumbprint }
    if ($actual -ne $pin) { throw 'Unexpected signer certificate.' }

    if ($RequireSignTool) {
        # Use an installed Windows SDK, never a program from the artifact folder.
        $root=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Windows Kits\10\bin'
        $sdk=Get-ChildItem -LiteralPath $root -Directory -ErrorAction SilentlyContinue |
            Where-Object { $_.Name -match '^\d+\.\d+\.\d+\.\d+$' -and
                (Test-Path -LiteralPath (Join-Path $_.FullName 'x64\signtool.exe')) } |
            Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
        if (!$sdk) { throw 'No Windows SDK x64 SignTool found.' }
        $tool=Join-Path $sdk.FullName 'x64\signtool.exe'
        & $tool verify /pa /all /tw /q $file.FullName | Out-Host
        if ($LASTEXITCODE -ne 0) { throw "SignTool verification failed or warned (exit $LASTEXITCODE)." }
    }
    $stream.Position=0
    $hash=(Get-FileHash -InputStream $stream -Algorithm SHA256).Hash
    if ($ExpectedSHA256 -and $hash -ne $ExpectedSHA256) { throw 'Unexpected SHA-256 for the signed file.' }
    [pscustomobject]@{
        Status='Valid'
        SHA256=$hash
        SignerThumbprint=$cert.Thumbprint
        SignerSHA256=$certSHA256
        Timestamped=$true
        SignToolVerified=[bool]$RequireSignTool
    }
} finally {
    $stream.Dispose()
}
