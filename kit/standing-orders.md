# Standing Orders

These are the rules for anyone working on this game, human or AI. Read them
before every job.

## The Project

[A kind of game] in C++20 with SDL3, for Windows first and the browser
later. Visual Studio 2026 is installed, with its CMake and Ninja. SDL3's
Visual C++ package is in `third_party/SDL3`.

## Rules

- Build with CMake, so Visual Studio can open the folder.
- Don't add or download a library without asking me first.
- Keep code lines to 80 characters, and give every type and function a
  one-sentence comment that says what it's for.
- Don't commit. Tell me what you changed and how to check it, and I'll
  commit once I've looked.
- Ask before deleting anything you didn't make in this job.
- When you learn something the next session will need, such as how to build
  the game, add it to this file.

---

- The first `AGENTS.md` of both games in *Building C++ Games with AI*, with
  the kind of game as a blank. Save what's above the rule as `AGENTS.md` at
  the top of the game's folder, and for Claude Code, add a `CLAUDE.md` that
  holds `@AGENTS.md`.
- Change the language, library, platforms or tools if yours differ, and say
  where the game will run later. Wickstand's first session read "the
  browser later" and built for it from the start.
- Write down any style you care about. What the file leaves out, each
  session decides for itself.
- Read what each session adds under the last rule, as you read its code.
- Add what the lead's note said with every brief in the book: work only in
  this folder, apart from files a brief names. An agent can't see the window
  or hear the sound, so tell it to check its work in other ways, and to close
  the game again whenever it starts it.
