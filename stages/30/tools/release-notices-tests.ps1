# The release's notices' tests, from Part 6's review: tools/release.ps1's
# notices, as release-notices.ps1 gathers them, and each folder's
# LICENSES.txt held to the inventory, release-inventory.psd1, checked
# without building anything. They gather the notices from this computer's
# own copies, as the release does, and see every one the inventory lists
# in each folder's LICENSES.txt; then, on copies of just the files the
# notices read, in a folder of their own under the temporary folder, they
# take one away, empty one or cut one short at a time, and see the release
# find it missing, or LICENSES.txt fail the inventory. Run it in this
# folder's parent, the project folder, where Emscripten is in
# C:\_tools\emsdk, or the folder WICKDOWN_EMSDK names:
#
#     powershell -ExecutionPolicy Bypass -File .\tools\release-notices-tests.ps1
#
# It says each case it checks, and exits with 0 if every one passed, or
# with 1, naming those that didn't, or with 77, which CTest can take as a
# test skipped, where there's no Emscripten to read the ports' notices from.
$ErrorActionPreference = "Stop"
$project = Split-Path -Parent $PSScriptRoot

$emsdk = $env:WICKDOWN_EMSDK
if (-not $emsdk)
{
    $emsdk = "C:\_tools\emsdk"
}
$realThird = Join-Path $project "third_party"
$realEmscripten = Join-Path $emsdk "upstream\emscripten"
$realPorts = Join-Path $realEmscripten "cache\ports"
if (-not (Test-Path (Join-Path $realPorts "sdl3")))
{
    Write-Host ("release-notices-tests: there's no Emscripten with its " +
        "ports in $emsdk, so there's nothing to test")
    exit 77
}

# What release.ps1 hands its notices: the version, the owner's line, and a
# wrapping, here plain, since the inventory reads past how lines wrap
$version = "0.0.0"
$OWNER_LINE = "The owner's line."
function Format-Text([string]$text)
{
    return $text
}
. (Join-Path $PSScriptRoot "release-notices.ps1")
. (Join-Path $PSScriptRoot "release-inventory.ps1")

$failures = New-Object System.Collections.ArrayList

# Says whether a case passed, noting it if it didn't
function Test-Case($name, [bool]$passed, $detail)
{
    if ($passed)
    {
        Write-Host "  passed: $name"
    }
    else
    {
        Write-Host "  FAILED: $name. $detail"
        [void]$failures.Add($name)
    }
}

# Gathers the notices from these folders, as the release does, and writes
# each folder's LICENSES.txt into this one, returning what it found missing
# and what the inventory found wrong with each
function Invoke-Notices($thirdAt, $portsAt, $emscriptenAt, $into, $change)
{
    $script:third = $thirdAt
    $script:ports = $portsAt
    $script:emscripten = $emscriptenAt
    $script:notices = New-Object System.Collections.ArrayList
    $script:missing = New-Object System.Collections.ArrayList
    $script:missingFor = @{ windows = New-Object System.Collections.ArrayList
                            web = New-Object System.Collections.ArrayList }
    $script:noticeReads.Clear()
    Add-Notices
    if ($change)
    {
        & $change
    }
    New-Item -ItemType Directory -Force $into | Out-Null
    $inventory = Get-Inventory
    $wrong = @{}
    foreach ($kind in "windows", "web")
    {
        $file = Join-Path $into "$kind-LICENSES.txt"
        [System.IO.File]::WriteAllText($file, (Get-Licenses $kind "About."),
            (New-Object System.Text.UTF8Encoding $false))
        $wrong[$kind] = Test-Licenses $kind $file $inventory
    }
    return [pscustomobject]@{
        Missing = @($script:missing)
        Wrong = $wrong
        Folder = $into
        Inventory = $inventory
    }
}

