# Building C++ Games with AI, Second Edition

The code and the evidence for *Building C++ Games with AI*, second edition, by John Horton. It holds Wickdown, the deckbuilder the book builds, as it stands at the end of every chapter, and every brief, report and review the book quotes from its build. You'll find the book, free to read online, and the rest of the *Learning C++ by Building Games* series at [GameCodeSchool.com](https://gamecodeschool.com).

## Getting It

Copy the repository with git, as Chapter 2 shows, from the folder that holds your game's folder:

```
git clone https://github.com/EliteIntegrity/Building-C-Games-with-AI-2nd-Edition
```

Keep the folder you clone into short, such as `C:\Code`, since a stage's build makes long paths, and Windows' build tools refuse a path of more than 250 characters.

Use git rather than the ZIP that GitHub's page offers. Every stage is a whole game, and from `stages/21` on, each holds its own copy of the pictures, music and sounds, so the ZIP would be several GB. Git fetches each file once: the download is about 360 MB, though the copy takes about 2.7 GB on disk.

To take one stage alone, ask git for only the files it needs, here `stages/21`:

```
git clone --filter=blob:none --sparse https://github.com/EliteIntegrity/Building-C-Games-with-AI-2nd-Edition
cd Building-C-Games-with-AI-2nd-Edition
git sparse-checkout set stages/21
```

You get that stage and the files at the top, such as this one. Later, `git sparse-checkout add stages/22` adds another stage.

## What's Here

| Folder or file | What it holds |
|---|---|
| `stages` | The book's game at the end of each chapter, from `stages/02` to `stages/31`, to compare yours with or to start again from |
| `contracts` | The contracts that an earlier Wickdown was built to, before the book's, with the libraries that Chapter 15 copies from `contracts/third_party`, as `contracts/README.md` describes |
| `kit` | The director's kit: templates made from the book's own files, ready for a game of your own |
| `evidence` | Each brief, report and review the book quotes, word for word, with the playtest notes, whose spelling and grammar are lightly edited, as in the book. From Chapter 6, a chapter's `pilot` folder holds the book's game's records, and the folder above it the records of an earlier Wickdown, built ahead of the book's, which the reports call the first build |
| `wickstand` | Wickstand, the book's second game, as the book leaves it |
| `materials/DESIGN.md` | The design you copy into your game in Chapter 4 |
| `ARCHITECTURE.md` | The sketch of the game's architecture, approved before the build began, which Appendix B quotes |
| `REWRITE PLAN.md` | The passages of the book's working plan that Appendix B quotes, and nothing more |

## The Stages

Each stage is one commit of the game, exactly as git committed it.

| Folder | Chapter | Commit |
|---|---|---|
| `stages/02` | 2. Tools and the First Session | `54c0c20` |
| `stages/03` | 3. The Prototype You Throw Away | `3642246` (the prototype) |
| `stages/04` | 4. The Architecture Conversation | `41112ef` |
| `stages/05` | 5. The Skeleton | `79f7d24` |
| `stages/06` | 6. The Contract Your AI Writes | `2146614` |
| `stages/07` | 7. Chance You Can Test | `fb89bd1` |
| `stages/08` | 8. Cards as Data | `66327bc` |
| `stages/09` | 9. The Reviewer | `1d45122` |
| `stages/10` | 10. Reading C++ You Didn't Write | `67b5d03` |
| `stages/11` | 11. Features That Interact | `3eac1cc` |
| `stages/12` | 12. The AI's Bad Habits | `fd198fc` |
| `stages/13` | 13. Checks Instead of Rules | `14e51c6` |
| `stages/14` | 14. The Dev Screen and Debugging | `c7c7b61` |
| `stages/15` | 15. Splitting the Work | `1984869` |
| `stages/16` | 16. Saves That Survive Change | `65876bc` |
| `stages/17` | 17. Judging Feel | `e94f0de` |
| `stages/18` | 18. The Content Department | `20963ad` |
| `stages/19` | 19. Integration Day | `e87dde7` |
| `stages/20` | 20. Sound and Music | `d0d84a8` |
| `stages/21` | 21. The Look | `a69a7d4` |
| `stages/22` | 22. Keeping Up With Your Own Code | `566c75e` |
| `stages/23` | 23. The Platform Layer | `c56a3b8` |
| `stages/24` | 24. The Game in a Browser | `7870091` |
| `stages/25` | 25. Checking Every Build, Every Time | `45961f8` |
| `stages/26` | 26. The Bot That Plays | `74d21b0` |
| `stages/27` | 27. Balancing by the Numbers | `12c5f7f` |
| `stages/28` | 28. Long Jobs and Busy Evenings | `c694a9f` |
| `stages/29` | 29. Catching Drift | `8fab7de` |
| `stages/30` | 30. Ready to Ship | `50103d1` |
| `stages/31` | 31. Becoming the Director | `5375be1` |

Stage 03 holds the prototype, which the game leaves behind: Chapter 4 starts again from `stages/02`.

## Building a Stage

You'll need Windows 11 and Visual Studio 2026 with its C++ workload, as the book does. From `stages/13` on, a stage has one command that builds every preset and runs every check. In PowerShell, in the stage's folder, run `.\check.ps1`. From `stages/24` on, it builds the browser's version too, where Emscripten is set up as Chapter 24 shows. The earlier stages build with CMake, as their chapters show. Wickstand's one command is `check.cmd`, in its own folder.

A build goes into the stage's own `out` folder, which git leaves out. To start your game from a stage, copy the stage's folder, as Chapter 5's section Start Again From a Stage shows.

## Licenses

The code is under the license in [LICENSE.md](LICENSE.md). You may use it in your own games and programs, free or commercial, but please don't republish it as teaching material of your own.

Wickdown's pictures, music and sounds have a license of their own, in [ASSETS-LICENSE.md](ASSETS-LICENSE.md). You may use them in your own games, free or commercial, with credit.

Each stage's `third_party` folder holds the libraries and the font it uses, each with its own license beside it. SDL3, SDL3_ttf and SDL3_mixer are under the zlib license, and SDL3_ttf includes FreeType and HarfBuzz, under their own licenses. nlohmann/json and doctest are under the MIT license. The font, Roboto Mono, is under the Apache License 2.0, and its SemiBold under the SIL Open Font License 1.1.

Each game's own README and `LICENSES.txt` credit it in one line: "Made by John Horton for the book Building C++ Games with AI, GameCodeSchool.com. Its code is shared in the book's repository, on that repository's terms."
