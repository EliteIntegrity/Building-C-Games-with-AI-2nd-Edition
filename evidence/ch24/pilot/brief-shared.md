Read `AGENTS.md` first, as always, and then `docs/HANDOFF.md`. This job is the shared code's side of the web build. The contract for Chapter 24 found, before any builder started, that the game's shared code can't do three things a browser needs. Its write-ups are the first three entries in `docs/WEB-CHANGES.md`, and my answer to them, as the shared code's owner, is in my contract commit `19611c6`: `src/platform/Assets.h`, the section "The Assets" in `docs/WEB.md`, and the tests for what Windows can show. Don't change any of them. You make the changes, as the owner would.

You work in `C:\LCPPBBG\WITH AI\pilot`, on the branch `pilot`, and nowhere else. At the same time, a web builder is at work in a copy of its own, `C:\LCPPBBG\WITH AI\pilot-web`, on the branch `web`, which you must leave alone. It changes only what's the web's, and takes up your work once it's committed. So everything you change must work and be tested on Windows, and you may edit the documents yourself.

The job:

- **The contract's tests.** Replace the stand-ins in `src/platform/Chapter24StandIns.cpp` with the real Windows side of `Assets.h`, and make the new cases in `tests` and `canvas_tests` pass. The download check and the copies' tests are the web builder's, so they may still fail.
- **The drawing layer** reads every picture through `loadPicture()`, tries again the next time it draws one it couldn't load, and lets go of a picture not drawn for the frames the rules give.
- **The sound part** asks for every cue as it's made, and for a place's music as soon as the mood names the place before it, and opens a place's layers once all of them are ready, silent until then.

On Windows every asset is ready, so the game must play exactly as it does now: no golden record's hash may change, and the sound must start as it does. Before each change, write a test that fails without it, wherever the tests can reach. Keep the one command passing, but for the web builder's cases, make the map again, and bring the documents up to date, `docs/WEB-CHANGES.md` among them, saying what each of its first three entries became. Don't commit. Report what you changed, and what the web build must do to use it.
