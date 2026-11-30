# Judged by Results

For a job nobody on the project has done, such as a build for a new
platform: what a contract brief adds, and the new build's builder's brief,
with the rule that keeps it to its own files. Made from Wickdown's and
Wickstand's web builds in Chapter 24 of *Building C++ Games with AI*, with
their game details turned into blanks. Start from `kit/contract-brief.md`.

---

For the contract brief:

> Nobody on this [project] has done [the job], so the builder will be
> judged by what [it] does, not by how it's made, and the contract is what
> it's judged by.
>
> - **What it carries:** [a limit, such as the download before the first
>   screen], measured by a script in the project, so it's never a guess.
> - **What's the [new build]'s:** it takes the shared code as it is and
>   changes only [its own files]. When it needs a change anywhere else, it
>   writes it up in [a file of write-ups], with what, why, how it showed
>   the need and what it does meanwhile, and the owner decides.
> - **What it's judged by:** [each result, as something that can be
>   shown], and the [existing build] exactly as it was.
>
> Where only [the new place] can show a thing, say how it'll be shown.
> Build the shared code [there] in a throwaway copy, and tell me what it
> can't do yet.

---

The new build's builder's brief, in a working copy of its own:

> It's a job nobody on this [project] has done, so you're judged by what
> the build does, not by how you made it. You work in [its copy], on
> [branch], and nowhere else. A builder on [the main branch] is making the
> shared changes the contract found. When I tell you its work is
> committed, merge it into your branch and build on it. Where you need a
> change to shared code, don't make it: write it up, and tell me. Measure
> as you go, show each thing [the rules] judge the build by, and say what
> you saw.

---

- Give the shared changes to a builder of their own on the main branch,
  with proof the existing build plays as before.
- Name every folder the job mustn't write to, and how to keep it so.
- Read how the build was made after its results, and keep nothing that
  hides what it does.
