Write the contract for checking every build, every time: the same seed must give the same game on Windows and in a browser, and the one command must prove it without anyone having to remember. The web build now passes the one command, but it runs only the book's tests and the runner check in Node. The game's own tests and the real canvas's harness are built for Node and not yet run there.

What the contract must settle:

- **Every test in Node.** Run by hand, `tests` passes 665 of 668 there and `canvas_tests` 19 of 28, as `docs/WEB-CHANGES.md` and `C:\LCPPBBG\WITH AI\evidence\ch24\pilot\report.md` say: file paths written for Windows, a failed save, text measured a few units off the rules, and pictures, which a page decodes but Node has no page to decode. Say what each must become, so the counts in Node and on Windows differ only by what's said, and why. The game's own download must still carry no picture decoder of its own.
- **The same records.** Every golden record must replay to the same hash on Windows and in Node, and a run saved in a browser must replay with the Windows runner to the hash the browser had. Say how the one command shows both, with a case that shows it catching a difference.
- **The traps the plan named.** Containers whose order differs between two standard libraries, and `std::shuffle`, were designed out from Chapter 7. Prove it stays so with a rule check that fails on them, and say what it allows.
- **Exceptions.** The content part catches the JSON library's exceptions to report bad data, and a browser build may turn exceptions off. Bad data must be reported in the browser as on Windows, not stop the page dead. Say how that's shown.
- **The web's last two needs,** entries 6 and 7 of `docs/WEB-CHANGES.md`. My answers as the owner: Clang's switch warnings are fixed in the shared code, every switch naming its cases, so the web needn't turn the warning off; and since a browser doesn't count Escape as a person's input, Escape on the dark title in a browser lights nothing, and the title waits for a click or another key. Put both in the rules. The second change is the first build's rule too: its Chapter 24 test in `tests/book` is marked to fail on it today, so change our Chapter 23 contract test with it, and take that mark off once the test passes.
- **The one command** builds and tests both platforms whenever Emscripten is installed, says plainly when it isn't, and still passes for Windows alone.

Later chapters build on these names, so your contract must use them: the rules in `docs/SAME.md`, beside `docs/PLATFORM.md` and `docs/WEB.md`; a rule check named `same_order`; and the tests in `tests/contracts/Chapter25Tests.cpp`, with each check's own cases beside them, each proved with a planted mistake.

As before, write the contract only, with no code behind it, and prove your tests with throwaway code and planted mistakes. Every earlier test must still compile and pass, in both builds where it runs today.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
