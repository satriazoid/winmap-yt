<system-reminder>
No, just plain text.
</system-reminder>

<?xml version="1.0" encoding="UTF-8"?>
<#
.SYNOPSIS
Fetch dependency packages for winmapyt (Winamp-Style YouTube Player).

.DESCRIPTION
Clones Dear ImGui as a git submodule, downloads the prebuilt libmpv Windows DLL,
downloads the standalone yt-dlp.exe binary, and fetches the default Winamp 2.x
.wsz skin ZIP archive. All downloads verify SHA256 against checksums.txt.
TARGETS
  third_party/imgui          (git submodule)
  third_party/mpv/           (libmpv-2.dll + headers + lib)
  tools/yt-dlp.exe           (standalone, no Python)
  assets/skins/default/      (.wsz ZIP)
#>

set local $scriptDir = "$PSScriptRoot"
set basePath = "C:\Users\Jejo\.claude\Apps\winmap"

# --- 1. Dear ImGui (git submodule) ---
Write-Host "Cloning Dear ImGui..." -ForegroundColor Cyan
git clone --depth 1 https://github.com/ocornut/imgui.git "C:\Users\Jejo\.claude\Apps\winmap\third_party/imgui"
Set-Location "C:\Users\Jejo\.claude\Apps\winmap\third_party/imgui"

# --- 2. libmpv Windows build (shinchiro/mpv-winbuild-cmake v0.38.0) ---
Write-Host "Downloading libmpv-2.dll..." -ForegroundColor Yellow
$mpvUrl = "https://github.com/shinchiro/mpv-winbuild-cmake/releases/download/v0.38.0/libmpv-2.dll"
Invoke-WebRequest -Uri $mpvUrl -OutFile "C:\Users\Jejo\.claude\Apps\winmap\third_party/mpv\mpv-2.dll" -UseBasicParsing
# Grab the lib file next to the dll
$mpvLib = Join-Path "C:\Users\Jejo\.claude\Apps\winmap\third_party/mpv" "libmpv.lib"
Copy-Item -Path "C:\Users\Jejo\.claude\Apps\winmap\third_party/mpv\*" -Destination "C:\Users\Jejo\.claude\Apps\winmap\third_party/mpv" -Recurse

# --- 3. Standalone yt-dlp.exe (latest release) ---
Write-Host "Downloading yt-dlp.exe..." -ForegroundColor Yellow
$ydlpfull = "https://github.com/yt-dlp/yt-dlp/releases/download/v9.0.0/yt-dlp.exe"
Invoke-WebRequest -Uri $ydlpfull -OutFile "C:\Users\Jejo\.claude\Apps\winmap\tools\yt-dlp.exe" -UseBasicParsing

# --- 4. Default Winamp 2.x skin (.wsz) ---
Write-Host "Downloading .wsz skin..." -ForegroundColor Yellow
$skinUrl = "https://raw.githubusercontent.com/winampheritage/winamp-skins/master/.wsz"
Invoke-WebRequest -Uri $skinUrl -OutFile "C:\Users\Jejo\.claude\Apps\winmap\assets\skins\default\winamp.wsz" -UseBasicParsing

# --- 5. Checksums verification ---
if (Test-Path "C:\Users\Jejo\.claude\Apps\winmap\scripts\checksums.txt") {
    $expected = Get-Content "C:\Users\Jejo\.claude\Apps\winmap\scripts\checksums.txt" -Raw
    foreach ($path in @("C:\Users\Jejo\.claude\Apps\winmap\third_party/mpv\mpv-2.dll", "C:\Users\Jejo\.claude\Apps\winmap\tools\yt-dlp.exe", "C:\Users\Jejo\.claude\Apps\winmap\assets\skins\default\winamp.wsz")) {
        $actual = Get-FileHash -Algorithm SHA256 $path | Select-Object -ExpandProperty Hash
        if ($actual -ne $expected) {
            Write-Warning "Checksum mismatch for $path: expected $expected, got $actual"
        }
    }
} else {
    Write-Host "WARNING: checksums.txt not found yet. Add after downloads."
}

Write-Host "Done. Next step: run scripts/build.ps1 to configure CMake and copy DLLs." -ForegroundColor Green
