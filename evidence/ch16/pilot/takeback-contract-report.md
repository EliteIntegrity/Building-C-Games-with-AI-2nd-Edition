# The Contract Writer's Report, Taking a Card Back (Chapter 16)

26 November 2026. A fresh contract writer, from `takeback-contract-brief.md`, on the branch `pilot` before the three builders split up. The harness's counters: 61 tool uses, about 20 minutes and 268,926 tokens. What it said, word for word:

---

I've written the take-back contract, and it's ready for your review. Nothing is staged or committed, and I didn't touch the other three working copies, `C:\_tools`, the Desktop, or the network.

**What I wrote** (in `C:\LCPPBBG\WITH AI\pilot`)
- **`src/rules/Fight.h`**: the names the brief asked for, `canTakeBack()` and `takeBack()`, plus the reason for a refusal: `takeBackRefusal()`, returning a `TakeBackRefusal` with a reason (`TakeBackReason`), the card, and a sentence for the screen. There's a new paragraph on the rules in the fight's big comment, and the comments on `events()` and `choices()` now leave out what was taken back. It's 484 lines.
- **`src/rules/TakeBack.cpp`**: stand-ins that do nothing, so every program builds and the tests can run and fail. I added it to `src/rules/CMakeLists.txt`.
- **`tests/contracts/Chapter16TakeBackTests.cpp`**: 12 tests with real numbers, covering everything on the brief's list. The file came to 615 lines with its helpers, so the helpers went into `Chapter16TakeBackHelpers.h` and `.cpp`, in a namespace of their own. All three are in `tests/CMakeLists.txt`.
- **`tests/contracts.sha256`**: written again for the new files and the changed `Fight.h`.

**Proof**
- **Throwaway code:** I put working take-back code behind the header and all 407 tests passed.
- **Planted mistakes:** I then planted 20 mistakes in that code, one at a time, and each was caught. They included not putting back the enemies, finds, statuses, Gear, events, choices or card numbers, a card going back to the wrong place in the hand, the wrong reason order, the card named by its id, and ending the turn not being final.
- **Cleanup:** after that I put the contract back. `Fight.cpp` is unchanged, and no throwaway code is left in the folder.

**The contract job's check from AGENTS.md**
- Every preset builds, and all 8 checks other than the two test programs pass in each.
- `tests.exe` fails exactly the 12 new take-back tests, all because the stand-ins refuse every take-back and give no reason. The other 395 pass, the golden records included.
- `book_tests.exe` passes, with only its 4 known expected failures.

**What I chose that the brief didn't say**
1. **Dev commands can be taken back too,** since they never show anything new. The first build's uncopied Chapter 14 test, "A dev command can be taken back, since it shows nothing new", agrees. One made after a card that drew can be taken back, but the card can't.
2. **What actually happened is what counts,** not what the card could do:
   - Thrown Rock against a single enemy is refused, because it still draws a random number.
   - A draw from two empty piles is allowed, and so is a random effect whose condition didn't hold.
   - A Light gain at 10 is allowed. A find or enemy trigger that raises the Light makes the card refused.
3. **The reasons are checked in this order:** the fight is over; nothing played this turn; drew a card; used a random number; raised the Light. So Trim the Wick "drew a card", as in your example.
4. **The words:**
   - "The fight is over."
   - "Nothing has been played this turn."
   - "Trim the Wick drew a card." (always "a card")
   - "Thrown Rock left something to chance."
   - "Lamp Oil raised the Light."

   The card is always the one played, even when a trigger did it. The rules write the sentence from the catalog's name.
5. **A take-back isn't a choice:** it makes no event and goes in no record. It also puts back the number the next added card will get.

**Left for the builder:** the code behind the header, which can stay in `TakeBack.cpp`, and the screens' button and key.

**What the contract couldn't settle**
- **The run:** the run branch's contract is on its own branch, so I couldn't add a take-back to the run's front or the run's record. I looked at that branch's file list through git, read-only, to copy its stand-in style and foresee clashes.
- **Saving:** the game has to save again after a take-back.
- **Second check:** the book's `Chapter12UndoTests.cpp` and that Chapter 14 test can be copied in once the code exists.
- **Merging:** `tests/CMakeLists.txt` and `src/rules/CMakeLists.txt` are the run builder's files, and the run branch also changes them and `contracts.sha256`. The clashes are small, and the hash list needs writing again after the merge.

**For AGENTS.md at the merge** (AGENTS.md and `docs/` are frozen just now, so I left them alone): the take-back's rules; that `TakeBack.cpp` holds stand-ins; and that the book's take-back tests still aren't copied.
