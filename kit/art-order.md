# An Art Order

For pictures made by a painter who never sees the game, such as another
maker's AI: a style guide, the order itself, and a brief that asks a fresh
session to write an order matched to art you already have. Made from
Wickdown's fifth art order and the brief that asked for it, in Chapter 21
of *Building C++ Games with AI*, with their game details turned into
blanks.

---

The style guide, `STYLE.md`:

> [Two sentences on the world and its tone.]
>
> - **[The medium]:** [the kind of picture, its brushwork and palette].
> - **[The light]:** [where it comes from, and what falls into shadow].
> - **Readable when small:** the screen is [its size], and on it [each
>   kind of picture is seen this big]. A strong, simple silhouette, and
>   no detail that turns to noise at that size.
> - **[The period or the setting]:** [what belongs, and what never does].
> - **One hand:** every picture as if the same artist made it.
> - **[What the game does to a picture, such as darkening it]:** so
>   paint [each kind] as it looks before the game does it.
>
> Never: [words, frames, signatures, and the styles that don't belong].

The order, `ART.md`, with `art.csv` beside it, one line a picture: its
name, file, size, background, which way it faces and what it shows.

> Please paint [N] pictures for [the game], exactly as `art.csv` lists
> them: [how many of each kind]. [What they'll sit beside.]
>
> - **Match [the earlier pictures],** in `reference/`, and begin every
>   prompt with [the paragraph that began the earlier ones], word for
>   word.
> - **[Each kind of picture]:** [what it shows, which way it faces, where
>   it stands, what the game draws over it, and the part to keep clear].
> - **The files:** [each kind's folder and name, its size in pixels and
>   its background], as the game's list has them.
> - **A long order:** keep `PROGRESS.md`, a line for each picture done,
>   so a run that stops can carry on.
> - **Deliver** one folder, [its name], with the pictures, `NOTE.md` (for
>   each picture, the tool, every prompt and every edit) and `sources/`
>   (each picture as the tool first made it).
> - **Before you deliver,** check every file with a script: [each kind's
>   size, and its corners or its edges]. Then make preview sheets of the
>   new pictures beside the old, at the size the game shows them.
> - **Ownership:** use only your own tool and scripts. No stock images, no
>   other artists' work, and no living artist's name or style in a prompt.

For a fresh session, when there's art to match:

> You're writing an art order for [the painter]. [What it painted before,
> and what's now missing, with the counts.] Read [the earlier orders, the
> pictures themselves, and the data and design that say what each new
> one is]. Keep the style guide, sizes, names and frame guides exactly.
> Make the order in [a folder], with a line in `art.csv` for each picture
> and its subject from what it is or does. Where a new one comes close to
> one that stays, name that one, so the painter keeps them apart. Check
> the list against [the data and the pictures] with a short script, so
> nothing is missing or extra. Tell me how many pictures it asks for, and
> anything I should know before I run it.

---

- Check a delivery with a script before you look at it, and judge the
  style only once the script has passed it.
- Judge by preview sheets, new beside old, at the size the game shows the
  pictures, and then in the game, at every light it has.
- Pin each picture's name, size and background in the game's own code,
  with a check that fails on a wrong one, so the order and the code can't
  drift apart.
