# The Builder's Reports, Chapter 3

One fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only the game's folder on its `prototype` branch, the standing orders and the brief, on 10 November 2026. The three follow-ups went to the same instance, as one evening's session. Each report is word for word.

## Step 1: The Brief

It took 71 minutes, 151 tool uses and about 529,000 tokens. Afterwards the prototype was 4,880 lines in 16 files, the largest being `game.cpp` at 1,510.

---

The prototype is playable: the caver (50 health) against the Pale Crawler (24), with your deck, 3 Stamina and five cards a turn, and the Crawler's bite, bite, hunker pattern always shown above its head. You click a card and then the Crawler to play it, and End Turn hands over to the Crawler. Nothing is committed.

**What I changed**
- **`src/main.cpp`**: it now runs the card game. The window can be resized and the picture keeps its shape, with black bars. Starting it with `--shots <folder>` plays a scripted fight in a hidden window and saves ten pictures instead.
- **New files in `src/`**:
  - `battle`: the rules only. Your numbers sit in `Tuning` in `battle.h` and in the tables at the top of `battle.cpp`.
  - `game`: the screen, the animation and the mouse and keys.
  - `art`: the cave, the caver, the Crawler and the cards, all drawn in code.
  - `canvas` and `font`: smooth shapes and a font I made, because adding a font library would need your OK. It does capitals only.
  - `sound`: the effects are made from sine waves and noise at startup, so there are no sound files.
  - `shots`: the screenshot script.
- **`CMakeLists.txt`**: lists the new files and turns on level 4 warnings (`/W4`). It builds with none.
- **`AGENTS.md`**: now covers the code layout, where the tuning numbers are, and how to take screenshots without playing.

**The details**
- The headlamp lights the scene. Each point of Light makes the cave and the Crawler brighter, and Trim the Wick makes the lamp flare and throw sparks.
- The Crawler is pale and eyeless, with twitching legs and moving feelers. It lunges when it bites, curls up with a blue shimmer while it has Guard, and collapses when it dies.
- Cards fly in from the draw pile and lift when you point at them. A dotted arrow runs from the chosen card to the pointer. Played cards go to the discard pile, and you can see the reshuffles.
- Damage numbers float up, along with how much Guard soaked. Health bars drain with a pale trail, and the Crawler's bar flickers to preview a hit.
- The screen shakes and flashes red when you're bitten. The End Turn button glows when nothing else can be played.
- Water drips from the stalactites and splashes on the floor.
- Pointing at things shows help boxes, and the end screen gives the fight's stats.
- Keys: 1 to 5 pick a card, Space ends the turn, Esc or right-click cancels a chosen card, R starts a new fight and M mutes.

**How I checked it**
- Clean Debug and Release builds with no warnings.
- I looked at every picture from the scripted fight, which covers the first hand, aiming, a hit, a bite, a hunker, the win and the loss. I used zoomed crops to fix things: the cards hid each other's text, the Crawler looked like a caterpillar on stilts, and the resting pick looked like a headband.
- At first a Debug frame took 30 ms to draw, which is too slow for F5 in Visual Studio. It now takes 3 to 5 ms.
- I also opened the real window, captured it, and closed it with its close button; it exited cleanly.

**Chosen without being told**
- Brace and Trim the Wick also play if you click the caver. Clicking the Crawler, as you asked, works for every card.
- Unplayed cards are discarded at the end of each turn, and Stamina resets to 3 rather than carrying over.
- The Crawler's Guard lasts until its next turn, the same rule as yours.
- Light starts at 0 and does nothing in the rules yet, because you didn't say what it's for.
- I left the `--shots` mode in the game as a checking tool. To drop it, delete `src/shots.*` and its few lines in `main.cpp`.

**Is it fun? The numbers say it can't be lost yet.** I ran 20,000 fights per strategy with the real rules code, in a throwaway program I've since deleted:
- **Attacking first** always wins, on turn 2 in 73% of fights. Trim the Wick cycles the deck fast enough to reach a fifth Pick Swing, and the Crawler never gets to hunker.
- **Bracing against bites** always wins, with about 49 of 50 health left. Two Braces (8 Guard) cover a 6-point bite with Stamina to spare.
- **Random play** always wins and never drops below 38 health.

