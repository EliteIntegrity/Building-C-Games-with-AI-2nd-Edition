Chapter 16 starts with taking a card back. Its contract is in place:
`canTakeBack()`, `takeBack()` and `takeBackRefusal()` in `Fight.h`, with
stand-ins in `src/rules/TakeBack.cpp` and new tests in
`tests/contracts/Chapter16TakeBackTests.cpp`.

- Write the code behind them, so that every test passes, the earlier ones
  included, without changing the headers' public parts.
- Keep it in the rules. The card table's builder adds the Undo button and
  Ctrl+Z in Chapter 17, so leave the screens alone.
- A take-back must never change what's left of a fight's random numbers,
  so the balance stays exactly as it was.

`Fight.h` has a private part you may add to. The contract check hashes its
whole text, so a change there changes its line in `tests/contracts.sha256`
too: make it with my OK, in the same change, and say so in your report.
Run `.\check.ps1` before you finish, and tell me what you built, what you
chose and anything you'd like decided.
