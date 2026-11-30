# The review's checks on Wickstand, from a clean build of each preset.
# Runs in Wickstand's folder, whose out/ git ignores, and keeps each output
# beside this script.
$ErrorActionPreference = "Continue"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$vs = "C:\Program Files\Microsoft Visual Studio\18\Community"
& "$vs\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation | Out-Null
Set-Location "C:\LCPPBBG\WITH AI\wickstand"
$env:SDL_AUDIO_DRIVER = "dummy"
$env:SDL_VIDEO_DRIVER = "offscreen"
foreach ($preset in "windows-debug", "windows-release")
{
    $short = if ($preset -eq "windows-debug") { "debug" } else { "release" }
    if (Test-Path "out\build\$preset") { Remove-Item -Recurse -Force "out\build\$preset" }
    cmd /c "cmake --preset $preset > `"$here\$short-configure.txt`" 2>&1"
    cmd /c "cmake --build --preset $preset > `"$here\$short-build.txt`" 2>&1"
    cmd /c "ctest --preset $preset > `"$here\$short-ctest.txt`" 2>&1"
}
cmd /c "git status --short > `"$here\review-status.txt`" 2>&1"
cmd /c "git diff --stat > `"$here\review-diffstat.txt`" 2>&1"
"done"
