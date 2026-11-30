# Builds every preset and runs every check, and stops at the first failure,
# so a failed build can't pass for a good one. Run it in this folder, in
# PowerShell, before saying a job is done:
#
#     .\check.ps1
#
# First it starts Visual Studio's x64 build tools, as AGENTS.md does, unless
# this PowerShell has them already. Then it runs the workflow of each preset
# in CMakePresets.json in turn, windows-debug, windows-release and then
# windows-asan, and from Chapter 24 web, the browser's, and each workflow
# configures its preset, builds it, and runs CTest, which runs every test
# and every check. A workflow stops at the first of those steps that fails,
# and so does this: it says which preset failed, runs no more, and exits
# with 1. It says they all passed, and exits with 0, only when every step of
# every workflow has.
#
# From Chapter 24, it sets Emscripten up for the web preset itself, as
# docs/WEB.md says, unless this PowerShell has it set up already, which
# keeps its own: from the folder that WICKDOWN_EMSDK names, or else
# C:\_tools\emsdk, it sets EMSDK, EMSDK_NODE, EMSDK_PYTHON and the PATH as
# emsdk_env.bat would, with the Node and the Python that Emscripten's own
# settings file there, .emscripten, names, but without running it, since it
# writes a file into that folder, which nothing changes. With no Emscripten
# there, it says that the web was left out, and why, and passes once the
# Windows presets have, so Windows alone gets a pass. With Emscripten set up,
# CMake lists the web preset, and a check that finds no web preset to build
# fails, so the web is never left out without a word.
#
# From Part 4's review, once the web preset has passed, it runs the browser
# check, tests/CheckBrowser.mjs, with Emscripten's own Node, where Microsoft
# Edge is installed, as it runs the web where Emscripten is: the page
# served on this computer, in Edge, headless and muted, as the check's first
# comment says. With no Edge where it looks, in the folder that
# WICKDOWN_EDGE names, or else Edge's own, it says plainly that the browser
# check was left out, and why, naming where it looked, and still passes, as
# it does without the web, where the browser check is left out too.

# The presets, in the order they're checked: the web's is added below, if
# Emscripten is set up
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

# The file a line of .emscripten names, such as its NODE_JS, with $CFGDIR,
# the folder the file is in, put in, or "" if it names none
function Get-EmscriptenSetting($folder, $name)
{
    $line = Select-String -Path "$folder\.emscripten" `
        -Pattern "^$name\s*=\s*'([^']*)'" | Select-Object -First 1
    if ($null -eq $line)
    {
        return ""
    }
    $path = $line.Matches[0].Groups[1].Value.Replace('$CFGDIR', $folder)
    return $path.Replace("/", "\")
}

# Emscripten, for the web preset: this PowerShell's own, or set up here
$web = ""
if ($env:EMSDK)
{
    $web = "this PowerShell's Emscripten, in $env:EMSDK"
}
else
{
    $emsdk = $env:WICKDOWN_EMSDK
    if (-not $emsdk)
    {
        $emsdk = "C:\_tools\emsdk"
    }
    $emcc = "$emsdk\upstream\emscripten\emcc.exe"
    $node = ""
    $python = ""
    if ((Test-Path $emcc) -and (Test-Path "$emsdk\.emscripten"))
    {
        $node = Get-EmscriptenSetting $emsdk "NODE_JS"
        $python = Get-EmscriptenSetting $emsdk "PYTHON"
    }
    if (-not (Test-Path $emcc))
    {
        $leftOut = "there's no Emscripten in $emsdk, as $emcc"
    }
    elseif (-not $node -or -not (Test-Path $node) -or -not $python -or
            -not (Test-Path $python))
    {
        $leftOut = "Emscripten's settings in $emsdk\.emscripten name no" +
            " Node or Python that's there"
    }
    else
    {
        $env:EMSDK = $emsdk.Replace("\", "/")
        $env:EMSDK_NODE = $node
        $env:EMSDK_PYTHON = $python
        $nodeFolder = Split-Path $node
        $env:PATH = "$emsdk;$emsdk\upstream\emscripten;$nodeFolder;" +
            $env:PATH
        $web = "Emscripten in $emsdk"
    }
}

if ($web -ne "")
{
    # CMake lists the web preset only where Emscripten is set up, so one
    # that isn't listed would leave the browser's build out unchecked
    Push-Location $PSScriptRoot
    $listed = cmake --list-presets 2>&1 | Out-String
    Pop-Location
    if ($listed -notmatch '"web"')
    {
        Write-Host "check.ps1 FAILED: it found $web, but CMake lists no" `
            "web preset to build"
        exit 1
    }
    Write-Host "check.ps1: the web is built and checked too, with $web"
    $presets += "web"
}
else
{
    Write-Host "check.ps1: the web is left out, since $leftOut"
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

# From Part 4's review, the browser check, on the page the web preset made,
# with the runner the first Windows preset made, where Edge is installed
$edge = $env:WICKDOWN_EDGE
if (-not $edge)
{
    $edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
}
$browserLeftOut = ""
if ($web -eq "")
{
    $browserLeftOut = "the web was left out, so there's no page to check"
}
elseif (-not (Test-Path $edge))
{
    $browserLeftOut = "there's no Microsoft Edge at $edge"
}
else
{
    Write-Host "check.ps1: the browser check, in Edge at $edge"
    $checkNode = $env:EMSDK_NODE
    if (-not $checkNode)
    {
        $checkNode = "node"
    }
    Push-Location $PSScriptRoot
    try
    {
        & $checkNode tests\CheckBrowser.mjs out\build\web\Wickdown `
            out\build\windows-debug\runner.exe out\build\web\browser_check `
            $edge
        $browserCode = $LASTEXITCODE
    }
    finally
    {
        Pop-Location
    }
    if ($browserCode -ne 0)
    {
        Write-Host ""
        Write-Host "check.ps1 FAILED: the browser check failed, as shown above."
        exit 1
    }
}
Write-Host ""
if ($web -eq "")
{
    Write-Host "check.ps1: the web was left out, since $leftOut."
}
if ($browserLeftOut -ne "")
{
    Write-Host "check.ps1: the browser check was left out, since" `
        "$browserLeftOut."
}
else
{
    Write-Host "check.ps1: the browser check passed, in Edge."
}
Write-Host "check.ps1 passed: every preset built, and every check passed in" `
    "each: $($presets -join ', ')."
exit 0
