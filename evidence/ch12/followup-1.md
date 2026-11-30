# Follow-up 1, Chapter 12

John played the game after Chapter 11 and asked for undo, then for the balance to come first: "overrule everything I have said if there is the slightest chance I will mess up the balance". Undo can't change the balance if it never shows the player anything new, so the contract gained it with that limit, in a commit of mine on top of the builder's. John's word on the rest: "End turn/win/lose/map moves 100% final." The brief, exactly as it went back:

---

I've committed your work, and your choices stand. Your numbers for the two new fights are good, and so is the Swarm Mother's chance. On top of your commit, mine adds to the contract.

- **Taking a card back.** John asked for undo after playing. The `Fight.h` header now has `canTakeBack()` and `takeBack()`, and there are new contract tests in `Chapter12UndoTests.cpp`, which needs adding to the build. A card played this turn can be taken back unless playing it drew a card, used a random number or raised the Light, since each of those shows the player something new. Ending the turn is final, and so is a won or lost fight. On the screen, add an Undo button beside End Turn, and let Ctrl+Z do the same. When it can't be used, grey it out and say why, naming the card: "Trim the Wick drew a card." The saved record must hold only the choices that stood.
- **Below half.** Your rounding is right, as the design rounds every half down. The contract now says so, with a test.
- **The Brass Compass** does nothing until the map arrives in Chapter 16, so say so on the start screen.

## Its Report

When it finished, its counters stood at 11 minutes, 64 tool uses and about 741,000 tokens, the tokens counting on from the first brief. Its report, word for word:

---

All three of your additions are done and nothing is committed. In Debug and Release, all 234 tests pass with every warning treated as an error, the include check and runner checks pass, and the golden record still replays to its saved hash.

**Taking a card back**
- **How it works:** before each card is played, the fight keeps a copy of its state and how many events there were. Taking the card back puts those back and drops its choice, so a saved record holds only the choices that stood. Ending a turn forgets the copies.
- **The random streams** never need putting back, because a card can only be taken back if it drew nothing and used no random number.
- **`Fight.h`:** I only added a private snapshot type and list there, where its comment allows private members. The public part is exactly as you committed it.
- **Tests:** `Chapter12UndoTests.cpp` is now in the build, and all 8 of its tests pass.
- **My own tests** are in `tests/engine/TakeBackTests.cpp`. They show that taking a card back also sends away an enemy it called in, revives an enemy it killed (removing the frenzy Might too), and returns Gear to the hand. A card that raised the Light and lowered it again can be taken back. A fight with take-backs replays from its record to the same hash.

**On the screen**
- **The button:** Undo sits beside End Turn, and Ctrl+Z does the same. Ctrl+Z still works with Caps Lock on, and Ctrl+Shift+Z does nothing, since it usually means redo.
- **The line above the hint:** when Undo works, it says "Undo, or Ctrl+Z, takes back Brace". When it doesn't, the button is greyed and the line says why:
  - "Can't undo: Trim the Wick drew a card."
  - "Can't undo: Thrown Rock left it to chance."
  - "Can't undo: Lamp Oil raised the Light."
  - "No card played this turn to undo"
  - The wording of the last four, other than your "drew a card" example, is mine; change it if you like.
- **What happened list:** to make room for that line, it now shows 6 events instead of 7.
- **How I checked it:** I fed the game's own event handler synthetic clicks and key presses with no window open. A Pick Swing played at the Crawler came back on Ctrl+Z, and Ctrl+Shift+Z left it alone. I didn't press the keys in the real window.

**Below half:** your new test passes without any change, as the rounding already matched.

**Brass Compass:** when it's chosen, the start screen's description now ends "It does nothing until the map arrives, in Chapter 16." The note appears for any find whose only perks or triggers are for the map, so any later map find gets it too.

`AGENTS.md` now explains how taking back works, for the next session.

Pictures of every Undo state, the Ctrl+Z check and the start-screen note are in `out\shots` (the `undo_*` and `keys_*` files). That folder is safe to delete.

To try it, build as `AGENTS.md` says, run `ctest --preset windows-debug`, then start `Wickdown.exe`, play a Brace and press Ctrl+Z.
