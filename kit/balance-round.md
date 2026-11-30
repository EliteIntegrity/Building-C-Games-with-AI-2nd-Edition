# A Balance Round

For a game a bot can play by the thousand: a contract for measuring it
against targets set before anyone looks, and a round that measures,
proposes and stops. Made from Wickdown's and Wickstand's briefs in
Chapter 27 of *Building C++ Games with AI*, with their game details
turned into blanks.

---

For the contract brief:

> Write the contract for balancing [the game] by the numbers. Say how
> each number, [how often runs win, where the others end, what fights
> cost], is counted from a batch's files, so a reader can count it
> again. Judge one [card] by a batch where the bot always takes it
> against one where it never does, over the same seeds, and say how
> many runs a judgment needs. Try every change on a copy of the data,
> in a folder of its own, never on the game, until it's decided. The
> targets are [the owner's, decided before any batch]. The bot [never
> does these things], so say how the numbers tell its weakness from the
> game's. The questions waiting are [each known doubt, by name].

For each round's builder:

> Measure as the contract says, and where the numbers judge the bot,
> say so. Then propose, in one list, bot changes first, then rules, then
> data, each with its question and its numbers before and after over
> the same seeds, tried on a copy. Nothing in the game changes in this
> job: I decide each proposal, and a follow-up makes the ones I choose.

For the follow-up that makes them:

> Make the changes I chose, then [the golden files] again, in a commit
> of their own. Measure the changes again together, with the game's own
> data, and say where a verdict moved from its trial.

---

- Only the seeds that went differently count. With a and b the seeds
  only one batch won, a difference means something when (b - a)
  squared is at least 4 times (a + b).
- A card the bot never plays judges the bot, and so does an aim no bot
  can reach as a person would, such as dodging.
- What a batch can't see becomes a test.
- A player plays after each round, and has the last word.
