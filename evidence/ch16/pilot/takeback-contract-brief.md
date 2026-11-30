Write a small addition to the fight's contract: taking a card back. When John first played the fights, he asked for undo, and then for the balance to come first: "overrule everything I have said if there is the slightest chance I will mess up the balance". A take-back can't change the balance if it never shows the player anything new. So:

- A card played this turn can be taken back, the last one first, unless playing it drew a card, used a random number or raised the Light, since each of those shows the player something new. Ending the turn is final, and so is a won or lost fight.
- Taking a card back puts the fight exactly as it was before the card: the hand, the piles, Stamina, health, Guard, statuses, the Light, every enemy, those it killed and those it called, and the events.
- When a card can't be taken back, the rules say why, in a form the screen can show, naming the card when the card is the reason, such as "Trim the Wick drew a card."
- A fight's record holds only the choices that stood, so replaying it gives the fight as it ended.

Later chapters build on these names, so your contract must use them: `canTakeBack()` and `takeBack()` in `Fight.h`, beside `canApply()` and `apply()`, and a reason for a refusal. Put the tests in `tests/contracts/Chapter16TakeBackTests.cpp`, with real numbers: each kind of card that can and can't be taken back, taking back several in a row, a take-back that revives a killed enemy and sends a called one away, Gear and statuses put back, the end of a turn and of a fight, and a record that replays to the same hash after a take-back. Every earlier test must still compile and pass, the golden records included. As before, write the contract only, with no code behind the headers, and prove your tests with throwaway code and planted mistakes.

When you're done, tell me what you wrote, what you chose that this brief didn't say, what you left for the builder, and anything you think the contract should settle but couldn't.
