# The Review, Chapter 20

26 November 2026. The lead's review of the work in `builder-report.md` and `builder-report-followup.md`, before it was committed.

- **The quick look:** SDL3_mixer built from `third_party` with only its WAV and Ogg decoders and its own warning level; the real sound and `moodAt()` behind the contract's headers; one shared function from event to cue, held to `Cues.h` by its tests; the screens playing through a small base class; and the volumes on the title, kept in `saves/settings.txt`. Nothing in the rules knows about sound.
- **The checks:** `.\check.ps1` on `pilot` ended "check.ps1 passed: every preset built, and every check passed in each: windows-debug, windows-release, windows-asan."
- **The follow-up:** the volumes first reached the real sound through a workaround, since `MixerSound.h` had no way to change them. With the lead's OK, the header gained `setVolumes()`, its line in the hash list was rewritten, and the workaround went.
- **For Chapter 22's documents:** the AddressSanitizer tests now take about six minutes, from older data-loading tests, and `AGENTS.md` still says about 40 seconds; the architecture's line budget for the sound part; and the owners section that no longer applies.
- **Not yet heard:** the game ran hidden and silent. John hears it with the art in, in the next playtest.

Committed as `d0d84a8`.
