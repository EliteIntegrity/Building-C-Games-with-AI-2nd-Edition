Write the contract for Chapter 21: the game's pictures. They're made: Codex painted them to five orders, the first four for the game's first build and the fifth for this one, and they're reused as they are, so the contract names each picture as its file is named.

First, copy in the pictures the game's data and screens use, as they are, into `assets/pictures`, where the game looks for them. From the first build's art, in `C:\LCPPBBG\WITH AI\game\assets\art`, take every card picture and creature the data names, the caves, the caver and the title. From Codex's fifth delivery, in `%USERPROFILE%\Desktop\Wickdown art delivery 005\art`, take all 57. Put the creatures in `enemies`, since the game names them so, and the cards in `cards`. Both are other folders, so read them and copy from them, and change nothing there. As before, write the contract only, with no code behind the headers.

Read `docs/DESIGN.md` and `docs/ARCHITECTURE.md` first, then Codex's orders in `C:\LCPPBBG\WITH AI\evidence\ch21`, from `art-order-001` to `art-order-004`, and `pilot\art-order-005`, whose `STYLE.md` and `ART.md` say each picture's size, its shape and what the game's frame covers. Where they're silent, decide, and say so.

Later chapters build on these names, so your contract must use them:
- In a new `src/screen/Pictures.h`, the list of every picture the game draws, named as its file is, with its size and whether it has a background.
- The Canvas draws a picture at its own shape, fitted inside the box it's given and never stretched, and a picture that's missing still draws as a labeled box.

Then write the tests: every card and every enemy in the data has its picture; every picture in the list has its file, at its size and with or without its background, as the list says; and a picture fitted to a box keeps its shape, which the recording canvas can show. Then a check that CTest runs, which fails on a picture of the wrong size, name or background, as the orders define them. Every earlier test must still pass, and `check.ps1` must stay as the standing orders say for a contract job.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
