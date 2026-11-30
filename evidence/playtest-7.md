# Playtest 7: The Art Comparison

12 and 13 November 2026. John played "Wickdown to play (the art comparison)": both kinds of art behind F2, the card table as a scene, all five pieces of music and all 57 sounds. The evening he got it: "[...]" His full review the next morning, lightly edited, with the four pictures he attached, kept in `playtest-7/`:

> [...]
> [...]
> "Fight log" could be a small notebook icon in the top right and undo a small icon next to end turn where it's quicker to access.
> [...]
> The generated art is far superior but 100 MB for Web is silly. Let's use both (generated for native, programmed for Web). [...]
> [...]
>
> [...]

The pictures: `labels.png`, the untidy labels; `brace-card.png`, a card as it is now; and two screenshots of another deckbuilder, kept as reference only and never for the book: `reference-only-another-game-hand.webp`, its curved hand, and `reference-only-another-game-zoomed-out.webp`, its zoomed-out fight.

## What It Decides

- **Plan decision 10, the art: both.** The paintings for Windows, and the drawn art for the browser, where 100 MB of paintings would be "[...]" The drawn art takes another pass, the Silt Leech first.
- **The sounds and the music stand.** "All the engineers choices seem fine as they are," so the Sound Engineer's three open choices stay as it built them, and the second batch is accepted. Stage 20 was saved from `main` at `fef1740`.
- **The look builder's layout choices stand,** for now: the slower attacks, one row of statuses under each figure, and the smaller End Turn.

## What Comes Next

- **Tidier labels,** and the turn as a number in a frame.
- **Full screen by default,** with no window or title bar.
- **Icons:** a small notebook for the Fight Log at the top right, and a small Undo beside End Turn.
- **A curved hand,** which frees the corners for the buttons.
- **A scene drawn smaller,** with room for two rows of small creatures, and for effects: particles and decals.
- **Smaller card text and bigger pictures,** in a proper card template, or a set of them. I surveyed all 144 cards: at today's 15 points, the longest words take five lines, 100 units. At 12 points, only Flare, Ambush and their mended forms take five, 80 units, and at 11 points none takes more than four, 60 units.
- **Two questions for my advice:** Guard as a bar, and an automatic end of turn, with "End early" in place of End Turn.

## After the Second Round

John played "Wickdown to play (the second round)" and wrote, with a picture of another game's hand, `playtest-7/stamina-position.webp`, kept as reference only:

> [...]

His perception was right. The figures had shrunk, but the cave painting behind them hadn't changed, and the cards had grown, so the scene gained no real room. I measured web-sized copies of the paintings: the creatures came to about 27 KB each as WebP, against 168 KB as plain PNG. So all the game's pictures could come to 2 or 3 MB. I recommended the paintings everywhere, with smaller copies for the browser, and a real zoom out: caves painted from far back, and a hand that rests lower, with the card under the pointer rising to be read. John: "[...]"