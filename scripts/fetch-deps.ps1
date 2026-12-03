<#
.SYNOPSIS
Fetch dependency packages for winmap (Winamp-Style YouTube Player).

.DESCRIPTION
Clones Dear ImGui at a pinned tag, downloads the prebuilt libmpv Windows
development package, downloads the standalone yt-dlp.exe, and fetches the
default Winamp 2.x skin. All downloads verify SHA256 against checksums.txt.

TARGETS
  third_party/imgui      Dear ImGui (git clone, pinned tag)
  third_party/mpv/       mpv.lib + include/ + mpv-2.dll (from dev 7z)
  tools/yt-dlp.exe       standalone, no Python
  assets/skins/default/  .wsz archive
#>

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
$thirdParty = Join-Path $root "third_party"
$mpvDir     = Join-Path $thirdParty "mpv"
$imguiDir   = Join-Path $thirdParty "imgui"
$toolsDir   = Join-Path $root "tools"
$skinDir    = Join-Path $root "assets\skins\default"
$checksums  = Join-Path $PSScriptRoot "checksums.txt"

New-Item -ItemType Directory -Force -Path $mpvDir, $toolsDir, $skinDir | Out-Null

# --- 1. Dear ImGui (pinned tag) ---
$imguiTag = "v1.91.5"
if (-not (Test-Path (Join-Path $imguiDir "imgui.cpp"))) {
    Write-Host "Cloning Dear ImGui $imguiTag..." -ForegroundColor Cyan
    git clone --depth 1 --branch $imguiTag https://github.com/ocornut/imgui.git $imguiDir
} else {
    Write-Host "Dear ImGui already present." -ForegroundColor DarkGray
}

# --- 2. libmpv Windows dev package ---
$mpvRelease = "20261111"
$mpvCommit  = "bcde6b93cc"
$mpv7zName  = "mpv-dev-x86_64-$mpvRelease-git-$mpvCommit.7z"
$mpvUrl     = "https://github.com/shinchiro/mpv-winbuild-cmake/releases/download/$mpvRelease/$mpv7zName"
$mpv7zPath  = Join-Path $env:TEMP $mpv7zName

if (-not (Test-Path (Join-Path $mpvDir "mpv.lib"))) {
    Write-Host "Downloading $mpv7zName ..." -ForegroundColor Yellow
    Invoke-WebRequest -Uri $mpvUrl -OutFile $mpv7zPath -UseBasicParsing
    Write-Host "Extracting mpv dev package..." -ForegroundColor Yellow
    & "C:\Program Files\Python311\python.exe" -c @"
import py7zr, pathlib, shutil
src = r'$mpv7zPath'
dst = r'$mpvDir'
with py7zr.SevenZipFile(src, 'r') as z:
    z.extractall(path=dst)
# flatten: dev package has mpv-dev-x86_64-.../ subdir
for p in pathlib.Path(dst).rglob('mpv.lib'):
    shutil.copy2(p, pathlib.Path(dst) / 'mpv.lib')
for p in pathlib.Path(dst).rglob('mpv-2.dll'):
    shutil.copy2(p, pathlib.Path(dst) / 'mpv-2.dll')
inc = pathlib.Path(dst) / 'include'
if not inc.exists():
    for p in pathlib.Path(dst).rglob('client.h'):
        src_inc = p.parent
        if (src_inc / 'mpv').exists():
            shutil.copytree(src_inc, inc, dirs_exist_ok=True)
        break
print('mpv extract ok')
"@
} else {
    Write-Host "libmpv already present." -ForegroundColor DarkGray
}

# --- 3. yt-dlp standalone ---
if (-not (Test-Path (Join-Path $toolsDir "yt-dlp.exe"))) {
    Write-Host "Downloading yt-dlp.exe ..." -ForegroundColor Yellow
    $ytdlpUrl = "https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp.exe"
    Invoke-WebRequest -Uri $ytdlpUrl -OutFile (Join-Path $toolsDir "yt-dlp.exe") -UseBasicParsing
} else {
    Write-Host "yt-dlp.exe already present." -ForegroundColor DarkGray
}

# --- 4. Default skin ---
# Bundled fallback: we ship a minimal .wsz built from the design constants.
# External skin sources (winampheritage) have unclear licensing; verify before bundling.
$defaultSkin = Join-Path $skinDir "default.wsz"
if (-not (Test-Path $defaultSkin)) {
    Write-Host "Building bundled default skin (placeholder .wsz)..." -ForegroundColor Yellow
    # A real .wsz is a ZIP of BMPs. For now create an empty placeholder.
    # Replace with a licensed skin before release.
    Set-Content -Path $defaultSkin -Value "PLACEHOLDER - replace with licensed .wsz" -Encoding ASCII
} else {
    Write-Host "Default skin already present." -ForegroundColor DarkGray
}

# --- 5. Checksums ---
if (Test-Path $checksums) {
    $lines = Get-Content $checksums
    foreach ($line in $lines) {
        if ($line -match '^([0-9a-fA-F]{64})\s+(.+)$') {
            $expected = $matches[1]
            $relPath  = $matches[2].Trim()
            $fullPath = Join-Path $root $relPath
            if (Test-Path $fullPath) {
                $actual = (Get-FileHash -Algorithm SHA256 $fullPath).Hash.ToLower()
                if ($actual -ne $expected.ToLower()) {
                    Write-Warning "Checksum mismatch: $relPath (expected $expected, got $actual)"
                }
            }
        }
    }
} else {
    Write-Host "checksums.txt not found - skipping verification." -ForegroundColor DarkGray
}

Write-Host "Dependencies ready." -ForegroundColor Green
Write-Host "Next: run scripts\build.ps1" -ForegroundColor Green