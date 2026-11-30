Wickstand @VERSION@
===============

A lone caver holds out for ten minutes in a dark cave while Pale Crawlers
and Drip Bats close in. You only steer: your pick swings by itself. Kills
drop sparks, sparks fill levels, and each level offers three upgrades. Your
lamp is all you see by, the creatures hate its light, and it shrinks as
its oil runs low. Last until 10:00 to win.

To play, run Wickstand.exe. It needs nothing installed but Windows 10 or
later, 64-bit, and it can run from any folder.

Controls
--------

Walk                        WASD or the arrow keys
Choose an upgrade           1, 2 or 3; or Left and Right, then Enter or
                            Space; or click a card
Pause                       Esc or P
On the pause screen         Enter or P goes on, R starts again, Esc quits
After a run                 Enter skips to the results, then goes
                            again; Esc quits
Turn the sound off or on    M
Fill the screen             F11 or Alt+Enter

The pick needs no key. The run pauses itself when the window loses focus
or is minimized. A gamepad isn't supported yet.

What the game keeps
-------------------

Your best time, the runs you've won and whether the sound is off are kept
in %APPDATA%\Wickstand\Wickstand\save.txt. Type %APPDATA% into the address
bar of a File Explorer window to find that folder.

If the game ever stops on an error, it leaves a crash log in the same
folder. The next time it starts, its title says the log's name, such as
crash-1.txt. A crash log holds the game's version and the seed of the run
it was playing. It says what the game was doing, and what went wrong in a
few words of the game's own, with a fault's code and place as numbers.
Then comes the run's record: every call the game made on the run, such as
each step's steering and each card chosen. It holds nothing else: never
the error's own words, no file's or folder's name, and nothing about you
or your computer. So you can send it with a bug report.

Made by John Horton for the book Building C++ Games with AI,
GameCodeSchool.com. Its code is shared in the book's repository, on that
repository's terms.

The notices of the parts of Wickstand made by others are in LICENSES.txt.
