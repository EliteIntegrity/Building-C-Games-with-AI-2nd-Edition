Thanks: the hand-played fights and the batch runs are exactly what I needed. With my OK to change the contract where it pins these, make three changes:

1. **The Tunnel Worm:** health 30, and its rule becomes a strike. The first time it drops below half health, it Crushes. A wounded worm lashing out is a danger the player sees coming, where a second burrow only made the fight longer.
2. **The Swarm Mother:** health 50.
3. **Lash's two hits:** an intention shows how many times a move hits as well as its number, so Lash shows its 6 twice in the Bright. Add the hit count to the `Intention` in `View.h`, with a test, and show it on the screen.

Then run the batches again for both foes, and tell me the new numbers. Keep every test passing, and change nothing else.

Its answer (49 more tool uses, about 8 minutes; the session came to 646,883 tokens): the Worm at 30 with its rule a Crush, the Mother at 50, and the Intention's new hits field, shown as "hits twice" under the number. 301 test cases. Batches: the Worm's fight about 3 turns shorter with the same health lost; the racing player beats the Mother 97.7% of the time; a careful player still never does. FightDraw.cpp is at 494 lines, so the next change to it must split it.
