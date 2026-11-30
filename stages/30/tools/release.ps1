# The release, from Chapter 30, as docs/SHIP.md says: one script, run in
# the project folder, that builds the windows-release and web presets, makes
# a folder of each in out\release, Wickdown-<version>-windows and
# Wickdown-<version>-web, each with the game, LICENSES.txt and README.txt,
# and then checks each from a copy of its own under the system's temporary
# folder, away from the project. Run it in PowerShell, in this folder's
# parent, the project folder:
#
#     .\tools\release.ps1
#     powershell -ExecutionPolicy Bypass -File .\tools\release.ps1
#
# It starts Visual Studio's x64 build tools and Emscripten as .\check.ps1
# does, from C:\_tools\emsdk unless this PowerShell has them, and Edge,
# headless and muted, for the web's check, using only the tools there and
# downloading nothing. It stops at the first step that fails, saying which,
# and exits with 1; with every step passed, it exits with 0 and its report,
# also kept as out\release\report.txt, says for each folder what it holds,
# its size, every notice in its LICENSES.txt and where it came from, and
# what the check saw.
#
# Every notice comes from this computer's own copies, in third_party and in
# Emscripten's folder, never from the internet. One it can't find, it
# doesn't guess: it stops before making anything, naming what's missing,
# for the owner to decide. With -TryWithoutMissing it makes and checks the
# folders all the same, each named with -UNFINISHED after it and its
# LICENSES.txt saying what's missing at its top, and still exits with 1, so
# a release with a notice missing can be tried and never shipped.
#
# From Chapter 30's seams, its parts are in files of their own beside it,
# which it dot-sources: the notices and LICENSES.txt in
# release-notices.ps1, README.txt in release-readme.ps1, and the check of
# the folders in release-check.ps1, with the web's half in
# release-browser.mjs. From Part 6's review, each LICENSES.txt is held to
# the inventory, release-inventory.psd1, by release-inventory.ps1, which
# release-notices-tests.ps1 tests without building, and the Windows copy's
# start, with each of the check's asks, is in release-windows.ps1.
param([switch]$TryWithoutMissing)

# ---------------------------------------------------------------------------
# THE OWNER'S LINE: who made Wickdown, and on what terms it's shared, as
# the owner decided it, in each README.txt and under the title of each
# LICENSES.txt, before the notices, each wrapped as the rest of its file
# is. Only the owner changes it
$OWNER_LINE = "Made by John Horton for the book Building C++ Games with " +
    "AI, GameCodeSchool.com. Its code is shared in the book's repository, " +
    "on that repository's terms."
# ---------------------------------------------------------------------------

$ErrorActionPreference = "Continue"
$project = Split-Path -Parent $PSScriptRoot
Set-Location $project

# Stops the release, saying why, with 1
function Stop-Release($why)
{
    Write-Host ""
    Write-Host "release.ps1 FAILED: $why"
    exit 1
}

# Says a step of the release
function Say($words)
{
    Write-Host "release: $words"
}

# From Chapter 30's seams, how wide a README's or LICENSES.txt's own lines
# are, before they wrap
$TEXT_WIDTH = 74

# This text, its words wrapped onto lines as wide as TEXT_WIDTH at most,
# and a word wider than that on a line of its own, joined by "`n"
function Format-Text([string]$text)
{
    $lines = New-Object System.Collections.ArrayList
    $line = ""
    foreach ($word in ($text -split " +" | Where-Object { $_ -ne "" }))
    {
        if ($line -eq "")
        {
            $line = $word
        }
        elseif ($line.Length + 1 + $word.Length -le $TEXT_WIDTH)
        {
            $line += " $word"
        }
        else
        {
            [void]$lines.Add($line)
            $line = $word
        }
    }
    if ($line -ne "")
    {
        [void]$lines.Add($line)
    }
    return $lines -join "`n"
}

# Writes text to a file as UTF-8, with no mark at its start, and from Part
# 6's review, stops the release if it can't
function Write-Text($path, $text)
{
    try
    {
        [System.IO.File]::WriteAllText($path, $text,
            (New-Object System.Text.UTF8Encoding $false))
    }
    catch
    {
        Stop-Release "it couldn't write ${path}: $($_.Exception.Message)"
    }
}

