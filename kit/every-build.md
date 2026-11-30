# Every Build, Checked Every Time

For a game built for more than one platform: a contract that proves the
same game on each, every time the one command runs, with nothing left for
anyone to remember. Made from Wickdown's and Wickstand's briefs in
Chapter 25 of *Building C++ Games with AI*, with their game details turned
into blanks.

---

For the contract brief:

> Write the contract for checking every build, every time: the same seed
> must give the same game on [each platform], and the one command must
> prove it. Say what each test that fails on [the second platform] must
> become, so the counts differ only by what's said, and why. Every golden
> record must replay to the same [hash] on each, and a run recorded on
> [the second platform] must replay on [the first] to the [hash] it had
> there. Prove that [the traps of two compilers and two libraries] stay
> out, with a check that fails on them, and say what it allows. The one
> command builds and tests every platform whose tools are installed,
> says plainly when they aren't, and still passes for [the first] alone.

For the owner's decision on anything only a real [browser or device]
can show:

> Make it one check, which the one command runs when [the tool] is
> installed, and says plainly when it isn't. It plays [a short real
> session], takes what it saved, replays it on [the first platform], and
> checks [what a player would see go wrong].

For the review of the part, added to `kit/review-brief.md`'s brief:

> Look hardest at what can differ between the builds, with their two
> compilers and their two standard libraries, and at checks that pass
> without checking what their names say, the new ones above all.

---

- Give each check a planted case it must fail, and a real file it must
  find, so a check that passes on nothing is caught.
- A check in the one command that fails on a good build is worse than
  none: find the cause, then run it many times in a row.
- Where a skill can't reach the second platform, say so in the contract.
