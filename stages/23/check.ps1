# Builds every preset and runs every check, and stops at the first failure,
# so a failed build can't pass for a good one. Run it in this folder, in
# PowerShell, before saying a job is done:
#
#     .\check.ps1
#
# First it starts Visual Studio's x64 build tools, as AGENTS.md does, unless
# this PowerShell has them already. Then it runs the workflow of each preset
# in CMakePresets.json in turn, windows-debug, windows-release and then
# windows-asan, and each workflow configures its preset, builds it, and runs
# CTest, which runs every test and every check. A workflow stops at the
# first of those steps that fails, and so does this: it says which preset
# failed, runs no more, and exits with 1. It says they all passed, and exits
# with 0, only when every step of every workflow has.

# The presets, in the order they're checked
$presets = "windows-debug", "windows-release", "windows-asan"

# What CMake writes to stderr is only words: whether a step failed is in the
# code it exits with
$ErrorActionPreference = "Continue"

if ($env:VSCMD_ARG_TGT_ARCH -ne "x64")
{
    $vs = "C:\Program Files\Microsoft Visual Studio\18\Community"
    $devShell = "$vs\Common7\Tools\Launch-VsDevShell.ps1"
    if (-not (Test-Path $devShell))
    {
        Write-Host "check.ps1 can't find Visual Studio's build tools in $vs"
        exit 1
    }
    & $devShell -Arch amd64 -HostArch amd64 -SkipAutomaticLocation |
        Out-Null
}

# Without CMake, nothing below would run, and nothing would fail
if (-not (Get-Command cmake -ErrorAction SilentlyContinue))
{
    Write-Host "check.ps1 can't find CMake, which Visual Studio's build" `
        "tools bring"
    exit 1
}

$failed = ""
Push-Location $PSScriptRoot
try
{
    foreach ($preset in $presets)
    {
        cmake --workflow --preset $preset
        if ($LASTEXITCODE -ne 0)
        {
            $failed = $preset
            break
        }
    }
}
finally
{
    Pop-Location
}

if ($failed -ne "")
{
    Write-Host ""
    Write-Host "check.ps1 FAILED: the $failed preset failed, as shown above," `
        "and nothing after it was run."
    exit 1
}
Write-Host ""
Write-Host "check.ps1 passed: every preset built, and every check passed in" `
    "each: $($presets -join ', ')."
exit 0
