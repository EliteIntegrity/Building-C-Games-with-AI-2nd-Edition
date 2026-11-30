# REWRITE PLAN.md, in Excerpts

These are excerpts of one of the book's working plans: only the passages Appendix B quotes, word for word, in the plan's order. The rest of the plan isn't published.

**An original deckbuilder roguelike.** The genre only, never a clone of one game. ("yes, deckbuilder (I didn't mean an actual clone, just the genre)")

**The theme: the descent.** An expedition goes down through a cave system, with a lamp that burns down during each fight, and lamplit painted pictures. ("yes, the descent.")

**`GAME DESIGN.md` is the brief.** ("yes, approve it as the brief.") The bot and the balance runs tune its numbers later.

**Tougher enemies choose some moves by chance.** John left this to me on 11 November 2026: "Pick what fits the book best, and if that is different to what makes the game best, then it can be a discussion we have with the reader."

**The decision:** the upper caves' enemies only cycle, so they can be learned and they teach the player to read intentions. Every enemy from the flooded middle down, and every hard fight and boss, also chooses some moves by chance, from the fights' random stream, so replays stay exact.

John, 11 November 2026: "Rules seem fine."

**The architecture and contracts,** in two steps, each approved by John before the next. First the shape, in `ARCHITECTURE.md`: the parts, their dependencies, the targets, the key types, the data and record formats, and the checks (approved 10 November 2026). Then the contracts themselves: the real headers and tests, compiled. The book prints them, so they're settled before any building.

John approved the contracts and Emscripten's download on 10 November 2026 ("yes, and download Emscripten").

**Replays match.** The contracts and tests build for Node with `-Wall -Wextra -Werror`, give the same random numbers as Windows, and pass all 36 tests. That includes replaying the golden record made by the Windows build, to the same hash.

John approved this on 10 November 2026 ("yes"), with me as the lead instance:

Its first commit holds what a reader sets up by hand in Chapter 2: SDL3 3.4.4's 64-bit Visual C++ package (copied from FUNDAMENTALS, no download), the first standing orders (`AGENTS.md`, which `CLAUDE.md` imports), and the ignore and line-ending files.

I do the reader's manual steps, as the book will describe them.

**`materials`** holds what the book hands the reader besides the contracts: so far, `DESIGN.md`, the approved design without the notes to John, which the reader copies into `docs/` in Chapter 4.
