# Builds the release folder release\BioNick2 and release\BioNick2-v<version>-Windows-x64.zip from the static-runtime release build. The zip name says
# the system and processor, and recomplauncher.json sits beside bcr2.exe, as RecompLauncher installs it.
# Usage: powershell -NoProfile -File tools\make_release.ps1 [-NoBuild]   (the version is BCR2_VERSION in host\version.h, which the exe also reports)
#   The release build lives in build\release_obj (Release, BCR2_STATIC_CRT=ON, so no Visual C++ redistributable is needed); it is configured here
#   the first time. -NoBuild packages the exe already there.
# Zip entries use forward slashes (Windows PowerShell 5.1's Compress-Archive writes backslashes, which other unzip tools mishandle).
#   -SignThumbprint <SHA-1 of a code-signing certificate in the user's certificate store>: signs bcr2.exe (Authenticode, SHA-256, timestamped). A signature
#   is what antivirus programs and SmartScreen trust most. Without it the exe is unsigned.
param([switch]$NoBuild, [string]$SignThumbprint = '', [string]$TimestampUrl = 'http://timestamp.digicert.com')
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if ((Get-Content -Raw (Join-Path $root 'host\version.h')) -notmatch '#define BCR2_VERSION "([^"]+)"') { throw 'no BCR2_VERSION in host\version.h' }
$Version = $Matches[1]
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
Copy-Item (Join-Path $root 'RELEASE_NOTES.md') $out
New-Item -ItemType Directory -Force (Join-Path $out 'docs\images') | Out-Null
Copy-Item (Join-Path $root 'docs\images\bionick2-logo.png') (Join-Path $out 'docs\images')   # the README's logo
$lic = New-Item -ItemType Directory -Force (Join-Path $out 'licenses')
$ra = Join-Path $root 'thirdparty\recompachievements'
Copy-Item (Join-Path $ra 'LICENSE') (Join-Path $lic 'RecompAchievements-LICENSE.txt')
Copy-Item (Join-Path $ra 'rcheevos\LICENSE') (Join-Path $lic 'rcheevos-LICENSE.txt')
Copy-Item (Join-Path $ra 'cjson\LICENSE') (Join-Path $lic 'cJSON-LICENSE.txt')
Copy-Item (Join-Path $root 'recomplauncher.json') $out
Copy-Item (Join-Path $root 'host\assets') (Join-Path $out 'assets') -Recurse

if ($SignThumbprint) {
    $signtool = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\*\x64\signtool.exe" -ErrorAction SilentlyContinue | Sort-Object FullName | Select-Object -Last 1
    if (-not $signtool) { throw 'signtool.exe not found (Windows SDK)' }
    & $signtool.FullName sign /sha1 $SignThumbprint /fd SHA256 /tr $TimestampUrl /td SHA256 /d 'Bio Nick 2' (Join-Path $out 'bcr2.exe')
    if ($LASTEXITCODE -ne 0) { throw 'signing failed' }
}
$lines = foreach ($f in Get-ChildItem $out -Recurse -File | Sort-Object FullName) { (Get-FileHash $f.FullName -Algorithm SHA256).Hash.ToLower() + '  ' + $f.FullName.Substring($out.Length + 1).Replace('\', '/') }
[System.IO.File]::WriteAllLines((Join-Path $out 'SHA256SUMS.txt'), [string[]]$lines)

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
(Get-FileHash $zip -Algorithm SHA256).Hash.ToLower() + "  " + (Split-Path -Leaf $zip) | Set-Content -Encoding ascii "$zip.sha256.txt"
"Release: $zip ($([math]::Round((Get-Item $zip).Length / 1MB, 1)) MB)"
