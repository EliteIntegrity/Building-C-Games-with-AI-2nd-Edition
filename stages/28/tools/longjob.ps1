# Wickdown's long job: every batch docs/BALANCE.md judges the game by, each
# over 20,000 seeds, with runner numbers and runner compare for each, played
# on all but two of this computer's processors at low priority, with no
# window and no sound, and checked before any number is believed, as
# docs/LONGJOB.md says. Run it from the project folder:
#
#     powershell -ExecutionPolicy Bypass -File tools\longjob.ps1
#
# It writes into C:\Temp\wickdown-longjob, or the folder -Out names, and
# takes -Seeds, for a trial with fewer, -Workers, for how many batches play
# at once, -Runner, for another runner than the Release build's to copy at
# the first start, -Only, for a trial of the batches it names, and -Check,
# to check the batches there are, and print the table, playing nothing. Run
# again, it carries on from the first batch not finished, and once every
# batch is, it checks them all and prints the table. Its checks and its
# table are in longjob-checks.ps1 and longjob-results.ps1, beside it.

[CmdletBinding()]
param(
    [int]$Seeds = 20000,
    [string]$Out = "C:\Temp\wickdown-longjob",
    [int]$Workers = 0,
    [string]$Runner = "",
    [string[]]$Only = @(),
    [switch]$Check
)

$ErrorActionPreference = "Stop"
$project = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot "longjob-checks.ps1")
. (Join-Path $PSScriptRoot "longjob-results.ps1")
$env:SDL_VIDEO_DRIVER = "offscreen"
$env:SDL_AUDIO_DRIVER = "dummy"
# Low priority, which every program it starts inherits
[System.Diagnostics.Process]::GetCurrentProcess().PriorityClass = "Idle"
if ($Workers -lt 1)
{
    $Workers = [Math]::Max(1, [Environment]::ProcessorCount - 2)
}
if ($Runner -eq "")
{
    $Runner = Join-Path $project "out\build\windows-release\runner.exe"
}
# -Only a,b given to powershell -File is one word, a,b, so it's split here
$Only = @($Only | ForEach-Object { $_ -split "," } | Where-Object { $_ })
# A relative -Out made whole from the folder the job was started in, so the
# runner's path is whole too, as Windows gives a running program's
$Out = [IO.Path]::GetFullPath(
    $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath(
        $Out))
$jobFolder = Join-Path $Out "job"
$batches = Join-Path $Out "batches"
$jobRunner = Join-Path $jobFolder "runner.exe"
$offered = "common", "uncommon", "rare"

# One line, said on the console and added to the progress file
function Add-ProgressLine($text)
{
    $line = "{0:yyyy-MM-dd HH:mm:ss}  {1}" -f (Get-Date), $text
    Write-Host $line
    [IO.File]::AppendAllText((Join-Path $Out "progress.txt"), "$line`r`n")
}

