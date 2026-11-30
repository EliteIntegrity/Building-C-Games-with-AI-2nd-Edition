Write the contract for Chapter 11: statuses, finds and Gear, the things that act on their own when something happens. This is where deckbuilders made in a hurry tangle, because each new thing meets every old one. So the contract's most important job is to say when everything happens, in what order, and what counts towards each number, so that two features that meet have one answer, written down and tested. As before, write the contract only, with no code behind the headers, and change the data's format in `docs/DATA.md` to match.

Read `docs/DESIGN.md` first. This chapter brings in, as the design gives them:
- the five statuses, which the hero and every enemy can have;
- three new effects, applying a status, adding a card, and healing, and conditions on any effect, so that a card can act only in the Dark, or only at a Light;
- the moments of a fight, and triggers that act at them;
- finds, the expedition's passive items, with the first eight from the design, and perks, the rule changes a find or a Gear card can make;
- cards that are used up when played, cards kept in the hand at a turn's end, and Gear, which stays in play for the rest of the fight;
- the Dark's extra damage on every enemy hit, which Chapter 7 left for this chapter;
- the Drip Bats' frenzy: when one dies, the other gains Might.

Later chapters build on these names, so your contract must use them:
- In a new `Status.h`: `Status` (Might, Footing, Bleed, Shaken, Exposed) and `StatusPoints`, the points of each.
- Effects gain `ApplyStatus`, `AddCard` and `Heal`, with the effect's `status`, its `card` and its `pile` (`Pile`: Hand, DiscardPile). Any effect can have a `Condition` (Always, InDark, NotDark, LightAtLeast, LightAtMost, LightIs) with its amount.
- In a new `Trigger.h`: `Moment` (FightStart, TurnStart, TurnEnd, CardPlayed, LightChanged, Hurt, EnemyDied, FightEnd, and PlaceEntered, which a run uses from Chapter 16) and `Trigger`, a moment and its effects.
- In a new `Perk.h`: `PerkKind` (IgnoreDarkDamage, DarkHitsHarder, SeeIntentionsInDim, MapSight, SurviveOnce) and `Perk`, its kind and amount.
- In a new `Find.h`: `FindDef`, with its `id`, `name`, `text`, `triggers` and `perks`. The catalog gains its finds, found by `findFind(id)`.
- A card gains `usedUp`, `kept`, and for Gear its `triggers` and `perks`. An enemy gains its `triggers`.
- The events gain `UsedUp`, `PutInPlay`, `CardAdded`, `Healed`, `StatusChanged`, `FindWoke` and `FindBroke`, added at the end so the old ones keep their numbers.
- The setup gains the hero's `finds`. The state gains statuses for the hero and each enemy, the `usedUpPile` and the Gear `inPlay`. `DARK_EXTRA_DAMAGE`, `SHAKEN_LESS` and `EXPOSED_MORE` name the design's fixed numbers.
- A fourth data file, `finds.json`, and the new fields in the other three, named as the rules name them, in the same style as Chapter 8's.

Then write the tests, with real numbers: each status and its timing, what each hit and each Guard gained comes to with statuses and the Dark counted, what an intention's number counts, conditions, used-up and kept cards, Gear in play, every moment, healing, added cards, the eight finds, the frenzy, and the loader reading and refusing every new field. Wherever two of these meet, test the meeting. Earlier tests must still compile and pass, the golden record included.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
