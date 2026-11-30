# The long job's checks of its own copy and of each batch's folder, which
# tools/longjob.ps1 dot-sources, as docs/LONGJOB.md says: that the job's
# runner and data are still those its manifest pinned, with each find's copy
# of the data starting with that find alone, and that a batch's folder holds
# the batch its name says, whole, before it's believed, and that its numbers
# count again from its runs. They read the job's settings from the script
# that dot-sources them: $Seeds, $Out, $jobFolder and $jobRunner.

# The first line of these lines that the pattern matches, as its match, or
# nothing
function Find-Line($lines, $pattern)
{
    foreach ($line in $lines)
    {
        $found = [regex]::Match($line, $pattern)
        if ($found.Success) { return $found }
    }
    return $null
}

# The lines of the file at this path, or nothing if there's no such file
function Read-Lines($path)
{
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { return $null }
    return , [IO.File]::ReadAllLines($path)
}

# What a JSON file holds, a list's entries one by one, since ConvertFrom-Json
# in Windows PowerShell passes a list on whole, as one
function Read-Json($path)
{
    $read = Get-Content -Raw -LiteralPath $path | ConvertFrom-Json
    return $read
}

# A file's hash, as job.txt and the manifest give it
function Get-Hash($path)
{
    return (Get-FileHash -Algorithm SHA256 -LiteralPath $path).Hash.ToLower()
}

# The text of the tuning.json of a find's copy of the data: the data's own,
# from its tuning.json, giving that find alone as its startingFinds
function Get-FindTuning($tuning, $id)
{
    $start = "{`r`n  `"startingFinds`": [`"$id`"],"
    return ([regex]"^\s*\{").Replace($tuning, $start, 1)
}

