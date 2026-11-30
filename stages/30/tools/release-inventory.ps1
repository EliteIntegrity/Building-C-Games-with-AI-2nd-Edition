# The release's inventory check, from Part 6's review, which tools/release.ps1
# and tools/release-notices-tests.ps1 dot-source, as docs/SHIP.md says:
# each folder's LICENSES.txt, as it was written, held to the inventory in
# release-inventory.psd1, which lists apart from release-notices.ps1, which
# gathers the notices, every notice each folder must carry and what its text
# must hold. They read the release's settings from the script that
# dot-sources them, $third, $ports and $emscripten, to find the files the
# inventory names, and return what's wrong, for it to note.

# This text with every run of white space made one space, for comparing a
# notice with its file however it was wrapped
function Get-Plain([string]$text)
{
    return ($text -replace "\s+", " ").Trim()
}

# The inventory, release-inventory.psd1 beside this script, with its paths'
# words put in: {third}, {sdl}, SDL 3.4.2's source, {ports} and
# {emscripten}, as the release has them
function Get-Inventory
{
    $file = Join-Path $PSScriptRoot "release-inventory.psd1"
    $read = Import-PowerShellDataFile -Path $file
    $sdl = Join-Path $ports "sdl3\SDL-release-3.4.2"
    $put = {
        param($path)
        return $path.Replace("{third}", $third).Replace("{sdl}", $sdl).
            Replace("{ports}", $ports).Replace("{emscripten}", $emscripten)
    }
    $inventory = @{}
    foreach ($kind in "windows", "web")
    {
        $inventory[$kind] = @($read[$kind] | ForEach-Object {
            [pscustomobject]@{
                Heading = $_.Heading
                ReadFrom = $_.ReadFrom
                Whole = @($_.Whole | Where-Object { $_ } |
                    ForEach-Object { & $put $_ })
                Holds = @($_.Holds | Where-Object { $_ })
            }
        })
    }
    return $inventory
}

# The notices in a LICENSES.txt's text, as an ordered list of headings and
# their text: each heading a line that starts with a letter, under two blank
# lines, as Get-Licenses() puts them, over a line of as many dashes, and
# then a blank line, so a license's own headings, under one, are its text
function Get-LicenseSections([string]$text)
{
    $text = $text.Replace("`r`n", "`n")
    $found = [regex]::Matches($text,
        "(?<=\n\n\n)([^\s\-=][^\n]*)\n(-+)\n\n")
    $sections = New-Object System.Collections.ArrayList
    for ($at = 0; $at -lt $found.Count; ++$at)
    {
        $match = $found[$at]
        if ($match.Groups[1].Value.Length -ne $match.Groups[2].Value.Length)
        {
            continue
        }
        $start = $match.Index + $match.Length
        $end = if ($at + 1 -lt $found.Count) { $found[$at + 1].Index } else {
            $text.Length }
        [void]$sections.Add([pscustomobject]@{
            Heading = $match.Groups[1].Value
            Text = $text.Substring($start, $end - $start)
        })
    }
    return ,$sections
}

# What's wrong with a folder's LICENSES.txt, at this path, held to the
# inventory for that kind of folder, "windows" or "web": every notice the
# inventory lists must be there, once, under its heading, holding each of
# its files' whole text and each of its words, and every notice there must
# be one the inventory lists. Returns the problems, each a line
function Test-Licenses($kind, $path, $inventory)
{
    $problems = New-Object System.Collections.ArrayList
    if (-not (Test-Path -LiteralPath $path -PathType Leaf))
    {
        [void]$problems.Add("there's no $path")
        return ,$problems
    }
    $sections = Get-LicenseSections ([System.IO.File]::ReadAllText($path))
    $listed = @($inventory[$kind] | ForEach-Object { $_.Heading })
    foreach ($section in $sections)
    {
        if ($listed -notcontains $section.Heading)
        {
            [void]$problems.Add("$path has a notice the inventory doesn't " +
                "list for the $kind folder: $($section.Heading)")
        }
    }
    foreach ($entry in $inventory[$kind])
    {
        $under = @($sections | Where-Object { $_.Heading -eq $entry.Heading })
        if ($under.Count -ne 1)
        {
            $times = if ($under.Count -eq 0) { "isn't there" } else {
                "is there $($under.Count) times" }
            [void]$problems.Add("in $path, the notice of $($entry.Heading) " +
                $times)
            continue
        }
        $plain = Get-Plain $under[0].Text
        if ($plain -eq "")
        {
            [void]$problems.Add("in $path, the notice of " +
                "$($entry.Heading) is empty")
            continue
        }
        foreach ($file in $entry.Whole)
        {
            $whole = if (Test-Path -LiteralPath $file -PathType Leaf) {
                Get-Plain ([System.IO.File]::ReadAllText($file)) } else { "" }
            if ($whole -eq "")
            {
                [void]$problems.Add("the inventory's file for " +
                    "$($entry.Heading), $file, is missing or empty")
            }
            elseif ($plain.IndexOf($whole, [StringComparison]::Ordinal) -lt 0)
            {
                [void]$problems.Add("in $path, the notice of " +
                    "$($entry.Heading) doesn't hold all of $file")
            }
        }
        foreach ($words in $entry.Holds)
        {
            if ($plain.IndexOf((Get-Plain $words),
                    [StringComparison]::Ordinal) -lt 0)
            {
                [void]$problems.Add("in $path, the notice of " +
                    "$($entry.Heading) doesn't say: $words")
            }
        }
    }
    return ,$problems
}
