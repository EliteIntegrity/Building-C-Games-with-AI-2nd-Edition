# The long job's results, which tools/longjob.ps1 dot-sources, as
# docs/LONGJOB.md says: each card and find judged with runner compare, what
# it said checked against the batches' own runs, seed by seed, and the
# table, with the totals for each target, which leave every judgment not
# made unsettled. They read the job's settings from the script that
# dot-sources them, $Seeds, $Out, $Only, $batches, $jobFolder, $jobRunner
# and $offered, and its checks of a batch, in tools/longjob-checks.ps1.

# The fewest seeds runner compare judges, as docs/BALANCE.md says
$fewestJudged = 1000

# Runs the job's runner with these words, giving back the code it exited
# with and the lines it said, its errors among them
function Invoke-JobRunner([string[]]$words)
{
    $ErrorActionPreference = "Continue"
    $said = @(& $jobRunner @words 2>&1 | ForEach-Object { "$_" })
    return [pscustomobject]@{ Exit = $LASTEXITCODE; Said = $said }
}

# Checks what runner compare said of two whole batches against their own
# runs.txt, counted again seed by seed: its seeds, each batch's won, and the
# seeds only each won, with the verdict those give, as "Judging One Card or
# One Find" in docs/BALANCE.md says. Puts the seeds only each won in the
# row, adds what's wrong to the problems, and gives back the verdict:
# failed, where compare refused them or said other than the runs, void,
# where a batch has a stopped run, or else compare's
function Test-Comparison($said, $exit, $first, $second, $name, $row,
    $problems)
{
    $pattern = "^seeds (\d+) won (\d+) (\d+) only first (\d+) " +
        "only second (\d+) verdict (.+)$"
    $found = [regex]::Match(($said -join " "), $pattern)
    if ($exit -ne 0 -or -not $found.Success)
    {
        $problems.Add("${name}: runner compare refused it: $said")
        return "failed"
    }
    $row.OnlyFirst = [int]$found.Groups[4].Value
    $row.OnlySecond = [int]$found.Groups[5].Value
    $only = [System.Collections.Generic.HashSet[int]]::new(
        [int[]]$first.WonSeeds)
    $only.ExceptWith([int[]]$second.WonSeeds)
    $a = $only.Count
    $only = [System.Collections.Generic.HashSet[int]]::new(
        [int[]]$second.WonSeeds)
    $only.ExceptWith([int[]]$first.WonSeeds)
    $b = $only.Count
    $means = ($b - $a) * ($b - $a) -ge 4 * ($a + $b)
    $verdict = "same"
    if ($Seeds -lt $fewestJudged) { $verdict = "too few" }
    elseif ($means -and $b -gt $a) { $verdict = "better" }
    elseif ($means -and $a -gt $b) { $verdict = "worse" }
    $counted = ("seeds $Seeds won $($first.Won) $($second.Won) only " +
        "first $a only second $b verdict $verdict")
    if ($found.Value -cne $counted)
    {
        $problems.Add("${name}: runner compare said '$($found.Value)', " +
            "but the two runs.txt say '$counted'")
        return "failed"
    }
    if ($first.Stopped.Count + $second.Stopped.Count -gt 0)
    {
        return "void"
    }
    return $verdict
}

