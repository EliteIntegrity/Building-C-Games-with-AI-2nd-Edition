Chapter 11's contract is in place. The rules' headers in `src/rules` gain
statuses, conditions, triggers, perks and finds. The four new headers are
shared vocabulary, as `Card.h` is. The data format in `docs/DATA.md` gains
a fourth file, `data/finds.json`, with the design's eight finds, the Drip
Bat has its frenzy, and there are new tests in `tests/contracts`.

- Add the design's other cards to `data/cards.json`, from Heavy Hammer to
  Night Eyes.
- Make every test pass, the earlier ones included. The rules grow more
  here than anywhere else, so keep each status's, each moment's and each
  perk's rule in one place.
- Show it all on the screen: each status, the Gear in play, the cards used
  up and the finds. Before a fight, let me choose the deck as well as the
  enemies: the starting deck, or one of every card. Let me bring a find
  too, or none. The runner must still replay every save, so make each save
  say how its fight began.
