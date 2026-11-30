# The long job's own tests, from Part 5's review. CTest runs them in the
# Windows presets, with this build's runner, as
#
#     powershell -ExecutionPolicy Bypass -File tests/LongJobTests.ps1
#         -Runner <runner.exe> -Work <a folder of their own>
#
# They play seven of tools/longjob.ps1's batches, over three seeds, into a
# job of their own in the work folder, and then plant what the review found
# the job let past, each of which it must catch and name: a finished batch
# under another's name, a batch's done.txt gone, a batch that isn't there, a
# changed runner or find's data, a runner still going from a stopped job,
# which it must stop, though not a runner of another folder, and must wait
# for, losses moved between levels, a target turned, a never batch that took its
# card, and a comparison whose two counts of seeds only one batch won were
# both raised. A trial too short to judge anything must settle no target.

param(
    [Parameter(Mandatory)][string]$Runner,
    [Parameter(Mandatory)][string]$Work
)

$ErrorActionPreference = "Stop"
$env:SDL_VIDEO_DRIVER = "offscreen"
$env:SDL_AUDIO_DRIVER = "dummy"
$tools = Join-Path (Split-Path -Parent $PSScriptRoot) "tools"
$script = Join-Path $tools "longjob.ps1"
$Work = [IO.Path]::GetFullPath($Work)
$out = Join-Path $Work "job"
$batches = Join-Path $out "batches"
$jobRunner = Join-Path $out "job\runner.exe"
$cards = "heavy_hammer", "thrown_rock"
$finds = "chalk_bag", "seep_flask"
$only = @("base") + @($cards | ForEach-Object { "never-$_", "take-$_" }) +
    @($finds | ForEach-Object { "find-$_" })
$failures = [System.Collections.Generic.List[string]]::new()

# Notes a failure, in these words, unless what was checked holds
function Assert-Holds($holds, $what)
{
    if (-not $holds) { $failures.Add($what) }
}

# The text of a file, or nothing if it isn't there
function Get-Text($path)
{
    if (-not (Test-Path -LiteralPath $path)) { return "" }
    return [IO.File]::ReadAllText($path)
}

# Runs the job, from the work folder, into the folder at, with the test's
# seeds, workers, runner and batches, and these words besides, and gives
# back the code it exited with and everything it said
function Invoke-Job($at, [string[]]$more)
{
    $words = @("-NoProfile", "-ExecutionPolicy", "Bypass", "-File",
        $script, "-Seeds", "3", "-Workers", "2", "-Out", $at,
        "-Runner", $Runner, "-Only", ($only -join ",")) + $more
    $ErrorActionPreference = "Continue"
    Push-Location $Work
    try
    {
        $said = @(& powershell.exe @words 2>&1 | ForEach-Object { "$_" })
        return [pscustomobject]@{ Exit = $LASTEXITCODE
            Said = ($said -join "`n") }
    }
    finally
    {
        Pop-Location
    }
}

# Moves a batch's folder to another name in the batches folder
function Move-Batch($from, $to)
{
    Move-Item (Join-Path $batches $from) (Join-Path $batches $to)
}

# Exchanges two batches' folders, as two names written the wrong way round
function Switch-Batches($first, $second)
{
    Move-Batch $first "$first.swap"
    Move-Batch $second $first
    Move-Batch "$first.swap" $second
}

# Starts a runner, as the job starts one, playing a batch far longer than
# the tests last into this folder, with the job's data, and gives back the
# console that started it, once the runner has begun its first run
function Start-Worker($program, $folder)
{
    New-Item -ItemType Directory -Force $folder | Out-Null
    $info = New-Object System.Diagnostics.ProcessStartInfo
    $info.FileName = $env:ComSpec
    $info.Arguments = "/d /s /c `"`"$program`" batch 1000000 1 " +
        "`"$folder`" --data `"$out\job\data`" > `"$folder\play.log`" 2>&1`""
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    $console = [System.Diagnostics.Process]::Start($info)
    $until = (Get-Date).AddSeconds(30)
    while (-not (Test-Path "$folder\playing.txt") -and
        (Get-Date) -lt $until)
    {
        Start-Sleep -Milliseconds 100
    }
    return $console
}

