# Wickdown: Music Brief 001

For John's Composer. Issued 12 November 2026.

## The Game

Wickdown is a turn-based deckbuilder. A caver goes down through a vast cave system, about a century ago, following the chalk marks of an expedition that never came back. The caver has rope, brass, leather, chalk, picks and an oil lamp that burns down in every fight. The tone is an eerie adventure, not horror and not gore.

## Music That Follows the Lamp

The lamp's Light runs from 10 down to 0. It falls by one at each turn's start, and at 0 the Dark begins: the caver can no longer see what the enemies will do. The music is built in four layers that fall away as the Light drops, so the Dark is nearly silent. The game mixes the layers itself:

| Light | What plays |
|---|---|
| 7 to 10 | All four: the base, the pulse, the harmony and the melody |
| 4 to 6, the Bright | The base, the pulse and the harmony |
| 1 to 3, the Dim | The base and the pulse |
| 0, the Dark | The base alone, quietly |

So each set of layers must stand on its own. The base alone is near-silence with a presence, like a held breath. The base and the pulse are tension. The harmony brings back warmth and space, and the melody is the full, lamplit sound. The game fades a layer in or out over about a second as the Light changes, so a long fight walks down through the layers.

## What's Wanted

Five pieces, each as four stems: base, pulse, harmony and melody. All four stems of a piece are exactly the same length, start together and loop seamlessly.

| Place | When it plays | Mood |
|---|---|---|
| `title` | The title screen | The descent's invitation: wonder, with unease under it |
| `upper` | The dry upper caves, levels 1 to 4 | Curious and careful, dusty and still |
| `middle` | The flooded middle, levels 5 to 8 | Wet, flowing and uneasy |
| `deep` | The deep, levels 9 to 12 | Vast, strange and pressing |
| `boss` | The fight with the Unlit | Dread. The Unlit smothers the lamp every third turn, so the music drops to the base alone again and again, and the base must carry the dread by itself |

Between fights, on the map and at the places, the zone's music plays at the lamp's level, which is usually 6: the base, the pulse and the harmony. The melody is a reward for good Light.

If the layers would work better another way, say so before making all five.

## Start With One

Make the upper caves first, as a test of the direction. When John has listened and answered, make the other four.

## Format

- **Each stem:** 48 kHz stereo, 60 to 120 seconds long, looping seamlessly, with no gap or click at the seam and reverb tails wrapped round.
- **For the game:** Ogg Vorbis at about quality 4, named `music/<place>/<layer>.ogg`, as `music/upper/base.ogg`.
- **Masters:** FLAC of each stem, and of the full mix.
- **Levels:** the four stems summed make the full mix, which should sit at about -16 to -18 LUFS integrated, peaking no higher than -1 dBTP. Don't normalize the stems one by one, since the game plays them at the levels you set.
- **Size:** all twenty Ogg files together under about 8 MB, since the game will also run in a web browser.

## Ownership

Note what instruments and sounds made each piece. A book about making the game will say how its music was made, and the game's author must own it outright. Ableton's own instruments and sounds may be used, as its license allows, but nothing sampled from other people's music.

## Delivery

A folder on John's Desktop named `Wickdown-Music-Delivery-001`, holding the game's files under `music/`, the masters, and a short note: each piece's tempo, key, length and instruments, and anything John should listen for. The game copies `music/` into its assets as it stands.
