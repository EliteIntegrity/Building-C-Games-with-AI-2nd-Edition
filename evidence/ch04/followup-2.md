Good work. Yes to both questions: say "finds, Gear and enemies" in the
moments list, and add the caver's 50 health to "A Run" in the design.

Five corrections, then we're done:

1. **The screen and the bot may read the catalog.** A card's name, cost and
   text are printed on it, so they're no secret. What's off limits is the
   fight beyond its View. So the View carries ids, and anything printed on a
   card or known about an enemy comes from the catalog. Change
   `ARCHITECTURE.md` and the dependency rules in `AGENTS.md` to say so.
2. **Every chapter has something to play.** The skeleton in Chapter 5 brings
   in `platform`, with the callbacks and the window. Until the screen part
   arrives, the game program shows each fight in SDL's own debug text. Change
   "How It Arrives" to say so, and drop the line about the window staying
   dark.
3. **The tests arrive in Chapter 5,** with its contract, not Chapter 6.
   Change `AGENTS.md`, and the contracts' chapters in the test table: 5, 6, 7
   and 11.
4. **The program is called Wickdown** from Chapter 5, so call it
   `Wickdown.exe` in `ARCHITECTURE.md` rather than "built today as
   CaveDeckbuilder.exe".
5. **Add a decision** for the first correction, with its reason, to
   `DECISIONS.md`.

Tell me what you changed.
