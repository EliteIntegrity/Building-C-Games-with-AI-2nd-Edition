# The long job's checks: job.txt read, each part of a batch read and
# checked on its own before its runs are merged, and each batch checked
# whole, as docs/LONGJOB.md says, so that no number is believed from a part
# that isn't as the job played it. longjob.ps1, beside it, reads it in.
#
# Its functions use longjob.ps1's $Seeds, $Part, $Out, $batches, $tool and
# $job, the job that Read-Job gives. A problem is said as a short sentence,
# such as "it has no closing line", which the caller puts after the batch
# and part it's about.

# The SHA-256 hash of a file, in lowercase hex, as job.txt names a tool's.
function Get-ToolHash($path) {
    $sha = [Security.Cryptography.SHA256]::Create()
    $stream = [IO.File]::OpenRead($path)
    try { $bytes = $sha.ComputeHash($stream) }
    finally { $stream.Dispose(); $sha.Dispose() }
    return ([BitConverter]::ToString($bytes) -replace "-", "").ToLower()
}

# A file's lines as a table of each line's first word and the rest of it,
# a word given twice holding nothing, or nothing when there's no such file.
function Read-Words($path) {
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { return $null }
    $table = [Collections.Hashtable]::new()
    foreach ($line in [IO.File]::ReadAllLines($path)) {
        $word, $rest = $line.Split(" ", 2)
        if ($table.ContainsKey($word)) { $table[$word] = $null }
        else { $table[$word] = "$rest" }
    }
    return $table
}

# The job job.txt describes, read by each line's first word, so that an
# older job's, with a commit line and no version, reads too; it throws,
# saying why, when job.txt is missing or lacks what a job needs.
function Read-Job($folder) {
    $words = Read-Words (Join-Path $folder "job.txt")
    if ($null -eq $words) {
        throw "There's no job in ${Out}: it has no job\job.txt"
    }
    if ("$($words['seeds'])" -notmatch "^([1-9]\d{0,8}) part ([1-9]\d{0,8})$") {
        throw "${Out}'s job.txt has no line of its seeds and part's size"
    }
    $size = [int]$Matches[2]
    $it = [pscustomobject]@{ Seeds = [int]$Matches[1]; Part = $size
        Tool = "$($words['tool'])"; Version = $null; Upgrades = @() }
    if ($it.Tool -notmatch "^[0-9a-f]{64}$") {
        throw "${Out}'s job.txt has no line of its tool's hash"
    }
    if ("$($words['upgrades'])" -notmatch "^[a-z_]+( [a-z_]+)*$") {
        throw "${Out}'s job.txt has no line of the upgrades' names"
    }
    $it.Upgrades = $words["upgrades"].Split(" ")
    if ($words.ContainsKey("version")) {
        if ("$($words['version'])" -notmatch "^\S+$") {
            throw "${Out}'s job.txt has a version line naming no version"
        }
        $it.Version = $words["version"]
    }
    return $it
}

# Every batch the job plays, in order, each with its words for the tool and
# the lean its summary must say.
function Get-Batches {
    $random = "--cards", "random"
    $list = @([pscustomobject]@{ Name = "base-random"; Words = $random
            Lean = "leaning toward no upgrade, taking cards at random" },
        [pscustomobject]@{ Name = "base-rules"; Words = @()
            Lean = "leaning toward no upgrade" })
    foreach ($name in $job.Upgrades) {
        $list += [pscustomobject]@{ Name = "take-$name"
            Words = @("--take", $name) + $random
            Lean = ("taking $name whenever it's offered, taking cards " +
                "at random") }
        $list += [pscustomobject]@{ Name = "never-$name"
            Words = @("--shun", $name) + $random
            Lean = "never taking $name, taking cards at random" }
    }
    return $list
}

# The parts of a batch, each a run of seeds of its own folder's name.
function Get-Parts($batch) {
    for ($first = 1; $first -le $Seeds; $first += $Part) {
        $last = [Math]::Min($Seeds, $first + $Part - 1)
        [pscustomobject]@{ Batch = $batch; First = $first; Last = $last
            Name = "$($batch.Name) seeds-$first-$last"
            Folder = Join-Path $batches "$($batch.Name)\seeds-$first-$last" }
    }
}