# From Part 6's review: copies files or a folder for the release, as
# Copy-Item does, stopping the release if any of it fails
function Copy-Release($from, $to, [switch]$Recurse)
{
    try
    {
        Copy-Item -Path $from -Destination $to -Recurse:$Recurse `
            -ErrorAction Stop
    }
    catch
    {
        Stop-Release "it couldn't copy $from to ${to}: $($_.Exception.Message)"
    }
}

# From Part 6's review: makes an empty folder for the release, taking away
# one already there, stopping the release if either fails
function New-ReleaseFolder($path)
{
    if (Test-Path -LiteralPath $path)
    {
        Remove-Item -Recurse -Force -LiteralPath $path `
            -ErrorAction SilentlyContinue
        if (Test-Path -LiteralPath $path)
        {
            Stop-Release "it couldn't take away the $path made before"
        }
    }
    try
    {
        New-Item -ItemType Directory $path -ErrorAction Stop | Out-Null
    }
    catch
    {
        Stop-Release "it couldn't make ${path}: $($_.Exception.Message)"
    }
}

# The release's parts, beside this script
. (Join-Path $PSScriptRoot "release-notices.ps1")
. (Join-Path $PSScriptRoot "release-inventory.ps1")
. (Join-Path $PSScriptRoot "release-readme.ps1")
. (Join-Path $PSScriptRoot "release-check.ps1")
. (Join-Path $PSScriptRoot "release-windows.ps1")

# ---------------------------------------------------------------------------
# The tools: Visual Studio's x64 build tools, Emscripten and Edge, as
# .\check.ps1 finds them
if ($env:VSCMD_ARG_TGT_ARCH -ne "x64")
{
    $vs = "C:\Program Files\Microsoft Visual Studio\18\Community"
    $devShell = "$vs\Common7\Tools\Launch-VsDevShell.ps1"
    if (-not (Test-Path $devShell))
    {
        Stop-Release "it can't find Visual Studio's build tools in $vs"
    }
    & $devShell -Arch amd64 -HostArch amd64 -SkipAutomaticLocation |
        Out-Null
    Set-Location $project
}

