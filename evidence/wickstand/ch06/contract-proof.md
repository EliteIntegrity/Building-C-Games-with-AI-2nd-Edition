# The Proof of Wickstand's First Contract, Chapter 6

19 November 2026. The same instance, after `contract-followup-1.md`, which asked it to prove its tests. The harness's counters for the follow-up: 33 tool uses, and about 13 minutes. The session came to 467,775 tokens in all. What it said, word for word:

---

The proof is done, and it settles the question: a straightforward implementation of the contract passes every test, and each of the 22 mistakes I planted is caught. Proving it found one wrong test, one way a failing test could crash the whole suite, and one gap. All three are fixed. Nothing is committed.

**Your answers, applied.** `Won` is gone and the skeleton's test now says `Win`. The skeleton's `run.cpp` also used `Won`, so I renamed it there, one word, to keep it compiling. `kGameVersion` is now "0.2.0".

**The proof.** I wrote a throwaway of the 17 functions in `out\proof`. It also replaced the skeleton's run and record code, which the contract extends. I linked it with the tests' own compiled objects in place of the rules library, so nothing under `src` changed. All 138 test cases pass in about a second in the debug build: the 46 earlier ones and 92 new ones. My last report said 108 new tests; 92 is the right count. The throwaway, its script and its build are now deleted.

**What the proof fixed:**
1. **A wrong test**, in `rules_pick_tests.cpp`: "A swing hits anything within 3 pixels of touching the caver". The crawler behind the caver was meant to be caught only by the 3-pixel rule. But its edge was nearer than the intended target's, so by the contract's own rule the pick rightly aimed behind. I moved the target to 1.5 pixels from touching, so it's the nearest.
2. **A crash in place of a failure.** When a planted mistake let the pick kill a crawler that a test then read, the test program crashed and hid every later result. Tests now read crawlers and sparks through new helpers in `rules_worlds.h`, which stop just that test if what they want is gone.
3. **A gap**, in `rules_lamp_tests.cpp`. The tests checked where the win's swell and the fall's fade start and end, but a light that jumped at once still passed. Each now checks the light halfway through as well.

**Planted mistakes, each caught by the tests named:**

| Planted mistake | Caught by |
|---|---|
| 1. Reach measured to a creature's middle, not its edge | 4 pick tests, including nearest, waiting and Long Haft |
| 2. Safe one step too long after a bite | the 0.8-second test, step order |
| 3. The pick swings before the bites | step order, the fall ends the step |
| 4. Low health doesn't force Field Dressing | the below-35% test |
| 5. The offer ignores how often each comes up | the "three times as often" test |
| 6. Crawlers due at the 300 limit saved up, not dropped | the 300-limit test |
| 7. The light set before the sparks, so no flare at the new level | the flare-at-a-new-level test |
| 8. The win checked after the step's play | the win-comes-first test |
| 9. Lodestone ignored | the Lodestone test, the stats test |
| 10. A fingerprint of the clock alone | the whole-world fingerprint test |
| 11. A killed crawler left in the world until the step ends | 4 tests, including Hot Wick's order and two kills at once |
| 13. Quick Hands as 15% off a level instead of times 0.85 | Quick Hands, the stats test |
| 14. Records written without their choice lines | the record-with-choices test |
| 15. Elders from 0:00 instead of 3:30 | the elder share and 1:30 numbers tests |
| 16. A held step still moves the clock | the hold test |
| 17. An offer can repeat a card | 3 offer tests |
| 18. The pick's timer runs with nothing in reach | the "waits, ready" test |
| 19. Sparks never go out | the 45-second test |
| 21. Bites ignore the safe time | the 0.8-second test |
| 22. Field Dressing heals past the most | the Field Dressing test |
| 23. The win's light jumps at once | the swell test, through its new midway check |
| 25. Crawlers keep one pace in light and dark | the hurry-and-creep test |

The repository is back to the contract: it compiles with no warnings, the test program stops at the link with the same 17 missing functions, and the borders check passes.

Files changed in this pass, in C:\LCPPBBG\WITH AI\wickstand:
- `src\rules\events.h`
- `src\rules\record.h`
- `src\rules\run.cpp`
- `tests\rules_tests.cpp`
- `tests\rules_worlds.h`
- the six system test files: `tests\rules_caver_tests.cpp`, `rules_crawler_tests.cpp`, `rules_pick_tests.cpp`, `rules_spark_tests.cpp`, `rules_step_tests.cpp`, `rules_upgrade_tests.cpp`
- `tests\rules_lamp_tests.cpp`
