# The release's check of its folders, which tools/release.ps1
# dot-sources, as docs/SHIP.md says: what each folder holds, checked whole,
# each problem noted, and then each folder started from a copy of its own
# under the temporary folder, away from the project, unseen and silent.
# They read the release's settings from the script that dot-sources them,
# $project, $windows, $web, $windowsBuild, $webBuild, $version, $edge, and
# the copies' $work, $windowsCopy and $webCopy, note what they see in its
# $saw and what's wrong in its $problems, and stop the release with
# Stop-Release where a copy fails. From Part 6's review, every file each
# folder and its copy must hold is checked, and the web's copy must fetch
# every file that comes after its title, and fail with one taken away; the
# Windows copy's start is in release-windows.ps1.

# What the Windows game and its DLLs need: no DLL but Windows' own and
# SDL's, which are in the folder, read with dumpbin. A DLL of Windows' own
# is one in its system folder that isn't one of Visual C++'s runtime's,
# which may be there too, put there by its redistributable. From Part 6's
# review, dumpbin that fails, or reads no DLL at all, stops the release,
# since every program needs at least KERNEL32.dll
function Test-Needs
{
    $system = Join-Path $env:SystemRoot "System32"
    $runtime = "^(vcruntime|msvcp|concrt|vccorlib|vcomp|msvcr|mfc|ucrtbased)"
    foreach ($file in Get-ChildItem $windows -File |
             Where-Object { $_.Extension -in ".exe", ".dll" })
    {
        $read = dumpbin /nologo /dependents $file.FullName
        if ($LASTEXITCODE -ne 0)
        {
            Stop-Release ("dumpbin couldn't read what $($file.Name) needs: " +
                "it exited with $LASTEXITCODE")
        }
        $needs = @($read | Select-String -Pattern "^\s+(\S+\.dll)\s*$" |
            ForEach-Object { $_.Matches[0].Groups[1].Value })
        if ($needs.Count -eq 0 -or
            -not ($needs | Where-Object { $_ -ieq "KERNEL32.dll" }))
        {
            Stop-Release ("dumpbin read no DLL that $($file.Name) needs, not " +
                "even KERNEL32.dll, so what it needs isn't known")
        }
        $others = @()
        foreach ($dll in $needs)
        {
            $ours = Test-Path (Join-Path $windows $dll)
            $windowsOwn = (Test-Path (Join-Path $system $dll)) -and
                ($dll -notmatch $runtime)
            if (-not $ours -and -not $windowsOwn)
            {
                $others += $dll
            }
        }
        if ($others.Count -gt 0)
        {
            [void]$problems.Add("$($file.Name) needs " + ($others -join ", ") +
                ", neither SDL's, in the folder, nor Windows' own")
        }
        else
        {
            [void]$saw.windows.Add("$($file.Name) needs only " +
                (($needs | Sort-Object) -join ", ") + ", each SDL's, in the " +
                "folder, or Windows' own, as dumpbin reads it")
        }
    }
}

