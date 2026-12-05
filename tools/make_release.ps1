# Builds the release folder release\BioNick2 and release\BioNick2-v<version>-Windows-x64.zip from the static-runtime release build. The zip name says
# the system and processor, and recomplauncher.json sits beside bcr2.exe, as RecompLauncher installs it.
# Usage: powershell -NoProfile -File tools\make_release.ps1 [-Version 1.1] [-NoBuild]
#   The release build lives in build\release_obj (Release, BCR2_STATIC_CRT=ON, so no Visual C++ redistributable is needed); it is configured here
#   the first time. -NoBuild packages the exe already there.
# Zip entries use forward slashes (Windows PowerShell 5.1's Compress-Archive writes backslashes, which other unzip tools mishandle).
param([string]$Version = '1.1', [switch]$NoBuild)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$bin = Join-Path $root 'build\release_obj'
$out = Join-Path $root 'release\BioNick2'
$zip = Join-Path $root "release\BioNick2-v$Version-Windows-x64.zip"

if (-not $NoBuild) {
    $vcvars = 'C:\Program Files\Microsoft Visual Studio\18\Professional\VC\Auxiliary\Build\vcvars64.bat'
    $cfg = if (Test-Path (Join-Path $bin 'build.ninja')) { '' } else {
        "cmake -S `"$root\host`" -B `"$bin`" -G Ninja -DCMAKE_CXX_COMPILER=clang-cl -DCMAKE_BUILD_TYPE=Release -DBCR2_STATIC_CRT=ON && " }
    cmd /c "call `"$vcvars`" >nul && $cfg cmake --build `"$bin`" --target bcr2"
    if ($LASTEXITCODE -ne 0) { throw "release build failed" }
}
$exe = Join-Path $bin 'bcr2.exe'
if (-not (Test-Path $exe)) { throw "$exe is missing" }

if (Test-Path $out) { Remove-Item -Recurse -Force $out }
New-Item -ItemType Directory -Force $out | Out-Null
Copy-Item $exe $out
Copy-Item (Join-Path $root 'host\shader_manifest.txt') $out
Copy-Item (Join-Path $root 'README.md') $out
Copy-Item (Join-Path $root 'recomplauncher.json') $out
Copy-Item (Join-Path $root 'host\assets') (Join-Path $out 'assets') -Recurse

Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
if (Test-Path $zip) { Remove-Item $zip }
$z = [System.IO.Compression.ZipFile]::Open($zip, [System.IO.Compression.ZipArchiveMode]::Create)
try {
    $base = Split-Path -Parent $out
    foreach ($f in Get-ChildItem $out -Recurse -File | Sort-Object FullName) {
        $name = $f.FullName.Substring($base.Length + 1).Replace('\', '/')
        [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($z, $f.FullName, $name, [System.IO.Compression.CompressionLevel]::Optimal) | Out-Null
    }
} finally { $z.Dispose() }
"Release: $zip ($([math]::Round((Get-Item $zip).Length / 1MB, 1)) MB)"