# Judges two batches with runner compare, keeping what it said in the
# judgments folder, and checks it against the batches' own runs. Gives back
# the row's numbers and its verdict: missing, where a batch isn't there,
# failed, where one isn't whole, or else as Test-Comparison gives it
function Get-Judgment($first, $second, $name, $problems)
{
    $row = [pscustomobject]@{ First = $first.Won; Second = $second.Won
        OnlyFirst = ""; OnlySecond = ""; Verdict = "missing" }
    if (-not $first.There -or -not $second.There) { return $row }
    $row.Verdict = "failed"
    if (-not $first.Whole -or -not $second.Whole) { return $row }
    $folder = Join-Path $Out "judgments"
    New-Item -ItemType Directory -Force $folder | Out-Null
    $ran = Invoke-JobRunner @("compare", (Join-Path $batches $first.Name),
        (Join-Path $batches $second.Name))
    [IO.File]::WriteAllLines("$folder\$name.txt", [string[]]$ran.Said)
    $row.Verdict = Test-Comparison $ran.Said $ran.Exit $first $second `
        $name $row $problems
    return $row
}

# What the table says of a card the bot can't be judged by, from its whole
# take batch: never drawn, or passed at least as often as it's played
function Get-CardNote($take, $id)
{
    if (-not $take.Whole) { return "" }
    $card = Find-Line $take.Lines ("^card $id offered \d+ taken \d+ " +
        "drawn (\d+) played (\d+) passed (\d+) ")
    if ([int]$card.Groups[1].Value -eq 0) { return "never drawn" }
    if ([int]$card.Groups[3].Value -ge [int]$card.Groups[2].Value)
    {
        return "bot holds it"
    }
    return ""
}

# How many of these rows have each verdict that isn't a judgment, such as
# "void 1, too few 2", with how many more were left out, or "none"
function Get-Unjudged($rows, $leftOut)
{
    $words = @()
    foreach ($verdict in "void", "too few", "failed", "missing")
    {
        $count = @($rows | Where-Object { $_.Row.Verdict -eq $verdict }).Count
        if ($count -gt 0) { $words += "$verdict $count" }
    }
    if ($leftOut -gt 0) { $words += "left out by -Only $leftOut" }
    if ($words.Count -eq 0) { return "none" }
    return $words -join ", "
}

# The lines the table opens with: what the checks found, the base batch's
# wins, losses and targets, and the totals for each target
function Get-Totals($list, $seen, $rows, $problems, $cardCount, $findCount)
{
    $text = [System.Collections.Generic.List[string]]::new()
    $text.Add("Wickdown's long job, $Seeds seeds a batch, in $Out")
    $text.Add("")
    if ($Only.Count -gt 0)
    {
        $text.Add("It played and checked $($list.Count) batches, as -Only " +
            "named them: $(($list | ForEach-Object Name) -join ", ").")
    }
    if ($problems.Count -eq 0)
    {
        $text.Add("Every check passed: all $($list.Count) batches " +
            "finished, no run stuck, endless or crashed, and the counts " +
            "add up, each counted again from the runs.")
    }
    else
    {
        $text.Add("The checks found $($problems.Count) problem(s):")
        foreach ($problem in $problems) { $text.Add("  $problem") }
    }
    $text.Add("")
    $base = $seen["base"]
    if ($base -and $base.Whole)
    {
        $deep = 0
        foreach ($level in 9..13) { $deep += $base.LostOn[$level] }
        $targets = ($base.Lines -match "^target ") -join ", "
        $line = ("The base batch won {0} of {1}, {2:N1}%, and of its {3} " +
            "lost, {4} were on levels 9 to 13.") -f $base.Won, $Seeds,
            (100.0 * $base.Won / $Seeds), $base.Lost, $deep
        $text.Add($line)
        $text.Add("Its targets: $targets.")
    }
    elseif ($base)
    {
        $text.Add("The base batch isn't whole, so its targets aren't known.")
    }
    $cards = @($rows | Where-Object { $_.Kind -ne "find" })
    $worse = @($cards | Where-Object { $_.Row.Verdict -eq "worse" })
    $real = @($worse | Where-Object { $_.Note -eq "" })
    $names = ($real | ForEach-Object { $_.What.Substring(5) }) -join ", "
    if ($real.Count -eq 0) { $names = "none" }
    $text.Add("Cards judged worse when taken: $($worse.Count), of which " +
        "the bot plays $($real.Count) when it can: $names")
    $open = @($cards | Where-Object {
        $_.Row.Verdict -notin "better", "same", "worse" }).Count +
        $cardCount - $cards.Count
    $text.Add("Cards not judged: $open of $cardCount, " +
        (Get-Unjudged $cards ($cardCount - $cards.Count)))
    $yes = "yes"
    if ($real.Count -gt 0) { $yes = "no" }
    elseif ($open -gt 0)
    {
        $yes = "not settled, with $open card(s) not judged"
    }
    $text.Add("No card is better left untaken: $yes")
    $finds = @($rows | Where-Object { $_.Kind -eq "find" })
    foreach ($verdict in "better", "same", "worse")
    {
        $count = @($finds | Where-Object { $_.Row.Verdict -eq $verdict }).Count
        $text.Add("Finds judged $verdict to start with: $count")
    }
    $open = @($finds | Where-Object {
        $_.Row.Verdict -notin "better", "same", "worse" }).Count +
        $findCount - $finds.Count
    $text.Add("Finds not judged: $open of $findCount, " +
        (Get-Unjudged $finds ($findCount - $finds.Count)))
    return , $text
}

# Checks every batch, judges each card and find whose batches the job
# plays, and prints the table, giving back how many problems it found
function Show-Results($list)
{
    $problems = [System.Collections.Generic.List[string]]::new()
    $deck = @((Read-Json "$jobFolder\data\tuning.json").startingDeck)
    $seen = @{}
    foreach ($batch in $list)
    {
        $it = Test-Slot $batch (Join-Path $batches $batch.Name) $true `
            $problems
        if ($it.Whole) { Test-Numbers $it $deck $problems }
        if ($it.Stopped.Count -gt 0)
        {
            $first = ($it.Stopped | Select-Object -First 5) -join ", "
            $problems.Add("$($it.Name): $($it.Stopped.Count) run(s) " +
                "stopped: $first")
        }
        $seen[$batch.Name] = $it
    }
    $rows = @()
    $cards = @(Read-Json "$jobFolder\data\cards.json" |
        Where-Object { $_.rarity -in $offered })
    foreach ($card in $cards)
    {
        $never = $seen["never-$($card.id)"]
        $take = $seen["take-$($card.id)"]
        if ($null -eq $never -or $null -eq $take) { continue }
        $rows += [pscustomobject]@{ What = "card $($card.id)"
            Kind = $card.rarity; Note = Get-CardNote $take $card.id
            Row = Get-Judgment $never $take "card-$($card.id)" $problems }
    }
    $finds = @(Read-Json "$jobFolder\data\finds.json")
    foreach ($find in $finds)
    {
        $with = $seen["find-$($find.id)"]
        if ($null -eq $seen["base"] -or $null -eq $with) { continue }
        $row = Get-Judgment $seen["base"] $with "find-$($find.id)" $problems
        $rows += [pscustomobject]@{ What = "find $($find.id)"; Kind = "find"
            Note = ""; Row = $row }
    }
    $text = Get-Totals $list $seen $rows $problems $cards.Count $finds.Count
    $text.Add("")
    $text.Add("First is never taking the card, or the data as it is; " +
        "second is taking it")
    $text.Add("whenever it's offered, or starting with the find.")
    $text.Add("")
    $format = "{0,-26} {1,-8} {2,6} {3,6} {4,6} {5,6}  {6,-8} {7}"
    $text.Add(($format -f "Judged", "Kind", "Won", "Won", "Only", "Only",
        "Verdict", "Note"))
    $text.Add(($format -f "", "", "first", "second", "first", "second",
        "", ""))
    foreach ($row in $rows)
    {
        $text.Add(($format -f $row.What, $row.Kind, $row.Row.First,
            $row.Row.Second, $row.Row.OnlyFirst, $row.Row.OnlySecond,
            $row.Row.Verdict, $row.Note))
    }
    [IO.File]::WriteAllLines((Join-Path $Out "results.txt"), $text)
    $text | ForEach-Object { Write-Host $_ }
    return $problems.Count
}
