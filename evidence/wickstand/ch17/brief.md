John played Wickstand as the merge left it, and wrote that it's fast,
fun and "genuinely pleasing to play", and that the weapons "make a great
rhythm". So the feel stays. What he wants is to see what he's choosing:
"Let's quantify the upgrades. What are they now and what will they be if
the player chooses it (Heavy pick already does this). I notice the pause
screen shows your selected upgrades so far. Will they fit on the select a
new upgrade screen?"

- Each upgrade card says what its numbers are now and what they'll be if
  it's chosen, such as a swing's damage going from 12 to 15.6, worked out
  from `src/rules/tuning.h` and the levels already taken, never typed in.
  Keep the test that every number a card shows matches the tuning.
- The choice of upgrades also shows the upgrades taken so far, as the
  pause screen does, if they fit beside the cards. If they don't, tell me
  what you'd do instead.
- On the results, say "or Esc to quit" on Windows, where Esc quits.
- The comment on `Hearing::held` in `src/sound/sound.h` still says the
  pause screen doesn't exist. Correct it, with my OK to change that front
  and its line in `tests/contract.txt`, and nothing else in the contract.
- Nothing you do may change a run, so no golden run's fingerprint may
  change.

Show me pictures of the choice of upgrades, early in a run and late, run
unseen. Run `.\check.cmd` before you finish, and tell me what you changed,
what you chose and anything you'd like decided.
