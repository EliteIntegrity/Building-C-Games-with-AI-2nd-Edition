# The Builder's Report, Chapter 18

26 November 2026. A fresh builder, from `brief.md`, in `pilot-content` on the branch `content`, one of three builders working at once. The harness's counters: 69 tool uses, about 24 minutes and 281,503 tokens. What it said, word for word:

---

I wrote 58 cards, 20 enemies and 17 finds, all in `data/`. They load with no problems, but `.\check.ps1` fails, on exactly one assertion. It's in the run builder's file `tests/engine/DesignCardTests.cpp`, line 109, which I can't touch:

```cpp
CHECK(catalog.cards.size() == designCards().size() + 3);
```

It expects only the design's 15 cards, so any new card breaks it. Because the debug preset fails, `check.ps1` stops there and runs nothing after it. So I ran all three presets as AGENTS.md describes for a contract job. In debug, release and ASan alike:
- Every preset builds.
- The 8 checks besides the two test programs all pass.
- `book_tests.exe` passes (130 tests).
- `tests.exe` fails only that one assertion (406 of 407 test cases pass).

Only three files changed, all by additions: `data/cards.json`, `data/enemies.json` and `data/finds.json`. Nothing that was already there was altered, and nothing is staged.

**What I wrote**
- **Cards (73 in all, 58 new):** about 12 in each of the design's six groups.
  - Picks and hammers: Single Jack, Double Jack, Sledgehammer, Crowbar, Follow Through, Scree, Spit and Grip, Blasting Charge.
  - Ropes and bracing: Shore Up, Sure Footing, Abseil, Boulder Wall, Catch Your Breath, Double Knot, Clove Hitch, Hold Fast, Take Cover.
  - Lamp work: Aimed Blow, By Lamplight, Lantern Swing, Polish the Glass, Turn Up the Wick, Burn the Oil, Magnesium Flash, Light the Way, Limelight.
  - Dark work: Knife in the Dark, Strike Unseen, Feel the Way, Hide in the Dark, Eyes Adjust, Night Work, Lights Out, Snuff the Wick, Close the Shutter, Embrace the Dark.
  - Chisels and hooks: Point Chisel, Barbed Hook, Splinter, Handful of Hooks, Hook and Line, Stone Saw, Feather and Wedge, Chip Away, Unseen Hooks, Gaff Hook, Open the Seam.
  - Gear: Carbide Lamp, Hobnail Boots, Whetstone, Polished Mirror, Smoked Goggles, Ear Trumpet, Rock Sack, Trotline, Padded Harness, Leather Apron, Tin Whistle.
  - Rarities across all 73: 33 common, 25 uncommon, 12 rare, plus the 3 starters.
- **Enemies (24 in all, 20 new):** the design's ten, plus extras for choice. The data says nothing about where each appears; I note what each extra was meant for so you have it after the merge.
  - Upper caves (cycles only, as the design says): Wick Moth, Rock Mimic, Cave Spider, plus Cave Cricket (teaches Shaken) and Dust Beetle (meant in threes).
  - Flooded middle: Glowworm Swarm, Gas Pocket, plus Silt Crab and Pale Leech.
  - The deep: Blind Eel, Lost Prospector, plus Stone Eater, Pale Listener (gains Guard whenever you play a card) and Cave Shade (gains Might whenever the Light falls).
  - Hard fights: Lamp Thief, Deep Warden, plus Moth Queen (calls Wick Moths) and Pale Twin (a pair; the one left alone wails for Might).
  - Bosses: Unlit, plus Last Lamplighter, which keeps the Light high and grows stronger in the Bright, a counter to dark decks.
  - Every enemy from the flooded middle down picks some moves by chance.
- **Finds (25 in all, 17 new):** John's flask is the **Seep Flask**, "Heal 1 health at the start of each turn". The others are Chalk Bag, Blasting Caps, Rusty Hooks, Oil Can, Leather Sling, Oilskin Coat, Shuttered Lantern, Tin Reflector, Field Notebook, Smelling Salts, Obsidian Charm, Knotted Cord, Tally Stick, Glowworm Jar, String of Bells and Echo Whistle.

**How I checked it**
- I built a throwaway harness in my scratchpad (not in the repo) from the real sources and the tests' own helpers. Every enemy, alone, in twos and in threes, fought with both decks and every find, from 3 seeds each: 11,232 fights. All of them ended, and their events added up.
- Tests in it confirmed that each new enemy's special behaviour, and the Seep Flask and Obsidian Charm, do what their descriptions say.
- I used it to nudge the numbers into line with the existing Tunnel Worm and Swarm Mother. With the starting deck and the harness's simple player, every upper-caves foe is beaten every time. The hard fights cluster around the Mother: she's beaten 9% of the time, the Lamp Thief 17%, the Pale Twins 15%, the Moth Queen 52%, and the Deep Warden never. With every card, the Unlit and the Last Lamplighter are beaten about 30% of the time. These are placeholders for Chapter 27's balance runs.

**What I'm least sure of**
1. **The Gas Pocket's Burst.** It hits you, puts the lamp out, then deals itself 999 damage, because the vocabulary has no word for "it's gone". This uses only existing effects, but it's the closest thing to a clever entry I wrote. The fight log will read "Burst: 999…", and its death sets off death-triggered things such as the Drip Bats' frenzy and the Tally Stick. The alternative is to drop that last effect, so it keeps swelling and bursting until it's killed.
2. **Two names drop the design's "The".** I named them "Lamp Thief" and "Unlit", because the screens put "The " in front of enemy names themselves ("The right Drip Bat's Swoop"). Otherwise they'd read "The The Lamp Thief's Grab", but the enemy's box now says just "Unlit".
3. **Every number.** They were only checked against the harness's simple player.
4. **A rules detail behind two of my numbers.** An enemy that makes you Exposed needs 2 points for it to matter, because 1 point runs out at the end of your own turn, before anything hits you. So Shriek and Glare give 2.
5. **Aimed Blow** does nothing below 4 Light. That's on purpose, but it is a dead card in the Dim.

**Decisions for you**
1. **The count check.** The run builder's line 109 needs to stop counting every card in the data, for example by checking only that the design's cards are there. Until it does, `check.ps1` fails. Should I ask for that, or will you take it to the run builder?
2. **Test time.** The run builder's "every card with each find" test grows with cards × finds. `tests.exe` went from 5 s to 22 s in debug, and from 65 s to 136 s in ASan. AGENTS.md's "about 40 seconds" for `check.ps1` will be out of date; that test could use fewer seeds.
3. **The Gas Pocket:** should it burst itself to death, or keep cycling?
4. **What's left out on purpose.** There are no finds for silver, rests or the map, beyond the existing Brass Compass, because a trigger can't use `place_entered` yet. There are no junk cards for enemies to slip into your deck either, since a card must have a rarity and would then turn up among the rewards.
