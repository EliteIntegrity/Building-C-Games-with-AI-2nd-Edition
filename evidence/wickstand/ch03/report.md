# Wickstand's Prototype, Chapter 3

19 November 2026. A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only Wickstand's folder on the branch `prototype`, from the window's commit (`fb8dd6d`), its standing orders, and the brief in `brief.md`, word for word. It was told it couldn't see a window or play, and to check its work unseen and silent, by any means it chose. The harness's counters at its hand-back stood at 168 tool uses, 606,686 tokens and 4,455,320 ms, about 74 minutes. Its work was committed on the branch as `d49a7af`, "The prototype: a survivors-like in one session, to see if it's fun". Its eight frames are in the build folder, `build\shots`, which git ignores. What it said, word for word:

---

The window is now a playable survivors-like, built with SDL3 alone, and the Debug build at warning level 4 builds clean. Nothing is committed. A bot finished a full ten-minute run and some runs to a loss. I drove the real program unseen with made-up key presses, a lost focus and a resize. Two things I could not check: I never heard the sound (I only measured levels), and I only saw the software renderer, not the window on your graphics card.

**What you get**
- **The run:** you light your lamp on the title screen, then Pale Crawlers and Drip Bats come out of the dark from every side, more as the minutes pass. The pick swings every 1.05 seconds at the nearest creature within reach and hits everything in its arc.
- **Sparks and upgrades:** dead creatures drop sparks, and a full spark bar offers three of 11 upgrades on cards. They include Quick Hands (faster swing), Heavy Pick (harder), Bright Lamp, a wider swing up to a full circle, and a lamp that scorches nearby creatures.
- **The lamp:** its light shrinks over the ten minutes and flickers more as the oil runs low. You have 50 health, and the run ends with a results screen whether you fall or last.
- **The look:** a 640×360 pixel-art view scaled up to the window, with everything drawn by code: a pixel font, icons, cave floor and creatures.
- **The sound:** every sound is made by code too, with a cave echo on all of it.

**Details I added for you to keep or veto**
- Stalagmites cast moving shadows away from the lamp, and creatures can lurk in them.
- Creatures' eyes glint just beyond the light. Sparks, glowing fungus and healing mushrooms (glowcaps) also show in the dark, since they make their own light. Everything else is only visible in the lamplight. If eyeshine stretches "I can only see what's in its light" too far, it's a small change to remove.
- At 2:30, 5:00, 7:30 and 9:00 a ring of eyes gathers around you, then charges.
- Bats hang in the air with a squeak before they dive, so you can step aside. Crawlers hurry through the dark and slow down in your light.
- Water drips in the dark, echoing from left or right. You leave footprints, spark chimes climb a scale as you gather them in a row, and your heart beats when health is low.
- Someone else's remains lie in the chamber, with a line of text when you find them. Elder crawlers turn up late. When you're badly hurt, one upgrade card is a Field Dressing (heal 20).
- On a win the creatures flee and every spark flies to you. On a loss the lamp rolls away and gutters out, and eyes gather round you in the dark.

**Changes from how it worked before**
- Escape now pauses, and a second Escape quits, so a stray key can't throw a run away. Losing focus also pauses.
- The window is resizable. F11 fills the screen and M turns the sound off; a gamepad works too.

**Balance**
- A bot that fought sensibly lasted 8.5 minutes on average and finished 7 runs in 16. One that stood still fell after about 2.5 minutes.
- Picking upgrades at random did worse, so the choices matter.
- At first a bot that only ran away won every time, because nothing could catch it. Creatures left far behind now come back out of the dark ahead of you, and new ones lean toward where you're heading.

**What changed in the folder**
- `C:\LCPPBBG\WITH AI\wickstand\CMakeLists.txt`: adds the new sources and warning level 4.
- `C:\LCPPBBG\WITH AI\wickstand\src\main.cpp`: rewritten for the window, input and sound.
- Twelve new files in `C:\LCPPBBG\WITH AI\wickstand\src\`:
  - `game` (the rules, which use no SDL)
  - `upgrades` (the upgrade table)
  - `painter` and `hud.cpp` (drawing and lighting)
  - `art` (the pictures)
  - `audio` (the synthesized sound)
  - `mathx.h` (maths helpers)
- `C:\LCPPBBG\WITH AI\wickstand\AGENTS.md`: now covers the controls, where each part of the code lives, which numbers set the balance, and how to check the game without a window.

**How to check**
- Build and run as before: press F5 in Visual Studio, or use the `cmake` lines in `AGENTS.md`.
- Please listen and tell me what sounds too loud or too quiet.
- Eight full-size frames are in `C:\LCPPBBG\WITH AI\wickstand\build\shots\` (git ignores that folder). I deleted my throwaway test program.