# Stops every runner the tests started that's still going, and the
# consoles that started them: those whose program is in the work folder
function Stop-TestRunners
{
    $mine = @(Get-CimInstance Win32_Process -Filter `
        "Name = 'runner.exe' OR Name = 'cmd.exe'" | Where-Object {
            ("$($_.ExecutablePath)").StartsWith("$Work\") -or
            ("$($_.CommandLine)").Contains("$Work\") })
    foreach ($process in $mine)
    {
        Stop-Process -Id $process.ProcessId -Force -ErrorAction Ignore
    }
}

# The comparison's own checks, with what runner compare said made by hand:
# its two counts of seeds only one batch won must be the two runs.txt's,
# counted again seed by seed, and its verdict theirs
function Test-Comparisons
{
    . (Join-Path $tools "longjob-checks.ps1")
    . (Join-Path $tools "longjob-results.ps1")
    $Seeds = 1000
    $never = [pscustomobject]@{ Name = "never-x"; Won = 3
        WonSeeds = [int[]](1, 2, 3); Stopped = @() }
    $take = [pscustomobject]@{ Name = "take-x"; Won = 2
        WonSeeds = [int[]](2, 3); Stopped = @() }
    $cases = @(
        @("only first 1", "only second 0", "same", 0),
        @("only first 6", "only second 5", "failed", 1),
        @("only first 1", "only second 0", "worse", 1))
    foreach ($case in $cases)
    {
        $said = "seeds 1000", "won 3 2", $case[0], $case[1],
            "verdict same"
        if ($case[2] -eq "worse") { $said[4] = "verdict worse" }
        $row = [pscustomobject]@{ OnlyFirst = ""; OnlySecond = "" }
        $problems = [System.Collections.Generic.List[string]]::new()
        $verdict = Test-Comparison $said 0 $never $take "card-x" $row `
            $problems
        $want = $(if ($case[3] -eq 0) { "same" } else { "failed" })
        Assert-Holds ($verdict -eq $want -and
            $problems.Count -eq $case[3] -and
            ($case[3] -eq 0 -or $problems[0] -match "^card-x: ")) `
            ("runner compare saying '$($said -join ", ")' of runs whose " +
            "only first is 1 and only second 0 should be judged $want, " +
            "with $($case[3]) problem(s), but was judged ${verdict}: " +
            ($problems -join "; "))
    }
    $said = "seeds 1000", "won 3 3", "only first 0", "only second 0",
        "verdict same"
    $problems = [System.Collections.Generic.List[string]]::new()
    $verdict = Test-Comparison $said 0 $never $never "card-x" $row $problems
    Assert-Holds ($verdict -eq "same" -and $problems.Count -eq 0) `
        ("Two batches that won the same seeds should be judged same, but " +
        "were judged ${verdict}: $($problems -join "; ")")
    $take.Stopped = @("7 endless")
    $said = "seeds 1000", "won 3 2", "only first 1", "only second 0",
        "verdict same"
    $row = [pscustomobject]@{ OnlyFirst = ""; OnlySecond = "" }
    $problems = [System.Collections.Generic.List[string]]::new()
    $verdict = Test-Comparison $said 0 $never $take "card-x" $row $problems
    Assert-Holds ($verdict -eq "void" -and $problems.Count -eq 0) `
        ("A pair with a stopped run should be judged void, but was " +
        "judged ${verdict}: $($problems -join "; ")")
}

try
{
    Test-Comparisons
}
catch
{
    $failures.Add("The comparison's checks couldn't be tried: $_")
}

if (Test-Path $Work) { Remove-Item -Recurse -Force $Work }
New-Item -ItemType Directory $Work | Out-Null
try
{
    # A trial: every batch played and checked, and too few seeds to judge
    $ran = Invoke-Job $out @()
    $results = Get-Text "$out\results.txt"
    Assert-Holds ($ran.Exit -eq 0 -and
        $results -match "Every check passed") `
        ("A trial of seven batches should pass every check, but the job " +
        "exited with $($ran.Exit), saying:`n$($ran.Said)")
    Assert-Holds ($results -match
        "No card is better left untaken: not settled") `
        ("A trial too short to judge any card should leave whether no " +
        "card is better left untaken not settled, but results.txt " +
        "says:`n$results")
    if ($failures.Count -gt 0 -or -not (Test-Path "$batches\base"))
    {
        throw "the first trial failed, so nothing more was tried"
    }

    # Run again, it finds every batch finished, and plays none again
    $ran = Invoke-Job $out @()
    Assert-Holds ($ran.Exit -eq 0 -and
        $ran.Said -match "7 of 7 batches finished") `
        ("Run again, the job should find all seven batches finished, " +
        "but it exited with $($ran.Exit), saying:`n$($ran.Said)")

    # A loss moved to another level, the wins' target turned, a never batch
    # that took its card, and a find's batch failed, checked as they are
    # with -Check
    $never = "$batches\never-heavy_hammer\numbers.txt"
    $neverKept = Get-Text $never
    $taking = [regex]("(?m)^(card heavy_hammer offered \d+ taken )0 ")
    [IO.File]::WriteAllText($never, $taking.Replace($neverKept, '${1}1 ', 1))
    $numbers = "$batches\base\numbers.txt"
    $kept = Get-Text $numbers
    $lines = [IO.File]::ReadAllLines($numbers)
    $at = 0
    while ($lines[$at] -notmatch "^lost on \d+ [1-9]\d*$") { $at += 1 }
    $level = [int]$lines[$at].Split(" ")[2]
    $to = $(if ($level -eq 1) { $at + 1 } else { $at - 1 })
    foreach ($place in @(@($at, -1), @($to, 1)))
    {
        $word = $lines[$place[0]].Split(" ")
        $word[3] = [string]([int]$word[3] + $place[1])
        $lines[$place[0]] = $word -join " "
    }
    $wins = [array]::IndexOf($lines, "target wins no")
    if ($wins -ge 0) { $lines[$wins] = "target wins yes" }
    else { $lines[[array]::IndexOf($lines, "target wins yes")] = `
        "target wins no" }
    [IO.File]::WriteAllLines($numbers, $lines)
    Move-Batch "find-seep_flask" "find-seep_flask.failed"
    $ran = Invoke-Job $out @("-Check")
    $results = Get-Text "$out\results.txt"
    $moved = $lines[$to].Split(" ")[2]
    Assert-Holds ($ran.Exit -eq 1 -and
        $results -match "base: its lost on $moved " -and
        $results -match "base: its target wins") `
        ("A loss moved between levels and a turned target should be " +
        "named, but the job exited with $($ran.Exit), and results.txt " +
        "says:`n$results`n$($ran.Said)")
    Assert-Holds ($results -match "find-seep_flask isn't there" -and
        $results -match "find seep_flask +find .* missing") `
        ("A find's batch that isn't there should be named, and judged " +
        "missing, but results.txt says:`n$results")
    Assert-Holds ($results -match
        "never-heavy_hammer: it took heavy_hammer, which it never takes") `
        ("A never batch that took its card should be named, but " +
        "results.txt says:`n$results")
    [IO.File]::WriteAllText($never, $neverKept)
    [IO.File]::WriteAllText($numbers, $kept)
    Move-Batch "find-seep_flask.failed" "find-seep_flask"

    # The base batch failed, which every find's judgment needs
    Move-Batch "base" "base.failed"
    $ran = Invoke-Job $out @("-Check")
    $results = Get-Text "$out\results.txt"
    Assert-Holds ($ran.Exit -eq 1 -and
        $results -match "base isn't there" -and
        $results -match "find chalk_bag +find .* missing") `
        ("A base batch that isn't there should be named, and every " +
        "find judged missing, but the job exited with $($ran.Exit), and " +
        "results.txt says:`n$results`n$($ran.Said)")
    Move-Batch "base.failed" "base"

    # A runner that isn't the job's, or a find's data starting with
    # another find, and the job refuses to go on, playing nothing
    $progress = Get-Text "$out\progress.txt"
    $length = (Get-Item $jobRunner).Length
    $file = [IO.File]::Open($jobRunner, "Append")
    $file.WriteByte(0)
    $file.Close()
    $ran = Invoke-Job $out @()
    Assert-Holds ($ran.Exit -eq 1 -and $ran.Said -match "runner\.exe" -and
        (Get-Text "$out\progress.txt") -eq $progress) `
        ("A job whose runner was changed should refuse to go on, but it " +
        "exited with $($ran.Exit), saying:`n$($ran.Said)")
    $file = [IO.File]::Open($jobRunner, "Open", "ReadWrite")
    $file.SetLength($length)
    $file.Close()
    $tuning = "$out\job\finds\chalk_bag\tuning.json"
    $kept = Get-Text $tuning
    [IO.File]::WriteAllText($tuning,
        $kept.Replace('"chalk_bag"', '"seep_flask"'))
    $ran = Invoke-Job $out @()
    Assert-Holds ($ran.Exit -eq 1 -and
        $ran.Said -match "finds\\chalk_bag" -and
        (Get-Text "$out\progress.txt") -eq $progress) `
        ("A job whose find's data starts with another find should refuse " +
        "to go on, but it exited with $($ran.Exit), saying:`n$($ran.Said)")
    [IO.File]::WriteAllText($tuning, $kept)

    # Two cards' take batches exchanged, two finds' batches exchanged, and
    # a batch's done.txt gone: each is set aside and played again
    Switch-Batches "take-heavy_hammer" "take-thrown_rock"
    Switch-Batches "find-chalk_bag" "find-seep_flask"
    Remove-Item "$batches\never-heavy_hammer\done.txt"
    $ran = Invoke-Job $out @()
    $results = Get-Text "$out\results.txt"
    $set = @(Get-ChildItem "$out\quarantine" -Directory -ErrorAction Ignore |
        ForEach-Object { $_.Name } | Sort-Object) -join ", "
    $want = "find-chalk_bag, find-seep_flask, never-heavy_hammer, " +
        "take-heavy_hammer, take-thrown_rock"
    Assert-Holds ($ran.Exit -eq 0 -and $set -eq $want -and
        $results -match "Every check passed") `
        ("Batches under the wrong names, or without done.txt, should be " +
        "set aside and played again, but the job exited with " +
        "$($ran.Exit), setting aside '$set', and saying:`n$($ran.Said)")
    $summary = Get-Text "$batches\take-heavy_hammer\summary.txt"
    $counted = Get-Text "$batches\find-chalk_bag\numbers.txt"
    Assert-Holds ($summary -match "(?m)^take heavy_hammer$" -and
        $counted -match "(?m)^find chalk_bag( \S+ \d+){3} runs 3 " -and
        (Test-Path "$batches\never-heavy_hammer\done.txt")) `
        ("The batches played again should be the ones their names say, " +
        "but take-heavy_hammer's summary is:`n$summary")

    # A runner still going from a job that was stopped, writing into a
    # batch's folder, which a job started with a relative -Out must stop,
    # and wait for, before it plays the batch again, and a copy of the
    # runner in another folder whose path ends as the job's would, were the
    # relative -Out left as it is, which the job mustn't stop
    Move-Batch "base" "base.playing"
    $worker = Start-Worker $jobRunner (Join-Path $batches "base.playing")
    $other = Join-Path $Work "other\job\job\runner.exe"
    New-Item -ItemType Directory (Split-Path -Parent $other) | Out-Null
    Copy-Item $jobRunner $other
    $decoy = Start-Worker $other (Join-Path $Work "other\batch")
    $ran = Invoke-Job "job" @()
    $left = @(Get-Process runner -ErrorAction Ignore |
        Where-Object { $_.Path -eq $jobRunner })
    Assert-Holds ($ran.Exit -eq 0 -and $left.Count -eq 0 -and
        $worker.HasExited -and (Test-Path "$batches\base\done.txt")) `
        ("A job started with a relative -Out should stop the runner left " +
        "going, and play its batch again, but it exited with " +
        "$($ran.Exit), leaving $($left.Count) runner(s) going, and " +
        "saying:`n$($ran.Said)")
    Assert-Holds (-not $decoy.HasExited) `
        ("A job started with a relative -Out should stop only its own " +
        "runners, but it stopped one in $other")
}
catch
{
    $failures.Add("The tests stopped: $_")
}
finally
{
    Stop-TestRunners
}

if ($failures.Count -gt 0)
{
    Write-Host "The long job's tests found $($failures.Count) problem(s):"
    foreach ($failure in $failures) { Write-Host "  $failure" }
    exit 1
}
Write-Host ("The long job's tests passed: a trial of seven batches over " +
    "three seeds settles no target, and the job names a batch moved, " +
    "missing or unfinished, a changed runner or data, a loss moved, a " +
    "target turned and a comparison's raised counts, sets aside what " +
    "isn't what its name says, and stops a runner left going")
exit 0
