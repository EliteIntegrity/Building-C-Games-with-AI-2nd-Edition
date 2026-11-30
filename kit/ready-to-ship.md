# Ready to Ship

For making a game ready for a stranger's computer: a brief for what a
player needs that no test of the rules asks for, the release's check,
and leaving the dev screen out of a real release. Made from Wickdown's
contract brief and Wickstand's brief in Chapter 30 of *Building C++
Games with AI*, with their game details turned into blanks.

---

For the contract brief, or a builder's brief on a smaller game:

> Write the contract for making [the game] ready to ship. No run may
> change. Settle each of these as a rule a test can hold, or, where only
> running the release can show it, say how a check that runs it does:
>
> - **Settings:** [the volumes, full screen and more], kept in [the
>   settings save], with an older save read as before.
> - **Past runs:** [what each holds], the newest [50], kept [where].
> - **Saves that never make the game wait:** written off the game's
>   thread, the newest save of a file winning, closing the game waiting
>   for the last write, and a failed save losing nothing.
> - **A crash log** of [the version, the seed and the record so far],
>   with no path beyond the saves folder and no user name. The next
>   start says where it is, and [the replay tool] plays it to the moment
>   before the error.
> - **A version** in one place, on [the title] and in every log, with
>   when each number rises, and whether a record names it.
> - **Every notice** the game's parts ask for, in `LICENSES.txt`, read
>   from the copies the build used, never from the internet.
> - **One release script** that makes a folder for [each platform], with
>   the game, `LICENSES.txt` and a short README for players.
>
> Leave one marked line for who made the game and on what terms it's
> shared. The owner decides it.

For the release's check:

> Read what each program needs with [dumpbin], and fail on any library
> that's neither the system's own nor in the folder. Copy each folder
> away from the project, start it from a working folder not its own,
> unseen and silent, and see it reach the title. Crash it on purpose,
> and replay its log.

For a real release, once the playtests are done:

> Leave the dev screen out of the build players get, by a build option
> that's off only in [the release's preset]. Keep [a playtest preset]
> with it. Have the release's check show it's gone. No run may change.

---

- A computer with everything runs a release whatever it lacks. Start a
  copy where the project isn't, and on a computer that isn't yours.
- A check reads only the files it's told to. When the project grows a
  new kind of file, such as a script, ask which checks see it.
- A rule written for one file holds only there.
- Give a player who isn't you the release folder and a page of what to
  try, and keep their words as they send them.
