# A Lead of Your Own

For handing one feature to a lead instance, which runs it the way you run
every feature: it designs the feature within your bounds, briefs a
contract writer, a builder and a reviewer of its own, judges what they
bring back and reports to you once, at the end. Made from the briefs for
the two leads of one-use supplies in Chapter 31 of *Building C++ Games
with AI*, with their game details turned into blanks.

---

For a fresh instance, on a branch of its own:

> You're the lead on one feature of a game, and you run it the way its
> owner runs every feature. [The game] is [a kind of game, in a language
> and a library]. Its owner writes a contract brief, and a fresh
> contract writer turns it into [documents, shared headers and tests],
> which it proves with throwaway code and planted mistakes. The owner
> reviews the contract and commits it. Then a fresh builder works in a
> copy of its own behind it, and a fresh reviewer reads the builder's
> work. This time you do all of that, for one feature. I'm the owner,
> and I'll only check your work once you report.
>
> **The feature is [the feature],** [where the design names it or leaves
> it out]. Keep it small. Decide [what it is, how a player gets it and
> when it's used]. Write it in the design's own voice, and only then
> brief the contract.
>
> **First, read how it's done here:** `AGENTS.md`, [the handover and the
> documents they point to], and [the last feature's briefs and reports].
> Your briefs follow the same form.
>
> **Where you work:** a copy of your own, [its folder], on the branch
> [name], made from [the main branch] at [commit]. Commit your contract
> there on its own, with [a word that marks it] in its subject. Your
> builder works in a copy you make from your branch with
> `git worktree add`. Your reviewer reads your branch and changes
> nothing. Never change [the main branch], any other copy or branch, or
> [the shared tools]. Don't push, and ask me before downloading
> anything.
>
> **Who you run:** a fresh contract writer, a fresh builder and a fresh
> reviewer, each an agent you start, with briefs you write. You may send
> any of them a follow-up. No more than [three] of you work at once,
> counting yourself, with no more than [N] processors in all. Your
> agents can't tell which agent started them, so tell each in its brief
> that a question goes in its report, as it ends its turn, and that
> you'll answer with a follow-up. Before you ask an agent about a
> situation, or for a test of one, check that the game can reach it.
>
> **What you keep,** in [a folder], word for word where it's a message:
> your design note, every brief and follow-up you send, every report you
> get back, and your verdicts on the contract and the review, with what
> you decided and why.
>
> **When you're done,** [the one command] passes on your branch, with
> the builder's work merged there. Then report what you designed and
> why, what the contract says, how each agent did, what you sent back
> and what you'd do differently, with your commits and your time and
> tokens. You have about [hours] in all.

After an outside review of the whole part, for the same lead:

> [The reviewer] has reviewed [the part], with your branch as a change
> of its own, and its findings on your branch are yours to settle, as
> the lead. [Where its report is.] Run it as you ran the feature: decide
> what to fix and what not, and why, brief whom you need, check the
> result and commit on your branch. Keep everything word for word, with
> a short note of your verdict on each finding.

---

- Your check, when it reports: its commits touch only its branch, the
  contract changes only in its contract commit, what it was told to
  leave is as it was, and the one command passes for you too.
- Keep the lead's branch apart until you've judged it. Then merge it,
  and run the one command on the merge, as after any builder's work.
- Test the design's promise as it's worded. "The same run" means the
  same hash after every choice, not only at the end.
- Give the reviewer the contract writer's reports but not your verdicts,
  and keep the verdicts out of its folder, so its read is its own.
- A question one of its agents sends you belongs to the lead. Pass it
  down, and answer nothing.
