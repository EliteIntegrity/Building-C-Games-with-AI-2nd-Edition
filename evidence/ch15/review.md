# My Review, Chapter 15

11 November 2026. The drawing layer and the screen part, so that three builders can share them from Chapter 16. While they were being built, John's fourth playtest asked for color and type that carry meaning, and that changed the layer before the split.

## The One-Minute Look

- **Files:** the first round touched 87, adding about 5,750 lines and taking out about 2,960, most of them moved from `src/game` into `src/screen`. The follow-up touched 54 more, adding about 2,900 and taking out 760.
- **Contracts:** none changed by the builder. One changed by me, between the rounds: `Canvas.h` gained text in pieces of their own color and weight.
- **Libraries:** SDL3_ttf, as the contract gave it, and Roboto Mono SemiBold, from John's Ammerow project.
- **Tests:** none removed. The follow-up moved the first round's tests onto the fight holder, and kept every check. There are 23 new screen tests over the two rounds, so 289 in all.
- **Size:** the largest file is the start screen's, at 456 lines.

## The Full Read

- **The layout is what Part 3 needs.** `src/screen/run`, `src/screen/table` and `src/screen/dev` each have their own CMake list and namespace, and the tests for the run's screens and the card table have folders and lists of their own. So two builders can add files without touching the same list.
- **Saving stayed in the game program,** since only the game may write a record's text and the data's fingerprint. The screens save through an interface, `screen::Records`.
- **I looked at the real game,** before and after the follow-up. Before, every number on the table was the same plain color, "Next: Attack 6: Bite 6" included, which is John's point. After the follow-up, attacks and damage are red and Guard is blue. The Light is gold, Stamina teal, and every number bold. The two bats are Drip Bat A and Drip Bat B.
- **The builder named where the contract was vague,** and what it decided: a line is drawn only if all of it fits, a word too wide for its box keeps a line of its own, and edges are drawn inside the box. Those all stand.

## What Went Back

- **Follow-up 1:** John's fourth playtest, and a seam. John asked for color and type that carry meaning, so I changed the contract first: `Canvas.h` gained `Span`, `spans()` and `wrapSpans()`, and Roboto Mono SemiBold arrived for the bold. Then the brief asked for:
  - a palette, and color on the table and in the log
  - intentions in their kind's color
  - status lines that say why
  - same-named enemies told apart
  - any enemy on the start screen

  It also asked for the seam: the builder's `FightInPlay` owned a fight of its own, but a run will own its fights. So the card table and dev screen now play through `FightHolder`, whose four functions are the run's own.

## The Checks

The one command passes on all three presets, with 12 checks each, after both rounds. The tests program has 289 test cases, all passing.

## For the Book

- **A playtest changed a frozen layer, before it was too late.** The drawing layer was frozen for Part 3, but John's notes showed it couldn't color part of a line. Changing it before the split cost one follow-up, but after the split, it would have meant two builders' work redone.
- **A seam found by reading the code.** Nothing failed: `FightInPlay` worked. It just couldn't be given a run's fight without the run's builder changing the card table's files. Reading the shared files before splitting the work found it.
- **The builder's measurement settled a question.** I'd assumed the two weights of Roboto Mono were as wide as each other, from their files. The builder measured it at every size, and they are, so a piece of text measures the same bold or not.
