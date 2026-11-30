# Wickstand's long job: the bot's batches decision 33 and the design's aims
# judge the game by, each over 1,000 seeds, played by the batch tool on all
# but two of this computer's processors at low priority, with no window and
# no sound, and checked before any number is believed, as docs/LONGJOB.md
# says. longjob.cmd, beside it, runs it.
#
# It writes into C:\Temp\wickstand-longjob, or the folder -Out names, and
# takes -Seeds, for a trial with fewer, -Part, how many seeds each part of a
# batch plays, and -Workers, how many parts play at once, 0 for all but two
# of the processors. Run again, it checks every part already finished and
# carries on from the first part not finished, and once every batch is, it
# checks them all and prints the table.
#
# With -Check, it only checks the job in -Out, taking its seeds and part's
# size from job.txt, writing nothing and running nothing, and exits with 0
# when every check passed and 1 otherwise. With -Expect <file> as well, it
# exits with 0 only when the problems it finds are exactly the lines of
# that file, as the checks of tests/longjob's planted faults need. The
# checks themselves are in longjob-checks.ps1, beside it.

param(
    [int]$Seeds = 1000,
    [int]$Part = 100,
    [string]$Out = "C:\Temp\wickstand-longjob",
    [int]$Workers = 0,
    [switch]$Check,
    [string]$Expect = ""
)

$ErrorActionPreference = "Stop"
$project = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot "longjob-checks.ps1")

# The folder in full, so that a relative one is taken from where the job
# is run, and every path made from it is named the same way
$Out = [IO.Path]::GetFullPath(
    $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath(
        $Out))
$jobFolder = Join-Path $Out "job"
$batches = Join-Path $Out "batches"
$tool = Join-Path $jobFolder "batch.exe"

# One line, said on the console and added to the progress file.
function Add-ProgressLine($text) {
    $line = "{0:yyyy-MM-dd HH:mm:ss}  {1}" -f (Get-Date), $text
    Write-Host $line
    [IO.File]::AppendAllText((Join-Path $Out "progress.txt"), "$line`r`n")
}

# The job's own copy of the batch tool, and job.txt, with the seeds, the
# part's size, the copy's hash, and its version and upgrades' names as the
# copy itself says them, made whole or not at all.
function New-JobCopy {
    $built = Join-Path $project "out\build\windows-release\batch.exe"
    if (-not (Test-Path $built)) {
        throw "There's no Release batch tool in ${built}: run check.cmd"
    }
    $making = "$jobFolder.making"
    if (Test-Path $making) { Remove-Item -Recurse -Force $making }
    New-Item -ItemType Directory $making | Out-Null
    Copy-Item $built "$making\batch.exe"
    $about = @(& "$making\batch.exe" --about | ForEach-Object { "$_".Trim() })
    if ($LASTEXITCODE -ne 0 -or $about.Count -ne 2 -or
        $about[0] -notmatch "^version \S+$" -or
        $about[1] -notmatch "^upgrades [a-z_]+( [a-z_]+)*$") {
        throw ("The batch tool in $built can't say its version and " +
            "upgrades with --about: run check.cmd to build it again")
    }
    $hash = Get-ToolHash "$making\batch.exe"
    $lines = "seeds $Seeds part $Part", "tool $hash", $about[0],
        "made $(Get-Date -Format s)", $about[1]
    [IO.File]::WriteAllLines("$making\job.txt", [string[]]$lines)
    Move-Item $making $jobFolder
}

