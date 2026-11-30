# The release's READMEs, which tools/release.ps1 dot-sources, as
# docs/SHIP.md says: a page for players in each folder, README.txt, saying
# what Wickdown is, how to start it, where its saves are, the keys, what to
# send with a bug, the crash log, the owner's line and the version. It reads
# the release's settings from the script that dot-sources it, $version and
# $OWNER_LINE, and wraps with its Format-Text.

# The README.txt of one folder, a page for players, "windows" or "web",
# each paragraph wrapped at the README's width, as Format-Text wraps it
function Get-Readme($folder)
{
    if ($folder -eq "windows")
    {
        $start = @"
To start it, open Wickdown.exe, in this folder. It needs nothing installed
but Windows itself, 64-bit, and keeps everything it needs here: data, font
and assets. Keep the folder whole, wherever you put it.

Your saves are in the saves folder, beside Wickdown.exe, made the first
time you play: run.txt is the expedition in progress, settings.txt your
settings and Field Journal, and expeditions.txt the Expedition Log. To
carry a run on, choose Carry On on the title; to carry it to another
computer, copy the saves folder into the same place there.
"@
        $keys = "F11 switches full screen, as the settings' Full Screen does."
        $bug = @"
If the game stops at an error, it writes a crash log, saves\crash.txt, and
the next start says where it is, as saves\last-crash.txt. It holds the
version, the seed and the choices made so far, and nothing about you or
your computer. With a bug, send what happened, the version below, and
that crash log, or saves\run.txt if the game didn't stop.
"@
    }
    else
    {
        $start = @"
This folder is the game's page: put all of it, as it is, on a web server,
and open the folder's address, as in https://example.com/wickdown/, in a
browser on a computer or a phone. Opened as a file, with no server, it
can't start. The title opens in the dark: click, tap or press a key to
light the lamp, and the sound starts.

The browser keeps your saves for that address: the expedition in progress,
your settings and Field Journal, and the Expedition Log. To carry a run on,
open the page again and choose Carry On on the title. Clearing the site's
data in the browser clears them too.
"@
        $keys = "Full Screen, on the title and in the settings, fills " +
            "the screen."
        $bug = @"
A browser keeps no crash log: if the game stops at an error, the page
stops, and the browser's own developer tools show what it said. With a
bug, send what happened, the browser, and the version below.
"@
    }
    $text = @"
Wickdown $version
$("=" * ("Wickdown $version").Length)

Wickdown is a deckbuilder: a caver goes down a cave of three zones, twelve
levels in all, to the creature at the bottom, playing cards in fights by
a lamp whose Light burns down, so the deeper the dark, the less you see of
what the creatures mean to do. Between fights are the map's places:
rewards, camps, traders, caches and discoveries.

$start

How to play: click or tap a card to pick it up, then an enemy to play it
at, or drag it there; End Turn ends your turn. Over each enemy is the move
it makes when you end yours. The title also has Practice Fights, the Field
Journal of what you've met, the Expedition Log of your finished runs, and
Settings: the volumes, the card table's pace and full screen.

Keys: Escape goes back, and on the title closes the game where it can. L
opens a fight's log. Ctrl+Z takes a card back in a practice fight. $keys

$bug

$OWNER_LINE

The notices of the parts made by others are in LICENSES.txt.

This is Wickdown version $version.
"@
    # Each paragraph wrapped at the README's width, the title's left as it
    # is, and the file ended with a line break
    $paragraphs = $text.Replace("`r`n", "`n").Trim() -split "`n`n"
    $wrapped = foreach ($paragraph in $paragraphs)
    {
        if ($paragraph -match "`n=+$") { $paragraph }
        else { Format-Text ($paragraph -replace "`n", " ") }
    }
    return (($wrapped -join "`n`n") + "`n").Replace("`n", "`r`n")
}
