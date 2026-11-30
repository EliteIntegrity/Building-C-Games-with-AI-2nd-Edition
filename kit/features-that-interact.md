# Features That Interact

The part of a contract brief that settles when everything happens, in what
order, and what counts towards each number. Made from Wickdown's and
Wickstand's contract briefs in Chapter 11 of *Building C++ Games with AI*.
Its passages replace the first and the tests' paragraphs of
`kit/contract-brief.md`.

---

Write the contract for [the features]: [what they do on their own, and
when]. This is where [the game]'s features start to meet, because each new
thing meets every old one. So the contract's most important job is to say
when everything happens, in what order, and what counts towards each
number, so that two features that meet have one answer, written down and
tested.

Then write the tests, with real numbers: [each feature and its timing],
what each [number the player sees] comes to with everything counted, and
the meetings you can name, such as [one thing reaching another]. Wherever
two of these meet, test the meeting. And test [the design's promise to the
player], across [the cases it must hold in]. Earlier tests must still
compile and pass, [the golden runs] included.

---

- Ask for the whole order in one place that every builder reads, and for
  who goes first when two things act at once.
- Ask what stops a loop, wherever a thing can set off its own moment.
- Ask for each number as one sum, a number the screen shows before it
  happens included.
- Expect a meeting the design hides, and decide it before the builder
  starts: in the contract, with a test.
- In the builder's brief, ask for each rule in one place.
