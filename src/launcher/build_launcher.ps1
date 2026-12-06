$ErrorActionPreference = 'Stop'
if (Test-Path "C:\msys64\mingw32\bin") {
    $env:PATH = "C:\msys64\mingw32\bin;" + $env:PATH
}

$repoRoot = Resolve-Path (Join-Path $PSScriptRoot "..\..")
$buildDir = Join-Path $repoRoot "build"
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null

$srcFile = Join-Path $PSScriptRoot "godzilla_launcher.c"
$outExe  = Join-Path $buildDir "godzilla_launcher.exe"

Write-Host "Building 32-bit godzilla_launcher.exe with i686 MinGW GCC (-Wall -Wextra -Werror)..."
& gcc -m32 -O2 -Wall -Wextra -Werror `
    -static-libgcc `
    -mwindows `
    $srcFile `
    -o $outExe `
    -lkernel32 -luser32 -lgdi32 -lshell32 -lole32 -luuid

if ($LASTEXITCODE -ne 0) {
    throw "GCC build failed with exit code $LASTEXITCODE"
}

$fi = Get-Item $outExe
Write-Host ("Built {0} ({1} bytes)" -f $fi.FullName, $fi.Length)

# Verify strictly standard Windows system DLL imports
$dump = & objdump -p $outExe | Out-String
$dlls = [regex]::Matches($dump, 'DLL Name:\s+(\S+)') | ForEach-Object { $_.Groups[1].Value }
Write-Host ("Imports: {0}" -f ($dlls -join ", "))
$allowed = @("kernel32.dll", "user32.dll", "gdi32.dll", "shell32.dll", "ole32.dll", "msvcrt.dll")
foreach ($d in $dlls) {
    if ($d.ToLower() -notin $allowed) {
        throw "Unexpected DLL import in godzilla_launcher.exe: $d"
    }
}
Write-Host "Verified clean system-only DLL imports."
