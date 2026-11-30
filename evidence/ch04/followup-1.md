This is close to what I want, and better than my own plan in one place.
Here are my answers.

1. **Content as data files, not C++ tables.** Cards, enemies, finds and
   discoveries go in JSON files in `data/`, and the content part loads and
   checks them. Your reasons for tables are good, but I want the balance
   runs to change numbers without a rebuild, and an AI writing content to
   fail a clear check rather than break the build. Cards keep their own text
   in the files, and a check makes sure its numbers match the effects. I'll
   add nlohmann/json, which is one header, when the data files arrive in
   Chapter 8.
2. **doctest, not a homemade harness.** The contracts are already written
   with it, and I'll put it in `third_party/doctest`.
3. **Yes to SDL_ttf** for the card table in Chapter 17.
4. **Yes, draft the missing parts of the fixed lists** in `docs/DESIGN.md`:
   a heal effect, a summon effect, a short fixed list of perks for the rules
   that Night Eyes, Canary Cage, Brass Compass and Lucky Carabiner change,
   and the list of outcomes for places. Tell me exactly what you added.
5. **Yes to one tuning table.** The caver starts with 50 health.
6. **Yes to the View.** The screens and the bot see a fight only through it,
   and what the lamp hides isn't in it at all. The tests may read the whole
   state. Events stay small: each says what changed and by how much, which
   is enough to animate, and the screen reads the View once a choice is
   done.
7. **Names:** call the parts `rules`, `content`, `screen`, `sound` and
   `platform`, each with its own namespace, and keep your drawing layer
   inside the screen part, as `screen/draw`. The bot is its own small
   library. The programs are `game`, `tests` and `runner`, which replays
   records and runs the bot and the balance batches.
8. **Yes, write it down.** Put the map in `docs/ARCHITECTURE.md`, and each
   decision we've made today in `docs/DECISIONS.md`, dated, with its reason.
   In `AGENTS.md`, add the dependency rules, the test command, that shared
   headers change only with my OK, and that no one edits a contract to make
   it pass. Add the code style too: braces on their own lines, PascalCase
   types, camelCase functions and variables, a trailing underscore on
   private members, and files under 500 lines.

When you've written them, tell me what you changed.
