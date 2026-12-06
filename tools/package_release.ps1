# Packages a clean, legally compliant Windows release zip for GitHub Releases & RecompLauncher.
# Contains ZERO copyrighted 1998 game binaries or assets.
param(
    [string]$Version = "v0.4.5",
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$stage = Join-Path $root "build\release_stage"
$zipName = "godzilla-online-offline-$Version-windows-x86.zip"
$zipPath = Join-Path $root "build\$zipName"

if (-not $SkipBuild) {
    & (Join-Path $root "src\offline_bots\build_offline_bots.ps1")
    & (Join-Path $root "src\launcher\build_launcher.ps1")
}

# Locate cnc-ddraw (CI downloads into third_party/cnc-ddraw; local dev uses work/tools/cnc-ddraw)
$ddrawDir = Join-Path $root "third_party\cnc-ddraw"
if (-not (Test-Path (Join-Path $ddrawDir "ddraw.dll"))) {
    $ddrawDir = Join-Path $root "work\tools\cnc-ddraw"
}
if (-not (Test-Path (Join-Path $ddrawDir "ddraw.dll"))) {
    throw "Missing cnc-ddraw! Place ddraw.dll and Shaders/ in third_party/cnc-ddraw/ (or work/tools/cnc-ddraw/)."
}

if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
if (Test-Path $zipPath) { Remove-Item -Force $zipPath }
New-Item -ItemType Directory -Force -Path $stage | Out-Null

$required = @(
    @{ Src = "build\godzilla_launcher.exe"; Dst = "godzilla_launcher.exe" },
    @{ Src = "build\offline_bots.dll";      Dst = "offline_bots.dll" },
    @{ Src = "config\BOTS.DAT.default";     Dst = "BOTS.DAT.default" },
    @{ Src = "config\ddraw.ini.default";    Dst = "ddraw.ini.default" },
    @{ Src = "config\MONSTER.DAT.default";  Dst = "MONSTER.DAT.default" },
    @{ Src = "recomplauncher.json";         Dst = "recomplauncher.json" },
    @{ Src = "LICENSE";                     Dst = "LICENSE" },
    @{ Src = "THIRD_PARTY_NOTICES.md";      Dst = "THIRD_PARTY_NOTICES.md" },
    @{ Src = "README.md";                   Dst = "README.md" }
)

foreach ($item in $required) {
    $srcPath = Join-Path $root $item.Src
    if (-not (Test-Path $srcPath)) {
        throw "Missing required release file: $srcPath"
    }
    Copy-Item -Force $srcPath (Join-Path $stage $item.Dst)
}

# Copy cnc-ddraw runtime (ddraw.dll + Shaders/) and create Display Settings shortcut
Copy-Item -Force (Join-Path $ddrawDir "ddraw.dll") (Join-Path $stage "ddraw.dll")
$shadersSrc = Join-Path $ddrawDir "Shaders"
if (Test-Path $shadersSrc) {
    Copy-Item -Recurse -Force $shadersSrc (Join-Path $stage "Shaders")
}
@"
@echo off
cd /d "%~dp0"
start "" godzilla_launcher.exe --display-config
"@ | Set-Content -Encoding ASCII (Join-Path $stage "Display Settings.bat")

# Strip debug symbols from our compiled binaries for cleaner, smaller PEs
$stripExe = $null
if (Test-Path "C:\msys64\mingw32\bin\strip.exe") {
    $stripExe = "C:\msys64\mingw32\bin\strip.exe"
} else {
    $stripCmd = Get-Command strip.exe -ErrorAction SilentlyContinue
    if ($stripCmd) { $stripExe = $stripCmd.Source }
}
if ($stripExe) {
    & $stripExe --strip-debug (Join-Path $stage "godzilla_launcher.exe")
    & $stripExe --strip-unneeded (Join-Path $stage "offline_bots.dll")
}

# Automated Clean-Room Asset Audit: fail if any copyrighted 1998 file or live config/log sneaks in
$forbiddenNames = @(
    "godzilla.exe", "godzilla_offline.exe", "commeg32.dll", "initar.dll", "mss32.dll",
    "bots.dat", "ddraw.ini", "launcher.ini", "char.bin", "arena.dat", "monster.dat", "spell.bin"
)
$forbiddenExts = @(".pcx", ".wav", ".vox", ".iso", ".bin", ".log", ".dmp", ".bmp")
$stagedFiles = Get-ChildItem -Recurse -File $stage
foreach ($f in $stagedFiles) {
    if ($forbiddenNames -contains $f.Name.ToLower()) {
        throw "CLEAN-ROOM AUDIT FAILED: Forbidden file in release stage: $($f.FullName)"
    }
    if ($forbiddenExts -contains $f.Extension.ToLower()) {
        throw "CLEAN-ROOM AUDIT FAILED: Forbidden extension in release stage: $($f.FullName)"
    }
}
Write-Host ("Clean-room audit passed ({0} files staged, 0 copyrighted assets, 0 live configs)." -f $stagedFiles.Count)

Compress-Archive -Path (Join-Path $stage "*") -DestinationPath $zipPath -CompressionLevel Optimal
$hash = (Get-FileHash -Algorithm SHA256 $zipPath).Hash
Write-Host "Created clean release package: $zipPath"
Write-Host "SHA-256: $hash"
Get-Item $zipPath | Select-Object Name, @{Name="MB";Expression={[math]::Round($_.Length/1MB,2)}}
