# Wickstand's Chamber Builder, Chapter 7

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given Wickstand's folder with the chamber's contract committed as `e329d10`, its standing orders, and the brief in `brief.md`, which it read from that file, word for word. It was cut off once by the usage limit, partway through, and resumed after the reset. The harness's counters at its hand-back stood at 118 tool uses, 573,610 tokens and 1,522,833 ms, about 25 minutes of work. What it said, word for word:

---

The chamber is done. The code behind the contract is in, every test passes in both presets, and the five golden fingerprints are saved. Nothing is committed.

**How long the tests take** (`ctest`, timed over three runs each):

| Build | Before the chamber | Now |
|---|---|---|
| Debug | about 1.1 s | about 2.2 s |
| Release | not measured | about 0.85 s |

- **The new tests** account for 0.9 seconds of the Debug time: 0.48 for the chamber, 0.32 for the golden runs and 0.09 for the oil.
- **The earlier tests** went from 0.93 to 1.19 seconds, since their whole runs now step through a chamber.
- **My first plain version** took 4.4 seconds, much like the contract writer's four. Three things brought it down:
  - The rock helper the systems share no longer holds a vector. In Debug every vector costs a heap allocation even when empty, and four systems were building one every step. It also reads the chamber only when first asked something.
  - A run hashes the wall and stalagmites once, when it lays them out, since nothing in play changes them. A fingerprint went from 5.4 to 0.5 µs.
  - The wall's waves are worked out by turning each one way by way, instead of 1,800 sine calls. Laying out a chamber went from 145 to 43 µs.

**The rules:**
- **New files:** `src/rules/chamber.h` and `chamber.cpp` hold `wallReach`, `layChamber` and the rock checks. `layChamber` keeps the stalagmites in order from left to right, so the ones near a body are found quickly.
- **Oil:** `takeOil` is in `loot.cpp`, and a step runs it after the sparks. The lamp adds 20 pixels for each lamp's oil taken.
- **Walking and crowding:** the caver's walk, the crawlers' spawning and movement, and the bite all keep bodies out of rock.
- **Headers:** no public part changed. The only header change is a private member in `run.h` that holds the layout's hash.

**Choices the contract left open:**
- A crawler with a stalagmite dead ahead turns to its own left. With two in its way, it turns from the nearer one. Crawlers also turn aside while closing in on a fallen caver.
- Whether a new crawler is an elder is now drawn before its spot, so the spot is checked against its own size. That changes the order of draws from the play stream.
- Each draw has an 18% chance of a big stalagmite, as in the prototype. Big ones are turned away more often, so 16.8% end up big.
- **Decision for you:** the count of two lost cavers is a constant in `chamber.cpp`, because `tuning.h` has no field for it and I couldn't change its public parts. I'd move it into `tuning.h` (yes/no?).

**The look:**
- **Wall and stalagmites:** the rock beyond the wall is dark, with its face lit where the light reaches. Stalagmites are lit inside the light and dim outside it.
- **Lost cavers:** each lies beside its lamp, which glints in the dark out to the range the design gives for eyes, until its oil is taken.
- **Banner:** "Someone else's lamp. You take its oil." shows at twice the size, fades out over 3.5 seconds (the prototype's timing), and waits while the cards are up. The words are in `words.h`.

I checked the look with pictures taken under the offscreen driver: the title, the stalagmites, the glint, the banner, and the caver against the wall.

**Golden runs:** Debug and Release reach identical fingerprints. I traced `walk_along_the_wall` to confirm that it really reaches the wall and slides along it in this chamber.

**Documents:** in `AGENTS.md` I updated the test time and added notes on what makes a step slow in Debug and on the cached layout hash. In `docs/ARCHITECTURE.md` I updated the folder table and the paragraph on fingerprints.

**To check it:**
1. From the folder, run `cmake --build --preset windows-debug` and `ctest --preset windows-debug`, then the same with `windows-release`.
2. Play the Debug build. Walk toward a glint in the dark to find a lost caver, step up to it for the banner and a wider light, then walk out to the wall.

I also ran the game unseen and silent from both builds for a few seconds, then stopped it; no game process is left.

**A slip:** early on I wrote two scratch files outside the folder, a helper script in the session's temp folder and a test log in `%TEMP%`. I deleted both once I noticed. Later scratch work, including a build of the previous commit for the before timing, went in the ignored `out` folder and is cleared too.

Files are in `C:\LCPPBBG\WITH AI\wickstand`:
- `src\rules\chamber.h`
- `src\rules\chamber.cpp`
- `src\look\look.cpp`
- `tests\records\` (the five `.fingerprint` files)

**A correction, 20 November 2026.** Chapter 7's writer checked these counters against the transcript. They cover only the builder's second sitting: its first, cut off by the five-hour usage limit, took 105 tool uses and about 19 minutes. The whole job was about 44 minutes and 223 tool uses. The tokens are right.