# The manifest's line for each file in the job's folder, from the folder,
# but job.txt and the manifest itself: "file <hash> <path>"
function Get-FileLines($folder)
{
    $root = [IO.Path]::GetFullPath($folder).TrimEnd("\") + "\"
    foreach ($file in Get-ChildItem -LiteralPath $folder -Recurse -File)
    {
        $path = $file.FullName.Substring($root.Length)
        if ($path -notin "job.txt", "manifest.txt")
        {
            "file $(Get-Hash $file.FullName) $path"
        }
    }
}

# What's wrong with the job's copies of the data for each find, each made
# from its own data: a copy that isn't there, holds other files than the
# data's, or differs from it but in its tuning.json, which must be the
# data's own with that find alone to start with
function Get-FindCopyProblems($folder)
{
    $data = Join-Path $folder "data"
    $names = @(Get-ChildItem -LiteralPath $data -File | ForEach-Object Name)
    $tuning = [IO.File]::ReadAllText((Join-Path $data "tuning.json"))
    foreach ($find in Read-Json (Join-Path $data "finds.json"))
    {
        $copy = Join-Path $folder "finds\$($find.id)"
        $there = @(Get-ChildItem -LiteralPath $copy -File -ErrorAction Ignore |
            ForEach-Object Name | Sort-Object) -join " "
        if ($there -ne ((@($names) | Sort-Object) -join " "))
        {
            "finds\$($find.id) doesn't hold the data's files, and no others"
            continue
        }
        $text = [IO.File]::ReadAllText((Join-Path $copy "tuning.json"))
        if ($text -ne (Get-FindTuning $tuning $find.id))
        {
            "finds\$($find.id) doesn't start with $($find.id) alone"
        }
        foreach ($name in $names | Where-Object { $_ -ne "tuning.json" })
        {
            if ((Get-Hash (Join-Path $copy $name)) -ne
                (Get-Hash (Join-Path $data $name)))
            {
                "finds\$($find.id)\$name isn't the data's"
            }
        }
    }
}

# Refuses, by throwing, a job whose copy isn't as it was made: job.txt's
# seeds aren't these, its runner isn't the job's runner.exe, a file isn't
# as the manifest pinned it, or is there and not in it, or a find's copy of
# the data isn't the data with that find alone to start with. Gives back
# each copy of the data's fingerprint, as the manifest pinned it, by its
# folder in the job's: data, or finds\<find>
function Assert-JobCopy
{
    $job = Read-Lines (Join-Path $jobFolder "job.txt")
    if ($null -eq $job -or $job[0] -ne "seeds $Seeds")
    {
        throw "$Out holds a job of $($job[0]), not $Seeds"
    }
    $manifest = Read-Lines (Join-Path $jobFolder "manifest.txt")
    if ($null -eq $manifest)
    {
        throw ("$jobFolder has no manifest.txt, so its runner and data " +
            "can't be checked: start the job again into a new folder")
    }
    $pinned = @{}
    $prints = @{}
    foreach ($word in $manifest | ForEach-Object { , $_.Split(" ", 3) })
    {
        if ($word[0] -eq "file") { $pinned[$word[2]] = $word[1] }
        if ($word[0] -eq "fingerprint") { $prints[$word[1]] = $word[2] }
    }
    $problems = [System.Collections.Generic.List[string]]::new()
    foreach ($word in Get-FileLines $jobFolder | ForEach-Object {
        , $_.Split(" ", 3) })
    {
        if (-not $pinned.ContainsKey($word[2]))
        {
            $problems.Add("$($word[2]) isn't in its manifest")
        }
        elseif ($pinned[$word[2]] -ne $word[1])
        {
            $problems.Add("$($word[2]) isn't as its manifest pinned it")
        }
        $pinned.Remove($word[2])
    }
    foreach ($path in $pinned.Keys)
    {
        $problems.Add("$path, in its manifest, isn't there")
    }
    if ((Test-Path $jobRunner) -and
        -not ($job -contains "runner $(Get-Hash $jobRunner)"))
    {
        $problems.Add("job.txt's runner isn't the job's runner.exe")
    }
    if ($problems.Count -eq 0)
    {
        foreach ($problem in Get-FindCopyProblems $jobFolder)
        {
            $problems.Add($problem)
        }
        $finds = @(Read-Json (Join-Path $jobFolder "data\finds.json") |
            ForEach-Object { "finds\$($_.id)" })
        foreach ($data in @("data") + $finds)
        {
            if (-not $prints.ContainsKey($data))
            {
                $problems.Add("its manifest has no fingerprint for $data")
            }
        }
        if (@($prints.Values | Sort-Object -Unique).Count -ne $prints.Count)
        {
            $problems.Add("two of its copies of the data share a " +
                "fingerprint")
        }
    }
    if ($problems.Count -gt 0)
    {
        throw ("The job in $Out isn't as it was made, so it can't go on: " +
            ($problems -join "; "))
    }
    return $prints
}

# Checks that a batch's folder holds the batch its name says, whole: played
# over seeds 1 to $Seeds with its own leanings and its own data, and
# counted with that data, with every run's record, and, if it's to be
# finished, done.txt. Adds what's wrong to the problems, each named by the
# batch, and gives back what the other checks need of it: whether it's
# there, and whole, its ends, the seeds it won, its losses on each level,
# and its stopped runs, by runs.txt, and the lines of its numbers.txt
function Test-Slot($batch, $folder, $finished, $problems)
{
    $name = $batch.Name
    $it = [pscustomobject]@{ Name = $name; Batch = $batch; There = $false
        Whole = $false; Won = $null; Lost = $null; WonSeeds = $null
        LostOn = $null; Stopped = @(); Lines = $null }
    if (-not (Test-Path -LiteralPath $folder -PathType Container))
    {
        $problems.Add("$name isn't there: it wasn't played, or it failed")
        return $it
    }
    $it.There = $true
    $before = $problems.Count
    if ($finished -and -not (Test-Path "$folder\done.txt"))
    {
        $problems.Add("$name isn't finished: it has no done.txt")
    }
    $files = [ordered]@{ "summary.txt" = (Read-Lines "$folder\summary.txt")
        "runs.txt" = (Read-Lines "$folder\runs.txt")
        "numbers.txt" = (Read-Lines "$folder\numbers.txt") }
    foreach ($file in @($files.Keys | Where-Object { $null -eq $files[$_] }))
    {
        $problems.Add("$name isn't whole: it has no $file")
    }
    $head = $files["summary.txt"]
    $runs = $files["runs.txt"]
    $lines = $files["numbers.txt"]
    if ($null -eq $head -or $null -eq $runs -or $null -eq $lines)
    {
        return $it
    }

    # Its summary: of $Seeds runs from seed 1, its ends, and its leanings,
    # exactly as the job asked for them, and nothing else
    $leaning = @()
    for ($i = 0; $i -lt $batch.Words.Count; $i += 2)
    {
        $leaning += "$($batch.Words[$i].Substring(2)) $($batch.Words[$i + 1])"
    }
    $said = @($head | Select-Object -Skip 6)
    if ($head.Count -lt 6 -or $head[0] -ne "runs $Seeds" -or
        $head[1] -ne "seeds 1 to $Seeds")
    {
        $problems.Add("${name}: its summary isn't of $Seeds runs from seed 1")
    }
    if (($said -join ", ") -ne ($leaning -join ", "))
    {
        $problems.Add(("${name}: it was played leaning '{0}', not '{1}'" -f
            ($said -join ", "), ($leaning -join ", ")))
    }

    # Its runs: seeds 1 to $Seeds in order, each once, each ended as a run
    # ends, their ends the summary's
    $ends = [ordered]@{ won = 0; lost = 0; stuck = 0; endless = 0 }
    $won = [System.Collections.Generic.List[int]]::new()
    $lostOn = New-Object int[] 14
    $inOrder = $runs.Count -eq $Seeds
    for ($i = 0; $i -lt $runs.Count; $i++)
    {
        $word = $runs[$i].Split(" ")
        if ($word.Count -ne 4 -or $word[0] -ne "$($i + 1)")
        {
            $inOrder = $false
        }
        $end = $word[1]
        if ($word.Count -lt 3 -or -not ($end -cin $ends.Keys))
        {
            $problems.Add("${name}: run $($word[0]) ended $end")
            continue
        }
        $ends[$end] += 1
        $level = 0
        $known = [int]::TryParse($word[2], [ref]$level) -and
            $level -ge 1 -and $level -le 13
        if ($end -eq "won") { $won.Add($i + 1) }
        if ($end -eq "lost" -and $known) { $lostOn[$level] += 1 }
        if ($end -eq "lost" -and -not $known)
        {
            $problems.Add("${name}: run $($word[0]) was lost on $($word[2])")
        }
        if ($end -eq "stuck" -or $end -eq "endless")
        {
            $it.Stopped += "$($word[0]) $end"
        }
    }
    if (-not $inOrder)
    {
        $problems.Add("${name}: runs.txt isn't seeds 1 to $Seeds in order")
    }
    $place = 2
    foreach ($end in $ends.Keys)
    {
        if ($head.Count -le $place -or
            $head[$place] -ne "$end $($ends[$end])")
        {
            $problems.Add("${name}: the summary's $end isn't runs.txt's")
        }
        $place += 1
    }
    if (Test-Path "$folder\playing.txt")
    {
        $problems.Add("${name}: a run crashed, as playing.txt shows")
    }
    $records = @([IO.Directory]::GetFiles($folder, "run-*.txt")).Count
    if ($records -ne $Seeds)
    {
        $problems.Add("${name}: it has $records records, not $Seeds")
    }

    # Its numbers: counted from its own summary, with its own data, and its
    # leaning or its find as they should be
    for ($i = 0; $i -lt $head.Count; $i++)
    {
        if ($i -ge $lines.Count -or $lines[$i] -ne $head[$i])
        {
            $problems.Add("${name}: numbers.txt doesn't start as summary.txt")
            break
        }
    }
    $data = Find-Line $lines "^data (\S+)$"
    $print = $(if ($data) { $data.Groups[1].Value } else { "none" })
    if ($print -ne $batch.Fingerprint)
    {
        $problems.Add("${name}: its data is $print, not its own, " +
            $batch.Fingerprint)
    }
    if ($batch.Card -and $null -eq (Find-Line $lines ("^card " +
        "$([regex]::Escape($batch.Card)) offered \d+ taken \d+ drawn \d+ " +
        "played \d+ passed \d+ ")))
    {
        $problems.Add("${name}: numbers.txt doesn't count $($batch.Card)")
    }
    $it.Whole = $problems.Count -eq $before
    $it.Won = $ends["won"]
    $it.Lost = $ends["lost"]
    $it.WonSeeds = $won.ToArray()
    $it.LostOn = $lostOn
    $it.Lines = $lines
    return $it
}

# Counts a whole batch's numbers again, from its runs.txt and its own card
# lines, adding to the problems wherever numbers.txt says otherwise: a
# never batch taking its card, a find batch's runs not all holding its
# find, its losses on each level, its silver, and its three targets, as "The
# Targets" in docs/BALANCE.md gives them, none met by a batch with a stopped
# run. The deck is the ids of the starting deck's cards
function Test-Numbers($it, $deck, $problems)
{
    $name = $it.Name
    $lines = $it.Lines
    for ($level = 1; $level -le 13; $level++)
    {
        $said = @($lines -match "^lost on $level \d+$")
        $want = "lost on $level $($it.LostOn[$level])"
        if ($said.Count -ne 1 -or $said[0] -ne $want)
        {
            $was = @($said | ForEach-Object { $_.Split(" ")[3] }) -join ", "
            $problems.Add("${name}: its lost on $level is '$was', where " +
                "runs.txt's lost runs on that level are $($it.LostOn[$level])")
        }
    }
    $batch = $it.Batch
    if ($batch.Way -eq "never")
    {
        $card = Find-Line $lines ("^card $([regex]::Escape($batch.Card)) " +
            "offered \d+ taken (\d+) ")
        $taken = $(if ($card) { $card.Groups[1].Value } else { "none" })
        if ($taken -ne "0")
        {
            $problems.Add("${name}: it took $($batch.Card), which it never " +
                "takes, $taken time(s)")
        }
    }
    if ($batch.Find)
    {
        $find = Find-Line $lines ("^find $([regex]::Escape($batch.Find)) " +
            "offered \d+ taken \d+ gained \d+ runs (\d+) ")
        if ($null -eq $find -or $find.Groups[1].Value -ne "$Seeds")
        {
            $problems.Add("${name}: not every run held $($batch.Find), " +
                "which every run starts with")
        }
    }
    $silver = Find-Line ($lines + "silver start 0 earned 0 spent 0 end 1") `
        "^silver start (\d+) earned (\d+) spent (\d+) end (\d+)$"
    $coins = @(1..4 | ForEach-Object { [int64]$silver.Groups[$_].Value })
    if ($coins[0] + $coins[1] - $coins[2] -ne $coins[3])
    {
        $problems.Add("${name}: its silver doesn't add up")
    }
    $met = $it.Stopped.Count -eq 0
    $late = 0
    foreach ($level in 9..13) { $late += $it.LostOn[$level] }
    $decks = $met
    foreach ($line in $lines -match "^card \S+ offered ")
    {
        $word = $line.Split(" ")
        if ($word.Count -eq 16 -and $word[1] -notin $deck -and
            $it.Won -gt 0 -and [int64]$word[15] * 10 -ge $it.Won * 9)
        {
            $decks = $false
        }
    }
    $targets = [ordered]@{
        wins = $met -and $it.Won * 5 -ge $Seeds -and $it.Won * 3 -le $Seeds
        losses = $met -and $late * 2 -gt $it.Lost
        decks = $decks }
    foreach ($target in $targets.Keys)
    {
        $want = "target $target $(if ($targets[$target]) { "yes" } else {
            "no" })"
        if (-not ($lines -ceq $want))
        {
            $said = Find-Line $lines "^target $target .*$"
            $problems.Add("${name}: its target $target, " +
                "'$(if ($said) { $said.Value } else { "none" })', isn't " +
                "as counted again, '$want'")
        }
    }
}
