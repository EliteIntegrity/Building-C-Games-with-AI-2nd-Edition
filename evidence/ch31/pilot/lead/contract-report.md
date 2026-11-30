# The Contract Writer's Report, Chapter 31

30 November 2026, 01:43. The fresh contract writer, from `contract-brief.md`, in `C:\LCPPBBG\WITH AI\pilot-supplies`, on `supplies`. It waited for the lead's check of the untouched copy, which passed on all four presets and in the browser at about 01:12, before it changed anything. The harness's counters: 245 tool uses, 3,168,029 ms (about 53 minutes) and 486,724 tokens. What it said, word for word:

---

I've written the contract for Chapter 31 on `supplies` in `C:\LCPPBBG\WITH AI\pilot-supplies`, uncommitted. All three Windows presets build, every check except the two test programs passes in each, and exactly Chapter 31's 16 new cases fail with the stand-ins in. Its 17th case, the golden records hashed after every choice, already passes. `.\check.ps1` stops at windows-debug's `tests`, as a contract job's should. The book's tests pass, and the web preset wasn't reached.

**Your decision needed:** one earlier contract test can't pass once the builder's code goes in. In `Chapter26RunTests.cpp`, the case "A run's allowed() is every Choice it allows but the dev screen's, in its phase's order" fails with my throwaway code. Its own helper, `runOrder()`, lists an offer's Choices as Skip then Take only. Its runs meet the real Lamp Oil and Flare, so they reach offers with PackCards. I changed none of it. I recommend you let `runOrder()` add each PackCard after the TakeCards, with its hash rewritten. Without that, the builder can't pass `.\check.ps1`. Yes or no?

**What the contract says**
- **The pack:** `PACK_SIZE = 2` is in `RunView.h`. The run's setup, state and View each hold `pack`, card ids in the order packed, and `newRun()`'s is empty. `checkRunSetup()` refuses more than 2 cards, or a card the catalog hasn't got or that isn't Used up.
- **Packing:** the new Choice is `Choice::packCard(place)`, record line `pack 1`. It's allowed in the Reward phase for a Used-up card while the pack has room. It adds a `CardPacked` event (id only), clears the offer and goes to the Map phase. It draws no random number. `allowed()` lists the packs after the takes, by place.
- **A fight's supplies:** the setup gains `supplies`. After `FightStarted` and the shuffle, before the FightStart moment, each comes into the hand with `CardAdded`, numbered from the deck's size. The fight's state and View hold the supplies' card numbers. Supplies stay in the hand as the turn ends, as Kept cards do.
- **Run and practice fights:** a run's fight gets the pack as its supplies, and a practice fight or the dev screen's gets none.
- **After the fight**, won or lost, each supply that was played leaves the pack, and the rest stay in order.
- **Nothing that was there changes:** `RULES_VERSION` stays 4. A run that packs nothing, or a fight with no supplies, is described and hashed exactly as before.

**Where the brief left me a choice**
- **A supply that isn't Used up:** I ruled it out where the fight's setup is checked, so a fight can never have one.
- **No event after the fight:** the fight's own Played and UsedUp events already say it, of a card the View marks as a supply. That's how a find that breaks in a fight is broken in the run with no event, and the run's View shows the pack.
- **The words** are in `Words.h`: `PACK` ("Pack"), `SUPPLY` ("Supply"), `packWords()`, `packingWords()` and `packedWords()`, worded as you gave them. "The Supplies" in `docs/WORDS.md` says where each is shown. The reward's line shows at every offer, so a full pack says it's full. The map screen shows "Lamp Oil goes in your pack." as it shows a card joining the deck. The card table's mark sits on the supply's face, turned with it.
- **Two moves to keep files to 500 lines:**
  - `Fight.h` was already at exactly 500 lines, so I moved the take-back reasons, unchanged, into a new shared header, `src/rules/TakeBack.h`, which `Fight.h` includes.
  - `tests/CMakeLists.txt` would have reached 505, so I moved the book tests' program, word for word, into `tests/BookTests.cmake`.
- **The hash list:** the golden records' hashes after every choice, 198 of them from no choice to the last, are in `tests/contracts/Chapter31Steps.txt`. The two runs' come from the runner as built at aa22c95. That runner prints no hash for a fight still going, so the fights' come from a throwaway program linked against the aa22c95 libraries. Each record's last hash matches its `.hash` file.
- I didn't change `docs/DESIGN.md`. Its facts all hold, including that the journal page's offer is the same Reward phase.

**How each test was proved**
- I wrote throwaway code that passed all 17 cases. With it in, the only earlier test that failed was the Chapter 26 one above.
- I planted 18 mistakes, one or two per case, and each case failed on its own mistake. For example:
  - a pack of 3 allowed;
  - no `CardPacked` event;
  - packs listed before the takes;
  - a pack line always written, which broke the golden hashes;
  - the bot packing;
  - supplies discarded at the turn's end;
  - played supplies kept in the pack;
  - `pack` read back as `take`, which broke the save-and-load case;
  - Pack buttons ignoring a full pack;
  - every Lamp Oil marked as a supply;
  - the show not saying a card was packed.
- A throwaway scan of 60 bot runs with the real data showed every situation the tests set up happens in the real game. That includes a full pack at an offer with a Used-up card, and a supply in the hand beside the same card drawn from the deck.
- The throwaway is gone. The stand-ins left are the words in `src/words/Supplies.cpp`, which say nothing, and the new cases in the six switches the web build's -Wswitch needs.

**Left for the builder:** the rules (setup, allowed, the fight's start and turn end, the View, after the fight, the description and the record line), the words, the reward's Pack buttons and line, the map's line, the card table's mark, and the runner's show. The reward screen is cramped: the cards end at y 510 and the skip line starts at 528.

**Two more things for you, both optional:**
1. Should the runner's show also mark supplies in a fight's hand? The brief didn't ask, but it's one line. I'd say yes.
2. Should `CardPacked` play a cue? No cue is asked for. I'd reuse the card-gained sound.

The new files are in `C:\LCPPBBG\WITH AI\pilot-supplies`:
- `src\rules\TakeBack.h`
- `src\words\Supplies.cpp`
- `tests\BookTests.cmake`
- `tests\contracts\Chapter31Tests.cpp`
- `tests\contracts\Chapter31FightTests.cpp`
- `tests\contracts\Chapter31TellTests.cpp`
- `tests\contracts\Chapter31Helpers.h`
- `tests\contracts\Chapter31Helpers.cpp`
- `tests\contracts\Chapter31Steps.txt`

`docs/HANDOFF.md`, `docs/MAP.md` and `tests/contracts.sha256` are rewritten to match.
