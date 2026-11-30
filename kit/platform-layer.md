# The Platform Layer

For taking a game to a device that allows less, such as a browser or a
phone: what the device changes, behind one interface the rules never see,
decided before any code. Made from Wickdown's and Wickstand's briefs in
Chapter 23 of *Building C++ Games with AI*, with their game details turned
into blanks.

---

For the contract brief:

> Write the contract for the platform layer: what changes when [the game]
> runs on [the new device], rather than as [what it is now]. [The build
> for the new device] is the next job's. This contract is the interface,
> the rules for both, and the tests of [the screens'] side, and [the
> device it runs on now] must play exactly as it does now.
>
> What [the new device] changes, and what the contract must settle:
> - **Saves:** where they live there, which it keeps, and what the game
>   does about the others.
> - **What the device allows:** [quitting, full screen, sound before the
>   first click or key, the shape of the screen].
> - **The pointer:** [a mouse and a finger are one pointer; whatever
>   pointing explains, a long press explains too; what happens when the
>   pointer leaves].
> - **The size:** [the game's own size], scaled to fit any window, with
>   bars.
> - **The download:** [how much before the first screen].
>
> Later chapters build on these names: [the one function that knows
> where the game runs], the only place in the game that knows; [the one
> struct the screens learn from], each field as it is on [the old device]
> unless [the new one] changes it, so a test can hand a screen either.
>
> [Any repair the checks need, which the owner's contract makes.] Show
> each repair failing first. Prove your tests with throwaway code and
> planted mistakes, then delete the code.

For the builder's brief:

> Write [the one function] for [the old device], and fill in [the
> struct] from it once, as the game starts. [Each thing the game does
> with what the struct says.] Before each change, write a test that
> fails without it. The platform's own side can only be tried by
> running the game, so run it unseen, through its real start and its
> real events, and say what you saw.

---

- One function knows where the game runs, and nothing else asks. Have
  the include check hold the screens to that.
- Give the struct the old device's values by default, so a struct made
  with nothing set changes nothing.
- A rule for one device can break another. Run the old one at every
  shape its windows really take.
- Name anything the new device's first click must start, such as the
  sound, and have nothing play before it.
