Chapter 12's contract is in place. Enemies now plan each move as the
hero's turn starts, choose some moves by chance, react once by rules, and
call others into the fight. The random numbers gain `pick()`, already
written in `Rng.cpp` like the rest of that file. The design and
`docs/DATA.md` say the same, the Tunnel Worm and the Swarm Mother are in
`data/enemies.json`, and there are new tests in `tests/contracts`.

- Make every test pass, the earlier ones included.
- Offer the Tunnel Worm and the Swarm Mother as fights to choose. Play
  each one with the starting deck, and tell me whether its numbers make a
  fair fight, and what you'd change.
- On the screen, show an enemy that won't act this turn, and show the
  called enemies arriving.
