# The Order Writer's Report, Art Order 005, Chapter 21

26 November 2026. A fresh instance, from `art-order-brief.md`, wrote Codex's fifth order: 57 paintings for the new game's cards and creatures that have none. The harness's counters: 50 tool uses, about 10 minutes and 199,317 tokens. What it said, word for word:

---

The order is written, checked, and copied to John's Desktop. It asks Codex for **57 pictures**: 48 cards' pictures and 9 creatures.

**Where it is**
- The order is in `C:\LCPPBBG\WITH AI\evidence\ch21\pilot\art-order-005`.
- John's copy is `%USERPROFILE%\Desktop\Wickdown art order 005`, and it matches the original file for file.
- It holds the four files the brief asked for:
  - `START-HERE.md`, John's steps for running it. He pastes "Read ART.md in this folder and follow it."
  - `STYLE.md`, the style guide from order 004.
  - `ART.md`, the order itself.
  - `art.csv`, one line per picture.
- It also holds `SHA256SUMS.txt` and a `reference/` folder:
  - the three frame guides;
  - the caver;
  - the 25 cards and 15 creatures the new game keeps;
  - Codex's own `Prepare.cs`, the same in all four earlier deliveries.

**What it asks for**
- **The 48 cards** are 16 Attacks, 24 Skills and 8 Gear. Eight are painted dark, the rest lamplit. Each card's picture comes from what the card does. Where a new card comes close to one the game keeps (for example Hobnail Boots and Sure Footing, or Gaff Hook and Barbed Hook), its line names that painting so Codex keeps them apart.
- **The 9 creatures** are Dust Beetle, Silt Crab, Pale Leech, Stone Eater, Pale Listener, Cave Shade, Moth Queen, Pale Twin and Last Lamplighter.
- The sizes, frame guides, file names and folders (`art/cards/<id>.png`, `art/creatures/<id>.png`) are kept exactly from the first build.
- `ART.md` gives Codex the opening paragraph it used in all its earlier prompts, word for word. It also asks for a progress list so a stopped run can carry on, and two preview sheets showing the new pictures beside the old ones.

**My check**
A short script checked the list against `pilot/data` and `game/assets/art`. Every card and creature without a painting is in it once, with nothing extra and no mended forms. The references are exactly the 40 paintings the game keeps, and the counts stated in `ART.md` are right. I also tested it on a broken copy, and it caught a missing card, an extra mended card and a missing reference. The script is `%USERPROFILE%\AppData\Local\Temp\claude\f19dc5029dbf70e5\37660157-a47c-47c9-989a-83d24ed3b130\scratchpad\check_order_005.py`, in the scratchpad, so it won't last.

**What John should know before he runs it**
1. **The new game looks for its pictures somewhere else.** It loads `cards/<id>.png` and `enemies/<id>.png` from `pilot/assets/pictures`, which is empty for now. The order keeps the first build's folders, as the brief said, so whoever puts the paintings in must rename `art/creatures` to `enemies`. That applies to the 40 that fit as well.
2. **The new game will squash every painting.** Its card table stretches each picture to fill its box, and the boxes aren't the paintings' shapes:
   - a card's picture box is about 136 by 54;
   - a creature's box is its slot's width by 150 tall.
   The paintings are right at the first build's sizes, so this needs fixing in the table, not in the art. `STYLE.md`'s on-screen sizes also still describe the first build.
3. **I changed one thing in the style guide.** Its pointer "as `START-HERE.md` says" now says `ART.md`, because in this folder `ART.md` is the order.
4. **I added two instructions the earlier orders didn't have:**
   - Cards are to be saved as plain RGB, the way the game keeps them. Last time, more than a third of the cards' size was an empty alpha channel.
   - Blasting Charge is described as a plain historical mining picture from the start, because the image tool refused Black Powder last time.
5. **Some old paintings are close to new cards.** The game no longer uses 47 card paintings and 5 creature paintings. A few are near some of the new cards: Feel Your Way and Feel the Way, Snuff Out and Snuff the Wick, Pocket Chisel and Point Chisel, Silt Leech and Pale Leech. The order paints all 57 fresh, as the brief said.
6. **It's a long run.** Order 004's 72 cards took 46 minutes. The folder is 52 MB because it carries the 40 reference paintings.

Nothing outside the order folder and its Desktop copy was changed.
