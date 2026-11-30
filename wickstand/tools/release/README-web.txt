Wickstand @VERSION@, for the browser
================================

A lone caver holds out for ten minutes in a dark cave while Pale Crawlers
and Drip Bats close in. You only steer: your pick swings by itself. Kills
drop sparks, sparks fill levels, and each level offers three upgrades. Your
lamp is all you see by, the creatures hate its light, and it shrinks as
its oil runs low. Last until 10:00 to win.

To put it on a website, put this folder's files on a web server and open
its address in a browser. A browser won't run the game from a file on
your own computer, and the server must send index.wasm as
application/wasm, as most do. The game is for computers, played with a
keyboard and a mouse, not for phones.

Controls
--------

Walk                        WASD or the arrow keys
Choose an upgrade           1, 2 or 3; or Left and Right, then Enter or
                            Space; or click a card
Pause                       Esc or P
On the pause screen         Enter or P goes on, R starts again
After a run                 Enter skips to the results, then goes
                            again
Turn the sound off or on    M
Fill the screen             F11 or Alt+Enter

The browser lets the game make a sound only once you've pressed a key or
clicked, so the first press starts the sound and does nothing more. The
pick needs no key. The run pauses itself when its tab is out of sight.
Close the tab to stop playing. A gamepad isn't supported yet.

What the game keeps
-------------------

Your best time, the runs you've won and whether the sound is off are kept
in the browser's own storage for the site the game is on, and every tab of
it shares them.

If the game ever stops on an error in a browser, its page says so, and
reloading the page starts it again, with what it keeps as it was. It
leaves no crash log there.

Made by John Horton for the book Building C++ Games with AI,
GameCodeSchool.com. Its code is shared in the book's repository, on that
repository's terms.

The notices of the parts of Wickstand made by others are in LICENSES.txt.