# A game that names the project's own folders would find its files there,
# on this computer alone
function Test-Names
{
    $bytes = [System.IO.File]::ReadAllBytes("$windows\Wickdown.exe")
    $exeText = [System.Text.Encoding]::GetEncoding(28591).GetString($bytes)
    foreach ($folder in "data", "assets", "third_party")
    {
        foreach ($named in "$project\$folder", ("$project/$folder").Replace(
            "\", "/"))
        {
            $at = $exeText.IndexOf($named,
                [StringComparison]::OrdinalIgnoreCase)
            if ($at -ge 0)
            {
                [void]$problems.Add("Wickdown.exe names $named, the " +
                    "project's own folder, so it would need files only the " +
                    "project has")
            }
        }
    }
    if (-not ($problems | Where-Object { $_ -like "Wickdown.exe names*" }))
    {
        [void]$saw.windows.Add("Wickdown.exe names none of the project's " +
            "folders")
    }
}

# ---------------------------------------------------------------------------
# From Part 6's review: what each folder must hold, checked file by file

# Notes each file under one folder that another hasn't, or has at another
# size, as this says of them, and returns how many files it compared
function Test-SameFiles($from, $to, $what)
{
    $compared = 0
    foreach ($file in Get-ChildItem -LiteralPath $from -Recurse -File)
    {
        $inside = $file.FullName.Substring($from.Length).TrimStart("\")
        $there = Join-Path $to $inside
        $compared++
        if (-not (Test-Path -LiteralPath $there -PathType Leaf))
        {
            [void]$problems.Add("$what hasn't $inside")
        }
        elseif ((Get-Item -LiteralPath $there).Length -ne $file.Length)
        {
            [void]$problems.Add("$what has $inside at another size")
        }
    }
    return $compared
}

# The list of the page's files that its index.html holds, WICKDOWN_FILES,
# read from its JSON, or $null if it has none
function Get-PageFiles($folder)
{
    $html = [System.IO.File]::ReadAllText((Join-Path $folder "index.html"))
    $start = $html.IndexOf("var WICKDOWN_FILES = ")
    if ($start -lt 0)
    {
        return $null
    }
    $start = $html.IndexOf("{", $start)
    $depth = 0
    $quoted = $false
    for ($at = $start; $at -lt $html.Length; ++$at)
    {
        $c = $html[$at]
        if ($quoted)
        {
            if ($c -eq '\') { ++$at } elseif ($c -eq '"') { $quoted = $false }
        }
        elseif ($c -eq '"') { $quoted = $true }
        elseif ($c -eq '{') { ++$depth }
        elseif ($c -eq '}')
        {
            --$depth
            if ($depth -eq 0)
            {
                return ($html.Substring($start, $at + 1 - $start) |
                    ConvertFrom-Json)
            }
        }
    }
    return $null
}

# What the folders hold: the Windows folder, the game, its DLLs, its two
# texts, and every file of the data, the font and the assets but the web's,
# as the project has them; the web folder, every file its build made, and
# every file its page names, as it names them, at the size it gives. A file
# missing, or at another size, is a problem
function Test-Packaged
{
    foreach ($file in "Wickdown.exe", "SDL3.dll", "SDL3_ttf.dll",
                      "LICENSES.txt", "README.txt", "font\RobotoMono-Light.ttf",
                      "font\RobotoMono-SemiBold.ttf")
    {
        if (-not (Test-Path -LiteralPath (Join-Path $windows $file) `
                -PathType Leaf))
        {
            [void]$problems.Add("the Windows folder hasn't $file")
        }
    }
    $count = Test-SameFiles (Join-Path $project "data") `
        (Join-Path $windows "data") "the Windows folder's data"
    foreach ($kind in Get-ChildItem (Join-Path $project "assets") -Directory |
             Where-Object { $_.Name -ne "web" })
    {
        $count += Test-SameFiles $kind.FullName `
            (Join-Path $windows "assets\$($kind.Name)") `
            "the Windows folder's assets\$($kind.Name)"
    }
    [void]$saw.windows.Add("it holds the game, its DLLs, LICENSES.txt, " +
        "README.txt, the font and every one of the project's $count data " +
        "files, pictures, sounds and music, each at its size")

    foreach ($file in "LICENSES.txt", "README.txt")
    {
        if (-not (Test-Path -LiteralPath (Join-Path $web $file) -PathType Leaf))
        {
            [void]$problems.Add("the web folder hasn't $file")
        }
    }
    $built = Test-SameFiles $webBuild $web "the web folder"
    $page = Get-PageFiles $web
    if ($null -eq $page)
    {
        [void]$problems.Add("the web folder's index.html names no files, " +
            "as WICKDOWN_FILES")
        return
    }
    $named = @($page.program.script, $page.program.wasm) + @($page.title) +
        @($page.later.PSObject.Properties | ForEach-Object { $_.Value })
    foreach ($file in $named)
    {
        $path = Join-Path $web $file.url.Replace("/", "\")
        if (-not (Test-Path -LiteralPath $path -PathType Leaf))
        {
            [void]$problems.Add("the web folder hasn't $($file.url), which " +
                "its page fetches")
        }
        elseif ((Get-Item -LiteralPath $path).Length -ne $file.size)
        {
            [void]$problems.Add("the web folder's $($file.url) isn't the " +
                "size its page says, $($file.size) bytes")
        }
    }
    $later = @($page.later.PSObject.Properties).Count
    [void]$saw.web.Add("it holds every one of the $built files its build " +
        "made, and every one of the $($named.Count) its page fetches, " +
        "$later of them after the title, each at the size the page says")
}

# The copies, each the same as its folder, file by file
function Test-Copies
{
    $windowsCount = Test-SameFiles $windows $windowsCopy `
        "the Windows folder's copy, $windowsCopy,"
    $webCount = Test-SameFiles $web $webCopy "the web folder's copy, $webCopy,"
    [void]$saw.windows.Add("its copy holds all $windowsCount of its files")
    [void]$saw.web.Add("its copy holds all $webCount of its files")
}

# ---------------------------------------------------------------------------
# The web copy, served

# Serves a web folder's copy and opens it in Edge, headless and muted, with
# tools/release-browser.mjs, returning its exit code and what it said
function Start-WebCopy($folder)
{
    $node = if ($env:EMSDK_NODE) { $env:EMSDK_NODE } else { "node" }
    $said = & $node "tools\release-browser.mjs" $folder $edge 2>&1 |
        Out-String
    return [pscustomobject]@{ Code = $LASTEXITCODE; Said = $said }
}

# Serves the web folder's copy, which must show its title and fetch every
# file that comes after it, and then the copy again with one of those taken
# away, which must fail, naming it, stopping the release if either doesn't
function Test-WebCopy
{
    $browser = Start-WebCopy $webCopy
    if ($browser.Code -ne 0)
    {
        Stop-Release ("the web's folder, served from $webCopy, failed:`n" +
            $browser.Said)
    }
    [void]$saw.web.Add(($browser.Said.Trim() -replace
        "release browser check: ", "") + ", in Edge, headless and muted")

    $later = Get-ChildItem "$webCopy\later\pictures\cards" -File |
        Sort-Object Name | Select-Object -First 1
    $url = "later/pictures/cards/$($later.Name)"
    $away = $later.FullName + ".away"
    Move-Item -LiteralPath $later.FullName $away
    try
    {
        $short = Start-WebCopy $webCopy
    }
    finally
    {
        Move-Item -LiteralPath $away $later.FullName
    }
    if ($short.Code -eq 0 -or $short.Said.IndexOf($url) -lt 0)
    {
        Stop-Release ("with $url taken from the web folder's copy, the " +
            "browser check didn't fail naming it:`n$($short.Said)")
    }
    [void]$saw.web.Add("with $url, which comes after the title, taken from " +
        "the copy, the browser check failed, naming it")
}
