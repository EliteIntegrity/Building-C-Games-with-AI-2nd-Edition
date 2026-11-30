Good work, and thank you for checking every finding. Two of the could fixes are worth doing now:

- **Finding 4.** A replay that prints a hash and exits with 0 for a fight that never happened is a check telling a lie, which is worse than no check. Take the foe from the record's file name when one isn't given, and when a replay's choices run out before the fight is over, say so, and exit with 1.
- **Finding 2.** A player can't tell which Drip Bat they hit. Name the two so the boxes and the list of what happened agree, such as "the left Drip Bat" and "the right Drip Bat".

Leave findings 1 and 5. The problem list is rarely seen, and the two helpers can't be mixed up by the build. Add a test for each change where one can be written, run every test, and tell me what you changed.
