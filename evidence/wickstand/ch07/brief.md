The chamber's contract is now in `src/rules` and `tests/`: the chamber
laid out from the run's seed, walking and crowding around the rock, the
lost cavers' oil, and five golden runs in `tests/records`. Write the code
behind the three functions it declares, so that every test passes, the
earlier ones included, without changing the headers' public parts. Once
every other test passes, save each golden run's fingerprint, as the golden
test's message says.

Then let me see it: draw the chamber's wall, its stalagmites and the two
lost cavers in the plain look, and the banner when the oil is taken. The
contract's writer found that the whole-run tests slowed to about four
seconds in Debug, since every step now carries the chamber, so keep the
tests quick. Build both presets, and tell me how long the tests take.