# Starts the batch tool on a part, with no window, its console into a log,
# having first written part.txt, which binds the part to the job's tool and
# the words it's given, and gives back its process.
function Start-Part($slice) {
    $folder = "$($slice.Folder).playing"
    New-Item -ItemType Directory -Force $folder | Out-Null
    $words = Get-PartWords $slice
    [IO.File]::WriteAllLines((Join-Path $folder "part.txt"),
        [string[]]@("tool $($job.Tool)", "words $($words -join ' ')"))
    $quoted = ($words + "--out", $folder |
        ForEach-Object { "`"$_`"" }) -join " "
    $info = New-Object System.Diagnostics.ProcessStartInfo
    $info.FileName = $env:ComSpec
    $log = Join-Path $folder "console.txt"
    $info.Arguments = "/d /s /c `"`"$tool`" $quoted > `"$log`" 2>&1`""
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    return [System.Diagnostics.Process]::Start($info)
}

# Plays every part not finished, as many at once as there are workers, a
# part finished only once it has passed its checks and its folder loses
# .playing from its name, and a batch once all its parts are.
function Invoke-Parts($list) {
    $waiting = [System.Collections.Queue]::new()
    $left = @{}
    foreach ($batch in $list) {
        $left[$batch.Name] = 0
        foreach ($slice in Get-Parts $batch) {
            if (-not (Test-Path $slice.Folder)) {
                $waiting.Enqueue($slice)
                $left[$batch.Name] += 1
            }
        }
    }
    $done = @($list | Where-Object { $left[$_.Name] -eq 0 }).Count
    $parts = $waiting.Count
    Add-ProgressLine ("$done of $($list.Count) batches finished; playing " +
        "$parts parts, $Workers at once, $Part seeds a part")
    $running = @()
    while ($waiting.Count -gt 0 -or $running.Count -gt 0) {
        while ($waiting.Count -gt 0 -and $running.Count -lt $Workers) {
            $slice = $waiting.Dequeue()
            $running += [pscustomobject]@{ Part = $slice
                Process = Start-Part $slice }
        }
        Start-Sleep -Milliseconds 500
        $still = @()
        foreach ($slot in $running) {
            if (-not $slot.Process.HasExited) { $still += $slot; continue }
            $slice = $slot.Part
            $exit = $slot.Process.ExitCode
            $folder = "$($slice.Folder).playing"
            $name = $slice.Batch.Name
            # The tool exits with 2 when a run was still going or crashed,
            # but goes on, and closes the summary only once all are played
            $wrong = @()
            if ($exit -eq 0 -or $exit -eq 2) {
                $wrong = @((Read-Part $slice $folder).Problems)
            }
            if (($exit -eq 0 -or $exit -eq 2) -and $wrong.Count -eq 0) {
                Move-Item $folder $slice.Folder
                $left[$name] -= 1
            } else {
                Move-Item $folder "$($slice.Folder).failed"
                $said = "$($slice.Name) FAILED, exiting with $exit"
                Add-ProgressLine $(if ($wrong.Count -eq 0) {
                    "$said; see its console.txt" } else {
                    "$said, and its checks found:" })
                foreach ($problem in $wrong) {
                    Add-ProgressLine "$($slice.Name): $problem"
                }
                $left[$name] = -1
            }
            if ($left[$name] -eq 0) {
                $done += 1
                $quiet = [Collections.Generic.List[string]]::new()
                $won = (Read-Batch $slice.Batch $quiet).Won
                Add-ProgressLine ("$done of $($list.Count) done: $name, " +
                    "won $won of $Seeds")
            }
        }
        $running = $still
    }
}

# Adds the aims, each upgrade's verdict and the table to a whole job's
# results, from its batches as read.
function Add-Table($list, $seen, $text) {
    $rows = @()
    $outside = @()
    foreach ($batch in $list) {
        $it = $seen[$batch.Name]
        $row = [pscustomobject]@{ Name = $batch.Name; Won = $it.Won
            Fell = $it.Fell; FellAt = Get-FellAt $it; Level = "{0:N1}" -f
            ($it.Levels / [Math]::Max(1, $it.Rows.Count)); Only = ""
            Other = ""; Verdict = ""; Aim = "" }
        if ($batch.Name -eq "base-random") {
            $met = 10 * $it.Won -ge 4 * $Seeds -and 10 * $it.Won -le 6 * $Seeds
            $row.Aim = "4 to 6 in 10: $(if ($met) { 'yes' } else { 'no' })"
        }
        if ($batch.Name -like "take-*") {
            $never = $seen["never-" + $batch.Name.Substring(5)]
            $row.Only, $row.Other, $row.Verdict = Get-Judgment $it $never
            $met = 10 * $it.Won -ge 3 * $Seeds -and 10 * $it.Won -le 8 * $Seeds
            if (-not $met) { $outside += $batch.Name.Substring(5) }
            $row.Aim = "3 to 8 in 10: $(if ($met) { 'yes' } else { 'no' })"
        }
        $rows += $row
    }
    $random = $seen["base-random"]
    $line = ("Taking the cards at random, the bot won {0} of {1}, " +
        "{2:N1}%: the aim, 4 to 6 in 10, is met: {3}.") -f $random.Won,
        $Seeds, (100.0 * $random.Won / $Seeds), $rows[0].Aim.Split(" ")[-1]
    $text.Add($line)
    $names = $(if ($outside.Count) { $outside -join ", " } else { "none" })
    $text.Add("Upgrades outside 3 to 8 in 10 when always taken: " +
        "$($outside.Count), $names")
    $counts = foreach ($verdict in "better", "same", "worse", "too few") {
        "$verdict " + @($rows | Where-Object { $_.Verdict -eq $verdict }).Count
    }
    $text.Add("Each upgrade always taken, judged against never taken: " +
        ($counts -join ", "))
    $text.Add("")
    $text.Add("Only take is the seeds a take batch won and its never " +
        "batch didn't, and only")
    $text.Add("never the other way; random cards but in base-rules.")
    $text.Add("")
    $format = "{0,-22} {1,5} {2,5} {3,7} {4,5}  {5,5} {6,5}  {7,-8} {8}"
    $text.Add(($format -f "Batch", "Won", "Fell", "Fell at", "Level",
        "Only", "Only", "Verdict", "Aim"))
    $text.Add(($format -f "", "", "", "on avg", "avg", "take", "never",
        "", ""))
    foreach ($row in $rows) {
        $text.Add(($format -f $row.Name, $row.Won, $row.Fell, $row.FellAt,
            $row.Level, $row.Only, $row.Other, $row.Verdict, $row.Aim))
    }
    if (@($rows | Where-Object { $_.FellAt.EndsWith("*") }).Count -gt 0) {
        $text.Add("")
        $text.Add("* From the runs' whole seconds, since that batch's " +
            "summaries give no steps.")
    }
}

# Checks every batch and prints what the checks found, and when they found
# nothing wrong, the aims, the verdicts and the table, writing them into
# results.txt too when told to, and gives back what Test-Job found.
function Show-Results($list, $write) {
    $checked = Test-Job $list
    $problems = $checked.Problems
    $text = [System.Collections.Generic.List[string]]::new()
    $by = $(if ($checked.Versions.Count -gt 0) {
        ", by version $($checked.Versions -join ', ')" })
    $text.Add("Wickstand's long job, $Seeds seeds a batch, in $Out$by")
    $text.Add("")
    if ($problems.Count -eq 0) {
        $text.Add("Every check passed: all $($list.Count) batches " +
            "finished, no run still going or crashed, and the counts add up.")
        $text.Add("")
        Add-Table $list $checked.Seen $text
    } else {
        $text.Add("The checks found $($problems.Count) problem(s), so no " +
            "aim is measured and no upgrade judged:")
        foreach ($problem in $problems) { $text.Add("  $problem") }
    }
    if ($write) {
        [IO.File]::WriteAllLines((Join-Path $Out "results.txt"), $text)
    }
    $text | ForEach-Object { Write-Host $_ }
    return $checked
}

# Says whether the problems found are exactly the lines of a file, as the
# checks of planted faults need, saying what differs when they aren't.
function Test-Expected($problems, $path) {
    $found = [string[]]@($problems)
    $wanted = [string[]]@([IO.File]::ReadAllLines($path) |
        Where-Object { $_ -ne "" })
    [Array]::Sort($found, [StringComparer]::Ordinal)
    [Array]::Sort($wanted, [StringComparer]::Ordinal)
    if (($found -join "`n") -ceq ($wanted -join "`n")) {
        Write-Host ("The check found all $($wanted.Count) problems it " +
            "should, and no others")
        return $true
    }
    Write-Host "The check found:"
    $found | ForEach-Object { Write-Host "  $_" }
    Write-Host "but it should have found:"
    $wanted | ForEach-Object { Write-Host "  $_" }
    return $false
}

# The check alone, which reads the job in -Out and writes nothing
if ($Check) {
    foreach ($name in "Seeds", "Part", "Workers") {
        if ($PSBoundParameters.ContainsKey($name)) {
            Write-Host ("-Check takes the seeds and the part's size from " +
                "job.txt, so give it -Out alone, not -$name")
            exit 1
        }
    }
    try { $job = Read-Job $jobFolder }
    catch { Write-Host $_.Exception.Message; exit 1 }
    $Seeds = $job.Seeds
    $Part = $job.Part
    $checked = Show-Results (Get-Batches) $false
    if ($Expect) {
        $path = $ExecutionContext.SessionState.Path.
            GetUnresolvedProviderPathFromPSPath($Expect)
        exit $(if (Test-Expected $checked.Problems $path) { 0 } else { 1 })
    }
    exit $(if ($checked.Problems.Count -eq 0) { 0 } else { 1 })
}
if ($Expect) {
    Write-Host "-Expect is for -Check alone"
    exit 1
}
if ($Seeds -lt 1 -or $Part -lt 1 -or $Workers -lt 0) {
    Write-Host ("-Seeds and -Part must be 1 or more, and -Workers 0, for " +
        "all but two of the processors, or more")
    exit 1
}
$env:SDL_VIDEO_DRIVER = "offscreen"
$env:SDL_AUDIO_DRIVER = "dummy"
# Low priority, which every program it starts inherits
[System.Diagnostics.Process]::GetCurrentProcess().PriorityClass = "Idle"
if ($Workers -lt 1) {
    $Workers = [Math]::Max(1, [Environment]::ProcessorCount - 2)
}
$Part = [Math]::Min($Part, $Seeds)

New-Item -ItemType Directory -Force $batches | Out-Null
try {
    $lock = [IO.File]::Open((Join-Path $Out "running.lock"),
        "OpenOrCreate", "ReadWrite", "None")
} catch {
    Write-Host "The long job is running already, into $Out"
    exit 1
}
try {
    if (Test-Path $jobFolder) {
        # A batch tool of this job's still going after a stopped job
        Get-Process batch -ErrorAction SilentlyContinue |
            Where-Object { $_.Path -eq $tool } | Stop-Process -Force
    } else {
        New-JobCopy
    }
    # Each refusal says why and exits with 1, changing nothing more
    try { $job = Read-Job $jobFolder }
    catch { Write-Host $_.Exception.Message; exit 1 }
    if ($job.Seeds -ne $Seeds -or $job.Part -ne $Part) {
        Write-Host ("$Out holds a job of $($job.Seeds) seeds in parts of " +
            "$($job.Part), not $Seeds in parts of $Part")
        exit 1
    }
    if (-not (Test-Path $tool) -or (Get-ToolHash $tool) -cne $job.Tool) {
        Write-Host ("$Out's job\batch.exe isn't the tool its job.txt " +
            "names, by its hash, so no part can be played by it")
        exit 1
    }
    $list = Get-Batches
    # A finished part that fails its checks stops the job, changing nothing
    $wrong = @()
    foreach ($slice in $list | ForEach-Object { Get-Parts $_ }) {
        if (Test-Path $slice.Folder) {
            $wrong += @((Read-Part $slice $slice.Folder).Problems |
                ForEach-Object { "$($slice.Name): $_" })
        }
    }
    if ($wrong.Count -gt 0) {
        $wrong | ForEach-Object { Write-Host $_ }
        Write-Host ("$($wrong.Count) problem(s) with the parts already " +
            "finished, above, so the job stops and changes nothing more")
        exit 1
    }
    # A part not finished counts for nothing, and is played again whole
    @(Get-ChildItem $batches -Directory -Recurse) |
        Where-Object { $_.Name -match "\.(playing|failed)$" } |
        Remove-Item -Recurse -Force
    $started = Get-Date
    Invoke-Parts $list
    Add-ProgressLine ("Every batch played, in {0:N1} minutes; checking" -f
        ((Get-Date) - $started).TotalMinutes)
    $found = (Show-Results $list $true).Problems.Count
    Add-ProgressLine "Checked: $found problem(s), the table in results.txt"
    exit $(if ($found -eq 0) { 0 } else { 1 })
} finally {
    # A job stopped with Ctrl+C stops the batch tools it started too
    Get-Process batch -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -eq $tool } | Stop-Process -Force
    $lock.Close()
}