# Starts a program with these words with no window, its output into a log,
# and gives back its process
function Start-Runner($program, $words, $log)
{
    $quoted = ($words | ForEach-Object { "`"$_`"" }) -join " "
    $info = New-Object System.Diagnostics.ProcessStartInfo
    $info.FileName = $env:ComSpec
    $info.Arguments = "/d /s /c `"`"$program`" $quoted > `"$log`" 2>&1`""
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    return [System.Diagnostics.Process]::Start($info)
}

# The project's commit, or unknown, outside a repository
function Get-Commit
{
    $ErrorActionPreference = "Continue"
    $commit = (& git -C $project rev-parse --short HEAD 2>$null)
    if ($LASTEXITCODE -ne 0 -or -not $commit) { return "unknown" }
    return $commit
}

# The job's own copy of the runner and the data, one copy of the data for
# each find, starting with it, job.txt, and the manifest, which pins every
# file's hash and each copy of the data's fingerprint, made whole or not at
# all
function New-JobCopy
{
    if (-not (Test-Path $Runner))
    {
        throw "There's no runner in ${Runner}: run .\check.ps1 first"
    }
    $making = "$jobFolder.making"
    if (Test-Path $making) { Remove-Item -Recurse -Force $making }
    New-Item -ItemType Directory $making | Out-Null
    Copy-Item $Runner "$making\runner.exe"
    Copy-Item -Recurse (Join-Path $project "data") "$making\data"
    $tuning = [IO.File]::ReadAllText("$making\data\tuning.json")
    if ($tuning -match "startingFinds")
    {
        throw "data/tuning.json gives startingFinds already"
    }
    $finds = Get-Content -Raw "$making\data\finds.json" | ConvertFrom-Json
    foreach ($find in $finds)
    {
        $copy = "$making\finds\$($find.id)"
        New-Item -ItemType Directory $copy | Out-Null
        Copy-Item "$making\data\*" $copy
        [IO.File]::WriteAllText("$copy\tuning.json",
            (Get-FindTuning $tuning $find.id))
    }

    # Each copy of the data's fingerprint, from the record of a run played
    # with it by the job's runner, so every batch is held to its own data
    $folders = @("data") + @($finds | ForEach-Object { "finds\$($_.id)" })
    New-Item -ItemType Directory "$making\probe" | Out-Null
    $playing = @()
    foreach ($data in $folders)
    {
        $probe = "$making\probe\$($data -replace "\\", "-")"
        $playing += Start-Runner "$making\runner.exe" @("batch", 1, 1,
            $probe, "--data", "$making\$data") "$probe.log"
        if ($playing.Count -ge $Workers -or $data -eq $folders[-1])
        {
            $playing | ForEach-Object { $_.WaitForExit() }
            $playing = @()
        }
    }
    $prints = foreach ($data in $folders)
    {
        $probe = "$making\probe\$($data -replace "\\", "-")"
        $found = Find-Line (Read-Lines "$probe\run-1.txt") "^data (\S+)$"
        if ($null -eq $found) { throw "The runner can't play with $data" }
        "fingerprint $data $($found.Groups[1].Value)"
    }
    Remove-Item -Recurse -Force "$making\probe"
    $hash = Get-Hash "$making\runner.exe"
    $lines = "seeds $Seeds", "commit $(Get-Commit)", "runner $hash",
        "made $(Get-Date -Format s)"
    [IO.File]::WriteAllLines("$making\job.txt", [string[]]$lines)
    $manifest = @(Get-FileLines $making) + $prints
    [IO.File]::WriteAllLines("$making\manifest.txt", [string[]]$manifest)
    Move-Item $making $jobFolder
}

# Every batch the job plays, in order: the base batch, each card's never
# and take batches, and each find's batch, with the data each is played by
# and that data's fingerprint, from the manifest; only those -Only names
function Get-Batches($prints)
{
    $data = Join-Path $jobFolder "data"
    $list = @([pscustomobject]@{ Name = "base"; Words = @(); Data = $data
        Fingerprint = $prints["data"]; Card = $null; Way = $null
        Find = $null })
    $cards = Get-Content -Raw "$data\cards.json" | ConvertFrom-Json
    foreach ($card in $cards | Where-Object { $_.rarity -in $offered })
    {
        foreach ($way in "never", "take")
        {
            $list += [pscustomobject]@{ Name = "$way-$($card.id)"
                Words = @("--$way", $card.id); Data = $data
                Fingerprint = $prints["data"]; Card = $card.id; Way = $way
                Find = $null }
        }
    }
    $finds = Get-Content -Raw "$data\finds.json" | ConvertFrom-Json
    foreach ($find in $finds)
    {
        $list += [pscustomobject]@{ Name = "find-$($find.id)"; Words = @()
            Data = Join-Path $jobFolder "finds\$($find.id)"
            Fingerprint = $prints["finds\$($find.id)"]; Card = $null
            Way = $null; Find = $find.id }
    }
    if ($Only.Count -eq 0) { return $list }
    foreach ($name in $Only | Where-Object { $_ -notin $list.Name })
    {
        throw ("There's no batch ${name}: the batches are base, " +
            "never-<card>, take-<card> and find-<find>")
    }
    return @($list | Where-Object { $_.Name -in $Only })
}

# The ids of the processes of the job's own runner still going, and of the
# consoles that started them, after a job that was stopped
function Get-JobProcesses
{
    $filter = "Name = 'runner.exe' OR Name = 'cmd.exe'"
    foreach ($process in Get-CimInstance Win32_Process -Filter $filter)
    {
        $line = "$($process.CommandLine)"
        if ($process.ExecutablePath -eq $jobRunner -or
            $line.IndexOf($jobRunner,
                [StringComparison]::OrdinalIgnoreCase) -ge 0)
        {
            $process.ProcessId
        }
    }
}

# Stops every process of the job's own runner still going, and the
# consoles that started them, and waits until each has exited, so none
# writes into a folder the job is about to take away
function Stop-JobProcesses
{
    $ids = @(Get-JobProcesses)
    foreach ($id in $ids)
    {
        Stop-Process -Id $id -Force -ErrorAction Ignore
    }
    foreach ($id in $ids)
    {
        $process = Get-Process -Id $id -ErrorAction Ignore
        if ($process -and -not $process.WaitForExit(60000))
        {
            throw "A runner of this job's, process $id, won't stop"
        }
    }
}

# Sets a batch's folder aside in the quarantine folder, outside the
# batches, with what was wrong with it, so it's never counted, and its batch
# is played again
function Move-ToQuarantine($name, $folder, $problems)
{
    $aside = Join-Path $Out "quarantine"
    New-Item -ItemType Directory -Force $aside | Out-Null
    $to = Join-Path $aside $name
    for ($i = 2; Test-Path $to; $i++) { $to = Join-Path $aside "$name-$i" }
    Move-Item $folder $to
    [IO.File]::WriteAllLines("$to\quarantined.txt", [string[]]$problems)
    Add-ProgressLine ("$name set aside, as $(Split-Path -Leaf $to) in " +
        "quarantine, since $($problems[0]); it's played again")
}

# A batch's slot: it plays the batch, then counts its numbers
function Start-Slot($batch)
{
    $folder = Join-Path $batches "$($batch.Name).playing"
    New-Item -ItemType Directory $folder | Out-Null
    $words = @("batch", $Seeds, 1, $folder) + $batch.Words +
        @("--data", $batch.Data)
    return [pscustomobject]@{ Batch = $batch; Folder = $folder
        Step = "play"; Started = Get-Date; PlayExit = $null
        Process = Start-Runner $jobRunner $words "$folder\play.log" }
}

# Ends a slot whose numbers were counted: once its folder holds the batch
# its name says, whole, it gets done.txt and loses .playing from its name,
# and otherwise it gets problems.txt and .failed. Gives back the progress
# line's words
function Complete-Slot($slot, $seconds)
{
    $name = $slot.Batch.Name
    $folder = $slot.Folder
    $problems = [System.Collections.Generic.List[string]]::new()
    $it = Test-Slot $slot.Batch $folder $false $problems
    if ($problems.Count -gt 0)
    {
        [IO.File]::WriteAllLines("$folder\problems.txt", $problems)
        Move-Item $folder (Join-Path $batches "$name.failed")
        return "$name FAILED its checks: $($problems[0])"
    }
    $text = "play $($slot.PlayExit) count 0 seconds $seconds"
    [IO.File]::WriteAllText("$folder\done.txt", "$text`r`n")
    Move-Item $folder (Join-Path $batches $name)
    return "${name}, won $($it.Won) of $Seeds, in $seconds s"
}

# Plays every batch not finished, as many at once as there are workers, a
# batch finished only once its folder loses .playing from its name. A
# folder of a batch's own name is checked first, and set aside if it isn't
# the batch, whole
function Invoke-Batches($list)
{
    $waiting = [System.Collections.Queue]::new()
    foreach ($batch in $list)
    {
        $folder = Join-Path $batches $batch.Name
        if (Test-Path $folder)
        {
            $wrong = [System.Collections.Generic.List[string]]::new()
            $null = Test-Slot $batch $folder $true $wrong
            if ($wrong.Count -eq 0) { continue }
            Move-ToQuarantine $batch.Name $folder $wrong
        }
        $waiting.Enqueue($batch)
    }
    $done = $list.Count - $waiting.Count
    Add-ProgressLine ("$done of $($list.Count) batches finished; playing " +
        "the rest, $Workers at once, $Seeds seeds each")
    $running = @()
    while ($waiting.Count -gt 0 -or $running.Count -gt 0)
    {
        while ($waiting.Count -gt 0 -and $running.Count -lt $Workers)
        {
            $running += Start-Slot $waiting.Dequeue()
        }
        Start-Sleep -Milliseconds 500
        $still = @()
        foreach ($slot in $running)
        {
            if (-not $slot.Process.HasExited) { $still += $slot; continue }
            $exit = $slot.Process.ExitCode
            $folder = $slot.Folder
            # The runner's batch exits with 1 when a run was stopped, but
            # writes its summary only once every run is played
            $whole = Test-Path "$folder\summary.txt"
            if ($slot.Step -eq "play" -and $whole -and $exit -le 1)
            {
                $slot.PlayExit = $exit
                $slot.Step = "count"
                $words = "numbers", $folder, "--data", $slot.Batch.Data
                $slot.Process = Start-Runner $jobRunner $words `
                    "$folder\count.log"
                $still += $slot
                continue
            }
            $name = $slot.Batch.Name
            $seconds = [int]((Get-Date) - $slot.Started).TotalSeconds
            $done += 1
            $of = "$done of $($list.Count) done"
            if ($slot.Step -eq "count" -and $exit -eq 0 -and
                (Test-Path "$folder\numbers.txt"))
            {
                Add-ProgressLine "${of}: $(Complete-Slot $slot $seconds)"
            }
            else
            {
                Move-Item $folder (Join-Path $batches "$name.failed")
                Add-ProgressLine ("${of}: $name FAILED as it was at " +
                    "$($slot.Step), exiting with $exit; its logs say why")
            }
        }
        $running = $still
    }
}

