# Closing the Proof's Gap, Chapter 6

19 November 2026. After the builder's work was committed as `62e1e70`, the lead asked the contract writer to add the test it had described for gap 20, and to run it against the real code without changing any code. The harness's counters for the job: 5 tool uses, and about 2 minutes. The session came to 481,613 tokens in all. What it said, word for word:

---

Gap 20 is closed. The new test passes against the builder's code, so there's no bug to report, and the rest of the suite still passes.

**The test**, in `tests\rules_crawler_tests.cpp`, is "A crawler is in the light by its middle, so one whose body overlaps the light's edge still hurries". With the light reaching 150, one crawler stands at 152 pixels. Its middle is 2 pixels outside the light, but its body reaches 3 pixels in, and it must hurry at 1.35 times its speed, 40.5. The other stands at 148, just inside, and must creep at 0.8 times, 24. Each is held in place for two seconds so its walking settles on one pace. That way the check depends only on which pace the code picks, not on how it eases into it.

**Against the real code (62e1e70):**
- The build has no errors or warnings.
- All three CTest checks pass: the full test program, now 152 test cases, and both borders checks.
- The new test also passes when run on its own.

**Why it passes:** line 85 of `src\rules\crawlers.cpp` decides whether a crawler is lit from its middle, as the contract says. Had the builder measured to the body's edge instead, the crawler at 152 would count as lit and creep at 24. That's far short of the 40.5 the test expects, so the test would fail. I worked that out rather than planting the mistake, since you asked for no code changes.

The test file is the only change, and it isn't committed.