Changing health alone, or bites up to 12, didn't produce losses with sensible play. The Crawler needs to live longer and bite harder than two Braces cover before it's a threat.

**Not checked**
- I couldn't hear the sounds. They're quiet and short, but give them a listen; M mutes them.
- I didn't click through by hand with the real mouse. The script drives the same click code, but not SDL's conversion of real mouse positions.
- I only tested at 100% display scaling.

To see the pictures, run the command in `AGENTS.md`, or open `C:\LCPPBBG\WITH AI\game\build\shots\01-first-hand.png` and the nine after it.

## Step 2: The Lamp (Follow-Up 1)

It took 16 minutes, 87 tool uses and about 104,000 more tokens (633,000 in the session so far). Afterwards the prototype was 5,098 lines, with `game.cpp` at 1,655.

---

The lamp is in. Each fight starts at 6 Light, and the lamp burns down 1 at the start of each of your turns after the first. At 3 or less you see only the kind of move the Crawler is planning, shown as fangs or a shield with "?". At 0 its plan is a "?" marked HIDDEN, and its bites do 2 more, so 6 becomes 8. Playing Trim the Wick mid-turn brings the plan back into view at once. Nothing is committed.

**What I changed**
- **Rules (`battle.h`, `battle.cpp`)**:
  - The lamp starts at 6, burns down each turn, and adds the extra damage in the dark.
  - A new `Battle::sight()` decides how much of the Crawler's plan you can see.
  - The four lamp numbers are in `Tuning`: `startingLight`, `lightBurn`, `dimLight` and `darkDamage`.
- **Screen (`game.*`)**:
  - The lighting follows the lamp: bright at 6, low at 3, nearly dark at 0, where the Crawler is a faint pale shape and the headlamp an ember.
  - A lamp gauge in the top left has a pip for each point of Light. The pip that burns out next turn flickers, a mark shows where it goes dim, and a line spells out what the dark is hiding.
  - Each burn shows "-1 LIGHT" with a sputter and a puff of smoke, and the turn banner says "YOUR LAMP BURNS LOW" or "YOU'RE IN THE DARK".
  - A bite in the dark shows "+2 IN THE DARK".
  - The help boxes never give away what the lamp hides, and the lamp's own help box explains the rules.
  - The end screen shows the Light left, and the turn counter moved to the top right.
- **Sound**: a new sputter for the lamp burning down.
- **Screenshot script**: it now lets the lamp burn down and saves 11 pictures, including the dim turn, the dark turn, a bite in the dark and the lamp relit.
- **`AGENTS.md`**: the lamp numbers, a rule that the screen must never show more than `sight()` allows, the new picture list, and a note that slow-frame counts vary from run to run.

**How I checked it**
- Clean build with no warnings.
- In the scripted fight I looked at every picture: 6 Light on turn 1, 3 on turn 4 (showing "BITE ?"), 0 on turn 7 (HIDDEN), a dark bite of 8 (health 44 to 36), and a Trim bringing "BITE ?" back.
- Speed hasn't changed: about 4 to 5 ms per Debug frame. The slow-frame count swung between runs, so I timed your committed version alternately with the new one, and both behaved the same. The swings come from other programs on the computer.

**Chosen without being told**
- I read "starts each fight at 6" as turn 1 having the full 6, with the burn starting on turn 2. If turn 1 should burn too, change the `turn_ > 0` check in `Battle::startTurn`.
- Light has no upper limit, so Trims can take it past 6.
- The Crawler's current Guard still shows in the dark. It's what the Crawler has now, not what it plans.
- The extra 2 applies to its bites, its only hits, when the Light is 0 at the moment it bites.
- The losing screen used to say "YOUR LAMP GOES OUT", which would now be confusing, so it says "THE CRAWLER WINS".

**Does Trim the Wick matter now? Not yet, going by the numbers.** I ran 20,000 simulated fights per strategy with the real rules, in a throwaway program I've since deleted:
- If you play Trim the Wick whenever you have it, the lamp never drops to 3 in any fight. It's free and draws a card, so there's never a reason not to play it, and two in the deck make up about 1 Light a turn.
- Even if you never play it, the 24-health Crawler is usually dead before the lamp dims. That happened in only 3% of fights when attacking.
- Hiding the plan costs a practised player nothing, because the Crawler always goes bite 6, bite 6, hunker 8. Only the +2 in the dark really hurts.

