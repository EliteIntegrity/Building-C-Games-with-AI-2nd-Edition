Three builders worked on Wickstand at once, on its look, its sound and its
save, and their work is now merged on `main`. Every check passes, but a
clean merge can still hide what each builder couldn't see from its own
copy. Their reports are in `C:\LCPPBBG\WITH AI\evidence\wickstand\ch16`,
`ch20` and `ch21`, as `builder-report.md`, with my reviews beside them.
Read all three, then join up what's left between them:

- The sound should treat a paused run as held, from the flow's `paused()`.
- The look should draw what the save's flow now offers: the pause screen,
  the "Sound off" note at the foot of the view, the best time and the runs
  won on the title, and "A new best!" at the run's end, as the design
  says. The title's lines on how to play should name Esc and M.
- Then play the merged game unseen, through the real flow, look and sound,
  and look for anything else that doesn't fit: a word that says the wrong
  thing, a screen that shows what's gone, a sound that plays when it
  shouldn't. Fix what's small, and list the rest.
- Bring `AGENTS.md` and `docs/` up to date from the three reports' notes,
  and add the decisions they ask for, and take out the section "Who Owns
  What, in Part 3", since the three builders are done.

Nothing you do may change a run, so no golden run's fingerprint may
change. Run `.\check.cmd` before you finish, and tell me what you changed,
what you found and anything you'd like decided.
