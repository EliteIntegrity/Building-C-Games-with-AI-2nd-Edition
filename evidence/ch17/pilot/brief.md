From this chapter, three builders work at once, each in a working copy of
its own. You're building the card table, the fight's screen, and
`AGENTS.md` says what you own. The run is being built at the same time, so
the game is still one fight at a time.

- Make the card table for real, drawn through the Canvas with the
  palette's colors. Show the hand, the enemies and their intentions, each
  kind with its own icon, and everything the caver has. The discard pile
  can be looked through, and the draw pile shows only what's in it.
- Every card takes two steps to play: pick it up with a click, and play it
  with a second, on an enemy or above the hand, or drag it there. A mouse
  and a finger work the same. Pointing at an intention or a status
  explains it, and so does a long press. An intention shows its parts.
- At most five enemies are alive at once, but each one called in takes
  the next place, after the dead, so a long fight against the Swarm Mother
  goes through many more. Lay the table out so the living always fit.
  John played that fight and asked: "How many bats can there be? We will
  probably need 2 rows of them."
- Take a card back with an Undo button beside End Turn, or with Ctrl+Z,
  through the fight's `canTakeBack()` and `takeBack()`. When it can't be
  used, grey it out and show the rules' reason.
- Play out what happens from the fight's events, in order. Cards move,
  hits land and numbers change. Enemies arrive and fall, and the screen
  dims with the Light. Keep every timing in one place, so we can judge
  them and tune them together.
