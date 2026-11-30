# The release's notices, which tools/release.ps1 dot-sources, as
# docs/SHIP.md says: every notice the game's parts ask for, each read whole
# from its own file on this computer, in third_party and in Emscripten's
# folder, never from the internet, and each folder's LICENSES.txt made from
# them. They read the release's settings from the script that dot-sources
# them, $third, $ports, $emscripten, $version and $OWNER_LINE, gather what
# they find, and what they don't, into its $notices, $missing and
# $missingFor, and wrap with its Format-Text. From Part 6's review, each
# notice says what it was read from, as its ReadFrom, and release-
# inventory.ps1 holds each folder's LICENSES.txt, as it was written, to the
# inventory, release-inventory.psd1, which lists apart from this file every
# notice each folder must carry and what its text must hold.

# From Part 6's review: every file the notices read, in the order they read
# them, so tools/release-notices-tests.ps1 can copy them somewhere of its
# own and take one away
$noticeReads = New-Object System.Collections.ArrayList

# A file's text, with its lines ended by "\n" alone, or $null
function Read-Notice($path)
{
    if (-not $path)
    {
        return $null
    }
    [void]$noticeReads.Add($path)
    if (-not (Test-Path -LiteralPath $path -PathType Leaf))
    {
        return $null
    }
    $text = [System.IO.File]::ReadAllText($path)
    return $text.Replace("`r`n", "`n").Trim()
}

# Notes a notice as missing, for the folders named
function Add-Missing($heading, $where, $folders)
{
    [void]$missing.Add("$heading, looked for in $where")
    foreach ($folder in $folders)
    {
        [void]$missingFor[$folder].Add("$heading, looked for in $where")
    }
}

# Adds a part's notice, for the folders named, as "windows", "web" or both:
# the whole file, or with -Comment its first /* */ comment, or with -From
# what follows a line that starts with these words, to the comment's end.
# -ReadFrom says what the file is a copy of, such as which version
function Add-Notice
{
    param($heading, $path, $folders, $comment, $from, $readFrom)
    $text = Read-Notice $path
    if ($null -ne $text -and $comment)
    {
        $start = $text.IndexOf("/*")
        $end = $text.IndexOf("*/")
        $text = if ($start -ge 0 -and $end -gt $start) {
            $text.Substring($start, $end + 2 - $start) } else { $null }
    }
    if ($null -ne $text -and $from)
    {
        $start = $text.IndexOf($from)
        if ($start -lt 0)
        {
            $text = $null
        }
        else
        {
            $text = $text.Substring($start)
            $end = $text.IndexOf("*/")
            if ($end -ge 0)
            {
                $text = $text.Substring(0, $end)
            }
            $text = $text.Trim()
        }
    }
    if ($null -eq $text -or $text -eq "")
    {
        Add-Missing $heading $path $folders
        return
    }
    [void]$notices.Add([pscustomobject]@{
        Heading = $heading; Source = $path; Text = $text; Folders = $folders
        ReadFrom = $readFrom
    })
}

# Adds a notice of the release's own, with no file, such as for what asks
# for none
function Add-Statement($heading, $text, $folders)
{
    [void]$notices.Add([pscustomobject]@{
        Heading = $heading; Source = "this script"; Text = $text
        Folders = $folders; ReadFrom = "this script's own words"
    })
}

# From Part 6's review: the copyright lines at the top of each of these
# files, each once, in the order found, with the comment's marks taken off,
# or $null if any file is missing or has none
function Get-CopyrightLines($files)
{
    $lines = New-Object System.Collections.ArrayList
    foreach ($file in $files)
    {
        $text = Read-Notice $file
        if ($null -eq $text)
        {
            return $null
        }
        $found = @($text.Split("`n") | Select-Object -First 40 |
            ForEach-Object {
                if ($_ -match '^\s*(\*\*|\*|//)?\s*(Copyright\s.*\S)\s*$')
                {
                    $Matches[2]
                }
            })
        if ($found.Count -eq 0)
        {
            return $null
        }
        foreach ($line in $found)
        {
            if (-not $lines.Contains($line))
            {
                [void]$lines.Add($line)
            }
        }
    }
    return ,$lines
}