# The file a line of .emscripten names, with $CFGDIR put in, or ""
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
if (-not $env:EMSDK)
{
    $emsdk = $env:WICKDOWN_EMSDK
    if (-not $emsdk)
    {
        $emsdk = "C:\_tools\emsdk"
    }
    if (-not (Test-Path "$emsdk\upstream\emscripten\emcc.exe"))
    {
        Stop-Release ("the release is the web's too, and there's no " +
            "Emscripten in $emsdk")
    }
    $node = Get-EmscriptenSetting $emsdk "NODE_JS"
    $python = Get-EmscriptenSetting $emsdk "PYTHON"
    $env:EMSDK = $emsdk.Replace("\", "/")
    $env:EMSDK_NODE = $node
    $env:EMSDK_PYTHON = $python
    $env:PATH = "$emsdk;$emsdk\upstream\emscripten;$(Split-Path $node);" +
        $env:PATH
}
$emscripten = (Join-Path $env:EMSDK "upstream\emscripten").Replace("/", "\")
$ports = Join-Path $emscripten "cache\ports"
$edge = $env:WICKDOWN_EDGE
if (-not $edge)
{
    $edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
}
if (-not (Test-Path $edge))
{
    Stop-Release ("the web's check needs Microsoft Edge, and there's none " +
        "at $edge")
}

# ---------------------------------------------------------------------------
# 1. The two builds, as their presets make them
foreach ($preset in "windows-release", "web")
{
    Say "building $preset"
    cmake --preset $preset | Out-Null
    if ($LASTEXITCODE -ne 0)
    {
        Stop-Release "the $preset preset didn't configure"
    }
    cmake --build --preset $preset
    if ($LASTEXITCODE -ne 0)
    {
        Stop-Release "the $preset preset didn't build"
    }
}
$windowsBuild = Join-Path $project "out\build\windows-release"
$webBuild = Join-Path $project "out\build\web\Wickdown"

# The game's version, from the one place it's written
$versionLine = Select-String -Path "src\game\Version.h" `
    -Pattern 'VERSION = "([0-9]+\.[0-9]+\.[0-9]+)"' | Select-Object -First 1
if ($null -eq $versionLine)
{
    Stop-Release "src\game\Version.h names no version of three numbers"
}
$version = $versionLine.Matches[0].Groups[1].Value
Say "the version is $version"

# ---------------------------------------------------------------------------
# 2. The notices, each from its own file on this computer
$notices = New-Object System.Collections.ArrayList
$missing = New-Object System.Collections.ArrayList
$missingFor = @{ windows = New-Object System.Collections.ArrayList;
                 web = New-Object System.Collections.ArrayList }

$third = Join-Path $project "third_party"
Add-Notices

if ($missing.Count -gt 0)
{
    Write-Host ""
    Say "these notices aren't on this computer, so the owner must decide:"
    $missing | ForEach-Object { Write-Host "    $_" }
    if (-not $TryWithoutMissing)
    {
        Stop-Release ("$($missing.Count) notice(s) are missing, as above, " +
            "so there's no release. With -TryWithoutMissing, the folders " +
            "are made and checked all the same, as UNFINISHED")
    }
}

# ---------------------------------------------------------------------------
# 3. The folders
$release = Join-Path $project "out\release"
$windowsSuffix = if ($missingFor.windows.Count -gt 0) { "-UNFINISHED" }
$webSuffix = if ($missingFor.web.Count -gt 0) { "-UNFINISHED" }
$windows = Join-Path $release "Wickdown-$version-windows$windowsSuffix"
$web = Join-Path $release "Wickdown-$version-web$webSuffix"
if (-not (Test-Path -LiteralPath $release))
{
    New-ReleaseFolder $release
}

# From Part 6's review, a copy that fails stops the release, and what each
# folder holds is checked file by file once it's made, in Test-Packaged
Say "making $windows"
New-ReleaseFolder $windows
foreach ($file in "Wickdown.exe", "SDL3.dll", "SDL3_ttf.dll")
{
    if (-not (Test-Path "$windowsBuild\$file"))
    {
        Stop-Release "$windowsBuild\$file isn't built"
    }
    Copy-Release "$windowsBuild\$file" $windows
}
Copy-Release "$project\data" "$windows\data" -Recurse
New-ReleaseFolder "$windows\font"
Copy-Release "$third\RobotoMono\*.ttf" "$windows\font"
New-ReleaseFolder "$windows\assets"
foreach ($kind in Get-ChildItem "$project\assets" -Directory |
         Where-Object { $_.Name -ne "web" })
{
    Copy-Release $kind.FullName "$windows\assets\$($kind.Name)" -Recurse
}
Write-Text "$windows\LICENSES.txt" (Get-Licenses "windows" ("This copy " +
    "of Wickdown, for Windows, is made with the parts below, made by " +
    "others, each under its own license: SDL in SDL3.dll, SDL_ttf with " +
    "what it carries in SDL3_ttf.dll, and SDL3_mixer, the JSON library and " +
    "Microsoft's runtime in Wickdown.exe, and the typeface in font. Their " +
    "notices follow in full, as each asks. None of them covers Wickdown's " +
    "own code, data, pictures and sounds."))
Write-Text "$windows\README.txt" (Get-Readme "windows")

Say "making $web"
if (-not (Test-Path "$webBuild\index.html"))
{
    Stop-Release "$webBuild\index.html isn't built"
}
New-ReleaseFolder $web
Copy-Release "$webBuild\*" $web -Recurse
Write-Text "$web\LICENSES.txt" (Get-Licenses "web" ("This copy of " +
    "Wickdown, for the browser, is made with the parts below, made by " +
    "others, each under its own license: SDL, SDL_ttf with what it " +
    "carries, SDL3_mixer, the JSON library and Emscripten's own, built " +
    "into the page's program, and the typeface. Their notices follow in " +
    "full, as each asks. None of them covers Wickdown's own code, data, " +
    "pictures and sounds."))
Write-Text "$web\README.txt" (Get-Readme "web")

# ---------------------------------------------------------------------------
# 4. The checks, each folder away from the project. What the folder holds
# is checked whole, each problem noted, before its copies are started, and
# the check fails once they've run if any was found
$saw = @{ windows = New-Object System.Collections.ArrayList;
          web = New-Object System.Collections.ArrayList }
$problems = New-Object System.Collections.ArrayList
Test-Needs
Test-Names
Test-Packaged

# Each folder's copy, in a folder of its own under the temporary folder,
# and from Part 6's review, each copy checked file by file, and each
# folder's LICENSES.txt, and its copy's, held to the inventory, as
# release-notices.ps1 says
$work = Join-Path ([System.IO.Path]::GetTempPath()) (
    "wickdown-release-" + [System.Guid]::NewGuid().ToString("N"))
New-ReleaseFolder $work
$windowsCopy = Join-Path $work "windows"
$webCopy = Join-Path $work "web"
Copy-Release $windows $windowsCopy -Recurse
Copy-Release $web $webCopy -Recurse
Test-Copies
$inventory = Get-Inventory
foreach ($pair in @(@("windows", $windows, $windowsCopy),
                    @("web", $web, $webCopy)))
{
    $kind = $pair[0]
    $before = $problems.Count
    foreach ($folder in $pair[1], $pair[2])
    {
        $wrong = Test-Licenses $kind (Join-Path $folder "LICENSES.txt") `
            $inventory
        foreach ($problem in $wrong)
        {
            [void]$problems.Add($problem)
        }
    }
    if ($problems.Count -eq $before)
    {
        [void]$saw[$kind].Add("its LICENSES.txt, and its copy's, hold " +
            "every one of the $($inventory[$kind].Count) notices the " +
            "inventory lists for it, each whole, and no other")
    }
}
try
{
    Test-WindowsCopy
    Test-WebCopy
}
finally
{
    Set-Location $project
    Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
}

