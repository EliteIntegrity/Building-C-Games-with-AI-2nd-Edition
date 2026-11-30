Chapter 14's contract is in place. Every number the rules work out now
comes with its parts: each hit, each Guard gained and each intention. The
dev screen's commands, giving a card and setting health, are choices now,
so records keep them. The new header, `Part.h`, is shared vocabulary.

- Make every test pass, the earlier ones included.
- Give the player a log of the fight, which they can open at any time. It
  lists everything that's happened, and explains each number from its
  parts: "Drip Bat's Swoop: 3, plus 2 Might, makes 5. Your Guard stops 4,
  and you lose 1." Show an intention's parts beside it too: "Attack 5:
  Swoop 3 + Might 2".
- Add a dev screen on F1, for us rather than the player. It shows the
  seed and every event, and it can give any card or set the hero's
  health. It can also save the record so far, so a bug found there can be
  replayed in the runner.
