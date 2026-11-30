# Playtest 4: John, After Chapter 14

11 November 2026. John played the Release build of the game after Chapter 14, from the Desktop folder "Wickdown to play (after Chapter 14)". The notes are his, lightly ordered.

- The fight log works.
- Color and type would make effects and outcomes easier to scan, in the log and on the game screen.
- Undo was genuinely useful when he took the Tunnel Worm's Burrow for an attack coming. He sees that as one more argument for colors and type that carry meaning.
- Testing one fight at a time is skewed, because the caver always starts at full health: "Even I can win." Finds that act at a fight's end can't be tested either.
- He finally lost one, though he was experimenting.
- He asked me to check Bleed. It shows in the log, but it wasn't clear to him when its health comes off.
- **A suggestion only:** some kind of bestiary, where the details of the creatures are slowly revealed, so the player can study them.
- **A suggestion only:** rename the Water Flask, which heals 4 after each fight, to a Heal Flask, and make the Water Flask heal 1 each turn.

## What the Saves Show

He saved four fights, and all four replay to exactly the hashes the game saved.

| Fight | Deck and find | Choices | How it ended |
|---|---|---|---|
| Two Drip Bats | The starting deck, Old Helmet | 5 | Won on turn 2 |
| Two Drip Bats | The starting deck, Spare Wick | 8 | Won on turn 2 |
| The Tunnel Worm | The starting deck, Old Helmet | 25 | Won on turn 6 |
| The Swarm Mother | One of every card, Old Helmet | 22 | Lost on turn 7 |

## Bleed, Checked

Bleed works as the contract says. I replayed the Swarm Mother fight with a small program that prints every event and the log as the game wrote it:

- On turn 2, Chisel Strike's 3 damage was all stopped by the Mother's Guard, and she gained 3 Bleed.
- At the end of her turn, right after her Shroud gave her 12 Guard, the Bleed took 3 health, past that Guard. Then it halved, rounding down, to 1.
- At the end of her next turn, it took 1 more and halved to 0. So 3 Bleed took 4 health in all.

The log says when each of these happened: "Swarm Mother's Bleed: it loses 3", then "Swarm Mother's Bleed is now 1". What it never says is why. Nothing explains that Bleed acts at the end of its holder's turn, that it goes past Guard, or that it halves. Its line comes straight after the Mother gains 12 Guard, so it looks as if the Guard should have stopped it.

The replay showed one more thing: two Drip Bats share a name, so lines such as "Drip Bat's Exposed is now 1" can't say which bat.

## Where Each Note Goes

| Note | Where it's taken up |
|---|---|
| The log works | Nothing to do |
| Color and type for effects and outcomes | Before Part 3 splits the work, Chapter 15's contract changes: the drawing layer gains text in several colors, and bold. A shared palette gives each meaning its own color: Guard, damage, the Light and each status. The log, the fight's screen and the run's screens all use it, and Chapter 17's card table uses it throughout |
| Burrow taken for an attack | Chapter 15's follow-up: each intention shows its kind in its own color. Chapter 17 adds an icon for each kind |
| When Bleed's health comes off | Chapter 15's follow-up: the log says why, at the moment it happens: "End of its turn: its Bleed takes 3, past its Guard, then halves to 1." Chapter 17's card table explains each status when you point at it |
| Two Drip Bats share a name | Chapter 15's follow-up: the log and the screen tell enemies of the same name apart |
| One fight always starts at full health | Chapter 16's run, where health carries over. The next playtest is a whole run |
| Finds that act at a fight's end can't be tested | Chapter 16 too: after a fight, the run shows what its end did, such as the Water Flask's healing |
| He lost one | Nothing to do |
| A bestiary that reveals itself | Chapter 28: the Field Journal, one of the busy evening's jobs, now in the design. John, 11 November 2026: "[...]" |
| A flask that heals 1 each turn | Chapter 18's content: a new find that heals 1 at the start of each turn, with a name of its own. The Water Flask keeps its name and effect, because the design, a contract test and his Worm fight from playtest 3 all name it |