# ---------------------------------------------------------------------------
# 5. The report
$report = "Wickdown $version's release, made by tools\release.ps1`r`n"
foreach ($pair in @(@("windows", $windows), @("web", $web)))
{
    $kind = $pair[0]
    $folder = $pair[1]
    $files = Get-ChildItem -Recurse -File $folder
    $bytes = ($files | Measure-Object -Property Length -Sum).Sum
    $report += "`r`n$folder`r`n  holds " + $files.Count + " files, " +
        [math]::Round($bytes / 1MB, 1) + " MB, " + $bytes + " bytes:`r`n"
    foreach ($entry in Get-ChildItem $folder | Sort-Object Name)
    {
        if ($entry.PSIsContainer)
        {
            $inside = (Get-ChildItem -Recurse -File $entry.FullName).Count
            $report += "    $($entry.Name)\, $inside files`r`n"
        }
        else
        {
            $report += "    $($entry.Name), $($entry.Length) bytes`r`n"
        }
    }
    # From Part 6's review, the notices as the folder's own LICENSES.txt
    # has them, each with where it came from and what that was a copy of,
    # as the inventory says
    $report += ("  its LICENSES.txt's notices, where each came from, and " +
        "what it was read from:`r`n")
    $written = Get-LicenseSections ([System.IO.File]::ReadAllText(
        (Join-Path $folder "LICENSES.txt")))
    foreach ($section in $written)
    {
        $notice = $notices | Where-Object { $_.Heading -eq $section.Heading } |
            Select-Object -First 1
        $listed = $inventory[$kind] |
            Where-Object { $_.Heading -eq $section.Heading } |
            Select-Object -First 1
        $source = if ($notice) { $notice.Source } else { "nowhere known" }
        $readFrom = if ($listed) { $listed.ReadFrom } else {
            "NOT IN THE INVENTORY" }
        $report += "    $($section.Heading)`r`n      from $source`r`n" +
            "      read from $readFrom`r`n"
    }
    foreach ($gone in $missingFor[$kind])
    {
        $report += "    MISSING: $gone`r`n"
    }
    $report += "  what the check saw:`r`n"
    foreach ($seen in $saw[$kind])
    {
        $report += "    $seen`r`n"
    }
}
foreach ($problem in $problems)
{
    $report += "`r`nPROBLEM: $problem"
}
Write-Text "$release\report.txt" $report
Write-Host ""
Write-Host $report
if ($problems.Count -gt 0)
{
    Stop-Release ("the check found $($problems.Count) problem(s) in what " +
        "the folders hold, as the report says")
}
if ($missing.Count -gt 0)
{
    Stop-Release ("the folders were made and checked, but as UNFINISHED, " +
        "since $($missing.Count) notice(s) are missing, as the report says")
}
Say "made and checked, in $release"
exit 0