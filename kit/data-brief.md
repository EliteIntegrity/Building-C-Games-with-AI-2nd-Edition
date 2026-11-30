# A Data Brief

For a contract that moves content out of the code into data files, which
a loader checks before the rules see them. Made from Wickdown's contract
brief and its review, in Chapter 8 of *Building C++ Games with AI*, with
its game details turned into blanks.

---

Write the contract for [the content] as data. Today [each kind of thing]
is C++ in [the part that makes it]. From this [step] they live in [JSON]
files that a new part, [content], loads and checks before the rules see
them, so adding [one] stops needing code. As before, write the contract
only, with no code behind the headers.

First, copy [the library] from [where it is] into [where it goes], as it
is, with its license.

Then read [the design and the architecture]. The data's format is part of
this contract, as the headers are, so write it down in a new
[docs/DATA.md]: every file, every field, and every rule a loader must
check. The data must be able to say everything the rules can do so far,
and nothing more.

Later [steps] build on these names, so your contract must use them:
- [Each file and its fields, and the words for each kind of thing.]
- [The loader's header: what it hands over, each problem's file, entry
  and words, a fingerprint, and two ways in, from a folder and from text.]
- [What leaves the code, and what stands in for it in the tests.]

Then write the tests, with real data: the real data loads with no
problems, [the content] is as the design gives it, and bad data is
refused. Test every rule in [docs/DATA.md] that a loader could get wrong,
each with its file, its entry and its message. The loader reports every
problem it finds, not just the first. Earlier tests must still compile
and pass, [the golden records] included.

When you're done, tell me what you wrote, what you chose that this brief
didn't say, what you left for the builder, and anything you think the
contract should settle but couldn't.

---

- Data suits content that grows by entries made from the rules' own
  vocabulary. Numbers tuned together can stay in one struct.
- Add the proof paragraph from `kit/contract-brief.md`.
- Ask for the exact words of every problem, and a loader that never
  throws and hands over nothing when anything is wrong.
- Have the loader check the numbers in each entry's text against it.
- Say who writes the data, and where the programs read it.
- Expect the build to stop wherever code calls what the contract took.
