# Codex's Fourth Order, Chapter 21

13 November 2026. With the caves in, the last paintings still to come are the cards. Art Order 004 asks Codex for the pictures of all 72 cards, at the template's 4:3. Its first three were painted at 3:2, before the template changed, so they're painted again. The order is kept word for word in `art-order-004/`, and a copy is on John's Desktop for him to run.

## What It Asks

- **One subject a card, from what the card does.** Each line of `art.csv` names the card and says in a few words what it does. Then it gives one picture, such as a pick in mid-swing for Pick Swing, or water thrown on the flame for Douse.
- **Close views, like Codex's first three:** the caver's hands and gear close up, or the rock they work on.
- **The frame's own shapes, drawn for the painter.** Three guides show what the game's frame covers, one for each kind of card. The cost's ring and the kind's tag cover the top corners, and the name's banner covers the bottom edge. Each kind's corners are cut, rounded or arched. The guides come from the template's numbers, with a dashed box for the subject that's clear of everything.
- **Lamplit or dark.** The game never darkens a card's picture as the Light falls, as it does the rest. So twelve cards about the dark are painted dark, with the subject picked out by a faint edge of light.
- **A long order made safe to stop.** Codex keeps a list of what it's done, so if it stops, John starts it again with the same words and it carries on.
- **A preview at the game's size:** a sheet of all 72 under their frames, at 216 by 162, nine to a row.

## Before It

- **The contract caught up.** It now says the caves are painted, and that the three first cards are to be painted again at 4:3 (`b516ead`, with the list refreshed in `7dad099`).
- **The style note's sizes were out of date** after the second round, so the order's copy gives the real ones: the caver 160 tall on a screen 1280 by 720, a creature's square 104 to 200 across, and a card's picture 144 wide.

## My Check

The order passed `check_art.py`: 72 pictures, every id a card in the data. Its `SHA256SUMS.txt` freezes it, references and guides included, and the Desktop copy matches.

## For the Book

- **Give the painter the frame, not a description of it.** "Keep the subject in the middle" leaves the painter guessing where the frame's parts fall. A picture of the frame's own shapes, made from the game's numbers, is something to lay over each painting and check.
- **Tell the painter which rules don't apply here.** The style said every picture is painted in full light because the game darkens it. That's true of the figures and the caves but not of the cards, so the order says so.
- **Make a long job safe to stop.** An order for 72 pictures may not finish in one run. A progress list turns a stop into a pause.