# The words a part gives the tool, but for --out, as part.txt names them.
function Get-PartWords($slice) {
    $runs = $slice.Last - $slice.First + 1
    return @("--runs", $runs, "--first", $slice.First) + $slice.Batch.Words
}

# A list of seeds as a problem names them, the first five in order.
function Format-Seeds($list) {
    $sorted = @($list | Sort-Object)
    $text = $(if ($sorted.Count -eq 1) { "seed " } else { "seeds " }) +
        (($sorted | Select-Object -First 5) -join ", ")
    if ($sorted.Count -gt 5) { $text += " and $($sorted.Count - 5) more" }
    return $text
}

# A time on the run's clock, from seconds, as the summary writes one.
function Format-Clock($seconds) {
    $whole = [int][Math]::Floor($seconds)
    return "{0}:{1:D2}" -f [Math]::Floor($whole / 60), ($whole % 60)
}

# A whole number divided by another, dropping what's left, as C++ divides.
function Get-Quotient($all, $of) {
    return [long][Math]::Floor([double]$all / $of)
}

# A run's line in a summary, with its steps in brackets or, from before
# the steps were written, without; and its why, if it crashed.
$rowPattern = [regex]::new(
    "^seed (\d+): (won|fell|still going|crashed) at (\d+):([0-5]\d)" +
    "(?: \((\d+) steps(?:; (.+))?\)| \((.+)\))?, level (\d+), " +
    "(?:hurt most by .+|never hurt), took .+$")

# A run's line read, or nothing when it isn't one the batch tool writes.
function Read-Row($line) {
    $found = $rowPattern.Match($line)
    if (-not $found.Success) { return $null }
    $g = $found.Groups
    $ending = $g[2].Value
    if (($ending -eq "crashed") -ne ($g[6].Success -or $g[7].Success)) {
        return $null
    }
    $row = [pscustomobject]@{ Seed = [int]$g[1].Value; Ending = $ending
        Time = "$($g[3].Value):$($g[4].Value)"; Steps = $null
        Seconds = 60 * [int]$g[3].Value + [int]$g[4].Value
        Level = [int]$g[8].Value }
    if ($g[5].Success) { $row.Steps = [long]$g[5].Value }
    return $row
}

# The lines a summary closes with after its closing line, which say
# nothing a check needs.
$closingPattern = "^# ((still going|crashed): seeds? \d+(, \d+)*|" +
    "lasted .+|hurt by .+|level .+)$"

# Adds to a part's problems what's wrong with its part.txt, which must
# name the job's tool and the part's own words.
function Test-Binding($slice, $folder, $problems) {
    $bound = Read-Words (Join-Path $folder "part.txt")
    if ($null -eq $bound) {
        $problems.Add("no part.txt binds it to the job's tool")
        return
    }
    if ($bound["tool"] -cne $job.Tool) {
        $problems.Add("its part.txt names another tool than the job's")
    }
    if ($bound["words"] -cne ((Get-PartWords $slice) -join " ")) {
        $problems.Add("its part.txt names other words for the tool " +
            "than its own")
    }
}

