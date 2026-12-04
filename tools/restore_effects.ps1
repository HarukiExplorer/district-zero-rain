param(
    [Parameter(Mandatory)][string]$Destination
)
$ErrorActionPreference = 'Stop'
if (-not $env:DISTRICT_ZERO_EFFECTS_KEY) {
    throw 'The private effect bank requires DISTRICT_ZERO_EFFECTS_KEY.'
}

$bank = Join-Path $PSScriptRoot '../.github/assets/district-zero-effects.zip.gpg'
if ($env:OS -eq 'Windows_NT') {
    $gpg = Join-Path $env:ProgramFiles 'Git/usr/bin/gpg.exe'
    if (-not (Test-Path -LiteralPath $gpg)) { $gpg = (Get-Command gpg.exe).Source }
} else {
    $gpg = (Get-Command gpg -CommandType Application -ErrorAction Stop).Source
}
$archive = Join-Path ([IO.Path]::GetTempPath()) ("district-zero-" + [Guid]::NewGuid() + ".zip")
try {
    # GnuPG reads through LF and keeps a preceding CR as part of the key.
    # Terminate the first input line explicitly so PowerShell's platform
    # newline cannot change it. Older banks were sealed by Windows PowerShell.
    $PSNativeCommandUseErrorActionPreference = $false
    $OutputEncoding = [Text.UTF8Encoding]::new($false)
    foreach ($terminator in "`r`n", "`n") {
        ($env:DISTRICT_ZERO_EFFECTS_KEY + $terminator) |
            & $gpg --batch --yes --quiet --no-symkey-cache --pinentry-mode loopback --passphrase-fd 0 --output $archive --decrypt $bank 2>$null
        if ($LASTEXITCODE -eq 0) { break }
    }
    if ($LASTEXITCODE -ne 0) { throw 'Could not authenticate the private effect bank.' }
    Expand-Archive -LiteralPath $archive -DestinationPath $Destination -Force
} finally {
    if (Test-Path -LiteralPath $archive) { Remove-Item -LiteralPath $archive -Force }
}
