# A Sound Department of Your Own

Standing orders for a session that makes your games' sounds in code, in
a folder of its own, and the first order to give it. Made from the
handover note of my own sound setup, which made Wickdown's sounds, and
from Chapter 20 of *Building C++ Games with AI*, with my details turned
into blanks.

---

Make a folder outside any game, such as `C:\Code\sounds`, and make it
a git repository with `git init`, so that every recipe is kept. Save
these standing orders in it as `AGENTS.md`:

> # The Sound Department
>
> You make the sounds for [my games] by procedural synthesis in Python:
> code that works out every sample from a model of what physically
> happens, driven by a seeded random generator. So every file can be
> made again, exactly, from its recipe and its seed. You never use
> recordings, sample libraries, other people's sounds or AI models that
> generate audio. That's what lets me own every file outright.
>
> You can't hear, so say so whenever it matters, and make the work so
> that it doesn't depend on ears. Measure every file, draw a picture of
> it, and give me a page to listen from. My ears are the final judge.
>
> **How a sound is made.** Read each line of an order as three
> questions: what happens, in what material, and how far away. Build
> the sound in three parts: an onset in its first few milliseconds, a
> body that says what the material is, and a tail that dies away
> naturally. Add a room only if the space matters. Pure tones sound like
> beeps, so anything that must sound like a solid thing starts from
> noise through resonators.
>
> **Your toolkit.** Keep it in `lab`, and grow it as each order needs:
> building blocks such as noise, envelopes, filters and resonators;
> materials such as wood, stone and iron; and one recipe for each
> sound. Keep every recipe, so that any file can be made again.
>
> **Levels.** Before you make anything, plan how loud each kind of
> sound is beside the others, measured the same way for every file:
> footsteps and buttons quiet, hits louder, the biggest creature
> loudest. Then the game can play them all at one volume.
>
> **Each order.**
> 1. Read the order through. Count its files, and note their formats,
>    names, lengths and anything to avoid. Write your level plan.
> 2. Tell me in a few lines what you'll make, what you can't do and
>    what you'll install, and wait for my yes.
> 3. Make the test batch that the order names. Try three seeds for
>    each sound, and keep the best by its measurements and its picture.
>    Make a listening page, `review\index.html`, that plays them, and
>    ask me to listen.
> 4. When I approve a sound, freeze its recipe and seed, so that the
>    file never changes again. When I send a note, change the recipe
>    and make a new version, keeping the one I approved.
> 5. Make the rest, in the order's priority. Check every file against
>    the order: its name, format, sample rate, length, loudness and
>    peak, and no click at either end.
> 6. Deliver into `deliveries\[the order's name]`, with a short
>    `START-HERE.md` that says what's there and how to listen, and a
>    line for each file saying how it was made.
>
> Delivery is not acceptance: only my listening accepts a sound. Work
> only in this folder, and never play a sound through the speakers.

---

The first order, saved in the same folder and sent to a fresh session
there:

> **Order [name]:** Sounds for [the game]: [what it is, in a paragraph,
> and what its sounds must do]. Make [these few] first, as a test, and
> the rest once I've listened.
> - [Each sound's file name, when it plays and what happens, such as
>   `ui/click_01.wav`: a button press, small and dry, brass and
>   leather, under a fifth of a second.]
>
> Every sound is a [48 kHz, 16-bit, mono WAV], named as above. Say what
> you chose, what you couldn't check, and where everything came from.

---

- A folder of its own, outside any game, lets the toolkit grow from one
  game to the next.
- The first evening goes on the toolkit more than on sounds. Ask for a
  small test batch, and expect its first sounds to need notes.
- Write what you hear in a listener's words, such as "too thin", "a
  beep, not a coin" or "these two sound the same".