# From Part 6's review: adds the notice of files that say only which license
# they're under, by its SPDX name or its name, with their copyright lines:
# those lines, and then the license's whole text, from this file. A file
# with no copyright line, or a license text that's missing or empty, is
# missing
function Add-NamedLicense
{
    param($heading, $files, $saying, $licensePath, $folders, $readFrom)
    $lines = Get-CopyrightLines $files
    $license = Read-Notice $licensePath
    $where = (($files | Select-Object -First 1) + " and the files beside " +
        "it, with $licensePath")
    if ($null -eq $lines -or $null -eq $license -or $license -eq "")
    {
        Add-Missing $heading $where $folders
        return
    }
    $text = (Format-Text $saying) + "`n`n" +
        (($lines | ForEach-Object { "    $_" }) -join "`n") + "`n`n" + $license
    [void]$notices.Add([pscustomobject]@{
        Heading = $heading; Source = $where; Text = $text; Folders = $folders
        ReadFrom = $readFrom
    })
}

# Adds every notice the release's two folders carry, each for the folders
# that carry its part: "windows", "web" or both
function Add-Notices
{
    $both = @("windows", "web")
    $sdlWeb = Join-Path $ports "sdl3\SDL-release-3.4.2"
    $sdlCarries = Join-Path $sdlWeb "src"
    $khronos = Join-Path $sdlCarries "video\khronos"
    $ttfWeb = Join-Path $ports "sdl3_ttf\SDL_ttf-release-3.2.2"
    $freetype = Join-Path $ports "freetype\freetype-VER-2-14-3"
    $harfbuzz = Join-Path $ports "harfbuzz\harfbuzz-3.2.0"
    $zlib = Join-Path $ports "zlib\zlib-1.3.2"
    $copiedNotices = "$third\notices"
    $mit = "$copiedNotices\MIT-License.txt"
    $apache = "$third\RobotoMono\RobotoMono-LICENSE.txt"
    $versionFile = "$third\SDL3\include\SDL3\SDL_version.h"
    [void]$noticeReads.Add($versionFile)
    $sdlLine = Select-String -Path $versionFile `
        -Pattern "#define SDL_(MAJOR|MINOR|MICRO)_VERSION +([0-9]+)" `
        -ErrorAction SilentlyContinue
    $sdlWindows = ($sdlLine |
        ForEach-Object { $_.Matches[0].Groups[2].Value }) -join "."

    # What each notice was read from. SDL3.dll is the version its own
    # package says, but the only SDL source on this computer, which holds
    # the notices of the code of others it carries, is Emscripten's port of
    # 3.4.2, so they're read from there, as the owner decided after Part
    # 6's review. The lead confirmed them against 3.4.4's own source, the
    # revision SDL3.dll carries, in which each is the same, byte for byte,
    # as its record, evidence\ch31\sdl-3.4.4-notices.md, shows
    $fromPackage = "SDL $sdlWindows's own package, in third_party\SDL3"
    $fromSdlSource = "SDL 3.4.2's source, Emscripten's port, the only SDL " +
        "source on this computer: the page's SDL is built from it, and " +
        "SDL3.dll is SDL $sdlWindows, against whose own source the lead " +
        "confirmed it"
    $fromSdlWindows = "SDL 3.4.2's source, Emscripten's port, the only " +
        "SDL source on this computer, confirmed against SDL $sdlWindows's " +
        "own source, which SDL3.dll is"
    $fromPort = "the Emscripten port the page is built from, of the " +
        "version its heading names"
    $fromFirstBuild = "the first build's own copy, in third_party\notices, " +
        "of the version its heading names, the version SDL3_ttf.dll carries"
    $fromProject = "the project's own copy, in third_party, of the " +
        "version it builds"
    $fromEmscripten = "Emscripten's own folder, of the version that " +
        "builds the page"

    # SDL, on Windows in SDL3.dll and in the browser built into the page,
    # and the code of others it carries
    Add-Notice -heading ("SDL $sdlWindows, the Simple DirectMedia Layer, " +
        "in SDL3.dll") -path "$third\SDL3\LICENSE.txt" -folders @("windows") `
        -readFrom $fromPackage
    Add-Notice -heading ("SDL 3.4.2, the Simple DirectMedia Layer, built " +
        "into the page") -path "$sdlWeb\LICENSE.txt" -folders @("web") `
        -readFrom $fromPort
    Add-Notice -heading ("HIDAPI, SDL's code for game controllers, under " +
        "the BSD-style license, the second of the three it offers: its " +
        "choice") -path "$sdlCarries\hidapi\LICENSE.txt" -folders $both `
        -readFrom $fromSdlSource
    Add-Notice -heading "HIDAPI's BSD-style license" `
        -path "$sdlCarries\hidapi\LICENSE-bsd.txt" -folders $both `
        -readFrom $fromSdlSource
    Add-Notice -heading ("yuv2rgb, SDL's code for turning YUV pictures " +
        "into RGB") -path "$sdlCarries\video\yuv2rgb\LICENSE" -folders $both `
        -readFrom $fromSdlSource
    Add-Notice -heading ("stb_image, SDL's code for reading PNG and JPEG " +
        "pictures, under the MIT license, the first of the two it offers") `
        -path "$sdlCarries\video\stb_image.h" -folders $both `
        -from "This software is available under 2 licenses" `
        -readFrom $fromSdlSource
    Add-Notice -heading ("Khronos's khrplatform.h, which SDL's OpenGL ES " +
        "and EGL headers share") `
        -path "$khronos\KHR\khrplatform.h" -folders $both -comment $true `
        -readFrom $fromSdlSource

    # From Part 6's review, Khronos's other headers say only, by SPDX name,
    # which license they're under, with their copyright lines, so each
    # notice is those lines and the license's whole text: the MIT license's
    # standard text, written out in third_party\notices, and the Apache
    # License 2.0's, as the copy beside Roboto Mono has it. Vulkan is
    # SDL3.dll's alone, since the page's SDL is built without it
    $gles = @("GLES2\gl2.h", "GLES2\gl2ext.h", "GLES3\gl3.h", "GLES3\gl31.h",
              "GLES3\gl32.h") | ForEach-Object { Join-Path $khronos $_ }
    Add-NamedLicense -heading ("Khronos's OpenGL ES headers, for SDL's " +
        "OpenGL ES and WebGL, under the MIT license") -files $gles `
        -saying ("SDL's copies of Khronos's OpenGL ES headers, gl2.h, " +
        "gl2ext.h, gl3.h, gl31.h and gl32.h, each say it's under the MIT " +
        "license, as SPDX-License-Identifier: MIT, with this copyright " +
        "line, and so this is their notice, with the MIT license's text:") `
        -licensePath $mit -folders $both -readFrom $fromSdlSource
    $egl = @("EGL\egl.h", "EGL\eglext.h", "EGL\eglplatform.h",
             "GLES2\gl2platform.h", "GLES3\gl3platform.h") |
        ForEach-Object { Join-Path $khronos $_ }
    Add-NamedLicense -heading ("Khronos's EGL headers, and its OpenGL ES " +
        "platform headers, under the Apache License 2.0") -files $egl `
        -saying ("SDL's copies of Khronos's EGL headers, egl.h, eglext.h " +
        "and eglplatform.h, and its OpenGL ES platform headers, " +
        "gl2platform.h and gl3platform.h, each say it's under the Apache " +
        "License 2.0, as SPDX-License-Identifier: Apache-2.0, with these " +
        "copyright lines, and so this is their notice, with the license's " +
        "text:") -licensePath $apache -folders $both -readFrom $fromSdlSource
    $vulkan = @(Get-ChildItem -Path "$khronos\vulkan", "$khronos\vk_video" `
        -Filter "*.h" -File -ErrorAction SilentlyContinue |
        Sort-Object FullName | ForEach-Object { $_.FullName })
    if ($vulkan.Count -eq 0)
    {
        $vulkan = @("$khronos\vulkan\vulkan_core.h")
    }
    Add-NamedLicense -heading ("Khronos's Vulkan headers, for SDL's Vulkan, " +
        "under the Apache License 2.0") -files $vulkan `
        -saying ("SDL's copies of Khronos's Vulkan headers, in " +
        "src\video\khronos\vulkan and src\video\khronos\vk_video, each say " +
        "it's under the Apache License 2.0, as SPDX-License-Identifier: " +
        "Apache-2.0, with these copyright lines, and so this is their " +
        "notice, with the license's text:") -licensePath $apache `
        -folders @("windows") -readFrom $fromSdlWindows
    Add-Notice -heading "SDL's math library, from Sun Microsystems' fdlibm" `
        -path "$sdlCarries\libm\e_sqrt.c" -folders @("windows") -comment $true `
        -readFrom $fromSdlWindows

    # From Part 6's review, d3d12.h says only that it's Microsoft's, under
    # the MIT license, so its notice is that line and the license's text
    Add-NamedLicense -heading ("Microsoft's DirectX headers, for SDL's " +
        "Direct3D 12, under the MIT license") `
        -files @("$sdlCarries\video\directx\d3d12.h",
                 "$sdlCarries\video\directx\d3d12sdklayers.h") `
        -saying ("SDL's copies of Microsoft's Direct3D 12 headers, d3d12.h " +
        "and d3d12sdklayers.h, each say only that they're Microsoft's, " +
        "licensed under the MIT license, with this copyright line, and so " +
        "this is their notice, with the MIT license's text:") `
        -licensePath $mit -folders @("windows") -readFrom $fromSdlWindows
    Add-Statement "Code in SDL in the public domain" ("SDL also carries " +
        "code that its authors put in the public domain, which asks for no " +
        "notice: Doug Lea's malloc, miniz, and the checks of sums in its " +
        "CRC code.") $both

    # SDL_ttf, with FreeType, the zlib FreeType carries, HarfBuzz, and on
    # Windows PlutoSVG and PlutoVG, which SDL3_ttf.dll carries too, as its
    # README says. On Windows, they're the versions SDL3_ttf.dll carries:
    # FreeType 2.13.2 and HarfBuzz 8.5.0, as it says itself, and PlutoSVG
    # 0.0.6 and PlutoVG 0.0.12, as the first build's release named them, whose
    # notices are the first build's own copies, put in third_party\notices by
    # the owner's decision, the nearest on this computer to what it carries,
    # as docs/SHIP.md says. In the browser, they're the Emscripten ports' own
    Add-Notice -heading ("SDL_ttf 3.2.2, SDL's library for TrueType fonts, " +
        "in SDL3_ttf.dll") -path "$third\SDL3_ttf\LICENSE.txt" `
        -folders @("windows") -readFrom ("SDL_ttf 3.2.2's own package, in " +
        "third_party\SDL3_ttf")
    Add-Notice -heading "SDL_ttf 3.2.2, SDL's library for TrueType fonts" `
        -path "$ttfWeb\LICENSE.txt" -folders @("web") -readFrom $fromPort
    Add-Notice -heading ("FreeType 2.13.2, SDL_ttf's font engine, in " +
        "SDL3_ttf.dll, under the FreeType License, the first of the two it " +
        "offers") -path "$copiedNotices\FreeType-2.13.2-FTL.txt" `
        -folders @("windows") -readFrom $fromFirstBuild
    Add-Notice -heading ("FreeType 2.14.3, SDL_ttf's font engine, under " +
        "the FreeType License, the first of the two it offers") `
        -path "$freetype\docs\FTL.TXT" -folders @("web") -readFrom $fromPort
    Add-Notice -heading "zlib, which FreeType uses to read compressed fonts" `
        -path "$zlib\LICENSE" -folders $both -readFrom ("zlib 1.3.2's " +
        "Emscripten port, the only zlib source on this computer")
    Add-Notice -heading ("HarfBuzz 8.5.0, SDL_ttf's text shaping, in " +
        "SDL3_ttf.dll") -path "$copiedNotices\HarfBuzz-8.5.0-COPYING.txt" `
        -folders @("windows") -readFrom $fromFirstBuild
    Add-Notice -heading "HarfBuzz 3.2.0, SDL_ttf's text shaping" `
        -path "$harfbuzz\COPYING" -folders @("web") -readFrom $fromPort
    Add-Notice -heading ("PlutoSVG 0.0.6, SDL_ttf's code for SVG glyphs, in " +
        "SDL3_ttf.dll") -path "$copiedNotices\PlutoSVG-LICENSE.txt" `
        -folders @("windows") -readFrom $fromFirstBuild
    Add-Notice -heading ("PlutoVG 0.0.12, SDL_ttf's code for vector " +
        "graphics, in SDL3_ttf.dll") `
        -path "$copiedNotices\PlutoVG-LICENSE.txt" `
        -folders @("windows") -readFrom $fromFirstBuild

    # SDL3_mixer, built from its source in third_party, with the one decoder of
    # others' it's built with, stb_vorbis; and the JSON library, with the code
    # its file names under the same license; and Roboto Mono's two licenses
    Add-Notice -heading "SDL3_mixer 3.2.4, SDL's library for sound and music" `
        -path "$third\SDL3_mixer\LICENSE.txt" -folders $both `
        -readFrom $fromProject
    Add-Notice -heading ("stb_vorbis, SDL3_mixer's reader of Ogg Vorbis, " +
        "under the MIT license, the first of the two it offers") `
        -path "$third\SDL3_mixer\src\stb_vorbis\stb_vorbis.h" -folders $both `
        -from "This software is available under 2 licenses" `
        -readFrom $fromProject

    # From Part 6's review, the JSON library's notice is missing, as any
    # other is, if its license is empty or its file names no one
    $jsonHeading = "JSON for Modern C++ 3.12.0, by Niels Lohmann"
    $jsonFile = "$third\nlohmann\json.hpp"
    $json = Read-Notice "$third\nlohmann\LICENSE.MIT"
    [void]$noticeReads.Add($jsonFile)
    $holders = @()
    if (Test-Path -LiteralPath $jsonFile -PathType Leaf)
    {
        $holders = @(Select-String -Path $jsonFile `
            -Pattern "SPDX-FileCopyrightText: (.*\S)\s*$" -Encoding UTF8 |
            ForEach-Object { $_.Matches[0].Groups[1].Value } |
            Sort-Object -Unique)
    }
    if ($null -ne $json -and $json -ne "" -and $holders.Count -gt 0)
    {
        $json = "json.hpp holds the code of these, each under the MIT " +
            "license below, as its own lines say:`n`n" +
            (($holders | ForEach-Object { "    Copyright (c) $_" }) -join
                "`n") +
            "`n`n" + $json
        Add-Statement $jsonHeading $json $both
        $notices[$notices.Count - 1].Source =
            "$third\nlohmann\LICENSE.MIT and json.hpp's lines"
        $notices[$notices.Count - 1].ReadFrom = $fromProject
    }
    else
    {
        Add-Missing $jsonHeading ("$third\nlohmann\LICENSE.MIT and the " +
            "copyright lines of json.hpp") $both
    }
    Add-Notice -heading ("Roboto Mono Light, the typeface, under the Apache " +
        "License 2.0") -path "$third\RobotoMono\RobotoMono-LICENSE.txt" `
        -folders $both -readFrom $fromProject
    Add-Notice -heading ("Roboto Mono SemiBold, the typeface, under the SIL " +
        "Open Font License 1.1") `
        -path "$third\RobotoMono\RobotoMono-SemiBold-OFL.txt" -folders $both `
        -readFrom $fromProject

    # Emscripten's own, built into the page: its code, its C library from
    # musl, and LLVM's C++ library, its support and the compiler's own
    Add-Notice -heading "Emscripten, its JavaScript and its libraries" `
        -path "$emscripten\LICENSE" -folders @("web") -readFrom $fromEmscripten
    Add-Notice -heading "musl, Emscripten's C library" `
        -path "$emscripten\system\lib\libc\musl\COPYRIGHT" -folders @("web") `
        -readFrom $fromEmscripten
    Add-Notice -heading "libc++, LLVM's C++ library" `
        -path "$emscripten\system\lib\libcxx\LICENSE.TXT" -folders @("web") `
        -readFrom $fromEmscripten
    Add-Notice -heading "libc++abi, LLVM's support for C++" `
        -path "$emscripten\system\lib\libcxxabi\LICENSE.TXT" -folders @("web") `
        -readFrom $fromEmscripten
    Add-Notice -heading "compiler-rt, LLVM's compiler's own library" `
        -path "$emscripten\system\lib\compiler-rt\LICENSE.TXT" `
        -folders @("web") -readFrom $fromEmscripten

    # The runtime the Windows game needs, which is built into it
    Add-Statement "Microsoft's Visual C++ runtime, in Wickdown.exe" (
        "Visual Studio built Microsoft's Visual C++ runtime into " +
        "Wickdown.exe, so it needs no runtime installed beside it, under " +
        "Visual Studio's license " +
        "for code it lets programs carry, which asks for no notice.") `
        @("windows")
}

# The LICENSES.txt of one folder: its title and the title's rule, the
# owner's line, what the folder is made with, as this says, what's missing,
# if anything is, and then every notice the folder carries, each under its
# heading, the paragraphs wrapped as the README's are
function Get-Licenses($folder, $about)
{
    $title = "Wickdown ${version}: the notices of the parts made by others"
    $text = "$title`n" + ("=" * $title.Length) + "`n`n" +
        (Format-Text $OWNER_LINE) + "`n`n" + (Format-Text $about) + "`n"
    $gone = $missingFor[$folder]
    if ($gone.Count -gt 0)
    {
        $text += "`nUNFINISHED: these notices are missing, so this isn't " +
            "a release:`n" + (($gone | ForEach-Object { "    $_" }) -join
            "`n") + "`n"
    }
    $own = $notices | Where-Object { $_.Folders -contains $folder }
    foreach ($notice in $own)
    {
        $text += "`n`n" + $notice.Heading + "`n" +
            ("-" * $notice.Heading.Length) + "`n`n" + $notice.Text + "`n"
    }
    return $text.Replace("`n", "`r`n")
}
