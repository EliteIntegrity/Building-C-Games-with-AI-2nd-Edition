# The Readability Builder's Answer to the Follow-Up, Chapter 28

28 November 2026. The same builder's answer to the lead's follow-up on the mend face's overflow. The harness's counters for the follow-up: 33 tool uses and about 42 minutes; its token count, 450,538, is the whole session's. Its pictures are in `readability-pictures`. What it said, word for word:

---

`.\check.ps1` passed again: "check.ps1 passed: every preset built, and every check passed in each: windows-debug, windows-release, windows-asan, web." The Edge browser check passed too. Nothing is staged or committed, and no record or batch changed.

**What changed.** Every line of the mend's card face, which the camp and the discovery both use, now stays inside the card. I used both of your options, chosen card by card, because dropping "To" alone wasn't enough: names up to 18 characters ("Knife in the Dark+") don't fit on one line even without it.
- **Short names** keep "To", as in "To Carbide Lamp+".
- **Names that only fit without "To"** drop it, as in "Blasting Charge+" and "Trim the Wick+".
- **Names that still don't fit** wrap onto two lines, as in "Polish the" / "Glass+". The card's own name at the top wraps the same way if it's too long.
- **Wrapped names** sit closer together, so the card's text keeps room.

The code is in `src/screen/run/RewardCamp.cpp`, and the run screens' README now says this.

**The test.** I added one to `tests/screen/run/MendFaceTests.cpp`. For every card in the data that can be mended, it draws the face at the picker's card size. It checks that every line fits its width and stays inside the card, and that the mended name and text are still there in full. Before the fix it failed on 46 lines, starting with "To Blasting Charge+", "To Polish the Glass+" and "To Trim the Wick+". It passes now, and so does the Chapter 28 contract's camp test.

**Pictures.** I took the after pictures again, and the camp and discovery ones now show no overflow:
- `<scratchpad>\pictures\after\10_camp_mend.png`
- `<scratchpad>\pictures\after\09_discovery_mend.png`

The table pictures in the same folder are unchanged.

One thing remains: on Catch Your Breath and Embrace the Dark, both names and four lines of text need room, so the text lines sit tightly. They don't run off the card, but they are the most cramped faces.
