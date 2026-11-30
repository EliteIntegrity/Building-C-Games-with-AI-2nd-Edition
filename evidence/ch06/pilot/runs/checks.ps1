# The review's checks on the pilot's Chapter 6, from a clean build.
# Runs in the pilot folder, whose out/ git ignores, and keeps each output
# beside this script.
$ErrorActionPreference = "Continue"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$pilot = "C:\LCPPBBG\WITH AI\pilot"
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath
& "$vs\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation | Out-Null
Set-Location $pilot
if (Test-Path "out\build\windows-debug") { Remove-Item -Recurse -Force "out\build\windows-debug" }
$env:SDL_AUDIO_DRIVER = "dummy"
$env:SDL_VIDEO_DRIVER = "offscreen"
$out = Join-Path $here "after"
cmd /c "cmake --preset windows-debug > `"$out-configure.txt`" 2>&1"
cmd /c "cmake --build --preset windows-debug > `"$out-build.txt`" 2>&1"
cmd /c "ctest --preset windows-debug > `"$out-ctest.txt`" 2>&1"
cmd /c ".\out\build\windows-debug\tests.exe > `"$out-tests.txt`" 2>&1"
cmd /c "git status --short > `"$here\review-status.txt`" 2>&1"
cmd /c "git diff --stat > `"$here\review-diffstat.txt`" 2>&1"
"done"
