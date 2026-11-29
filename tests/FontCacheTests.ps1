param([Parameter(Mandatory=$true)][string]$Executable, [string]$RuntimeDll)
$ErrorActionPreference = 'Stop'

$tempRoot = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
$fixture = Join-Path $tempRoot ('tsukino-font-cache-' + [Guid]::NewGuid().ToString('N'))
$stage = Join-Path $fixture 'engine'
$shared = Join-Path $fixture 'shared'
$junction = Join-Path $stage 'LinkedAssets'

New-Item -ItemType Directory -Path $fixture | Out-Null
try {
    New-Item -ItemType Directory -Path $stage,$shared | Out-Null
    New-Item -ItemType Junction -Path $junction -Target $shared | Out-Null
    $runner = Join-Path $stage 'FontCacheTests.exe'
    Copy-Item -LiteralPath $Executable -Destination $runner
    if ($RuntimeDll) { Copy-Item -LiteralPath $RuntimeDll -Destination $stage }
    Push-Location -LiteralPath $stage
    try {
        & $runner
        if ($LASTEXITCODE -ne 0) { throw "Font cache checks failed ($LASTEXITCODE)." }
    } finally {
        Pop-Location
    }
} finally {
    if ([IO.Directory]::Exists($junction)) { [IO.Directory]::Delete($junction) }
    if ([IO.Directory]::GetParent($fixture).FullName -ne $tempRoot.TrimEnd('\','/')) {
        throw "Unexpected fixture location: $fixture"
    }
    Remove-Item -LiteralPath $fixture -Recurse -Force
}
