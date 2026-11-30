# A Bot That Plays Like a Person

For a game that needs thousands of runs played while nobody watches: a
contract brief for a bot that sees only what a player sees and plays by
named rules, and a brief for an AI player that says why it chooses. Made
from Wickdown's and Wickstand's briefs in Chapter 26 of *Building C++
Games with AI*, with their game details turned into blanks.

---

For the contract brief:

> Write the contract for a bot that plays [the game]: a player in code
> that plays thousands of runs with no window, so that crashes, places
> the game can't get out of and [runs that never end] turn up by seed.
>
> - **What the bot sees.** Only what a player sees: [the views the
>   screens read], never the state behind them. Make a check hold it to
>   that.
> - **What the bot does.** It picks one of the [legal moves] its caller
>   gives it. The same view gives the same move, since it keeps no clock
>   and no chance of its own, so a bot's run is a record that replays.
>   It plays by plain rules of thumb, like a careful beginner, no more
>   than [ten], each named, each with a test, in the order it weighs
>   them. It plays better than [moves picked by chance], and better than
>   [the simplest player].
> - **Its limits as a person's.** [For a real-time game: it acts on what
>   it saw a person's reaction time ago, as a named number beside its
>   rules.]
> - **Leanings,** for the balance runs: take a named [card or upgrade]
>   whenever it's offered, or never take it.
> - **Batches.** A tool plays a number of runs from a first seed, each
>   run's seed the first plus its place, on every build. It writes a
>   summary, a line for each run and each run's record. A run that's
>   stuck, goes on past [its limit] or crashes is named by its seed, and
>   the batch goes on.
> - **How fast.** Say how many runs a minute a batch plays here, measured
>   rather than tested.

For the AI player, a fresh instance with the game's [text view] and a
copy of the program in a folder of its own:

> You're going to play [the game] as a player would, one choice at a
> time, and say why you make each one. [What the game is, in two
> sentences.] To see where you are, run [the show command]. To make a
> choice, add its line, exactly as listed, to [the record]. Play until
> [a point a few minutes in]. Before each choice, write one or two
> sentences saying why: what you see, what you expect and what you're
> weighing. You can see only what [the show command] prints, as a player
> sees only the screen, so don't read the game's source or its data. If
> something isn't clear, say so, and choose as a player would. Then tell
> me how far you got, what went well and badly, and anything that seemed
> odd or unfair.

---

- Measure the bot against two simpler players on the same seeds. A bot
  that loses to chance has a bug, and one that wins far more than you do
  sees or does more than a person can.
- Fix the order of the legal moves, since the simplest player, and the
  bot's own fallback, play whatever comes first.
- Write down what the bot never does, such as a kind of card it never
  plays, so the balance runs don't blame the game for the bot.
- Read the AI player's notes for what the words leave out. Its numbers
  prove nothing about balance.
