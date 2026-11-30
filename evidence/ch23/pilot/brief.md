Read `AGENTS.md` first, as always, and then `docs/HANDOFF.md`. This job is the platform layer: what changes when the game runs in a browser, and on a phone. The browser build itself is the next chapter's, so here you make the Windows side and the screens' side of the contract, and Windows must play exactly as it does now, but for the F11 key the contract adds.

You work in `C:\LCPPBBG\WITH AI\pilot`, on the branch `pilot`, and you're the only builder at work, so you may edit the documents yourself. The contract is in my commit, `541282b`: the rules in `docs/PLATFORM.md`, `src/platform/Browser.h`, `src/screen/Device.h` and the screens' new declarations, with nine tests in `tests/contracts/Chapter23Tests.cpp`. Don't change any of them. Read `docs/PLATFORM.md` closely, since everything below comes from it.

The job:

- **The contract's tests.** Replace everything in `src/screen/Chapter23StandIns.cpp` with the real code, and make the nine tests pass.
- **What the device allows.** Write `inBrowser()`, which answers false on Windows; the browser's answer is the next chapter's. The game fills in a `screen::Device` from it as it starts, and hands it to the screens that need it. It acts on the title's `Quit`, `FullScreen` and `LightLamp`, starting the sound only at `LightLamp` where the sound waits, and F11 switches full screen on Windows.
- **The pointer.** The game sends every move to the screen showing, and calls `leave()` when the mouse leaves the window, when a finger lifts, and when a phone turns upright. Tie `Timings.h`'s long press to `Pointed::LONG_PRESS_TIME`, so there's one.
- **An upright window,** where the device asks for the note, shows only the note, and the screens get nothing until it's wide again.
- **The saves in a browser.** The game makes only the two saves the rules keep there, and says what it says about the rest, as `docs/PLATFORM.md` has it, ready for the next chapter's storage.
- **The documents at their limits.** `AGENTS.md` is at its 200 lines and `docs/HANDOFF.md` at its 100, so trim each to leave room, without losing a rule. Two things to add while you're there. The handover's first task asks a fresh session to explain a part back and wait for John, but a builder sent with a brief, as you are, has its first task already, so say that the brief comes first. And the documents give the AddressSanitizer tests "six to nine" minutes, where the last run took nearly ten, so put what you measure.

Before each change, write a test that fails without it, wherever the tests can reach. The platform's own side can only be tried by running the game, so start it with SDL's offscreen video driver, as the documents show, and say what you saw.

Keep the one command passing, make the map again, and bring the documents up to date, the handover among them. Don't commit. Report what you changed, and anything the next chapter, the browser build, should know.
