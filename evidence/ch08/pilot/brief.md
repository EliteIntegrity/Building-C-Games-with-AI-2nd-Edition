Chapter 8's contract is in place: the data files' format in
`docs/DATA.md`, the data files themselves in `data/`, the content part's
header `src/content/Load.h`, and new tests in `tests/contracts`. The rules
no longer make the starting cards in code: `starterCatalog()` and
`starterDeck()` have left `Catalog.h`, and the tests now load them from the
data files.

- Take the code out of the rules that made the starting cards and the
  Pale Crawler.
- Write the content part behind `Load.h`, with nlohmann/json from
  `third_party/nlohmann`, so that every test passes, the earlier ones
  included.
- The game and the runner load the data folder when they start. If there
  are problems, the game shows them instead of a fight. Let me choose the
  fight at the start: the Pale Crawler, or two Drip Bats.
