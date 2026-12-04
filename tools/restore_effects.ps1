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
    $env:DISTRICT_ZERO_EFFECTS_KEY | & $gpg --batch --quiet --no-symkey-cache --pinentry-mode loopback --passphrase-fd 0 --output $archive --decrypt $bank
    if ($LASTEXITCODE -ne 0) { throw 'Could not authenticate the private effect bank.' }
    Expand-Archive -LiteralPath $archive -DestinationPath $Destination -Force
} finally {
    if (Test-Path -LiteralPath $archive) { Remove-Item -LiteralPath $archive -Force }
}
