Thanks: a careful contract, and a clear account of what you chose. Your choices stand, and so does the one change to the skeleton's test. My answers to your seven:

1. **`Won`** goes now: make its test say `Win`.
2. **The chamber,** with its wall and stalagmites, comes in the next chapter.
3. **The arc:** keep your reading, where a body partly inside it is hit.
4. **"Three times as often"** is about the weights, and your tests are right to check it on the first card.
5. **The slow elders:** keep the longer time.
6. **The version:** yes, raise `kGameVersion` now, since old records won't replay the same.
7. **The test time** is for the builder to write down once it's measured.

One more thing before I commit. None of the tests has run, so prove them: write a throwaway implementation of the 17 functions in the build folder that git ignores, and run every test against it. Then plant a few mistakes a builder might make, one at a time, and check that a test catches each. Delete the throwaway afterwards. If the proof shows that a test is wrong, fix the test, and tell me which and why.
