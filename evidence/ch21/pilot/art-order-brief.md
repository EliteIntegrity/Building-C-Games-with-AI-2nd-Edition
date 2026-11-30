You're writing an art order for Codex, which paints the pictures for Wickdown, a deckbuilder in a cave lit by a lamp. The game was built a first time, and Codex painted 72 cards, 20 creatures, 4 caves, the caver and the title for it, to orders the first build's lead wrote. The game has been built again, and its content builder wrote new cards and creatures. So 48 of its 73 cards and 9 of its 24 enemies have no painting. Your order asks Codex for those 57, in the same style, so they sit beside the 40 that fit.

## Read First

- The first build's four orders and their deliveries, in `C:\LCPPBBG\WITH AI\evidence\ch21`: `art-order-001` to `art-order-004`, with their `STYLE.md`, `ART.md`, `art.csv`, `HOW-TO-RUN.md` and `START-HERE.md`, and the `.md` notes beside them. Order 004, the cards, and the order that painted the creatures are your models. Keep their style guide, sizes, guides for the frame and file names exactly, so the new paintings match.
- The paintings themselves, in `C:\LCPPBBG\WITH AI\game\assets\art` (read only), to see the style.
- The new game's data, in `C:\LCPPBBG\WITH AI\pilot\data`: `cards.json` and `enemies.json`, for what each new card does and what each new creature is. Its design is `C:\LCPPBBG\WITH AI\pilot\docs\DESIGN.md`.

## The Order

Make a folder, `C:\LCPPBBG\WITH AI\evidence\ch21\pilot\art-order-005`, in the first build's shape: a `START-HERE.md` for John, saying in a few steps how to run it in Codex; the style guide, carried over; `ART.md`, the order itself; and `art.csv`, one line for each picture. The pictures:

- **The 48 cards** with no painting. Leave out the mended forms, whose ids end in `_plus` or which have the rarity `mended`, since a mended card shares its card's picture. For each, one subject from what the card does, as order 004 did.
- **The 9 creatures** with no painting, each from what it is and does in the data and the design.

Give each picture the file name the game will look for: the card's or creature's id, in the same folders and format as the first build's. Check your list against the data and the art folder with a short script, so no picture is missing or extra, and say in `ART.md` how many there are.

Then copy the whole folder to John's Desktop as `Wickdown art order 005`, so he can run it.

## Rules

- Read only, everywhere but your order's folder and its copy on the Desktop. Change nothing in the game or the evidence beside your folder.
- Download nothing, and change nothing in `C:\_tools`.
- Aim to finish within about 45 minutes. Your final message: where the order is, how many pictures it asks for, and anything John should know before he runs it.