$scratch = Join-Path ([System.IO.Path]::GetTempPath()) (
    "wickdown-notices-" + [System.Guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory $scratch | Out-Null
try
{
    Write-Host "release-notices-tests: the notices on this computer"
    $real = Invoke-Notices $realThird $realPorts $realEmscripten `
        (Join-Path $scratch "real") $null
    Test-Case "every notice is found" ($real.Missing.Count -eq 0) `
        ($real.Missing -join "; ")
    foreach ($kind in "windows", "web")
    {
        Test-Case ("the $kind LICENSES.txt holds every notice the " +
            "inventory lists, whole") ($real.Wrong[$kind].Count -eq 0) `
            ($real.Wrong[$kind] -join "; ")
    }
    $files = @($noticeReads | Sort-Object -Unique)

    # A copy of every file the notices read, under the same three folders
    $mirror = Join-Path $scratch "mirror"
    $roots = @(
        @($realThird, (Join-Path $mirror "third_party")),
        @($realPorts, (Join-Path $mirror "ports")),
        @($realEmscripten, (Join-Path $mirror "emscripten")))
    function Copy-Mirror
    {
        Remove-Item -Recurse -Force $mirror -ErrorAction SilentlyContinue
        foreach ($file in $files)
        {
            foreach ($root in $roots)
            {
                if ($file.StartsWith($root[0] + "\") -and
                    (Test-Path -LiteralPath $file -PathType Leaf))
                {
                    $to = $root[1] + $file.Substring($root[0].Length)
                    New-Item -ItemType Directory -Force (Split-Path $to) |
                        Out-Null
                    Copy-Item -LiteralPath $file $to
                }
            }
        }
    }
    function Invoke-Mirror($name, $change)
    {
        return Invoke-Notices (Join-Path $mirror "third_party") `
            (Join-Path $mirror "ports") (Join-Path $mirror "emscripten") `
            (Join-Path $scratch $name) $change
    }
    function Get-InMirror($relative)
    {
        return Join-Path $mirror $relative
    }

    Write-Host "release-notices-tests: copies of the files the notices read"
    Copy-Mirror
    $copied = Invoke-Mirror "copied" $null
    Test-Case "the copies find every notice, as the originals do" `
        ($copied.Missing.Count -eq 0 -and $copied.Wrong.windows.Count -eq 0 -and
         $copied.Wrong.web.Count -eq 0) (($copied.Missing +
            $copied.Wrong.windows + $copied.Wrong.web) -join "; ")

    # Each case takes a file away, empties it or cuts it short, as its How
    # says, and must fail
    $cases = @(
        @{ Name = "an empty FreeType 2.13.2 notice is missing"
           File = "third_party\notices\FreeType-2.13.2-FTL.txt"; How = "empty"
           Missing = "FreeType 2.13.2"; Kind = "windows" },
        @{ Name = "a missing MIT license text leaves DirectX's notice missing"
           File = "third_party\notices\MIT-License.txt"; How = "remove"
           Missing = "Microsoft's DirectX headers"; Kind = "windows" },
        @{ Name = "an empty LICENSE.MIT leaves the JSON library's missing"
           File = "third_party\nlohmann\LICENSE.MIT"; How = "empty"
           Missing = "JSON for Modern C++"; Kind = "web" },
        @{ Name = "json.hpp with no copyright lines leaves its notice missing"
           File = "third_party\nlohmann\json.hpp"; How = "empty"
           Missing = "JSON for Modern C++"; Kind = "windows" },
        @{ Name = "Vulkan headers with no copyright lines leave theirs missing"
           File = ("ports\sdl3\SDL-release-3.4.2\src\video\khronos\vulkan\" +
                   "vulkan_core.h")
           How = "empty"; Missing = "Khronos's Vulkan headers"
           Kind = "windows" },
        @{ Name = "SDL's license cut short fails the inventory"
           File = "third_party\SDL3\LICENSE.txt"; How = "cut"
           Wrong = "SDL 3.4.4"; Kind = "windows" },
        @{ Name = "a missing Emscripten license is missing from the web's"
           File = "emscripten\LICENSE"; How = "remove"
           Missing = "Emscripten, its JavaScript"; Kind = "web" }
    )
    foreach ($case in $cases)
    {
        Copy-Mirror
        $file = Get-InMirror $case.File
        if ($case.How -eq "remove")
        {
            Remove-Item -LiteralPath $file
        }
        elseif ($case.How -eq "empty")
        {
            [System.IO.File]::WriteAllText($file, "")
        }
        elseif ($case.How -eq "cut")
        {
            $text = [System.IO.File]::ReadAllText($file)
            [System.IO.File]::WriteAllText($file,
                $text.Substring(0, [int]($text.Length / 3)))
        }
        $result = Invoke-Mirror "case" $null
        $wrong = $result.Wrong[$case.Kind]
        if ($case.Missing)
        {
            $found = @($result.Missing | Where-Object {
                $_.StartsWith($case.Missing) })
            Test-Case $case.Name ($found.Count -gt 0 -and $wrong.Count -gt 0) `
                ("missing: " + ($result.Missing -join "; ") + "; wrong: " +
                 ($wrong -join "; "))
        }
        else
        {
            $found = @($wrong | Where-Object { $_ -like "*$($case.Wrong)*" })
            Test-Case $case.Name ($found.Count -gt 0) ($wrong -join "; ")
        }
    }

    # A notice the release no longer gathers, one it gathers that the
    # inventory doesn't list, and a LICENSES.txt cut short after it was
    # written, each fail the inventory
    Copy-Mirror
    $dropped = Invoke-Mirror "dropped" {
        $gone = @($script:notices | Where-Object {
            $_.Heading -like "zlib*" })
        foreach ($notice in $gone)
        {
            $script:notices.Remove($notice)
        }
    }
    $zlib = @(@($dropped.Wrong.windows) + @($dropped.Wrong.web) |
        Where-Object { $_ -like "*zlib*" })
    Test-Case "a notice dropped from LICENSES.txt fails it, in both" `
        ($zlib.Count -ge 2) (($dropped.Wrong.windows + $dropped.Wrong.web) -join
            "; ")
    $extra = Invoke-Mirror "extra" {
        Add-Statement "A part no one listed" "Its words." @("web")
    }
    $unlisted = @($extra.Wrong.web |
        Where-Object { $_ -like "*A part no one listed*" })
    Test-Case "a notice the inventory doesn't list fails it" `
        ($unlisted.Count -gt 0) ($extra.Wrong.web -join "; ")

    $whole = Invoke-Mirror "whole" $null
    $file = Join-Path $whole.Folder "windows-LICENSES.txt"
    $text = [System.IO.File]::ReadAllText($file)
    $at = $text.IndexOf("Permission is hereby granted, free of charge")
    [System.IO.File]::WriteAllText($file, $text.Remove($at, 400))
    $cut = Test-Licenses "windows" $file $whole.Inventory
    Test-Case "a LICENSES.txt cut short after it was written fails it" `
        ($cut.Count -gt 0) "it passed"
    $gone = Test-Licenses "web" (Join-Path $whole.Folder "none.txt") `
        $whole.Inventory
    Test-Case "a LICENSES.txt that isn't there fails the inventory" `
        ($gone.Count -gt 0) "it passed"
}
finally
{
    Remove-Item -Recurse -Force $scratch -ErrorAction SilentlyContinue
}

if ($failures.Count -gt 0)
{
    Write-Host ("release-notices-tests FAILED: " + ($failures -join "; "))
    exit 1
}
Write-Host "release-notices-tests: every case passed"
exit 0