Any of these would make it a real choice: a longer fight (more Crawler health), a faster burn (`lightBurn = 2` dims the lamp in most longer fights even with Trims played), or a cost on Trim. At 1 Stamina, playing Trim every time did worse than never playing it, at least for the simple strategies I tested. I haven't changed any of your numbers.

**Not checked (step 2):** I still can't hear the sounds, including the new sputter. Six pictures from last time are still in `build\shots` (`05-spent`, `06-bite`, `07-second-turn`, `08-hunkered`, `09-won`, `10-lost`). I left them because I didn't make them in this job. The new set starts with `C:\LCPPBBG\WITH AI\game\build\shots\01-first-hand.png` and ends with `11-lost.png`.

## Step 3: Drip Bats and Card Rewards (Follow-Up 2)

It took 37 minutes, 160 tool uses and about 177,000 more tokens (810,000 in the session so far). Afterwards the prototype was 6,268 lines in 18 files, with `game.cpp` at 2,199.

---

Drip Bats and card rewards are in. Each fight now belongs to a run that goes on until you lose, and the deck grows by one card per win. Nothing is committed.

**What I changed**
- **Drip Bats**: two bats with 10 health each that swoop for 3 every turn. You click the bat you want to hit, and each has its own health bar and its plan shown above it. When one dies, the other screeches and turns angry: its eyes go red, its wings beat faster, its plan reads "ANGRY SWOOP 5", and it hits 2 harder. Enemies move one after another, and the headlamp swings to whichever one is moving or being aimed at. Water drips off the bats now and then.
- **The run**: the Pale Crawler first, then the Drip Bats, then alternating. After each win you see three of the four new cards and click one (or press 1, 2 or 3), and it joins your deck for the rest of the run. A loss shows fights won and cards in your deck, with Try Again (or R).
- **The new cards**: Heavy Hammer, Rope Line, Lamp Oil and Blind Swing, with your numbers and their own pictures. Blind Swing glows violet in your hand when the lamp is out.
- **Files**:
  - `battle.*`: several enemies per fight, plus tables for every card and enemy.
  - `run.*` (new): the starting deck, the order of the fights, the card offers, and the health and deck that carry over.
  - `game.*`: reworked for several enemies, the card choice and the end of a run.
  - `art.*`: the bat, a claw icon and the four card pictures.
  - `sound.*`: a swoop and a screech.
  - `shots.cpp`, `CMakeLists.txt`, `AGENTS.md`: updated to match.

