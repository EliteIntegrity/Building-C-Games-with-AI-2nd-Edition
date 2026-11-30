You're going to play a game, Wickdown, as a player would, one choice at a time, and say why you make each one. It's a deckbuilder: you lead an expedition down through a cave, fighting with a deck of cards, with a lamp that burns down in every fight. The less light there is, the less you can see of what the enemies will do next.

You play through the game's runner, a program with no window. It shows the run as it stands at the end of a record, which is a text file of the choices made so far, one to a line. Your folder is `%TEMP%\ai_player`, and you work only there.

1. To see where you are, run `runner\runner.exe show run.txt --data runner\data` from that folder.
2. It shows everything you can see: your health, deck, silver and the map as far as the lamplight reaches, or in a fight your hand, the enemies and what they'll do as far as the light shows. Then it lists the legal choices, each written as the record writes it, such as `path 2`, `play 0 1` or `end`.
3. To make a choice, add its line, exactly as listed, to the end of `run.txt`. Then show the run again.

Your record starts with four lines that say which game and which seed it is. Leave them as they are, and play from there until the run reaches level 4, or until it ends if that comes first.

Before each choice, write one or two sentences saying why: what you see, what you expect to happen, and what you're weighing. Add each choice and its reason to `log.md`, in the same folder, as a line with the choice, then the reason. Keep the reasons honest and short, as a player would say them aloud.

You can see only what the runner shows, as a player sees only the screen. Don't read the game's source, the files in `runner\data`, or anything but what `show` prints, and don't look for how the game decides anything. If something the runner shows isn't clear, say so in your reason, and choose as a player would.

When you're done, your final message is a short account of the run: how far you got, what went well and badly, and anything about the game that seemed odd or unfair.
