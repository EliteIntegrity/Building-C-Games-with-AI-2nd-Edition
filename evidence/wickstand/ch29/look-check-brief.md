This job checks whether a game's look has drifted, and changes nothing. Wickstand, a survivors-like in C++20 and SDL3, is in the git repository `C:\LCPPBBG\WITH AI\wickstand`, on `main` at `6bd3ee3`. Read its `AGENTS.md` first, and then `docs/HANDOFF.md`.

Its sibling game, Wickdown, was found to have drifted: over several parts, in which every test passed, its card table grew plainer than an earlier build of it, and nobody saw it until the owner put the two side by side. Wickdown's survey of that is in `C:\LCPPBBG\WITH AI\evidence\ch29\pilot\look-survey\README.md`, for the method. The lesson is to compare a game's look against its references at every part's end. Your job is to do that for Wickstand.

Wickstand's references are the looks its owner judged and approved along the way:
- the prototype, on the branch `prototype`, which the owner called genuinely fun to play (`C:\LCPPBBG\WITH AI\evidence\wickstand\ch03`);
- its look as Chapter 21 made it, the lit cave drawn in code, with its pictures in `evidence\wickstand\ch21\shots`;
- and the evening's changes in Chapter 28, the pick's arc, the bat's tell and the tinted crawlers, with pictures in `evidence\wickstand\ch28\shots`, which the owner played in his fifth Wickstand playtest (`evidence\wickstand\ch28\playtest-5`).

- **Take pictures of `main` as it is now,** in the same situations as those references wherever you can, through the game's own replay tool and dev screen, at the same size: the title, a run's start, a crowded moment with the swarm and the bats, a bat's tell, the upgrade choice, the Dark near the end, and the run's end, and the web build in a phone-sized page. Put each beside its reference.
- **Say what's drifted,** if anything: any way the game now reads worse than a look the owner approved, from a player's side, and anything a later change undid. Be fair both ways, and say what now reads better too.
- **Say what you'd do about each,** with its size, but change nothing.

Write your report, with the pictures, to `C:\LCPPBBG\WITH AI\evidence\wickstand\ch29\look-check`, as `README.md` with the images beside it. Work only in a copy of the repository in the system's temporary folder; change nothing in `wickstand`. Use no more than 6 processors, play no sound and show no window (SDL_AUDIO_DRIVER=dummy, SDL_VIDEO_DRIVER=offscreen); the browser pictures may use Edge, headless and muted. Use the tools in `C:\_tools` as the one command does, but change nothing there, and never run a command with a folder in `C:\_tools` as its working folder. Download nothing, and write nothing to the Desktop. Report what you found and what you'd do. Aim to finish within about 90 minutes.
