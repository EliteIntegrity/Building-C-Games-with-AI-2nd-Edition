# The release check's start of the Windows folder's copy, from Part 6's
# review, which tools/release.ps1 dot-sources, as docs/SHIP.md says: the
# copy started away from the project, unseen and silent, with each of the
# release check's asks, as release-check.ps1 checks what the folders hold.
# They read the release's settings from the script that dot-sources them,
# $project, $windowsBuild, $version, and the copies' $work and
# $windowsCopy, note what they see in its $saw, and stop the release with
# Stop-Release where the copy fails.

# Starts the copy's game, unseen and silent, with one of the release
# check's variables set to this value, and returns its exit code, what it
# said in SDL's log and how long it ran, or $null if it didn't close within
# this many seconds, a minute unless it's said. Its working folder is the
# copy's parent, not the copy, as a shortcut or a terminal elsewhere would
# start it, so a game that found its files in the working folder, rather
# than in its own, fails
function Start-Copy($variable, $value, $name, $seconds = 60)
{
    $env:SDL_VIDEO_DRIVER = "offscreen"
    $env:SDL_AUDIO_DRIVER = "dummy"
    Set-Item "Env:\$variable" $value
    $said = Join-Path $work "$name-said.txt"
    $clock = [System.Diagnostics.Stopwatch]::StartNew()
    $process = Start-Process -FilePath "$windowsCopy\Wickdown.exe" `
        -WorkingDirectory $work -RedirectStandardError $said `
        -RedirectStandardOutput (Join-Path $work "$name-out.txt") `
        -NoNewWindow -PassThru
    $handle = $process.Handle
    $closed = $process.WaitForExit($seconds * 1000)
    $clock.Stop()
    Remove-Item "Env:\$variable"
    if (-not $closed)
    {
        Stop-Process -Id $process.Id -Force
        return $null
    }
    $process.WaitForExit()
    [void]$handle
    return [pscustomobject]@{
        Code = $process.ExitCode
        Said = [System.IO.File]::ReadAllText($said)
        Seconds = $clock.Elapsed.TotalSeconds
        Id = $process.Id
    }
}

# What a copy said, or that it never closed, for a release stopped by it
function Get-Told($started)
{
    if ($null -eq $started)
    {
        return "it never closed"
    }
    return "it closed with $($started.Code). It said:`n$($started.Said)"
}

