param(
    [switch]$DevCopy
)

$ErrorActionPreference = 'Stop'
if (Test-Path "C:\msys64\mingw32\bin") {
    $env:PATH = "C:\msys64\mingw32\bin;" + $env:PATH
}

$repoRoot = Resolve-Path (Join-Path $PSScriptRoot "..\..")
$srcDir = $PSScriptRoot
$buildDir = Join-Path $repoRoot "build"
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null
$outDll = Join-Path $buildDir "offline_bots.dll"

Write-Host "Building 32-bit offline_bots.dll with i686 MinGW GCC (-Wall -Wextra -Werror)..."
& gcc -m32 -O2 -Wall -Wextra -Werror -shared `
    "-Wl,--kill-at" `
    -static-libgcc `
    (Join-Path $srcDir "hooks.c") `
    (Join-Path $srcDir "engine_api.c") `
    (Join-Path $srcDir "crash.c") `
    (Join-Path $srcDir "config.c") `
    (Join-Path $srcDir "gamepad.c") `
    (Join-Path $srcDir "node_campaign.c") `
    (Join-Path $srcDir "node_terminal.c") `
    (Join-Path $srcDir "gz_node_adapter.c") `
    (Join-Path $srcDir "lobby.c") `
    (Join-Path $srcDir "actors.c") `
    (Join-Path $srcDir "reporter.c") `
    (Join-Path $srcDir "mode_common.c") `
    (Join-Path $srcDir "nav.c") `
    (Join-Path $srcDir "perception.c") `
    (Join-Path $srcDir "combat.c") `
    (Join-Path $srcDir "brain.c") `
    (Join-Path $srcDir "locomotion.c") `
    (Join-Path $srcDir "chatter.c") `
    (Join-Path $srcDir "debug.c") `
    (Join-Path $srcDir "telemetry.c") `
    (Join-Path $srcDir "mode_ffa.c") `
    (Join-Path $srcDir "mode_tdm.c") `
    (Join-Path $srcDir "mode_efny.c") `
    (Join-Path $srcDir "mode_eggs.c") `
    (Join-Path $srcDir "mode_lms.c") `
    -o $outDll `
    -lkernel32

if ($LASTEXITCODE -ne 0) {
    throw "GCC build failed with exit code $LASTEXITCODE"
}

$fi = Get-Item $outDll
Write-Host ("Built {0} ({1} bytes)" -f $fi.FullName, $fi.Length)

# Verify strictly KERNEL32.dll + msvcrt.dll imports and bots_init export
$dump = & objdump -p $outDll | Out-String
$dlls = [regex]::Matches($dump, 'DLL Name:\s+(\S+)') | ForEach-Object { $_.Groups[1].Value }
Write-Host ("Imports: {0}" -f ($dlls -join ", "))
foreach ($d in $dlls) {
    if ($d.ToLower() -notin @("kernel32.dll", "msvcrt.dll")) {
        throw "Unexpected DLL import: $d (must be strictly KERNEL32.dll + msvcrt.dll)"
    }
}
if ($dump -notmatch '\bbots_init\b') {
    throw "Missing expected export: bots_init"
}
Write-Host "Verified export: bots_init; imports strictly KERNEL32.dll + msvcrt.dll."

if ($DevCopy) {
    $devDir = Join-Path $repoRoot "work\godzilla_071_offline"
    if (Test-Path $devDir) {
        Copy-Item -Force $outDll (Join-Path $devDir "offline_bots.dll")
        Write-Host "Copied offline_bots.dll to local dev folder: $devDir"
    }
}
