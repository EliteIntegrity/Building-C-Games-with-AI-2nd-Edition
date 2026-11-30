# The Builder's Report, Chapter 18

A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only the game's folder in its own working copy, on the `content` branch, with the standing orders, the documents they point to, and the brief, on 11 November 2026. It worked at the same time as the run builder and the table builder, and finished before the account's usage limit stopped the other two. When it finished, its counters stood at 44 minutes, 138 tool uses and about 514,000 tokens. Its report, word for word:

---

I've written the content: 57 new cards, 16 new enemies and 16 new finds, all in the three data files and nothing else. CheckAll ends in **FAILED**, because two start-screen tests count the enemies in the data and any new enemy breaks them. Those tests belong to the run builder, so I left them alone, as the ownership table says.

## The blocker
`tests/screen/run/StartScreenTests.cpp` pins the fight count:
- Line 37 expects 6 fights; the data now gives 22.
- Line 64 expects 12; it's now 28.

The checks after them (which fight is fifth, "1 of 2" pages) assume the old roster too. The fix: count the fights from the catalog, and find the dummy's fight by its id instead of its place.

## What's in the data
New entries go after the existing ones in `cards.json`, `enemies.json` and `finds.json`; no existing line changed. One merge note: the run builder adds the starters' mended forms to `cards.json`. If they also add theirs at the end of the list, git will flag a small, easy conflict there.

- **Cards: 72, 12 in each of the six groups** (the design asks for about 60, so there's room to cut):
  - **Picks and hammers:** Double Blow, Wide Swing, Break Rock, Sledgehammer, Hail of Stones, Find the Seam, Steady Rhythm, Black Powder
  - **Ropes and bracing:** Timber Prop, Snare Line, Squeeze In, Bowline, Sure Footing, Cairn, Field Dressing, Hold the Line, Dig In
  - **Lamp work:** Lantern Swing, Light the Way, Shield the Flame, Raise the Lamp, Look Around, Lamplit Blow, Shine the Lamp, Good Light, Burning Bright
  - **Dark work:** Hold Still, Feel Your Way, Wild Swings, Ambush, Listen, Unseen Blow, Eyes Adjust, Thrash, Snuff Out, Embrace the Dark
  - **Chisels and hooks:** Drive the Wedge, Barbed Hook, Notch, Pocket Chisel, Stone Chips, Hidden Hook, Scatter Spikes, Grapnel, Hook and Haul, Chisel Flurry, Splitting Wedge
  - **Gear:** Billy Can, Bullseye Lens, Carbide Lamp, Deadfall, Climbing Harness, Tripwire, Tally Stick, Sling, Trotline, Whetstone
- **Enemies: 20.** These are the ten the roster still needed, plus six of my own:
  - **Cave Cricket** (upper caves): its chirp leaves you Exposed.
  - **Silt Leech** (flooded middle): causes Bleed, and drinks to heal.
  - **Gloom Lurker** (the deep): pounces once the Light hits 0.
  - **Pitch Ooze** (the deep): splits into two **Pitch Drops** below half health.
  - **The Great Olm** (hard fight): heals every turn, and regrows once below half.

  The upper caves only cycle. Everything from the flooded middle down, plus the hard fights and the boss, also chooses by chance. There's one boss, the design's.
- **Finds: 24.** John's flask is the **Hip Flask**: "[...]" Between the finds and the Gear, every moment and perk in the format gets used.
- As asked, no zones and no mended forms. I didn't touch `tuning.json`.

## How I checked it
- The untouched tree passed CheckAll on all three presets first.
- With the new data, the loader finds no problems. Leaving out only the two start-screen tests, all three presets pass everything, AddressSanitizer included. The game starts on the new data offscreen, and the runner plays.
- A throwaway harness played every new card, find and enemy through the real rules, and each did what its text and the design say.
- A text checker wraps words the way the screen does. Every new card's text fits on a full-size card and in a six-card hand, which Kept cards make common. Three need a fifth line in a seven-card hand. The design's own Flare and Night Eyes already overflow at six.
- A rough bot gave sane placeholder numbers. I shrank the Pitch Ooze and toughened the Lamp Thief because of it.

## What I'm least sure of
1. **The Hip Flask makes stalling pay.** A player who only braces against a lone Drip Bat, Cricket or Wick Moth climbs from 30 to 50 health in about 20 turns. Without the flask they gain nothing. Healing only while the lamp is lit doesn't stop it, because Trim the Wick relights. Even "heal while lit, then lose 1 Light" still gains about 12 health in 20 turns. The Dark's +2 can't break the starting deck's Guard against weak hits, so it's a rules question for you, not a data fix. I wrote the flask as John described.
2. **The Gas Pocket survives its burst** and swells again, each burst bigger than the last. Having it die would mean it hitting itself for its own health, the kind of clever entry `ARCHITECTURE.md` warns against.
3. **Some intentions read oddly.** A trick's intention shows its first number, so the Unlit's Smother reads "Trick 0", and the Gas Pocket's Seep shows its Might, not the Light it takes.
4. **The Lamp Thief puts the fight in the Dark by turn 3,** and relighting feeds its Might. The dilemma is intended, but it may feel unfair.
5. **The Lost Prospector keeps you Shaken all fight,** which hurts multi-hit cards badly.
6. **The Walking Stick heals when you reach a place,** which only the run will trigger. I don't know how it will apply a find's effect outside a fight.

Every number is a placeholder for Chapter 27.

## Choices I made without being told
- Status wording follows Flare: "Exposed for 2 turns".
- Sling and Deadfall say "Start each turn…" instead of Belay Rig's longer "At the start of each of your turns", so their text fits a six-card hand.
- Splitting Wedge costs 3 for 12 Bleed, rather than being used up.
- Ids drop "The": `lamp_thief`, `great_olm`, `unlit`.
- I avoided ids the tests rely on the data not having: `lost_map`, `no_such_card` and `dummy`.

## For `AGENTS.md` after the merge
A card's text must fit four lines of 23 characters on a full-size card, and 18 characters per line in a six-card hand. A trick's intention shows its first effect's number.

The harness and checker are in `C:\LCPPBBG\WITH AI\game-content\out\content-check\`. It's git-ignored, so delete it whenever you like. Nothing is committed.