# The crash log the copy left, saves\crash.txt, checked as every one is:
# there, saying the version, with this error line, exactly, naming no path
# beyond the saves folder and no user name. Returns its text
function Get-CrashLog($case, $errorLine)
{
    $log = "$windowsCopy\saves\crash.txt"
    if (-not (Test-Path $log))
    {
        Stop-Release "with $case, the game left no saves\crash.txt"
    }
    $logText = [System.IO.File]::ReadAllText($log)
    if (-not $logText.StartsWith("crash`nversion $version`n"))
    {
        Stop-Release ("with $case, saves\crash.txt doesn't say version " +
            "${version}:`n$logText")
    }
    $lines = $logText.Split("`n")
    if ($lines.Count -lt 6 -or $lines[4] -cne $errorLine)
    {
        Stop-Release ("with $case, saves\crash.txt's error line isn't " +
            "`"$errorLine`":`n$logText")
    }
    foreach ($told in $project, $work, $windowsCopy, $env:TEMP, $env:USERNAME)
    {
        if ($told -and $logText.IndexOf($told,
                [StringComparison]::OrdinalIgnoreCase) -ge 0)
        {
            Stop-Release "with $case, saves\crash.txt names $told"
        }
    }
    if ($logText -match "[A-Za-z]:[\\/]|(^|\s)[\\/]")
    {
        Stop-Release ("with $case, saves\crash.txt names a path beyond the " +
            "saves folder")
    }
    return $logText
}

# What runner crash says of the copy's crash log: its lines, having checked
# it exited with 0 and began with the crash's line
function Get-Replayed($case)
{
    $log = "$windowsCopy\saves\crash.txt"
    $replayed = & "$windowsBuild\runner.exe" crash $log 2>&1 | Out-String
    if ($LASTEXITCODE -ne 0 -or
        -not $replayed.StartsWith("A crash in Wickdown $version, at seed "))
    {
        Stop-Release ("with $case, runner crash couldn't replay " +
            "saves\crash.txt:`n$replayed")
    }
    return @($replayed.Replace("`r`n", "`n").TrimEnd("`n").Split("`n"))
}

# Starts the copy again with the title check, which must put the crash log
# in last-crash.txt's place, byte for byte as it was, and say so in SDL's
# log
function Test-Renamed($case)
{
    $log = "$windowsCopy\saves\crash.txt"
    $bytes = [System.IO.File]::ReadAllBytes($log)
    $again = Start-Copy "WICKDOWN_TITLE_CHECK" "1" "$case-again"
    $line = "The game stopped at an error last time. Its crash log is " +
        "saves\last-crash.txt, which runner crash replays."
    $last = "$windowsCopy\saves\last-crash.txt"
    if ($null -eq $again -or $again.Code -ne 0 -or -not (Test-Path $last) -or
        (Test-Path $log) -or $again.Said.IndexOf($line) -lt 0)
    {
        Stop-Release ("after $case, started again, the game didn't put " +
            "saves\last-crash.txt in crash.txt's place, or say so in SDL's " +
            "log: " + (Get-Told $again))
    }
    $renamed = [System.IO.File]::ReadAllBytes($last)
    if ($renamed.Length -ne $bytes.Length -or
        [System.Convert]::ToBase64String($renamed) -cne
        [System.Convert]::ToBase64String($bytes))
    {
        Stop-Release ("after $case, saves\last-crash.txt isn't crash.txt " +
            "as it was, byte for byte")
    }
}

# Starts the Windows folder's copy with each of the release check's asks,
# stopping the release at the first that fails: the title check; the load
# check, and again with a picture taken away, which it must find; the crash
# check at the title, and after a practice fight's first choice, each with
# its log replayed and renamed unchanged at the next start; a fault, which
# must close the game within FAULT_SECONDS with no window of Windows' own
# about it; and an error the game didn't raise itself, whose words the log
# mustn't carry
$FAULT_SECONDS = 15
function Test-WindowsCopy
{
    $title = Start-Copy "WICKDOWN_TITLE_CHECK" "1" "title"
    if ($null -eq $title -or $title.Code -ne 0)
    {
        Stop-Release ("the Windows game, started from $windowsCopy, never " +
            "reached its title: " + (Get-Told $title))
    }
    [void]$saw.windows.Add("started from $windowsCopy, with its parent " +
        "as the working folder, the game reached its title, with " +
        "WICKDOWN_TITLE_CHECK, and closed with 0")

    # Everything it loads after its title, and then with a card's painting
    # only in the project, not the copy
    $load = Start-Copy "WICKDOWN_LOAD_CHECK" "1" "load"
    $loaded = if ($null -ne $load) {
        [regex]::Match($load.Said, "The load check loaded [^\r\n]*") }
    if ($null -eq $load -or $load.Code -ne 0 -or -not $loaded.Success -or
        $load.Said.IndexOf("couldn't load") -ge 0)
    {
        Stop-Release ("with WICKDOWN_LOAD_CHECK, the copy didn't load " +
            "everything it loads after its title: " + (Get-Told $load))
    }
    [void]$saw.windows.Add("with WICKDOWN_LOAD_CHECK, it said `"" +
        $loaded.Value.Trim() + "`" and closed with 0")
    $picture = Get-ChildItem "$windowsCopy\assets\pictures\cards" `
        -Filter *.png | Sort-Object Name | Select-Object -First 1
    $away = $picture.FullName + ".away"
    Move-Item -LiteralPath $picture.FullName $away
    try
    {
        $short = Start-Copy "WICKDOWN_LOAD_CHECK" "1" "load-short"
    }
    finally
    {
        Move-Item -LiteralPath $away $picture.FullName
    }
    $named = "assets\pictures\cards\$($picture.Name)"
    if ($null -eq $short -or $short.Code -ne 1 -or
        $short.Said.IndexOf("The load check couldn't load $named") -lt 0)
    {
        Stop-Release ("with $named only in the project, the load check " +
            "didn't fail naming it: " + (Get-Told $short))
    }
    [void]$saw.windows.Add("with $named taken from the copy, as if only " +
        "the project had it, the load check named it and closed with 1")

    # The crash check at the title, as a crash at the start would be
    $crashLine = "error the crash check's error, at the title's first frame"
    $crash = Start-Copy "WICKDOWN_CRASH_CHECK" "1" "crash"
    if ($null -eq $crash -or $crash.Code -ne 3)
    {
        Stop-Release ("with WICKDOWN_CRASH_CHECK, the game didn't close " +
            "with 3: " + (Get-Told $crash))
    }
    [void](Get-CrashLog "WICKDOWN_CRASH_CHECK" $crashLine)
    $replayed = Get-Replayed "WICKDOWN_CRASH_CHECK"
    $none = "No run or practice fight was in play, so there's no record " +
        "to replay"
    if ($replayed.Count -ne 2 -or $replayed[1] -cne $none)
    {
        Stop-Release ("with WICKDOWN_CRASH_CHECK, runner crash didn't say " +
            "no record was in play:`n" + ($replayed -join "`n"))
    }
    Test-Renamed "WICKDOWN_CRASH_CHECK"
    [void]$saw.windows.Add("with WICKDOWN_CRASH_CHECK, the game closed " +
        "with 3 and left saves\crash.txt, which says version $version, " +
        "names no path beyond the saves folder and no user name, and " +
        "runner crash replays: " + $replayed[0].Trim() + " " +
        $replayed[1].Trim() + "; started again, it renamed the log " +
        "saves\last-crash.txt, byte for byte, and said so in SDL's log")

    # A crash after a known choice of a known practice fight, whose record
    # runner crash replays as runner events replays the record alone
    $practice = Start-Copy "WICKDOWN_CRASH_CHECK" "practice" "practice"
    if ($null -eq $practice -or $practice.Code -ne 3)
    {
        Stop-Release ("with WICKDOWN_CRASH_CHECK=practice, the game didn't " +
            "close with 3: " + (Get-Told $practice))
    }
    $logText = Get-CrashLog "WICKDOWN_CRASH_CHECK=practice" $crashLine
    $lines = $logText.Split("`n")
    $recordAt = $logText.IndexOf("`nrecord`n")
    if ($lines[3] -cne "seed 22" -or $recordAt -lt 0 -or
        $logText.Length -le $recordAt + 8)
    {
        Stop-Release ("with WICKDOWN_CRASH_CHECK=practice, saves\crash.txt " +
            "isn't the practice fight at seed 22, with its record:`n$logText")
    }
    $record = Join-Path $work "practice-record.txt"
    [System.IO.File]::WriteAllText($record,
        $logText.Substring($recordAt + 8))
    $events = @((& "$windowsBuild\runner.exe" events $record 2>&1 |
        Out-String).Replace("`r`n", "`n").TrimEnd("`n").Split("`n"))
    $eventsCode = $LASTEXITCODE
    $replayed = Get-Replayed "WICKDOWN_CRASH_CHECK=practice"
    $ends = "The record ends at the last choice made before the error, " +
        "choice 1"
    $shown = @($replayed | Select-Object -Skip 2)
    if ($eventsCode -ne 0 -or $replayed.Count -lt 3 -or
        $replayed[1] -cne $ends -or
        ($shown -join "`n") -cne ($events -join "`n"))
    {
        Stop-Release ("with WICKDOWN_CRASH_CHECK=practice, runner crash " +
            "didn't replay the fight's first choice as runner events " +
            "replays its record:`n" + ($replayed -join "`n") +
            "`n--- runner events said:`n" + ($events -join "`n"))
    }
    Test-Renamed "WICKDOWN_CRASH_CHECK=practice"
    [void]$saw.windows.Add("with WICKDOWN_CRASH_CHECK=practice, the game " +
        "closed with 3, its log the practice fight at seed 22, which runner " +
        "crash replays as runner events replays its record: " +
        $replayed[0].Trim() + " " + $replayed[1].Trim() + "; " +
        $shown[-1].Trim() + "; started again, it renamed the log unchanged")

    # A fault, which must leave its log and close at once, with no window
    $fault = Start-Copy "WICKDOWN_CRASH_CHECK" "fault" "fault" $FAULT_SECONDS
    if ($null -eq $fault -or $fault.Code -ne 3)
    {
        Stop-Release ("with WICKDOWN_CRASH_CHECK=fault, the game didn't " +
            "close with 3 within $FAULT_SECONDS seconds: " + (Get-Told $fault))
    }
    $reporting = @(Get-CimInstance Win32_Process `
        -Filter "Name = 'WerFault.exe'" -ErrorAction SilentlyContinue |
        Where-Object { $_.CommandLine -match "-p\s+$($fault.Id)(\s|$)" })
    if ($reporting.Count -gt 0)
    {
        Stop-Release ("with WICKDOWN_CRASH_CHECK=fault, Windows' own error " +
            "reporting, WerFault.exe, is still reporting the game")
    }
    [void](Get-CrashLog "WICKDOWN_CRASH_CHECK=fault" `
        "error a fault: the game read or wrote memory that isn't there")
    [void](Get-Replayed "WICKDOWN_CRASH_CHECK=fault")
    [void]$saw.windows.Add("with WICKDOWN_CRASH_CHECK=fault, a fault, the " +
        "game closed with 3 in " + [math]::Round($fault.Seconds, 1) +
        " seconds from its start, with no error reporting of Windows' own " +
        "still running, and left saves\crash.txt, which says the fault")

    # An error the game didn't raise itself, whose own words name a path
    $other = Start-Copy "WICKDOWN_CRASH_CHECK" "other" "other"
    if ($null -eq $other -or $other.Code -ne 3)
    {
        Stop-Release ("with WICKDOWN_CRASH_CHECK=other, the game didn't " +
            "close with 3: " + (Get-Told $other))
    }
    $logText = Get-CrashLog "WICKDOWN_CRASH_CHECK=other" `
        "error an unexpected error"
    if ($logText.IndexOf("Private", [StringComparison]::OrdinalIgnoreCase) `
            -ge 0)
    {
        Stop-Release ("with WICKDOWN_CRASH_CHECK=other, saves\crash.txt " +
            "carries the error's own words")
    }
    [void](Get-Replayed "WICKDOWN_CRASH_CHECK=other")
    [void]$saw.windows.Add("with WICKDOWN_CRASH_CHECK=other, an error the " +
        "game didn't raise itself, the game closed with 3, and its log " +
        "says `"an unexpected error`", none of the error's own words")
}
