# From a Playtest to a Brief

For how a game feels, which no test checks: a passage for a builder's
brief that sets the work up to be judged, notes for playing it, and a
brief that turns a player's notes into a job. Made from the briefs in
Chapter 17 of *Building C++ Games with AI*, with their game details turned
into blanks.

---

For the builder's brief, whenever a job makes something a player will
feel:

> Keep every timing in one place, [a file such as Timings.h], with one
> number that speeds or slows them all, so we can judge them and tune them
> together. Show me pictures of [the screen], drawn with no window, at
> [the moments that matter, such as a card picked up, a hit landing and
> the enemies' turn].

For playing it, before you read the numbers:

- Play [a few whole fights or runs] in a Release build. Write down, in a
  player's words, where you waited, what you misread, what you reached
  for and missed, and what you liked.
- Sort each note: how it looks, how it reads, how it answers, or a
  suspicion to check.

For the brief, to a fresh session, with the notes:

> I played [the game, at its commit] and wrote this:
>
> > [the notes, word for word]
>
> [What's right, which stays.] Then fix what lets it down:
>
> - **[A short name for the note]:** [what the player should get, said so
>   it can be checked, such as "a card can be picked up the moment the
>   last one's played"].
> - **Check [the suspicion]:** see whether [it happens], and fix it if so.
>
> Keep every timing in [the one file]. Nothing you do may change [the
> rules, the records, or any golden run's fingerprint]. Show me pictures
> of [the screen] before and after, drawn with no window. Run [the one
> command] before you finish, and tell me what you changed, what you
> chose and anything you'd like decided.

---

- Pass the notes on whole. A brief that rewrites them can lose what the
  player meant, and a builder has only the brief.
- Where a note can become a test, such as a press that must pick a card
  up, ask for one, so the fix stays fixed.
- Judge the fix by playing it. A picture shows how it looks, never how it
  answers.