**How I checked it**
- Clean build with no warnings.
- The screenshot script now plays a whole run, and I looked at all 12 pictures. They cover the Crawler fight, the card offer and pick, the bats (aimed at, swooping, one angered by the other's death), the second offer, a turn in the dark and a lost run. They're in `C:\LCPPBBG\WITH AI\game\build\run-shots`.
- Fixes made from the pictures: Blind Swing's text ran to three lines, "HEAVY HAMMER" touched the cost gem, the second bat's label crowded the End Turn button, and the anger label covered the plan.
- Speed is unchanged, at about 3 to 5 ms per Debug frame.

**Chosen without being told**
- Health carries from fight to fight with no healing. The lamp still relights to 6 each fight, as the lamp rule says. To heal fully between fights instead, change `Run::startFight` in `run.cpp` to start each fight at full health.
- The run has no final fight; it alternates until you lose.
- The three cards on offer are picked at random from the four, and there's no option to skip.
- The +2 for hits in the dark applies to every enemy and stacks with anger, so an angry bat in the dark swoops for 7.
- Cards that deal no damage can be played on any enemy or on the caver.
- Enemy health moved from `Tuning` into the enemy table in `battle.cpp`, so `crawlerHealth` is no longer in `Tuning`.
- Blind Swing reads "Deal 5 damage, 12 in the dark." so it fits on two lines. "In the dark" means 0 Light.
- The losing screen names the winner, for example "THE DRIP BATS WIN".

**How long a run lasts:** I ran 5,000 simulated runs per strategy with the real rules, in a throwaway program I've since deleted.
- If you mostly attack, a run ends after about 10 fights (8 to 13).
- If you guard first, it lasts about 27, and some runs pass 40.
- You lose 2 to 5 health per fight and can never heal, so runs end by slow attrition.
- Which cards you pick hardly changes run length: random picks did as well as my best guess at good picks.

**Not checked:** I can't hear the new swoop and screech sounds, and I didn't click through by hand with the real mouse. `build\shots` still holds pictures from the earlier versions of the script, which I left alone.

## Step 4: A Five-Fight Run (Follow-Up 3)

It took 50 minutes, 243 tool uses and about 86,000 more tokens (896,000 in the whole session). Afterwards the prototype was 6,753 lines in 18 files, with `game.cpp` at 2,415.

---

The run is in: five fights going down through the cave, with the boss, The Unlit, at the end. Nothing is committed.

**What I changed**
- **The run**: two Pale Crawler fights and two Drip Bat fights in a shuffled order, different each run, then The Unlit. Your health and deck carry from fight to fight, the lamp relights to 6 for each fight, and you pick a card after each of the first four wins.
- **The Unlit**: 80 health, and its moves repeat Grasp 10, Grasp 14, then Snuff, which puts your lamp out, so every third turn you're plunged into the dark. Its plan shows a struck-through flame before it does it.
  - It's drawn as a hunched shape of darkness with smoke for hair, a ring of shadow that seems to drink the light, and two cold eyes that burn brighter as your lamp dims.
  - One arm stretches right across the cave to grasp you or close over your lamp. It dissolves when it dies.
  - There's a new sound for the lamp going out.
- **Which fight you're on**: a track of five stops at the top of the screen. Won fights get a tick, the current one glows, and the boss's stop shows its face. "FIGHT 3 OF 5" also appears at the top right, on each fight's opening banner and on the card offer.
- **Starting again**: if you die, the screen says "YOUR RUN ENDS IN FIGHT 3 OF 5" with Try Again (or R). Beating the boss shows "THE UNLIT FALLS" with your stats and Play Again. R starts a new run at any time.
- **Files**: `battle.*` (The Unlit, Grasp and Snuff), `run.*` (the five-fight plan), `game.*` (the boss, the track and the end screens), `art.*`, `sound.*`, `shots.cpp` (now plays a whole run) and `AGENTS.md`.

**How I checked it**
- Clean build with no warnings.
- The screenshot script plays a whole run, from fight 1 to beating the boss, plus a lost run. I looked at all 11 pictures, which are in `C:\LCPPBBG\WITH AI\game\build\boss-shots`.
- Fixes made from the pictures:
  - The boss's plan collided with the banner.
  - Its empty face hung in the air after it died.
  - The first-turn hint ran into a bat's name.

**Chosen without being told**
- **The Unlit's hits**: you gave it 80 health and the lamp-snuffing; the 10 and 14 are mine. In 20,000 simulated runs:
  - At 8 and 12, a careful player always won.
  - At 10 and 14, a player who guards first wins about 84% of runs and one who mostly attacks about 3%.

  The numbers are in the enemy table in `battle.cpp`.
- **"Every third turn"** means its own third, sixth and ninth moves. So your fourth, seventh and tenth turns start in the dark unless you relight. Snuff only puts the lamp out and does no damage.
- **"Mixing"** means two Crawler fights and two bat fights shuffled for each run, with the boss always fifth.

**Worth knowing:** nobody died before the boss in the simulation. Careful players reached it with about 47 of 50 health, and attackers with about 34. The first four fights are a warm-up, and the boss decides the run.

**Not checked:** I still can't hear the sounds, including the new lamp-out one, and I didn't click through by hand with the real mouse. `build\shots` and `build\run-shots` hold pictures from earlier jobs, which I left alone.

**A correction, 19 November 2026.** The rework's writer of Chapter 3 found that the counters given here for steps 3 and 4 are running totals since the first follow-up, not each step's own cost: the harness's notices and the commit times on `prototype` agree that step 3 took about 21 minutes and 73 tool uses, and step 4 about 14 minutes and 83. The whole session was about two hours. The token figures were right.
