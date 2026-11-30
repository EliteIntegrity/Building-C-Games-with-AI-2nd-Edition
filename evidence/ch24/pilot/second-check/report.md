# The Second Check's Report, Chapter 24

27 November 2026. A fresh instance, from `brief.md`, on `pilot`. The harness's counters: 64 tool uses, about 20 minutes and 172,787 tokens. What it said, word for word:

---

The book's Chapter 24 file holds just one test. It passes 0, fails 1 (marked, so CTest passes) and skips 0. `.\check.ps1` passes on all four presets, the web's included, and nothing is committed.

**The failure: a different rule.** "Where sound waits for a click, Escape isn't the first key, since a browser plays nothing for it" is a fair question of our title, and ours answers differently. In the book's game, Escape leaves the title in the Dark. In ours, Escape lights the lamp, as our `docs/PLATFORM.md` says ("the first key, Escape among them"), and our Chapter 23 contract test holds it to that.
- **How it's marked:** it fails at two checks: the title is lit, and it doesn't say "Click to light the lamp". The last check, that a click leaves it lit, passes. So it's marked `expected_failures(2)`, not `(1)`. Doctest counts failed checks, and a `(1)` mark would fail in CTest. Chapters 20 and 23 used the same count.
- **Which game is right:** the documents disagree, so they leave it open.
  - `docs/PLATFORM.md` sides with ours.
  - `docs/WEB.md`'s "Sound from the first click" says the first click or key that lights the lamp starts the sound, and it's "never silent until a second click". In a browser ours breaks that at Escape, so on that rule the book's game is right.
  - `docs/DESIGN.md` says nothing about Escape.
- **It's already your open question:** this is entry 7 in `docs/WEB-CHANGES.md`, which has no answer yet. The book's own Chapter 24 `PLATFORM.md` went the book's way. If you answer entry 7 the book's way, this test will pass and its mark must come off, along with the change to our Chapter 23 contract test.

**The changes to the copy.** None changes what the test checks, and no new helper was needed.
- `TitleScreen` became our `TitleFront` from `ScreenHelpers.h`: a different name. It isn't handed the book's Art, since ours draws pictures through the canvas: a different convention.
- `screen::Key::Escape` became `Key::Escape`: a different name.
- `canvas.shows(...)` became the helper `shows(canvas, ...)`, since our recording canvas has no `shows()`: a different name.
- `screen::Point{640.0f, 360.0f}` became `screen::draw::Point{640, 360}`: a different name, and a different convention, since our game units are whole numbers.
- The book's includes became ours, `ScreenHelpers.h` and the recording canvas and sound from `tests/contracts`, with `using` lines for them: different names, for where things live.

**The files:**
- New: `C:\LCPPBBG\WITH AI\pilot\tests\book\Chapter24Tests.cpp`, with a comment on the renames and one on the rule that differs.
- `C:\LCPPBBG\WITH AI\pilot\tests\CMakeLists.txt`: the file added to `book_tests`, and its two comments now list Chapter 24.
- `C:\LCPPBBG\WITH AI\pilot\tests\book\ScreenHelpers.h`: its first comment now names the Chapter 23 and 24 tests.
- `C:\LCPPBBG\WITH AI\pilot\docs\ARCHITECTURE.md`: a Chapter 24 paragraph in "The Book's Tests".
- `C:\LCPPBBG\WITH AI\pilot\docs\MAP.md`: written again by the docs check.
- `C:\LCPPBBG\WITH AI\pilot\docs\HANDOFF.md`, as the standing orders ask: it said the browser's build was "not committed", but it's in aef221e on pilot, so I corrected that and added a line on this second check.

The first `check.ps1` run failed because those `HANDOFF.md` edits took it to 103 lines, over its limit of 100. I shortened the paragraph to 99 lines, and the second run passed. `book_tests` now has 194 tests passing and 4 skipped on Windows, and it passes in Node in the web preset too.

To check it, run `.\out\build\windows-debug\book_tests.exe "-tc=*Escape isn't the first key*" -s`. It shows the two failed checks and "Failed exactly 2 times as expected".