# Adds to a part's problems what's wrong with its first lines, of which
# there must be one, naming its runs and first seed, the bot, its batch's
# lean and the job's version, and gives back the version it names.
function Test-Head($slice, $heads, $problems) {
    if ($heads.Count -ne 1) {
        $problems.Add($(if ($heads.Count -eq 0) { "it has no first line" }
            else { "it has $($heads.Count) first lines, not one" }))
        return $null
    }
    if ($heads[0] -notmatch ("^# (\d+) runs from seed (\d+), played by " +
        "(\S+), (.+), by version (\S+)$")) {
        $problems.Add("its first line can't be read")
        return $null
    }
    $runs = $slice.Last - $slice.First + 1
    if ($Matches[1] -ne "$runs" -or $Matches[2] -ne "$($slice.First)") {
        $problems.Add("its first line names $($Matches[1]) runs from seed " +
            "$($Matches[2]), not $runs from seed $($slice.First)")
    }
    if ($Matches[3] -cne "bot") {
        $problems.Add("its first line names the player $($Matches[3]), " +
            "not bot")
    }
    if ($Matches[4] -cne $slice.Batch.Lean) {
        $problems.Add("its first line says `"$($Matches[4])`", not " +
            "`"$($slice.Batch.Lean)`"")
    }
    if ($job.Version -and $Matches[5] -cne $job.Version) {
        $problems.Add("its first line names version $($Matches[5]), not " +
            "the job's $($job.Version)")
    }
    return $Matches[5]
}

# Adds to a part's problems what's wrong with its closing lines, of which
# there must be one, naming its runs and counting its rows' endings.
function Test-Closing($slice, $closings, $count, $problems) {
    if ($closings.Count -ne 1) {
        $problems.Add($(if ($closings.Count -eq 0) {
            "it has no closing line" } else {
            "it has $($closings.Count) closing lines, not one" }))
        return
    }
    if ($closings[0] -notmatch ("^# (\d+) runs: won (\d+), fell (\d+), " +
        "still going (\d+), crashed (\d+)$")) {
        $problems.Add("its closing line can't be read")
        return
    }
    $runs = $slice.Last - $slice.First + 1
    if ($Matches[1] -ne "$runs") {
        $problems.Add("its closing line names $($Matches[1]) runs, not $runs")
    }
    $said = "won $($Matches[2]), fell $($Matches[3]), still going " +
        "$($Matches[4]), crashed $($Matches[5])"
    $rows = "won $($count['won']), fell $($count['fell']), still going " +
        "$($count['still going']), crashed $($count['crashed'])"
    if ($said -ne $rows) {
        $problems.Add("its closing line counts $said, but its rows $rows")
    }
}

# Adds to a part's problems what's wrong with its records: one missing, or
# not begun as its seed's by the version, for a run that won or fell; or a
# file left unfinished, ending .writing.
function Test-Records($folder, $rows, $version, $problems) {
    $missing = @(); $wrong = @()
    foreach ($row in $rows.Values) {
        if ($row.Ending -ne "won" -and $row.Ending -ne "fell") { continue }
        $path = Join-Path $folder "records\seed-$($row.Seed).txt"
        if (-not [IO.File]::Exists($path)) { $missing += $row.Seed; continue }
        $reader = [IO.StreamReader]::new($path)
        try {
            $head = $reader.ReadLine(), $reader.ReadLine(), $reader.ReadLine()
        } finally { $reader.Dispose() }
        $named = $(if ($version) { $head[1] -ceq "version $version" }
            else { $head[1] -cmatch "^version \S+$" })
        if ($head[0] -cne "wickstand record" -or -not $named -or
            $head[2] -cne "seed $($row.Seed)") { $wrong += $row.Seed }
    }
    if ($missing.Count -gt 0) {
        $problems.Add($(if ($missing.Count -eq 1) { "it has no record for " }
            else { "it has no records for " }) + (Format-Seeds $missing))
    }
    if ($wrong.Count -eq 1) {
        $problems.Add("its record for seed $($wrong[0]) isn't a record of " +
            "seed $($wrong[0]) by version $version")
    } elseif ($wrong.Count -gt 1) {
        $problems.Add("its records for $(Format-Seeds $wrong) aren't " +
            "records of those seeds by version $version")
    }
    $left = @([IO.Directory]::EnumerateFiles($folder, "*.writing",
        [IO.SearchOption]::AllDirectories) |
        ForEach-Object { $_.Substring($folder.Length + 1) } | Sort-Object)
    if ($left.Count -gt 0) {
        $problems.Add($(if ($left.Count -eq 1) {
            "it has a file left unfinished, " } else {
            "it has $($left.Count) files left unfinished, as " }) + $left[0])
    }
}

# What a part's folder holds, read and checked on its own: its rows by
# seed, the version its first line names, and its problems, none when it's
# whole and as its slice and the job say it must be.
function Read-Part($slice, $folder) {
    $it = [pscustomobject]@{ Rows = @{}; Version = $null
        Problems = [Collections.Generic.List[string]]::new() }
    Test-Binding $slice $folder $it.Problems
    $path = Join-Path $folder "summary.txt"
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {
        $it.Problems.Add("it has no summary.txt")
        return $it
    }
    $heads = @(); $closings = @(); $odd = @()
    $outside = @(); $twice = @(); $late = @()
    $count = @{ "won" = 0; "fell" = 0; "still going" = 0; "crashed" = 0 }
    foreach ($line in [IO.File]::ReadAllLines($path)) {
        if ($line.StartsWith("seed ")) {
            $row = Read-Row $line
            if ($null -eq $row) { $odd += $line; continue }
            $count[$row.Ending] += 1
            if ($null -ne $row.Steps -and $row.Time -ne
                (Format-Clock (Get-Quotient $row.Steps 120))) {
                $late += $row.Seed
            }
            if ($row.Seed -lt $slice.First -or $row.Seed -gt $slice.Last) {
                $outside += $row.Seed
            } elseif ($it.Rows.ContainsKey($row.Seed)) { $twice += $row.Seed }
            else { $it.Rows[$row.Seed] = $row }
        } elseif ($line -match "^# \d+ runs from seed ") { $heads += $line }
        elseif ($line -match "^# \d+ runs: ") { $closings += $line }
        elseif ($line -notmatch $closingPattern) { $odd += $line }
    }
    $it.Version = Test-Head $slice $heads $it.Problems
    Test-Closing $slice $closings $count $it.Problems
    Add-RowProblems $slice $it $outside $twice $late $odd
    $version = $(if ($job.Version) { $job.Version } else { $it.Version })
    Test-Records $folder $it.Rows $version $it.Problems
    return $it
}

# Adds to a part's problems what's wrong with its rows: a seed of its own
# with none, a seed not its own, one given twice, a time that isn't its
# steps, or a line that's no row.
function Add-RowProblems($slice, $it, $outside, $twice, $late, $odd) {
    $missing = @($slice.First..$slice.Last |
        Where-Object { -not $it.Rows.ContainsKey($_) })
    if ($missing.Count -gt 0) {
        $rows = $(if ($missing.Count -eq 1) { "row" } else { "rows" })
        $it.Problems.Add("it has no $rows for $(Format-Seeds $missing)")
    }
    if ($outside.Count -eq 1) {
        $it.Problems.Add("it has a row for seed $($outside[0]), which " +
            "isn't one of its seeds")
    } elseif ($outside.Count -gt 1) {
        $it.Problems.Add("it has rows for $(Format-Seeds $outside), which " +
            "aren't its seeds")
    }
    if ($twice.Count -gt 0) {
        $it.Problems.Add("it has more than one row for " +
            (Format-Seeds ($twice | Select-Object -Unique)))
    }
    if ($late.Count -eq 1) {
        $it.Problems.Add("its row for seed $($late[0]) gives a time that " +
            "isn't its steps")
    } elseif ($late.Count -gt 1) {
        $it.Problems.Add("its rows for $(Format-Seeds $late) give times " +
            "that aren't their steps")
    }
    if ($odd.Count -gt 0) {
        $first = $odd[0].Substring(0, [Math]::Min(60, $odd[0].Length))
        $it.Problems.Add($(if ($odd.Count -eq 1) {
            "it has a line it can't read: " } else {
            "it has $($odd.Count) lines it can't read, the first: " }) +
            $first)
    }
}

# A batch's runs, read part by part, each part checked on its own before
# its rows are merged, adding to the problems what's wrong, each named by
# its batch and part, or by its batch alone once all its parts are whole.
# A batch is Whole only when every part is and its runs are seeds 1 to
# $Seeds, once each.
function Read-Batch($batch, $problems) {
    $it = [pscustomobject]@{ Name = $batch.Name; Rows = @{}; Whole = $true
        Versions = @{}; Won = 0; Fell = 0; Still = @(); Crashed = @()
        FellSteps = [long]0; FellSeconds = 0; AllSteps = $true; Levels = 0 }
    foreach ($slice in Get-Parts $batch) {
        if (-not (Test-Path -LiteralPath $slice.Folder -PathType Container)) {
            $problems.Add("$($slice.Name): it isn't finished")
            $it.Whole = $false
            continue
        }
        $read = Read-Part $slice $slice.Folder
        foreach ($problem in $read.Problems) {
            $problems.Add("$($slice.Name): $problem")
        }
        if ($read.Problems.Count -gt 0) { $it.Whole = $false; continue }
        $it.Versions[$read.Version] = $true
        foreach ($row in $read.Rows.Values) { $it.Rows[$row.Seed] = $row }
    }
    if (-not $it.Whole) { return $it }
    foreach ($row in $it.Rows.Values) {
        $it.Levels += $row.Level
        if ($null -eq $row.Steps) { $it.AllSteps = $false }
        switch ($row.Ending) {
            "won" { $it.Won += 1 }
            "fell" {
                $it.Fell += 1
                $it.FellSeconds += $row.Seconds
                if ($null -ne $row.Steps) { $it.FellSteps += $row.Steps }
            }
            "still going" { $it.Still += $row.Seed }
            default { $it.Crashed += $row.Seed }
        }
    }
    $gone = @(1..$Seeds | Where-Object { -not $it.Rows.ContainsKey($_) })
    if ($it.Rows.Count -ne $Seeds -or $gone.Count -gt 0) {
        $problems.Add("$($batch.Name): its runs aren't seeds 1 to $Seeds, " +
            "once each")
        $it.Whole = $false
    }
    foreach ($kind in "still going", "crashed") {
        $named = $(if ($kind -eq "crashed") { $it.Crashed } else { $it.Still })
        if ($named.Count -gt 0) {
            $runs = $(if ($named.Count -eq 1) { "a run" }
                else { "$($named.Count) runs" })
            $problems.Add("$($batch.Name): $runs $kind, " +
                (Format-Seeds $named))
        }
    }
    return $it
}

# Checks the whole job: the frozen tool against job.txt's hash, and every
# part of every batch, giving back the problems, the batches as read, by
# name, and the versions their parts name.
function Test-Job($list) {
    $problems = [Collections.Generic.List[string]]::new()
    if (-not [IO.File]::Exists($tool)) {
        $problems.Add("job: it has no batch.exe")
    } elseif ((Get-ToolHash $tool) -cne $job.Tool) {
        $problems.Add("job: its batch.exe isn't the tool job.txt names, " +
            "by its hash")
    }
    $seen = @{}
    $versions = @{}
    foreach ($batch in $list) {
        $seen[$batch.Name] = Read-Batch $batch $problems
        foreach ($name in $seen[$batch.Name].Versions.Keys) {
            $versions[$name] = $true
        }
    }
    $named = @($versions.Keys | Sort-Object)
    if ($job.Version) { $named = @($job.Version) }
    elseif ($named.Count -gt 1) {
        $problems.Add("job: its parts name more than one version, " +
            ($named -join ", "))
    }
    return [pscustomobject]@{ Problems = $problems; Seen = $seen
        Versions = $named }
}

# When a batch's falls came on average, as the batch tool says it: from
# the runs' steps, the sum divided by their number and then into whole
# seconds, when every run gives its steps, and otherwise from their whole
# seconds, marked with a star.
function Get-FellAt($it) {
    if ($it.Fell -eq 0) { return "" }
    if ($it.AllSteps) {
        $steps = Get-Quotient $it.FellSteps $it.Fell
        return Format-Clock (Get-Quotient $steps 120)
    }
    return (Format-Clock ($it.FellSeconds / $it.Fell)) + "*"
}

# The paired judgment of two whole batches over the same seeds: how many
# each won that the other didn't, and the verdict as Wickdown's runner
# compare gives one, at two standard deviations.
function Get-Judgment($take, $never) {
    $onlyTake = 0; $onlyNever = 0
    foreach ($seed in 1..$Seeds) {
        if (-not ($take.Rows.ContainsKey($seed) -and
            $never.Rows.ContainsKey($seed))) {
            throw "Seed $seed is missing from $($take.Name) or its never batch"
        }
        $a = $take.Rows[$seed].Ending -eq "won"
        $b = $never.Rows[$seed].Ending -eq "won"
        if ($a -and -not $b) { $onlyTake += 1 }
        if ($b -and -not $a) { $onlyNever += 1 }
    }
    $gap = $onlyTake - $onlyNever
    $verdict = "same"
    if ($gap * $gap -ge 4 * ($onlyTake + $onlyNever) -and $gap -ne 0) {
        $verdict = $(if ($gap -gt 0) { "better" } else { "worse" })
    }
    if ($Seeds -lt 1000) { $verdict = "too few" }
    return $onlyTake, $onlyNever, $verdict
}
