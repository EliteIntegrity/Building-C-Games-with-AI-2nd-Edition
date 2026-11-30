# The Data Builder's Report, Chapter 19

26 November 2026. A fresh builder, from `brief.md`, in `pilot-content` on the branch `content`, one of the two merge-day builders. The harness's counters: 96 tool uses, about 36 minutes and 301,319 tokens. What it said, word for word:

---

I've done all four parts of the brief, in `data/` only. `.\check.ps1` fails, at the Debug preset's test program, so it ran nothing after that. There are two failures: the merge's known one, and one that pinned two of the design's card texts I had to change. Nothing is staged or committed.

## What I wrote

- **Where every enemy fights** (`data/encounters.json`): 26 encounters, and all 24 enemies have a place. I placed Chapter 18's extras as its builder meant. I removed the run builder's four stand-ins (`crawler_and_bats`, `worm_and_bats`, `mother_and_worm`, `the_mother_below`); no test or record names them.

| Zone | Fights | Hard fights |
|---|---|---|
| Upper | Pale Crawler; two Drip Bats; two Wick Moths; Rock Mimic; Cave Spider; Cave Cricket; three Dust Beetles | Moth Queen |
| Flooded | Tunnel Worm; Glowworm Swarm; Gas Pocket; Glowworm Swarm with a Gas Pocket; Silt Crab; Pale Leech | Swarm Mother; Lamp Thief |
| Deep | Blind Eel; Lost Prospector; Stone Eater; Pale Listener; Cave Shade | Deep Warden; two Pale Twins |

  The bosses, each equally likely: The Unlit alone, The Unlit with a Wick Moth, and the Last Lamplighter.
- **Mended forms** (`data/cards.json`): all 70 cards that can be offered now have one, so the file holds 146 cards. Each is named with a "+" and keeps its card's kind, keywords and effects. It has bigger numbers, or for 10 of them (mostly Gear) a lower cost.
- **Discoveries** (`data/discoveries.json`): four new ones bring it to eight. The Hanging Lamp (trim the lamp, or take a Lamp Oil), A Roll of Tools (a Heavy Hammer or a Chisel Strike), The Sump (lose 7 health for a find) and The Coin Ledge (pay 20 silver to heal 12, or take 35 and lose 5 health). Each has an option that can always be taken.
- **The boss's name** (`data/enemies.json`): "Unlit" is now "The Unlit".

## How much fits on a card in the hand

A card in the hand is 150 by 200. The text under the picture gets 134 by 86 units:
- **Small:** 3 lines of 11 characters.
- **Tiny:** 4 lines of 14 characters.

That still holds if the real font's lines are a unit taller. I measured it with a throwaway harness in my scratchpad, which draws every card through the table's own `drawCard()` and measures as the recording canvas does.

Before my changes, 9 texts ran off the bottom of the card. I shortened them: Flare, Night Eyes, Blasting Charge, Embrace the Dark, Magnesium Flash, Rock Sack, Take Cover, Tin Whistle and Trotline. Now all 146 texts fit, 43 of them in Small and 103 in Tiny, mended forms included.

I kept "Used up" and "Kept" in the texts. The reward and trader screens show a card's keywords only through its text, so the hand prints them twice.

A second harness fought every encounter from 100 seeds with the simplest play. Every fight ended. With the starting deck, every ordinary fight was won at least 96% of the time.

## What I'm least sure of

1. **The design's own wording.** Flare is now "Set the Light to 10. Expose every enemy. Used up", which brings in the verb "Expose". Night Eyes is now "In the Dark, take no extra damage, and hit for 2 more". Rock Sack and Tin Whistle say "Each turn," where Belay Rig keeps "At the start of each of your turns". The longer wording doesn't fit.
2. **Which zone each hard fight is in.** The design gives none, so I ordered them by how hard the Chapter 18 builder found them. The Moth Queen is the only upper one, so she's the only hard fight at level 4.
3. **The Unlit's company.** I first gave it the Lost Prospector, which suits the story best. But with one of every card, that boss was won only 6% of the time, against 24% for The Unlit alone. With a Wick Moth it's 17%, close to the Last Lamplighter's 28%.
4. **"The Unlit" before the other builder's work merges.** In my working copy the screens put "The" before a name, so the log reads "The The Unlit…". The other builder's brief says those sentences mustn't double it.
5. **Every mended number** is a placeholder for Chapter 27.

## What `.\check.ps1` said

`check.ps1 FAILED: the windows-debug preset failed`. That's 2 of 551 test cases:
- **"After a hard fight come more silver, a find, and the offer"** is the merge's known failure, and was the only failure before I changed anything.
- **"The design's other cards are in the data, as the design has them"**, in `tests/engine/DesignCardTests.cpp` at line 100, fails only because it pinned the old Flare and Night Eyes texts. I left it alone.

I then ran every preset as AGENTS.md describes for a contract job. All three build, the 8 checks besides the two test programs pass, and `book_tests.exe` passes. `tests.exe` fails just those two test cases in Debug, Release and ASan. The Debug `tests.exe` takes about 63 seconds, as it did before. To time it I briefly stashed my changes and popped them straight back.

## Decisions for you

1. **Card names don't fit their box.** It's 110 units wide, so 12 characters at Tiny, and 64 names are longer. Three of them are the design's own, Trim the Wick, Chisel Strike and Chalk the Wall, plus their "+" forms, so data alone can't fix it. A second name line would leave the text only 3 Tiny lines, unless the picture gives up 12 units. That's for the code builder. Blasting Charge's "Attack, Used up" line is also 1 unit too wide.
2. **The design-card test.** Should the code builder update its Flare and Night Eyes texts, or should I go back to the old texts, which don't fit?
3. **Lamp Thief.** The design calls it "The Lamp Thief". Should it get its "The" as The Unlit did?

The two harnesses are `<scratchpad>\fit\fit.cpp` and `<scratchpad>\fit\fights.cpp`.