if ($Check -and -not (Test-Path $jobFolder))
{
    Write-Host "There's no job to check in $Out"
    exit 1
}
New-Item -ItemType Directory -Force $batches | Out-Null
try
{
    $lock = [IO.File]::Open((Join-Path $Out "running.lock"),
        "OpenOrCreate", "ReadWrite", "None")
}
catch
{
    Write-Host "The long job is running already, into $Out"
    exit 1
}
try
{
    if ($Check)
    {
        # The batches as they are, checked, with nothing played or moved
        $list = @(Get-Batches (Assert-JobCopy))
        $found = Show-Results $list
        exit $(if ($found -eq 0) { 0 } else { 1 })
    }
    if (Test-Path $jobFolder)
    {
        # A runner of this job's still going after a stopped job, stopped
        # and waited for before anything of the job's is read or removed
        Stop-JobProcesses
    }
    else
    {
        New-JobCopy
    }
    $list = @(Get-Batches (Assert-JobCopy))
    # A batch not finished counts for nothing, and is played again whole
    @(Get-ChildItem $batches -Directory) |
        Where-Object { $_.Name -match "\.(playing|failed)$" } |
        Remove-Item -Recurse -Force
    $started = Get-Date
    Invoke-Batches $list
    Add-ProgressLine ("Every batch played, in {0:N1} minutes; checking" -f
        ((Get-Date) - $started).TotalMinutes)
    $found = Show-Results $list
    Add-ProgressLine "Checked: $found problem(s), the table in results.txt"
    exit $(if ($found -eq 0) { 0 } else { 1 })
}
finally
{
    # A job stopped with Ctrl+C stops the runners it started too
    try
    {
        if (-not $Check) { Stop-JobProcesses }
    }
    finally
    {
        $lock.Close()
    }
}
