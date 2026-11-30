# A Look Check

For keeping a game looking the way its owner approved: reference
pictures, taken in situations that can be made again, compared at every
part's end, and a survey that plans the restore once a look has drifted.
Made from Wickdown's look survey and Wickstand's look check in Chapter 29
of *Building C++ Games with AI*, with their game details turned into
blanks.

---

For the references, once the owner approves a look:

> Take pictures of [the game] as it is now, every screen a player sees:
> [the title, the main screen several ways, the end], each from [a seed
> and a record cut at a step], through the game's own [dev screen, saves
> and replay tool], unseen and silent, at [one size]. Keep each with the
> plan that made it, so the same situation can be drawn again. Change
> nothing in the game.

At each part's end, for a fresh instance:

> This job checks whether [the game]'s look has drifted, and changes
> nothing. Its references are [each look the owner approved, and where
> its pictures are]. Take pictures of [the game] as it is now, in the
> same situations and at the same size, and put each beside its
> reference. Say what's drifted: any way the game now reads worse than a
> look the owner approved, from a player's side, and anything a later
> change undid. Be fair both ways, and say what reads better now. Say
> what you'd do about each, with its size, but change nothing.

Once it has drifted, add to that brief:

> For each thing [the reference] does better, say how it would come
> across: the code that does it, the code it would change, whether a
> shared header or a contract changes, and roughly how big it is. Keep
> [what the game does better, by name]. Plan the work as jobs for
> builders at once, each owning files no other job touches, with the
> order they merge in, and a first job that only moves code if they'd
> otherwise share a file. List each decision that's the owner's, with
> your recommendation.

---

- Name what the game does better than its reference, or a restore can
  undo it.
- A job that only moves code proves it by drawing every reference again,
  the same to the pixel. Fix anything left to chance first, such as a
  fight with no fixed seed.
- After the merge, draw the references again, beside the first ones.
- A check's finding is a claim. Look at the screen it names before a
  builder acts on it.
