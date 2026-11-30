# Wickdown-Audio-Delivery-002-r01 - delivery notes

Order WD-AUDIO-002 revision 1, batch 2, delivery revision 1. Produced 2026-11-12.
Producer: Sound Engineer (Claude Fable 5.2, model id claude-fable-5-2, running as Claude Code in the Claude desktop app, with the sfxlab procedural synthesis toolkit) for John Horton.

Scope: 35 cues from `cues.csv`: 35 new sounds (33 one-shots, 2 loops), one selected file per row (variant `01`); no variation bank.

**Auditioned by a person: not yet.** No person has listened to this batch yet. Every check in this folder is instrumental (measurement, pictures, similarity scoring). John Horton is the listening reviewer; Wickdown verifies technical integration. Batch 001 (WD-AUDIO-001, delivery r01) is accepted: the brief of order WD-AUDIO-002 (12 November 2026) records that John Horton played the game with it over the Composer's music ("[...]") and that it is accepted as delivered, with no r02. Batch 002 has not been auditioned: this is its first delivery (r01). Delivery is not acceptance.

## What this batch is

Thirty-five new sounds for the thirty-five cue ids of order WD-AUDIO-002, one file each (asset id `cue_id#01`):
thirty-three mono one-shots and two stereo loops, the ambiences of the flooded middle and of the deep. With
batch 001's twenty-two they make Wickdown's library of fifty-seven. No variation bank, no music, nothing beyond
`cues.csv`. Everything is procedural synthesis: mathematics computing samples from models of materials and
gestures, driven by a seeded generator. No recordings, sample libraries, stock sounds, other games' sounds or
generative-audio models were used, and nothing was imitated. Each file is a recipe (a function in
`source/recipes/wickdown.py`) plus an integer seed, and each was rendered twice here to prove it reproduces byte
for byte. `provenance.csv` records the origin of every file, layer by layer, for the author and for the book.

The palette is batch 001's: the caver's kit of a century ago, cave animals made strange, and the lamp. There is
still no tone, no chime and no voice anywhere, by construction: every sound is shaped noise, short damped
resonances of modelled materials, or both, and nothing sweeps. Where a sound in this batch is the same thing as
one in batch 001, it is made from the same part, so the two batches are one library:

- the lamp's own voice (three fixed bands of noise) is in `run.trim`, `combat.lost`, `run.won` and `run.lost`;
- the pick's steel is in `combat.hit_blocked`, `combat.won` and `combat.lost`;
- the worn card, the canvas table and the deck's tap are in `cards.discard`, `cards.added`, `cards.used_up`,
  `ui.put_back` and `run.card_gained`;
- the old coin is in `run.coins_out`, the boot and the stone in `status.footing`, the rope and timber in
  `combat.guard_lost`, the breath caught in `run.hurt`, the drop in `status.bleed_tick` and `run.lost`, and the
  tin cup in `finds.wake`, `combat.lost` and `run.rest`.

What is new is small: a breath let out and a breath taken in (air through fixed resonances, no pitched source),
thick glass (dull and dead in a sixtieth of a second), a whetstone on steel, a pair of scissors, and water that
stands, laps, drips and trickles.

## Batch 001, and the brief's answers

- **Batch 001 is accepted**, so its seeds are now pinned in the recipes (`APPROVED_SEEDS_WD_001`) and none of
  its recipes was touched. The proof is in the deviations below: delivery 001 was rebuilt from its seeds with
  today's code and every file came out byte for byte the same.
- **The masters stay under `masters/`**, as the brief confirms.
- **The decoder.** The two new loops are written exactly as batch 001's were. Their lengths are 2,928,000 frames
  (middle) and 3,552,000 frames (deep); three decoders here return exactly those (libvorbis, ffmpeg and
  Chromium). The game's stb_vorbis reported batch 001's lengths exactly, so it should report these too; it is
  one line to confirm on the game's side.

## Choices made, disclosed as the order asks

1. **Loop lengths.** The middle's ambience is 61 s against its music's 67.2 s, and the deep's is 74 s against
   64 s in the deep and in the Unlit's fight. Each pair comes back into step only after a long time (five hours
   and forty minutes in the middle, thirty-nine minutes in the deep), so the ambience's events and the music's
   do not come round together. Sixty-one and seventy-four are also different from batch 001's 72 s.
2. **What the ambiences leave to the music.** Neither holds anything under 90 Hz: the share of each file's
   energy below 90 Hz is 42 dB under the whole in the middle and 46 dB under in the deep, where the music's
   base layers have most of their energy. The middle has no river and no rush. Its bed is one dark band of
   still air and nothing steady above 800 Hz, because in an earlier round a fainter band higher up read to the
   similarity scorer as river rapids, and the river is the music's. The deep has no rockfall, and its bed's
   only slow movement is a drift of under a decibel that takes most of a minute.
3. **Nothing that keeps a pace.** In both ambiences the gap before each event is drawn afresh, so nothing
   recurs at an even interval. Measured on the delivered files, the level of each ambience shows no repetition
   at the music's own periods (the middle's swell every 9.6 s, the Unlit's breath every 5.3 s and its half);
   the figures are in the table below.
4. **"A drip that takes a long time to land."** I built this as two sounds: a tiny tick as the drop glances
   off a ledge high up, then nothing for a little over two seconds, then its landing in water far below, low
   and mostly room, with one echo. A fall of that length is a drop of about twenty-five metres. If you would rather
   have only the far landing, the tick is one line to remove.
5. **The lamp in `combat.lost`.** The direction asks for the lamp knocked away and rolling, and says the lamp's
   voice can carry it, so the flame is heard guttering through the roll and left burning low. In the Dark the
   lamp is already out in the game. The flame is a separate stem (`stems/combat.lost/01/flame.wav`), and a
   version without it is one line, if the game would rather play a dark lamp rolling when Light is 0.
6. **One arrival for a bat and for an ooze.** `enemies.arrive` is a flutter of wings with a low wet drag under
   it, so the one cue can serve something that flies and something that slithers.
7. **Statuses that creatures share.** `combat.heal`, `status.might` and `status.exposed` have nothing in them
   that names the caver. `status.shaken` is built as its direction says, with loose kit and an unsteady breath,
   which suits the caver better than a creature. If it jars when an enemy is Shaken, a creature's version would
   be the fix.
8. **`combat.hit_blocked` is levelled at -25 LUFS**, in the lower half of its band, because the order's
   -6 dBTP ceiling holds a sound that short there. It sits 5 dB under batch 001's hit and 3 dB under the
   caver's own block, which suits a blow wasted.
9. **Scenes with assumed gaps.** The brief gives most timings and they are used as given. It does not give the
   gap between one enemy's move and the next, between a blow and the creature going down, between the card
   table and the end screen, or between a shuffle and the deal. Each scene that needs one says what it assumed.
10. **Scenes with the Composer's music.** The brief asks for the Dark in the middle and in the deep: each
    ambience under its music's base layer at unity gain. I added a third, the deep's ambience under the Unlit's
    base layer, because that base layer is the one that breathes and beats. The three base layers were read from
    the game's music folder and summed in unchanged; they are the Composer's work and are named with their
    hashes below. Nothing was written to the game's folders. To measure the ambiences against the music I read
    all twenty files in that folder, and nothing else of the game: I did not open its code.
11. **Batch 001's files beside this batch.** `review/reference/WD-AUDIO-001/` holds byte copies of the
    twenty-two accepted files, so the scenes can play a whole turn or a whole fight and the page can play the
    lamp's hiss under the new ambiences. They are marked as references and are not part of this order's output.
12. **Who produced it.** Claude Fable 5.2. `source/NOTICES.md` says which code was written when.

## The game's timings

Measured on the delivered files, with the level taken in 20 ms windows:

- **A turn's start.** `combat.turn` is 462 ms long, so it is over well before the next cue at 600 ms.
  `combat.guard_lost` peaks at about 131 ms and is 18 dB down at 200 ms, where `lamp.down` starts. The whole
  start of a turn (turn, Guard falling, lamp, five draws) measures -26.7 LUFS.
- **A turn's end.** `combat.enemies_turn` peaks at about 120 ms and is silent by 400 ms, where the discards
  begin. `cards.discard` is 63 ms long, so five of them 70 ms apart nearly touch and run together; one measures
  -37.0 LUFS and the five together -30.0, half a decibel under batch 001's dealt hand.
- **An enemy's trick.** `enemies.trick` peaks at about 108 ms and is 25 dB down at 190 ms, where what it does
  begins.
- **Enemies called in.** `enemies.arrive` is 444 ms long and ends on its landing at 366 ms, so two arrivals
  500 ms apart do not overlap.
- **A blow wasted.** `combat.hit_blocked` lands like the hit: after `cards.play_attack` at 100, 125 or 150 ms
  the pair measures -23.1 LUFS.
- **A fight won.** Batch 001's `enemies.die` has its last rattle about 650 ms in, which is 50 ms after
  `combat.won` begins. `combat.won` therefore starts almost from nothing (it is 38 dB under its own peak at that
  moment) and its breath rises after the rattle is over.
- **The run's screens.** Sounds that start together were checked together: `run.coins_out` with
  `run.card_gained` measures -25.5 LUFS, with `run.find` -24.6, with `run.mend` -25.2, and `run.hurt` with
  `run.trim` -23.0; none of the pairs peaks above -9 dBTP. The coins fall at about 105, 300 and 508 ms, between
  the other sound's own moments.
- **Tails.** Because playback may be sped up later, tails are short. Apart from the four endings
  (`combat.won`, `combat.lost`, `run.won`, `run.lost`), `run.rest` and `run.trim`, no one-shot is longer than 0.75 s.

The scenes on the review page play exactly these combinations, pre-rendered so the timings are exact.

## The level plan

Relative levels are baked into the files, as in batch 001. From quiet to loud, in LUFS: discard -37, put_back
-34.5, page -34, turn -31.5, added -31, card_removed -30; then used_up, card_gained, guard_lost, finds.wake
and run.rest at -29.5, enemies_turn -29, bleed_tick -28.7; then coins_out, gear, heal, might, footing, shaken,
exposed, mend and run.find at about -27.5; enemies.guard, enemies.trick and run.trim -26; combat.won,
enemies.arrive, finds.break and run.lost -25.5, hit_blocked -25.1, run.hurt -24, run.won -23.5 and
combat.lost -22. Both ambiences are integrated: the middle -32.0 and the deep -32.6, beside batch 001's upper
caves at -32.6. Nothing was normalised to a common peak.

## The two ambiences against the music

| | middle ambience | middle base layer | deep ambience | deep base layer | the Unlit's base layer |
|---|---:|---:|---:|---:|---:|
| loop length | 61.0 s | 67.2 s | 74.0 s | 64.0 s | 64.0 s |
| integrated loudness | -32.0 LUFS | -39.7 | -32.6 | -39.8 | -32.8 |
| true peak | -14.3 dBTP | -25.2 | -14.7 | -21.6 | -15.4 |
| energy under 90 Hz, against the whole file | -42.3 dB | -2.1 dB | -46.5 dB | -2.3 dB | -0.9 dB |
| level repeating at 2.7 s / 5.3 s / 9.6 s (1 = exactly) | -0.04 / -0.06 / -0.08 | -0.13 / -0.52 / 0.58 | -0.11 / -0.03 / 0.07 | 0.28 / 0.18 / -0.27 | 0.66 / 0.45 / -0.41 |

Summed at unity gain over four minutes, so that every alignment of the two loops is included:

| | integrated | true peak |
|---|---:|---:|
| middle ambience + its base layer (the Dark) | -31.4 LUFS | -13.7 dBTP |
| middle ambience + all four layers (full lamplight) | -16.9 LUFS | -4.1 dBTP |
| deep ambience + its base layer | -31.9 LUFS | -14.1 dBTP |
| deep ambience + all four layers | -16.9 LUFS | -4.2 dBTP |
| deep ambience + the Unlit's base layer | -29.7 LUFS | -13.5 dBTP |
| deep ambience + all four layers of the Unlit's fight | -16.9 LUFS | -4.7 dBTP |

In full lamplight the music is about -17 LUFS and each ambience adds under 0.2 dB to it and nothing to its
peak. In the Dark the ambience is the louder of the two by about 7 dB in the middle and the deep, by the
order's own bands, and about level with the Unlit's base layer.

When the game starts an ambience and its music together, their first pass is the one alignment that comes
back every time. The deep's music has its far rockfall at 36.5 s. The deep ambience delivered here was chosen
from eight candidates, by the designer and not by the automatic ranking, because its own rock sounds are the
furthest from that moment: its two trickles of stones are at 17.1 and 25.0 s and its two knocks at 46.9 and
60.0 s. One of its three drips lands at about 38 s, inside the rockfall; it is water, not rock. After the first
pass the two loops drift apart, as the brief asks. The middle ambience's nine laps are at 4.1, 12.7, 16.5,
25.0, 28.3, 35.5, 39.6, 47.8 and 52.7 s, against a swell in its music every 9.6 s; they never keep step.

## What to play first

On the review page, the scenes. "A turn's start, with Guard left over" and "A turn's end" are what is heard
every turn. "A blow wasted, and the caver's Guard holding" is the one confusion the brief warns of. "A fight
won", "A fight lost", "The run won" and "The run lost" are the four endings. "Buying at a trader", "Filling the
lamp with Rock Oil" and "The Knocking" are the pairs that start together. The three Dark scenes are each
ambience under its music's base layer. After those, "A fight in the middle caves" strings a turn, a few cards,
the enemies' turn and a win together over the middle's ambience and batch 001's hiss, and "The level ladder" is
the whole balance in one pass.

## What the scorer says, and how far to trust it

The text-audio similarity scorer is a second opinion only, and a noisy one (differences of a few hundredths
are inside its own noise, and it hears every one-shot looped once a second). Its hints were used where they
agreed with the physics, and then I stopped. The glass fragments in `finds.break` were lowered, dulled and set
under a tap of stone after it heard sparkle. The wingbeats in `enemies.arrive` were made uneven, and made to
slow before the landing, after it heard a helicopter. The scissors in `run.trim` were dulled after it heard an
electric spark. The strap in `cards.gear` was made coarser after it heard a zipper. The middle ambience's bed
was darkened after it heard river rapids. The breath in `combat.turn` was made lower and slower after it heard
sniffing. What it still says is listed per file below, as the first things to listen to and not as verdicts:
"radio static" for anything the lamp does, "wind" for any breath of air, "synthesizer" where it has no words
for a piece of kit.

## Who listened

Nobody has listened to these files. The producer cannot hear and worked from measurements, loop checks and
spectrogram pictures of every candidate (the final round has one hundred and forty-four candidates for the thirty-five cues,
after seven rounds of changes to the recipes). The review page exists so that John can. Delivery is not
acceptance.

## What is in the folder

- `runtime/` - exactly the 35 files the order lists, at the order's own paths and nothing else, so the folder can be copied into the game's `assets/sounds/` as it stands: 33 one-shots as 48 kHz 16-bit mono PCM WAV (TPDF dither, seeded) and 2 loops as Ogg Vorbis at quality 5: `runtime/ambience/middle_01.ogg` (stereo, 2,928,000 frames, 61 s), `runtime/ambience/deep_01.ogg` (stereo, 3,552,000 frames, 74 s).
- `masters/` - one 48 kHz 24-bit PCM WAV per runtime file, undithered, at the same path (for a loop the same name with `.wav`). Masters are the final processed audio: a one-shot's runtime file is its master dithered to 16 bits, a loop's runtime file is its master encoded as Ogg Vorbis, nothing else. The loops' 24-bit masters are kept here and not inside `runtime/`, so that `runtime/` holds only what the game loads.
- `stems/<cue_id>/<NN>/<stem>.wav` - 24-bit stems per asset (named material, onset, body and tail layers for one-shots; named environment layers for loops) that start at sample zero, have the master's length, and received the identical finishing chain; their raw sum reconstructs the master (error per file in `qa/metrics.csv`).
- `manifest.csv` (asset_id, cue_id, variant, work_type and baseline_sha256 columns), `provenance.csv`, `seeds.json` and `master-bus.json` (keyed by asset_id), `SHA256SUMS.txt` (every delivered file except itself, nested checksum lists included).
- `qa/metrics.csv`, `qa/report.json` (headroom margins, loop seam metrics, duplicates against the references), `qa/waveforms/`, `qa/spectrograms/`, `qa/candidates-considered.json`.
- `review/middle_01_seam_check.wav` (stereo), `review/deep_01_seam_check.wav` (stereo) - one seam-check file per loop: the last 3 s of the decoded runtime file followed by its first 3 s (288,000 frames), exactly as a decoder returns them, written as 16-bit PCM, no fades or processing. Review aids, not runtime assets.
- `review/scenes/` - 30 pre-rendered scenes: this delivery's files summed at unity gain at the game's own timings, with batch 001's accepted files where the game plays them and over the loops named where a scene has a bed, so the timings are exact however the page is opened. Three of them also hold the Composer's base layer, as the order asked. Review aids, not runtime assets; listed below.
- `review/reference/WD-AUDIO-001/` - byte copies of batch 001's 22 accepted runtime files with their own small manifest, so the page and the scenes can play them beside this batch. Clearly marked review extras: not deliverables of this order and not counted.
- `review/index.html` - offline listening page (relative links, no embedded audio, no remote dependencies, no autoplay): per-cue playback and repeats, the scenes, a loop selector with loop playback, a second loop under the first, a mono fold-down (over HTTP) and each loop's 24-bit master beside its Ogg file for comparison; `review/LISTENING-NOTES.md`.
- `source/` - the reproduction snapshot with its own README.

## Results at a glance

| cue | type | check | band (LUFS) | measured | headroom target | true peak | margin to -1 dBTP | window (ms) | length | onset ms | endpoints (steps) |
|---|---|---|---|---:|---:|---:|---:|---|---:|---:|---:|
| ui.put_back | new | PASS | -36 to -30 | -34.5 | -12 dBTP | -17.16 | 16.16 | 60-200 | 108 | 1.69 | 1 |
| ui.page | new | PASS | -36 to -30 | -34.0 | -12 dBTP | -15.82 | 14.82 | 100-350 | 235 | 5.31 | 1 |
| cards.gear | new | PASS | -30 to -25 | -27.5 | -9 dBTP | -9.21 | 8.21 | 200-500 | 368 | 2.71 | 1 |
| cards.discard | new | PASS | -38 to -32 | -37.0 | -14 dBTP | -16.98 | 15.98 | 40-100 | 63 | 1.08 | 1 |
| cards.used_up | new | PASS | -32 to -27 | -29.5 | -10 dBTP | -17.04 | 16.04 | 250-600 | 390 | 2.02 | 1 |
| cards.added | new | PASS | -34 to -28 | -31.0 | -12 dBTP | -13.05 | 12.05 | 150-400 | 178 | 0.25 | 1 |
| combat.hit_blocked | new | PASS | -26 to -22 | -25.1 | -6 dBTP | -6.05 | 5.05 | 120-350 | 175 | 0.52 | 1 |
| combat.guard_lost | new | PASS | -32 to -27 | -29.5 | -10 dBTP | -14.00 | 13.00 | 200-500 | 346 | 1.27 | 1 |
| combat.heal | new | PASS | -30 to -25 | -27.5 | -10 dBTP | -14.30 | 13.30 | 300-800 | 530 | 2.75 | 1 |
| combat.turn | new | PASS | -34 to -28 | -31.5 | -12 dBTP | -15.35 | 14.35 | 300-700 | 462 | 7.35 | 1 |
| combat.enemies_turn | new | PASS | -32 to -27 | -29.0 | -10 dBTP | -14.78 | 13.78 | 300-700 | 417 | 0.67 | 1 |
| combat.won | new | PASS | -28 to -23 | -25.5 | -8 dBTP | -14.08 | 13.08 | 800-2000 | 1634 | 1.38 | 1 |
| combat.lost | new | PASS | -24 to -20 | -22.0 | -6 dBTP | -8.47 | 7.47 | 1500-3000 | 2530 | 0.29 | 1 |
| status.might | new | PASS | -30 to -25 | -27.5 | -9 dBTP | -12.19 | 11.19 | 200-500 | 348 | 1.4 | 0 |
| status.footing | new | PASS | -30 to -25 | -27.5 | -9 dBTP | -9.79 | 8.79 | 200-500 | 261 | 0.25 | 1 |
| status.bleed_tick | new | PASS | -30 to -25 | -28.7 | -10 dBTP | -10.05 | 9.05 | 150-400 | 179 | 0.46 | 1 |
| status.shaken | new | PASS | -30 to -25 | -27.5 | -9 dBTP | -9.91 | 8.91 | 250-600 | 448 | 0.15 | 1 |
| status.exposed | new | PASS | -30 to -25 | -27.5 | -9 dBTP | -11.76 | 10.76 | 200-500 | 302 | 0.94 | 0 |
| enemies.guard | new | PASS | -28 to -24 | -26.0 | -8 dBTP | -12.80 | 11.80 | 250-600 | 479 | 3.27 | 1 |
| enemies.trick | new | PASS | -28 to -24 | -26.0 | -8 dBTP | -8.92 | 7.92 | 150-450 | 235 | 0.38 | 1 |
| enemies.arrive | new | PASS | -28 to -23 | -25.5 | -8 dBTP | -10.04 | 9.04 | 400-1000 | 444 | 0.21 | 1 |
| finds.wake | new | PASS | -32 to -27 | -29.5 | -10 dBTP | -12.09 | 11.09 | 150-400 | 206 | 0.79 | 1 |
| finds.break | new | PASS | -28 to -23 | -25.5 | -8 dBTP | -9.74 | 8.74 | 300-900 | 505 | 0.31 | 1 |
| run.coins_out | new | PASS | -30 to -25 | -27.7 | -9 dBTP | -9.05 | 8.05 | 300-800 | 652 | 1.79 | 1 |
| run.card_gained | new | PASS | -32 to -27 | -29.5 | -10 dBTP | -12.67 | 11.67 | 200-500 | 256 | 1.42 | 1 |
| run.card_removed | new | PASS | -32 to -27 | -30.0 | -10 dBTP | -15.92 | 14.92 | 250-600 | 332 | 4.35 | 1 |
| run.mend | new | PASS | -30 to -25 | -27.5 | -9 dBTP | -13.90 | 12.90 | 400-1000 | 742 | 0.92 | 1 |
| run.find | new | PASS | -30 to -25 | -27.5 | -9 dBTP | -13.71 | 12.71 | 300-800 | 521 | 3.31 | 1 |
| run.trim | new | PASS | -28 to -24 | -26.0 | -8 dBTP | -15.55 | 14.55 | 400-1000 | 909 | 2.98 | 1 |
| run.rest | new | PASS | -32 to -27 | -29.5 | -10 dBTP | -15.11 | 14.11 | 800-2000 | 1518 | 0.5 | 0 |
| run.hurt | new | PASS | -26 to -22 | -24.0 | -6 dBTP | -10.39 | 9.39 | 300-800 | 544 | 0.21 | 0 |
| run.won | new | PASS | -26 to -21 | -23.5 | -6 dBTP | -11.94 | 10.94 | 2000-5000 | 4328 | 0.81 | 0 |
| run.lost | new | PASS | -28 to -23 | -25.5 | -8 dBTP | -12.91 | 11.91 | 2000-5000 | 4703 | 0.21 | 0 |
| ambience.middle | loop | PASS | -34 to -30 | -32.0 | -9 dBTP | -14.29 | 13.29 | 45000-75000 | 61000 | 0.0 |  |
| ambience.deep | loop | PASS | -34 to -30 | -32.6 | -9 dBTP | -14.74 | 13.74 | 45000-75000 | 74000 | 0.08 |  |

Smallest margin to the -1 dBTP hard ceiling across every file in this delivery: 5.05 dB (combat.hit_blocked). There is no blanket safe gain increase; the per-cue margins are in the table and in `DELIVERY.json`.
Status is the worst of the automated checks: PASS, WARN (a suggested band or target missed, explained below) or FAIL (a hard rule broken; none in this delivery unless listed).

## Loops

| loop | frames | integrated LUFS | true peak | L/R correlation | mono fold loss | head vs tail 3 s | spectral similarity | seam step vs p99.9 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| ambience.middle | 2928000 | -32.0 | -14.29 | 0.808 | -0.44 dB | -0.23 dB | 0.9986 | 0.161 |
| ambience.deep | 3552000 | -32.6 | -14.74 | 0.691 | -0.73 dB | 0.02 dB | 0.9983 | 0.228 |

Beds are generated 2 s longer than the loop and crossfaded (equal power) into their own start; event layers are placed circularly so every tail wraps. The join is therefore part of the synthesis. Play the seam-check files and the loops themselves on repeat at low and normal levels; the numbers above cannot replace that.

## The Ogg Vorbis files against their masters

Every figure for an Ogg file in this document is measured on the decoded audio (decoded by libsndfile), because that is what the game plays. This table sets the decoded file beside its 24-bit master.

| file | size | nominal / average bitrate | decoded frames | master frames | loudness, decoded minus master | true peak, decoded minus master | spectral similarity | seam step, master | seam step, decoded |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `runtime/ambience/middle_01.ogg` | 543 KB | 160 / 72.9 kbps | 2928000 | 2928000 | -0.05 dB | +0.16 dB | 0.99997 | 0.15 | 0.161 |
| `runtime/ambience/deep_01.ogg` | 1078 KB | 160 / 119.4 kbps | 3552000 | 3552000 | -0.12 dB | -0.51 dB | 0.99993 | 0.291 | 0.228 |

Encoder: libvorbis inside libsndfile 1.2.2 (vendor string `Xiph.Org libVorbis I 20200704 (Reducing Environment)`), compression level 0.5, which is Vorbis quality 5 (nominal bitrates read from the streams' own headers: 160 kbps for the stereo ambience.middle, 160 kbps for the stereo ambience.deep), fed the float mix in 16384-frame blocks. Each file is one stream whose page checksums were recomputed and compared, with the end-of-stream flag set and a final granule position equal to the decoded frame count, so a decoder that honours the granule position returns exactly the master's length. libsndfile gives every stream a random serial number; it is replaced by a recorded value (`ogg_serial` in `seeds.json`) and the page checksums recomputed, which is what makes the files byte-repeatable; the audio packets are untouched. "Seam step" is the sample step across the loop point divided by the 99.9th percentile of all sample steps: at or under 1 the join is no larger than the signal's own ordinary movement. A perceptual codec does not keep the waveform of noise, so the sample-by-sample error of a hiss is large by design (it is in `master-bus.json`); the length, the level, the spectrum and the seam are what must survive, and those are the columns above.

## Scenes

The game's timings are tight (a hit 100 to 150 ms after its swing, a move's effect 190 ms after it, discards 70 ms apart, draws 110 ms apart), and a browser opened from disk cannot place two files that precisely. Each scene is therefore pre-rendered: this delivery's runtime files summed at unity gain at the stated offsets, together with batch 001's accepted files where the game plays them (their byte copies under `review/reference/`), over the loops named at the stated gains where a scene has a bed. Nothing is processed; a scene that would exceed 0.98 of full scale is scaled down and says so. The timings the brief gives are used as given; where a scene needs a gap the brief does not give, it says so and names the gap it assumed. The summed peaks show what a busy moment adds up to before the game's own category volumes and the music.

| scene | what it tests | length | summed true peak | max momentary | scaled |
|---|---|---:|---:|---:|---:|
| A turn's start, with Guard left over (`review/scenes/turn-start-guard.wav`) | from the second turn on, at the brief's timings: combat.turn, the caver's Guard falling away 600 ms later, the lamp guttering 200 ms after that (batch 001's lamp.down), and the hand dealt half a second on, five draws 110 ms apart. Twice. | 5.4 s | -13.8 dBTP | -26.7 LUFS | no |
| A turn's start with no Guard, and one with the shuffle (`review/scenes/turn-start-plain.wav`) | combat.turn, the lamp 600 ms later and the deal half a second on; then the same turn when the draw pile has run out, with the shuffle before the deal. The brief does not give the gap between the shuffle and the first draw: one second is assumed. | 6.0 s | -13.8 dBTP | -29.5 LUFS | no |
| A turn's end (`review/scenes/turn-end.wav`) | combat.enemies_turn, the five cards left in the hand discarded from 400 ms, 70 ms apart; then three enemies move: one guards, one plays a trick that leaves the caver Shaken 190 ms later, one lunges and lands 190 ms later. The 400, 70 and 190 ms are the brief's; it does not give the gap between one enemy's move and the next, and about a second is assumed. | 4.2 s | -5.0 dBTP | -17.6 LUFS | no |
| A turn's end, with a bleed (`review/scenes/turn-end-bleed.wav`) | combat.enemies_turn and three discards, then the bleed's toll from the caver; an enemy lunges and lands, and then bleeds in its turn. status.bleed_tick comes back every turn of a bleed, so it must stay small. The gaps around it are assumed. | 3.3 s | -5.0 dBTP | -17.6 LUFS | no |
| The hand gathered up, and dealt (`review/scenes/hand-gathered.wav`) | cards.discard five times 70 ms apart, three times: the hand gathered up in one quick movement. Then, for comparison, batch 001's five draws 110 ms apart. | 4.2 s | -17.0 dBTP | -29.5 LUFS | no |
| A blow wasted, and the caver's Guard holding (`review/scenes/blow-wasted.wav`) | an attack card and combat.hit_blocked 125 ms later; an enemy's lunge and batch 001's combat.blocked 190 ms later; an attack card and batch 001's combat.hit for comparison; and the wasted blow again. A blow wasted must never be taken for the caver's Guard holding. | 4.5 s | -4.4 dBTP | -19.3 LUFS | no |
| The wasted blow at 100 ms and at 150 ms (`review/scenes/blow-wasted-100-150.wav`) | the two ends of the game's range: combat.hit_blocked 100 ms after the swing starts, then 150 ms after. | 2.0 s | -5.8 dBTP | -23.1 LUFS | no |
| Hit, wasted, held (`review/scenes/hit-wasted-held.wav`) | batch 001's combat.hit, this batch's combat.hit_blocked and batch 001's combat.blocked, 900 ms apart, twice: a blow that lands, a blow wasted, a blow the caver's Guard takes. | 5.3 s | -4.3 dBTP | -20.0 LUFS | no |
| A fight won (`review/scenes/fight-won.wav`) | the last blow, the creature going down, and combat.won 600 ms after enemies.die begins, over its tail (the creature's last rattle falls 50 ms into combat.won and must still be heard). Then the reward: batch 001's coins and a card joining the deck. The 225 ms from the hit to the creature going down is as in batch 001's scenes; the reward's timing is the player's. | 4.6 s | -2.3 dBTP | -15.4 LUFS | no |
| A fight lost (`review/scenes/fight-lost.wav`) | an enemy lunges, the blow lands 190 ms later, and combat.lost starts 900 ms after the hurt begins: the caver going down and the lamp rolling away. | 4.0 s | -5.0 dBTP | -17.6 LUFS | no |
| The run won (`review/scenes/run-won.wav`) | over the deep's ambience at unity: the last blow on the Unlit, it goes down, combat.won 600 ms later on the table, and run.won as the end screen opens. The brief says run.won follows close behind combat.won and never overlaps it; the 700 ms between them here is assumed. | 8.9 s | -2.3 dBTP | -12.4 LUFS | no |
| The run lost (`review/scenes/run-lost.wav`) | the last blow lands on the caver, combat.lost 900 ms later on the table, and run.lost as the end screen opens, about 700 ms after combat.lost ends (assumed). No bed, so the long quiet in run.lost is heard as it is. | 9.4 s | -5.0 dBTP | -17.6 LUFS | no |
| Buying at a trader (`review/scenes/buying.wav`) | run.coins_out with run.card_gained, both starting at the same moment, as the game plays them; then run.coins_out with run.find. Each pair must sound right together. | 2.5 s | -9.1 dBTP | -24.6 LUFS | no |
| Filling the lamp with Rock Oil (`review/scenes/rock-oil.wav`) | run.hurt with run.trim, both starting at the same moment, twice: burned, and the lamp a level brighter. | 3.2 s | -9.2 dBTP | -23.0 LUFS | no |
| The Knocking (`review/scenes/the-knocking.wav`) | its mend: run.coins_out with run.mend, both starting at the same moment; then what ignoring it costs: run.hurt alone. | 2.7 s | -9.1 dBTP | -24.0 LUFS | no |
| The Dark in the middle (`review/scenes/dark-middle.wav`) | as the game plays it in the Dark: this batch's middle ambience under the Composer's base layer for the middle, both at unity gain, both from their first frame, for 80 s. The ambience loops at 61 s and the music at 67.2 s, so the scene holds one loop point of each. | 80.0 s | -13.9 dBTP | -26.5 LUFS | no |
| The Dark in the deep (`review/scenes/dark-deep.wav`) | this batch's deep ambience under the Composer's base layer for the deep, both at unity gain, for 80 s. The ambience loops at 74 s and the music at 64 s; the music's far rockfall comes at 36.5 s. | 80.0 s | -14.5 dBTP | -27.6 LUFS | no |
| The Dark in the Unlit's fight (`review/scenes/dark-unlit.wav`) | the deep's ambience also plays under the Unlit's fight: here it is under the Composer's base layer for that fight, both at unity gain, for 80 s. That base layer breathes every 5.3 s and beats under it, and is about 7 dB louder than the other base layers; nothing in the ambience should pulse with it or against it. | 80.0 s | -13.5 dBTP | -26.2 LUFS | no |
| An enemy's trick, five ways (`review/scenes/trick-five-ways.wav`) | enemies.trick with what it does 190 ms later: the caver Shaken; the caver Exposed; the creature healing; two creatures called in, 500 ms apart; and the Unlit putting the lamp out (batch 001's lamp.out). | 7.5 s | -8.0 dBTP | -22.0 LUFS | no |
| Two called in, and three (`review/scenes/arrivals.wav`) | enemies.trick, then enemies.arrive twice, 500 ms apart; then three arrivals 500 ms apart on their own: they must stay separate arrivals. | 3.8 s | -8.9 dBTP | -24.7 LUFS | no |
| An enemy's three moves (`review/scenes/enemy-moves.wav`) | batch 001's enemies.attack, then enemies.guard, then enemies.trick, a second apart, twice: a lunge, a drawing in, something uncanny. | 6.0 s | -7.7 dBTP | -23.0 LUFS | no |
| Guard, five ways (`review/scenes/guards.wav`) | the caver's brace (batch 001's combat.guard), the brace giving way (combat.guard_lost), a creature drawing in (enemies.guard), the caver's Guard holding (batch 001's combat.blocked) and a creature's guard wasting a blow (combat.hit_blocked). | 4.4 s | -6.0 dBTP | -22.0 LUFS | no |
| The statuses, and the heal (`review/scenes/statuses.wav`) | Might, Footing, Bleed applied (batch 001's status.bleed), the bleed's toll, Shaken, Exposed, and health coming back: seven things that must not be confused. | 6.1 s | -9.1 dBTP | -25.5 LUFS | no |
| The cards, both batches (`review/scenes/card-family.wav`) | a draw (batch 001), a discard, a card added; a card picked up (batch 001) and put back; a card used up; a card gained and a card left behind; and a page turned. One deck of worn cards on one canvas table, and one card on stone. | 6.1 s | -12.7 dBTP | -29.5 LUFS | no |
| The kit (`review/scenes/kit.wav`) | the interface's catch (batch 001's ui.click), a find waking, Gear made fast, a find stowed, a find breaking, and a card mended: brass, tin, steel, canvas, glass and stone. | 5.2 s | -9.2 dBTP | -25.5 LUFS | no |
| The lamp's voice in this batch (`review/scenes/lamp-voice.wav`) | batch 001's lamp.up, then the lamp trimmed, the run won, the fight lost and the run lost: the same lamp in all five. | 16.0 s | -8.5 dBTP | -22.0 LUFS | no |
| Two hurts, and the coins both ways (`review/scenes/hurts-and-coins.wav`) | batch 001's combat.hurt and this batch's run.hurt: one family, the second slower and duller. Then batch 001's coins going in and this batch's coins counted out. | 4.1 s | -5.0 dBTP | -19.0 LUFS | no |
| At a camp (`review/scenes/rest-and-leave.wav`) | a rest, the lamp trimmed, a card mended, and a card left behind. | 5.3 s | -13.9 dBTP | -26.0 LUFS | no |
| The level ladder (`review/scenes/level-ladder.wav`) | every one-shot of this batch once, from the quietest target to the loudest: the interface and the cards quietest, the statuses and the kit in the middle, the blows and the endings loudest. Nothing is turned up or down. | 50.6 s | -6.0 dBTP | -22.0 LUFS | no |
| A fight in the middle caves (`review/scenes/a-fight-in-the-middle.wav`) | over this batch's middle ambience at unity and batch 001's lamp hiss at -3 dB: a turn's start with Guard left over; Gear set up; an attack wasted on a guard; a skill and the Footing it gives; a blow that lands; the turn's end with two discards; an enemy guarding, an enemy's trick leaving the caver Shaken, an enemy that lands; the next turn's start; a find waking and healing; the last blow, the creature going down, the fight won, the coins and a card for the deck. The order of events is made up; the timings inside each pair are the brief's. | 21.6 s | -1.9 dBTP | -12.3 LUFS | no |

Scenes that contain the Composer's music (review aids only; the music is the Composer's work, read from the folder the order names and summed in unchanged):

- `review/scenes/dark-middle.wav`: `music/middle/base.ogg` (SHA-256 `b76047bcacb77a3619d11373c5824d603910f155ad58ca6c6db0da4bbc085b31`, 3,225,600 frames at 48000 Hz, 2 channels, integrated -39.7 LUFS, true peak -25.2 dBTP on its own) under ambience.middle; together over the scene: integrated -31.36 LUFS, true peak -13.9 dBTP.
- `review/scenes/dark-deep.wav`: `music/deep/base.ogg` (SHA-256 `7fac5c9568903d3639412093a7ea95f0a4079533a3061da0b2c411221e31cd19`, 3,072,000 frames at 48000 Hz, 2 channels, integrated -39.8 LUFS, true peak -21.6 dBTP on its own) under ambience.deep; together over the scene: integrated -31.84 LUFS, true peak -14.5 dBTP.
- `review/scenes/dark-unlit.wav`: `music/boss/base.ogg` (SHA-256 `1265f69bcab9d2616f8cc233037feeb7817640e2a9f76c6948deea199777a646`, 3,072,000 frames at 48000 Hz, 2 channels, integrated -32.8 LUFS, true peak -15.4 dBTP on its own) under ambience.deep; together over the scene: integrated -29.78 LUFS, true peak -13.5 dBTP.

## Deviations and exceptions

- Nobody has listened before delivery; the producer cannot hear and worked from measurements, loop checks and spectrogram pictures of every candidate. The text-audio similarity scorer is advisory; its nearest wrong labels are listed per file and its limits are stated in the notes.
- Batch 001 is treated as accepted on the strength of this order's brief. Its seeds are now pinned in recipes/wickdown.py (APPROVED_SEEDS_WD_001) and none of its recipes was changed. To prove it, delivery 001 was rebuilt from its seeds with today's code: all 128 of its runtime files, masters, stems and scenes, and both seam-check files, came out byte for byte identical to what was delivered.
- The order gives each loop a length window; the lengths built are 61 s (2,928,000 frames) for ambience.middle and 74 s (3,552,000 frames) for ambience.deep, chosen to differ from the music's 67.2 s and 64.0 s. The middle pair comes back into step after 20,496 s and the deep pair after 2,368 s.
- Every figure for the two Ogg Vorbis files is measured on the decoded audio. Three decoders were run on them, libvorbis (through libsndfile), ffmpeg's own Vorbis decoder, and the one in the Chromium browser used to test the review page, and all three return exactly the master's frame count. The brief reports that the game's stb_vorbis returned batch 001's lengths exactly; Wickdown should confirm that it reports 2,928,000 and 3,552,000 frames for these two.
- The decoded loops sit within 0.15 dB of their 24-bit masters (ambience.middle 0.05 dB under, ambience.deep 0.12 dB under), so both masters are levelled at their targets with no offset. Batch 001's hiss needed 0.4 dB.
- The scenes use the brief's timings as given. The gaps the brief does not give are assumed and named in each scene that has one: about a second between one enemy's move and the next, 225 ms between a blow and the creature going down (as in batch 001's scenes), about 700 ms between the card table's ending and the end screen's sound, one second between a shuffle and the first draw, and under a second around the bleed's toll.
- Three scenes (review/scenes/dark-middle.wav, dark-deep.wav and dark-unlit.wav) contain the Composer's base layers (middle/base.ogg, deep/base.ogg and boss/base.ogg), read from the game's music folder as the brief directs and summed in unchanged at unity gain. They are the Composer's work, they are review aids only, and their hashes are in the notes and in qa/report.json. The brief asks for the middle and the deep; the third, the deep's ambience under the Unlit's fight, was added. To measure the ambiences against the music, all twenty files in that music folder were read. Nothing was written to the game's folders, and the game's code was not opened.
- combat.lost carries the lamp's own voice (a flame guttering through the roll and left burning low), as its direction allows. In the Dark the lamp is already out in the game: the flame is a separate stem (stems/combat.lost/01/flame.wav) and a version without it is a one-line change.
- ambience.deep's 'drip that takes a long time to land' is built as a tiny tick high up and a landing 2.1 to 2.4 s later; the tick is one line to remove.
- Two seeds were chosen by the designer and not by the automatic ranking. ambience.deep is seed 8 of eight candidates: when the ambience and the deep's music start together, its trickles of stones (17.1 and 25.0 s) and its knocks (46.9 and 60.0 s) are the furthest of the eight from the music's rockfall at 36.5 s; one of its drips lands at about 38 s. status.shaken is seed 2 of four: its kit contacts run together as a tremor, where the automatic choice had three separate ticks and a late one alone.
- combat.hit_blocked is levelled at -25 LUFS, in the lower half of its band (-26 to -22), because the order's -6 dBTP ceiling holds a sound of 175 ms there; it measures -25.1.
- status.shaken is built as its direction says (loose kit, small stones, an unsteady breath), which suits the caver better than a creature, although the cue plays for anyone.
- The toolkit was extended for this order: a later order's own scenes and texts; an earlier delivery's accepted files as references (read from that delivery, copied under review/reference/ with a manifest, never re-rendered); and outside files as scene beds (the Composer's base layers). To prove the earlier projects are untouched, one NetHook delivery (004, 145 runtime files, masters and stems) and one Vertical Extremes delivery (006, 92 files) were rebuilt from their seeds with the changed code: every file came out byte for byte identical to what was delivered. The toolkit's bench render from the first commission also still gives its four recorded hashes.
- The source snapshot was tested on its own: copied out of the delivery folder and run with nothing else on the path, it rebuilt all 35 runtime files, the 35 masters, the 109 stems, the two seam-check files and the 30 scenes byte for byte identical to the ones delivered here. For the scenes it was given the delivery's own copies of batch 001's files (review/reference/WD-AUDIO-001) and the game's music folder; without the music folder it rebuilds the other 27 scenes and lists the three it left out.
- The source snapshot contains Wickdown's recipes only (recipes/wickdown.py holds both batches and imports numpy and the sfxlab toolkit and nothing else). The two pipeline modules are named after the project they were first written for (sfxlab/nethook.py, sfxlab/nethook_delivery.py) and contain that project's scorer captions and review-page texts as inert strings; they are declared tools, and no cue recipe, seed or audio of any other project is used.
- The review page was exercised over HTTP in the Claude desktop app's built-in browser (Chromium) only; from disk it falls back to plain audio elements, which is why the timings that matter are pre-rendered as scenes. The page plays the delivered Ogg files directly, so it needs a browser that plays Ogg Vorbis; the loops' 24-bit masters can be looped from the page for comparison, which needs a browser that plays 24-bit WAV. No other browser was tested.
- This delivery was produced by Claude Fable 5.2 (model id claude-fable-5-2). The toolkit modules it reuses were written for earlier commissions (recorded producer Claude Fable 5.1); source/NOTICES.md says which code was written when.
- review/reference/WD-AUDIO-001/ holds byte copies of batch 001's 22 accepted runtime files as clearly marked review extras, so the page and the scenes can play them beside this batch; each matches the hash in the accepted delivery's manifest. They are outside runtime/, hashed like every other file, and not counted as outputs of this order.
- review/*_seam_check.wav are review aids (the exact last 3 s then first 3 s of each runtime loop), hashed like every other file; they are not runtime assets and not counted as outputs.
- review/scenes/ holds 30 pre-rendered scenes (sums of files at the game's timings), hashed like every other file; they are review aids, not runtime assets, and not counted as outputs. 21 of them include accepted files of the earlier batch (the byte copies under review/reference/). 3 of them also contain the Composer's base layers, read from the game's music folder as the order asked and summed in unchanged: those files are the Composer's work, not this delivery's, and are named with their hashes in qa/report.json.

## Cue notes and selection

Each cue lists what was built (stems in playing order), the seeds tried and why the delivered seed was chosen. Levels inside a recipe are per-layer gains after peak normalisation; the finishing chain then sets loudness and the true-peak ceiling.

### ui.put_back (current; `runtime/ui/put_back_01.wav`)

Direction: ui.pick_up's partner: the same stiff card slid back into the hand. A short dry slide that ends in a soft settle, a little lower and softer than the pick-up.

Built: ui.pick_up's partner: the same stiff card slid back into the hand: a short dry slide that ends in a soft settle at 64 ms; lower and softer than the pick-up and without its flick, which belongs to a card leaving the table; about 110 ms

Stems: `card` (onset); `canvas` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -34.5 LUFS, 108 ms, match +0.07), s2 (PASS, -34.5 LUFS, 108 ms, match +0.05), s3 (PASS, -34.5 LUFS, 109 ms, match +0.05), s1 (PASS, -34.5 LUFS, 108 ms, match +0.03). Selected seed 4 (PASS; loudness -34.5 (mid -33.0); clap margin +0.07 pos 0.27).

Note: Listen beside batch 001's pick-up (scene 'The cards, both batches'): the same card going back, lower and softer, with no flick. The scorer's nearest wrong label is 'plastic', as it was for the pick-up; its own caption scores higher.

### ui.page (current; `runtime/ui/page_01.wav`)

Direction: A page of a field notebook turned, or a canvas flap lifted: a soft dry movement of paper or cloth. Players open the log often, so keep it among the quietest sounds.

Built: a page of a field notebook turned: soft dry paper lifted and carried over with a faint crackle, landing with a soft pat; nothing hard in it; among the quietest sounds in the set because the log is opened often; about 240 ms

Stems: `paper` (onset); `cloth` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s3 (PASS, -34.0 LUFS, 235 ms, match +0.11), s2 (PASS, -34.0 LUFS, 235 ms, match +0.02), s1 (PASS, -34.0 LUFS, 234 ms, match +0.10), s4 (PASS, -34.0 LUFS, 234 ms, match -0.03). Selected seed 3 (PASS; loudness -34.0 (mid -33.0); clap margin +0.11 pos 0.20).

Note: Soft paper and nothing hard. One of the quietest files in the library (-34 LUFS) because the log is opened often. If it is lost under the music at normal settings it can come up 2 dB and stay in its band. The scorer's nearest wrong label is 'sparkle', at a margin of 0.11 in the cue's favour.

### cards.gear (current; `runtime/cards/gear_01.wav`)

Direction: Kit set up and made fast: a brass buckle closing, a strap pulled through, a clip snapped onto a rope. It stays in play, so it should sound settled and secure.

Built: kit set up and made fast: a strap pulled through, a brass buckle closing with its tongue and seat, the hand running down to the rope, and a steel clip snapped onto it, which settles; one continuous purposeful movement in under 400 ms; settled and secure, nothing ringing

Stems: `strap` (onset); `buckle` (body); `clip` (body); `rope` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s3 (PASS, -27.5 LUFS, 368 ms, match -0.04), s1 (PASS, -27.5 LUFS, 374 ms, match -0.06), s2 (PASS, -27.5 LUFS, 382 ms, match -0.07), s4 (PASS, -27.5 LUFS, 378 ms, match -0.14). Selected seed 3 (PASS; loudness -27.5 (mid -27.5); clap margin -0.04 pos 0.06).

Note: Three gestures run together: a strap pulled through, a buckle closing (two contacts 18 ms apart), a clip snapped onto the rope. Listen for whether it reads as one piece of kit made fast or as separate clicks; the hand's movement between the buckle and the clip is what joins them and can come up. The strap was made coarser and duller after the scorer heard a zipper. The scorer has few words for kit like this (its own caption scores 0.06).

### cards.discard (current; `runtime/cards/discard_01.wav`)

Direction: cards.draw's partner: one card swept off the table onto a pile. Softer and shorter than the draw, so five at 70 ms apart read as the hand gathered up in one quick movement.

Built: cards.draw's partner: one card swept off the table onto the pile: a short soft slide and a softer pat 36 ms later; shorter and softer than the draw, so five of them 70 ms apart overlap into one gathering movement; the quietest sound in the library; about 60 ms

Stems: `card` (onset). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s2 (PASS, -37.0 LUFS, 63 ms, match -0.20), s3 (PASS, -37.0 LUFS, 61 ms, match -0.21), s1 (PASS, -37.0 LUFS, 75 ms, match -0.22), s4 (PASS, -37.0 LUFS, 60 ms, match -0.21). Selected seed 2 (PASS; loudness -37.0 (mid -35.0); clap margin -0.20 pos 0.05).

Note: The quietest file in the library (-37 LUFS) and 63 ms long. Judge it five in a row, 70 ms apart, in 'The hand gathered up, and dealt': the five measure -30.0 LUFS, half a decibel under batch 001's dealt hand. The same file five times is a soft flutter; if it reads as a rattle, a second variant is the fix. The scorer says 'rattle' because it hears every one-shot looped once a second.

### cards.used_up (current; `runtime/cards/used_up_01.wav`)

Direction: A card put away until the fight is over: slid into a canvas satchel or tucked under a strap, with a soft final pat. Not torn or burnt, and nothing magical.

Built: a card put away until the fight is over: slid off the table, into a canvas satchel where its sound goes dull, and patted down; soft and final; not torn, not burnt, nothing magical; about 400 ms

Stems: `card` (onset); `satchel` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s2 (PASS, -29.5 LUFS, 390 ms, match -0.10), s1 (PASS, -29.5 LUFS, 389 ms, match -0.12), s3 (PASS, -29.5 LUFS, 389 ms, match -0.11), s4 (PASS, -29.5 LUFS, 389 ms, match -0.16). Selected seed 2 (PASS; loudness -29.5 (mid -29.5); clap margin -0.10 pos 0.01).

Note: Listen for the sound going dull as the card goes into the satchel (a second, lower fixed band, not a sweep) and for the final pat at about 296 ms. The scorer's nearest wrong label is 'zipper', which it gives to the canvas.

### cards.added (current; `runtime/cards/added_01.wav`)

Direction: A card slipped onto the table from outside the deck: a short slide and a light tap, with a small papery flick to say it's new. Close to cards.draw's family, but clearly not a draw.

Built: a card slipped onto the table from outside the deck: a small papery flick first, a short slide and a light tap at 92 ms; the draw's family (same card, same canvas) but with the flick in front and a tap where the draw has a pat, so it is clearly not a draw; about 175 ms

Stems: `card` (onset); `canvas` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s2 (PASS, -31.0 LUFS, 178 ms, match -0.16), s3 (PASS, -31.0 LUFS, 179 ms, match -0.17), s4 (PASS, -31.2 LUFS, 178 ms, match -0.19), s1 (PASS, -31.0 LUFS, 178 ms, match -0.21). Selected seed 2 (PASS; loudness -31.0 (mid -31.0); clap margin -0.16 pos 0.09).

Note: It must be clearly not a draw: the papery flick is in front and the tap is lighter and higher than the draw's pat. Play it beside the draw in 'The cards, both batches'. The scorer says 'rattle', from the looping.

### combat.hit_blocked (current; `runtime/combat/hit_blocked_01.wav`)

Direction: The pick striking a creature's guard and doing nothing. It has the same steel contact as combat.hit, but onto shell or stone, with no crack and no body behind it. It's a dull glancing knock. It must read at once as a blow wasted, and never as combat.blocked, which is the caver's own Guard holding.

Built: the pick striking a creature's guard and doing nothing: the same steel contact as combat.hit, onto shell or stone: a hard dull knock in the mids and the point chattering off across it for a tenth of a second; no crack, no body and no low end behind it, so it reads as a blow wasted; steel and shell where combat.blocked is timber and rope, so the two cannot be confused; about 200 ms

Stems: `shell` (body); `steel` (onset); `skid` (body); `stone` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s2 (PASS, -25.1 LUFS, 175 ms, match +0.19), s1 (PASS, -25.0 LUFS, 179 ms, match +0.17), s3 (PASS, -25.1 LUFS, 166 ms, match +0.19), s4 (PASS, -25.2 LUFS, 164 ms, match +0.12). Selected seed 2 (PASS; loudness -25.1 (mid -24.0); clap margin +0.19 pos 0.28).

Note: The first file to listen to critically. It has the same steel contact as the hit, then a hard dull knock and the point chattering off across the guard for a tenth of a second; no crack, no body and no low end. It measures -25.1 LUFS against the hit's -20.0 and the caver's block at -22.0. Play 'A blow wasted, and the caver's Guard holding' and 'Hit, wasted, held'. If the chatter of the skid reads as a ratchet it can be shortened or smoothed. The scorer's nearest wrong label is 'human scream', at a margin of 0.19 in the cue's favour; nothing in the file is voiced.

### combat.guard_lost (current; `runtime/combat/guard_lost_01.wav`)

Direction: The caver's brace giving way, the reverse of combat.guard: a rope slackening, a timber settling back and a little grit sliding. Quieter than combat.guard, since it's a loss and not a blow.

Built: the caver's brace giving way, the reverse of combat.guard: the rope going slack with a last low creak, the timber settling back with one soft dull knock, and a little grit sliding; its weight is in the first fifth of a second, because lamp.down follows 200 ms after it; quieter than the brace; about 380 ms

Stems: `rope` (onset); `timber` (body); `grit` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s1 (PASS, -29.5 LUFS, 346 ms, match -0.01), s2 (PASS, -29.5 LUFS, 338 ms, match -0.07), s4 (PASS, -29.5 LUFS, 340 ms, match -0.06), s3 (PASS, -29.5 LUFS, 330 ms, match -0.07). Selected seed 1 (PASS; loudness -29.5 (mid -29.5); clap margin -0.01 pos 0.12).

Note: Its weight is in the first fifth of a second: it peaks at about 131 ms and is 18 dB down at 200 ms, where lamp.down starts. Listen in 'A turn's start, with Guard left over' for whether the timber's knock reads as a loss and not as another blow; it is lower, softer and duller than the wedge that set the brace.

### combat.heal (current; `runtime/combat/heal_01.wav`)

Direction: Health coming back, with nothing magical: a slow warm settling, like a breath let out or a dressing drawn tight. Creatures heal too, so it must suit a leech or an olm as well as the caver. No chime, no sparkle and no swallow.

Built: health coming back, with nothing magical: a slow warm settling of low-mid air, something drawn gently tight and coming to rest with a soft pat; no formants and no throat in it, so it suits a leech or an olm as well as the caver; no chime, no sparkle, no swallow; about 560 ms

Stems: `cloth` (onset); `warmth` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s2 (PASS, -27.5 LUFS, 530 ms, match -0.05), s1 (PASS, -27.5 LUFS, 530 ms, match -0.07), s3 (PASS, -27.5 LUFS, 530 ms, match -0.08), s4 (PASS, -27.5 LUFS, 530 ms, match -0.05). Selected seed 2 (PASS; loudness -27.5 (mid -27.5); clap margin -0.05 pos 0.17).

Note: A cue the ear must judge. It is a warm low-mid breath of air with something drawn tight and a soft pat at about 412 ms: nothing magical, and nothing that names the caver, so it can serve a leech or an olm. The risk is that it is too plain and reads as a puff of wind, which is what the scorer says. The drawn-tight friction and the closing pat can each come up.

### combat.turn (current; `runtime/combat/turn_01.wav`)

Direction: The caver steadying for the next move: a short breath in and kit settling, with a strap's creak. It's heard every turn, just ahead of the lamp and the deal, so keep it quiet. It's a cue to act, not an alarm.

Built: the caver steadying for the next move: the pack shifting, a strap's creak and a short breath in; no hard contact anywhere, because it is heard every turn; it is over by about 460 ms, ahead of the Guard's cue or the lamp at 600 ms; a cue to act, not an alarm

Stems: `kit` (onset); `strap` (body); `breath` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -31.5 LUFS, 462 ms, match -0.02), s2 (PASS, -31.5 LUFS, 464 ms, match -0.10), s1 (PASS, -31.5 LUFS, 463 ms, match -0.12), s3 (PASS, -31.5 LUFS, 464 ms, match -0.10). Selected seed 4 (PASS; loudness -31.5 (mid -31.0); clap margin -0.02 pos 0.09).

Note: Heard every turn, so it is quiet (-31.5 LUFS) and has no hard contact; it ends at 462 ms. The breath in is the risk: the scorer's nearest wrong label is 'sniffing', at a margin of about zero. The breath was made lower, slower and duller after an earlier round. If it still reads as a sniff it can come down or go, leaving the pack and the strap.

### combat.enemies_turn (current; `runtime/combat/enemies_turn_01.wav`)

Direction: The dark stirring: something large shifting in the gloom, gravel moving and a faint scrabble. A low, short warning that the enemies are about to act, with room for the discards just after it.

Built: the dark stirring: something large shifting in the gloom, gravel moving under it and a faint scrabble of claws; low and short, its weight inside the first 300 ms so the discards that start 400 ms after it are clear; a warning, not an attack; about 450 ms

Stems: `gravel` (onset); `mass` (body); `scrabble` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -29.0 LUFS, 417 ms, match +0.24), s1 (PASS, -29.0 LUFS, 394 ms, match +0.20), s3 (PASS, -29.0 LUFS, 400 ms, match +0.22), s2 (PASS, -29.0 LUFS, 418 ms, match +0.17). Selected seed 4 (PASS; loudness -29.0 (mid -29.5); clap margin +0.24 pos 0.32).

Note: Low and short: it peaks at about 120 ms and is silent by 400 ms, where the discards begin. The low push (70 to 330 Hz) is modest; on small speakers the gravel carries it. The scorer ranks its own caption first among the batch.

### combat.won (current; `runtime/combat/won_01.wav`)

Direction: A short settling, never a fanfare: the caver's breath let out, the pick lowered onto stone, grit settling and the cave's quiet coming back.

Built: a fight won, as a short settling: the caver's breath let out, the pick lowered onto stone with one soft contact of steel and haft, grit and dust settling and the cave's quiet coming back; its first tenth of a second is almost nothing, so the creature's last rattle is heard through it; nothing pitched and nothing that rises, so it cannot be a fanfare; about 1.6 s

Stems: `kit` (onset); `breath` (body); `pick` (body); `grit` (tail); `air` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -25.5 LUFS, 1634 ms, match +0.18), s2 (PASS, -25.5 LUFS, 1634 ms, match +0.13), s3 (PASS, -25.5 LUFS, 1636 ms, match +0.10), s1 (PASS, -25.5 LUFS, 1632 ms, match +0.14). Selected seed 4 (PASS; loudness -25.5 (mid -25.5); clap margin +0.18 pos 0.28).

Note: It starts almost from nothing, on purpose: batch 001's enemies.die has its last rattle 50 ms after this cue begins, and this file is 38 dB under its own peak there. Heard alone, the tiny first touch and the pause after it may seem odd; in the game it sits under that rattle. Listen in 'A fight won' for whether the rattle is still heard and whether the breath and the pick set down read as relief.

### combat.lost (current; `runtime/combat/lost_01.wav`)

Direction: The caver going down onto stone with kit scattering, and the lamp knocked away, rolling over rock with its glass and brass rattling until it comes to rest. The lamp's voice from the first batch can carry it. Heavy and final, never gory.

Built: the caver going down onto stone with the kit scattering, and the lamp knocked away: a dull heavy fall with a second softer thud, the pack, rope, tin cup and pick coming down around it, then the lamp struck clear and rolling over rock, its brass and glass rattling through nine uneven, slowing knocks until it rocks back and lies still, its flame guttering and left burning low; heavy and final, nothing wet and no voice; about 2.5 s

Stems: `fall` (body); `kit` (onset); `lamp` (body); `flame` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s3 (PASS, -22.0 LUFS, 2530 ms, match -0.06), s4 (PASS, -22.0 LUFS, 2530 ms, match -0.06), s2 (PASS, -22.0 LUFS, 2531 ms, match -0.09), s1 (PASS, -22.0 LUFS, 2526 ms, match -0.10). Selected seed 3 (PASS; loudness -22.0 (mid -22.0); clap margin -0.06 pos 0.09).

Note: A heavy fall and the kit coming down, then the lamp knocked away at about 235 ms and rolling: nine knocks, uneven and slowing, the last near 1.3 s, a rock back at about 1.6 s, and the flame left burning low to 2.5 s. Listen for whether the roll reads as a lamp rolling and not as a row of clicks: each knock draws its own pitch and a low rumble joins them. In the Dark the lamp is already out in the game; the flame is a separate stem (stems/combat.lost/01/flame.wav) and a version without it is one line. The scorer's nearest wrong label is 'sparkle' (the glass and brass), at a margin of 0.06 against the cue, after they were dulled.

### status.might (current; `runtime/status/might_01.wav`)

Direction: Strength gathering: a grip tightening, and a low creak of leather or sinew drawn taut, then a firm short knock. It must suit a creature as well as the caver.

Built: strength gathering: a grip tightening, a low dry creak of leather or sinew drawn taut, then one firm short knock, which is the loudest thing in it; no rope, no timber and no metal, so it suits a creature as well as the caver; nothing rises in pitch; about 380 ms

Stems: `grip` (onset); `creak` (body); `knock` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -27.5 LUFS, 348 ms, match -0.01), s2 (PASS, -27.5 LUFS, 343 ms, match -0.04), s1 (PASS, -27.5 LUFS, 345 ms, match -0.04), s3 (PASS, -27.5 LUFS, 349 ms, match -0.07). Selected seed 4 (PASS; loudness -27.5 (mid -27.5); clap margin -0.01 pos 0.22).

Note: A grip, a dry creak of about forty-five catches a second, and one firm knock, which is the loudest thing in it. No rope, timber or metal, so it can serve a creature. If the creak reads as a ratchet or a purr it can be slowed, roughened or shortened.

### status.footing (current; `runtime/status/footing_01.wav`)

Direction: A stance taken: a heel dug into grit and a short sure scrape on stone, one step planted. Unlike combat.guard's brace, it has no rope and no timber.

Built: a stance taken: a heel dug into grit, a short sure scrape on stone and one foot planted, run together as one movement; boot, grit and rock only, with no rope and no timber, so it is not the brace; about 300 ms

Stems: `heel` (onset); `scrape` (body); `plant` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s3 (PASS, -27.5 LUFS, 261 ms, match -0.06), s2 (PASS, -27.5 LUFS, 258 ms, match -0.07), s4 (PASS, -27.5 LUFS, 256 ms, match -0.13), s1 (PASS, -27.5 LUFS, 253 ms, match -0.14). Selected seed 3 (PASS; loudness -27.5 (mid -27.5); clap margin -0.06 pos 0.03).

Note: Heel, scrape and plant, run together; boot, grit and rock only. Play it beside batch 001's combat.guard in 'Guard, five ways': it must not be taken for the brace.

### status.bleed_tick (current; `runtime/status/bleed_tick_01.wav`)

Direction: The bleed's toll, and status.bleed's quiet partner: a small wet drip and a soft dull pat. It comes back every turn of a bleed, so keep it small and plain.

Built: the bleed's toll, status.bleed's quiet partner: a small wet drip, a smaller one after it and a soft dull pat a tenth of a second on; small and plain because it comes back every turn of a bleed; two drops, nothing thick, nothing splashing; about 200 ms

Stems: `pat` (onset); `drip` (onset). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s2 (PASS, -28.7 LUFS, 179 ms, match +0.05), s1 (PASS, -28.5 LUFS, 175 ms, match +0.03), s4 (PASS, -28.8 LUFS, 166 ms, match +0.02), s3 (PASS, -29.4 LUFS, 164 ms, match +0.03). Selected seed 2 (PASS; loudness -28.7 (mid -27.5); clap margin +0.05 pos 0.25).

Note: Small and plain: a drop, a smaller one at about 58 ms and a soft pat at about 108 ms, 179 ms in all. It comes back every turn of a bleed. The pat carries most of its loudness, because a drop is too short to; if it reads as a thud and not as a drip, the pat can come down 3 dB and stay in the band.

### status.shaken (current; `runtime/status/shaken_01.wav`)

Direction: Nerve going: a tremor through loose kit, a few small stones skittering and an unsteady breath. Uneasy, not loud.

Built: nerve going: a tremor through loose kit, a few small stones skittering away and an unsteady breath under them; uneasy rather than loud, no hard single contact and no voice; about 450 ms

Stems: `kit` (onset); `breath` (body); `stones` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s1 (PASS, -27.5 LUFS, 449 ms, match +0.04), s2 (PASS, -27.5 LUFS, 448 ms, match +0.04), s4 (PASS, -27.5 LUFS, 449 ms, match +0.01), s3 (PASS, -27.5 LUFS, 448 ms, match +0.01). Selected seed 2 (PASS; loudness -27.5 (mid -27.5); clap margin +0.04 pos 0.22) by designer override after inspecting the pictures.

Note: Built as its direction says: loose kit trembling, a few small stones, an unsteady breath. That suits the caver better than a creature, though the cue plays for anyone; if it jars when an enemy is Shaken, a creature's version is the fix. Seed 2 was chosen by eye over the automatic choice: its kit contacts run together as a tremor, where seed 1 had three separate ticks and a late one alone. The scorer's nearest wrong label is 'rattlesnake', at a margin of 0.04 in the cue's favour.

### status.exposed (current; `runtime/status/exposed_01.wav`)

Direction: A guard opened: a buckle coming loose, canvas flapping open and a small slip of metal. Something is now unprotected.

Built: a guard opened: a buckle coming loose with a late second contact, canvas flapping open with the puff of air it moves, and a small slip of metal that ends in one tick; something is now unprotected; about 330 ms

Stems: `buckle` (onset); `canvas` (body); `metal` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -27.5 LUFS, 302 ms, match +0.03), s3 (PASS, -27.5 LUFS, 296 ms, match +0.03), s2 (PASS, -27.5 LUFS, 288 ms, match -0.02), s1 (PASS, -27.5 LUFS, 287 ms, match -0.11). Selected seed 4 (PASS; loudness -27.5 (mid -27.5); clap margin +0.03 pos 0.17).

Note: A buckle coming loose with a late second contact, canvas flapping open, and a small slip of metal that ends in one tick. Listen for whether the slip reads as metal sliding and not as a hiss; it is grit and two short fixed resonances.

### enemies.guard (current; `runtime/enemies/guard_01.wav`)

Direction: A creature drawing in: shell plates closing, coils tightening or a body pressed low against rock, with a scrape and a settle. It's not the caver's brace, so it has no rope, timber or metal.

Built: a creature drawing in: a hard body scraped across rock, shell plates closing in five quickening dry ticks over the end of the scrape, and a dull settle as it presses low; shell and stone only, with no rope, no timber and no metal, so it is not the caver's brace; about 460 ms

Stems: `scrape` (onset); `plates` (body); `settle` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s1 (PASS, -26.0 LUFS, 479 ms, match -0.04), s3 (PASS, -26.0 LUFS, 481 ms, match -0.06), s4 (PASS, -26.0 LUFS, 490 ms, match -0.10), s2 (PASS, -26.0 LUFS, 484 ms, match -0.02). Selected seed 1 (PASS; loudness -26.0 (mid -26.0); clap margin -0.04 pos 0.11).

Note: A scrape, shell plates closing, a settle at about 285 ms. The five plate ticks begin at 170 ms over the end of the scrape and may be hard to pick out; they can come up. No rope, timber or metal: play it beside the caver's brace in 'Guard, five ways'.

### enemies.trick (current; `runtime/enemies/trick_01.wav`)

Direction: Something uncanny about to happen: a dry rasp, a click of chitin or a quick hiss from something not human. Like enemies.attack, it peaks within 150 ms and gets out of the way of what follows.

Built: something uncanny about to happen: a dry rasp of chitin, one click and a quick hiss from something not human; it peaks at about 120 ms and is more than 20 dB down by 190 ms, where what the trick does begins; no call, no voice; about 220 ms

Stems: `rasp` (onset); `click` (body); `hiss` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s3 (PASS, -26.0 LUFS, 235 ms, match +0.00), s4 (PASS, -26.0 LUFS, 236 ms, match -0.02), s2 (PASS, -26.0 LUFS, 234 ms, match -0.02), s1 (PASS, -26.3 LUFS, 235 ms, match -0.03). Selected seed 3 (PASS; loudness -26.0 (mid -26.0); clap margin +0.00 pos 0.21).

Note: A rasp, a click and a quick hiss: it peaks at about 108 ms and is 25 dB down at 190 ms, where what the trick does begins. The scorer's nearest wrong label is 'rattlesnake', at a margin of zero, which is fair: a dry rasp and a hiss is what a rattlesnake is to it. If it reads as a snake and not as something of the cave, the hiss can come down and the click up.

### enemies.arrive (current; `runtime/enemies/arrive_01.wav`)

Direction: Something coming out of the dark: a flutter or a wet slither growing from far to near, and ending close. Two in a row, 500 ms apart, must not blur together.

Built: something coming out of the dark: an uneven flutter of wings with a low wet drag under it, far off at first and growing to full in a third of a second, slowing as it brakes and landing close with a soft pat and two claws at 366 ms; it ends there, inside half a second, so two in a row 500 ms apart stay two arrivals; serves a bat or something that slithers; no call

Stems: `far` (onset); `near` (body); `slither` (body); `landing` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s3 (PASS, -25.5 LUFS, 444 ms, match -0.00), s2 (PASS, -25.5 LUFS, 454 ms, match -0.00), s1 (PASS, -25.5 LUFS, 452 ms, match -0.02), s4 (PASS, -25.5 LUFS, 442 ms, match -0.06). Selected seed 3 (PASS; loudness -25.5 (mid -25.5); clap margin -0.00 pos 0.21).

Note: A flutter of wings with a low wet drag under it, far to near, landing at 366 ms; 444 ms long, so two arrivals 500 ms apart do not overlap. The scorer's nearest wrong label is 'helicopter', at a margin of zero: wingbeats growing louder are a rotor to it. The beats were made uneven, and made to slow before the landing, after an earlier round. Listen in 'Two called in, and three'.

### finds.wake (current; `runtime/finds/wake_01.wav`)

Direction: The caver's kit answering: a stopper twisted, a brass catch clicked or a small tin lid. Short and neutral, since what the find does sounds after it.

Built: the caver's kit answering: a stopper twisted and a small tin lid coming free with a dull hollow pop; short and neutral, since what the find does sounds after it; tin and cork where the interface's catch is brass, so it is not a click of the interface; about 200 ms

Stems: `stopper` (onset); `lid` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s3 (PASS, -29.5 LUFS, 206 ms, match -0.05), s4 (PASS, -29.5 LUFS, 210 ms, match -0.11), s1 (PASS, -29.5 LUFS, 208 ms, match -0.11), s2 (PASS, -29.5 LUFS, 206 ms, match -0.12). Selected seed 3 (PASS; loudness -29.5 (mid -29.5); clap margin -0.05 pos 0.07).

Note: A cork twisted and a small tin lid coming free with a dull hollow pop, about 200 ms. Short and neutral by direction. Play it beside the interface's catch in 'The kit': tin and cork against brass.

### finds.break (current; `runtime/finds/break_01.wav`)

Direction: Something of the caver's breaking for good: a small glass vial cracking or brass snapping, and a few fragments falling on stone. Regret, not violence, and nothing magical.

Built: something of the caver's breaking for good: a small thick glass vial cracking in the hand, a dry crunch and not a shatter, the glass crumbling as the hand closes, and five fragments falling on stone in two pairs and a last one, each a dull tap with a little glass in it, over a third of a second; no ring longer than a sixtieth of a second and nothing above 4.5 kHz in the glass, so it does not sparkle; regret, not violence; about 550 ms

Stems: `crack` (body); `crumble` (body); `fragments` (body); `settle` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s3 (PASS, -25.5 LUFS, 505 ms, match +0.05), s4 (PASS, -25.6 LUFS, 493 ms, match +0.04), s2 (PASS, -25.8 LUFS, 496 ms, match +0.05), s1 (PASS, -26.1 LUFS, 504 ms, match +0.04). Selected seed 3 (PASS; loudness -25.5 (mid -25.5); clap margin +0.05 pos 0.19).

Note: A crack, the glass crumbling in the hand, and five fragments on stone, in two pairs and a last one (at about 113, 139, 224, 263 and 347 ms). Glass is the one material in the library that can sparkle, and sparkle is on the avoid list: the scorer heard it in the fragments in an earlier round, and they were lowered in pitch, dulled above 4.5 kHz and set under a tap of stone. Its nearest wrong label is now 'gore and splatter', at a margin of 0.05 in the cue's favour, which it gives to the crunch. Listen for a dull break and not a tinkle; if any tinkle is left, the glass in the fragments can go altogether.

### run.coins_out (current; `runtime/run/coins_out_01.wav`)

Direction: run.coins_in's partner: a few old coins counted out of a leather pouch onto a palm or a stone, one by one.

Built: run.coins_in's partner: the pouch's neck worked open and three old coins counted out one by one, about a fifth of a second apart and not on a beat, each a dull coin at its own random pitch with the hand moving in the pouch throughout; small money, nothing bright; about 620 ms

Stems: `pouch` (onset); `coins` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s1 (PASS, -27.7 LUFS, 652 ms, match +0.08), s4 (PASS, -27.5 LUFS, 627 ms, match +0.04), s3 (PASS, -27.5 LUFS, 642 ms, match +0.05), s2 (PASS, -29.2 LUFS, 640 ms, match +0.01). Selected seed 1 (PASS; loudness -27.7 (mid -27.5); clap margin +0.08 pos 0.21).

Note: The pouch worked open and three coins counted out at about 105, 300 and 508 ms. It plays together with run.card_gained, run.find or run.mend: scenes 'Buying at a trader' and 'The Knocking'. The same dull coin as batch 001's.

### run.card_gained (current; `runtime/run/card_gained_01.wav`)

Direction: A card slid into the deck and the deck squared: a slide and a firm tap. Small and satisfying.

Built: a card slid into the deck and the deck squared: a soft slide and one firm dull tap; small and satisfying, nothing bright; about 290 ms

Stems: `card` (onset); `deck` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s1 (PASS, -29.5 LUFS, 256 ms, match -0.20), s2 (PASS, -29.5 LUFS, 256 ms, match -0.20), s3 (PASS, -29.5 LUFS, 259 ms, match -0.19), s4 (PASS, -29.5 LUFS, 269 ms, match -0.23). Selected seed 1 (PASS; loudness -29.5 (mid -29.5); clap margin -0.20 pos -0.02).

Note: A slide and one firm tap, the same deck tap as batch 001's shuffle. The scorer's nearest wrong label is 'slap', as it was for the shuffle's taps.

### run.card_removed (current; `runtime/run/card_removed_01.wav`)

Direction: A card set down on stone and left: a soft slide and a final pat, then nothing. A small letting go, not a tear.

Built: a card set down on stone and left: a soft slow slide with grit under it, a final pat, the hand coming away, then nothing; a small letting go, not a tear; stone under it where every other card sound has canvas; about 330 ms

Stems: `card` (onset); `stone` (body); `hand` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s1 (PASS, -30.0 LUFS, 332 ms, match -0.10), s3 (PASS, -30.0 LUFS, 335 ms, match -0.15), s2 (PASS, -30.0 LUFS, 335 ms, match -0.17), s4 (PASS, -30.0 LUFS, 333 ms, match -0.18). Selected seed 1 (PASS; loudness -30.0 (mid -29.5); clap margin -0.10 pos 0.09).

Note: Stone under the card, where every other card sound has canvas: grit in the slide and a small tap of stone under the pat. Then the sleeve as the hand comes away, and nothing.

### run.mend (current; `runtime/run/mend_01.wav`)

Direction: Kit repaired by hand: a whetstone drawn along an edge, or a needle pulled through canvas and a knot pulled tight. Careful work, with a little satisfaction.

Built: kit repaired by hand: a whetstone drawn along a steel edge twice, the second stroke shorter and lighter, the edge wiped, and the tool set down with one small knock; careful work; the strokes are grit on steel, friction and not rings, so it is not a blade drawn; about 780 ms

Stems: `hand` (onset); `stone` (onset); `set` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s2 (PASS, -27.5 LUFS, 742 ms, match -0.15), s1 (PASS, -27.5 LUFS, 720 ms, match -0.15), s4 (PASS, -27.5 LUFS, 756 ms, match -0.12), s3 (PASS, -27.5 LUFS, 740 ms, match -0.17). Selected seed 2 (PASS; loudness -27.5 (mid -27.5); clap margin -0.15 pos 0.01).

Note: Two strokes of a whetstone along a steel edge and the tool set down. The scorer does not recognise it (its own caption scores 0.01), so this one is for the ear alone. The strokes are grit with two short fixed resonances of the edge; if they read as a hiss or a spray, the resonances can come up, and if they read as a blade drawn, down.

### run.find (current; `runtime/run/find_01.wav`)

Direction: Something useful stowed: a satchel's flap lifted, a thing of brass or glass set inside with a small clink, and the buckle closed.

Built: something useful stowed: a satchel's flap lifted, a thing of brass and glass set inside with a small muffled clink, the flap brought down and the buckle closed; three gestures with canvas moving between them; the clink is dull and short, never a chime; about 520 ms

Stems: `satchel` (onset); `thing` (body); `buckle` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s3 (PASS, -27.5 LUFS, 521 ms, match -0.14), s2 (PASS, -27.5 LUFS, 521 ms, match -0.06), s1 (PASS, -27.5 LUFS, 518 ms, match -0.09), s4 (PASS, -27.5 LUFS, 509 ms, match -0.16). Selected seed 3 (PASS; loudness -27.5 (mid -27.5); clap margin -0.14 pos 0.00).

Note: A flap lifted, a small muffled clink at about 240 ms (brass, then thick glass a hundredth of a second later), the flap brought down and the buckle closed. The clink is dull and short on purpose.

### run.trim (current; `runtime/run/trim_01.wav`)

Direction: The lamp's own voice, as in the first batch: the wick trimmed with a small snip of scissors, and the flame catching and growing brighter. Warm like lamp.up, but a careful task at a camp.

Built: the lamp trimmed: its own hiss burning low, a small snip of scissors at the wick, then the flame catching with a soft warm whoof and the hiss growing and brightening over half a second before it eases back; lamp.up's warmth with a careful hand in front of it; about 880 ms

Stems: `hiss` (onset); `snip` (body); `flame` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s1 (PASS, -26.0 LUFS, 909 ms, match -0.12), s2 (PASS, -26.0 LUFS, 909 ms, match -0.12), s4 (PASS, -26.0 LUFS, 909 ms, match -0.16), s3 (PASS, -26.0 LUFS, 909 ms, match -0.15). Selected seed 1 (PASS; loudness -26.0 (mid -26.0); clap margin -0.12 pos 0.06).

Note: The lamp's own voice with a snip in front: it burns low, dips as the wick is cut at about 62 ms, then catches and grows over half a second. The scorer's nearest wrong label is 'electric spark', which it gives both to the snip and to the hiss itself (it said the same of batch 001's flicker); the snip was dulled and kept under 5.5 kHz after an earlier round. It plays together with run.hurt when the lamp is filled with Rock Oil.

### run.rest (current; `runtime/run/rest_01.wav`)

Direction: A quiet pause: kit set down, a long breath out, and the cave still around the caver. Restful, but never sleepy or musical.

Built: a quiet pause: the pack set down with the rope and the cup, one long even breath out, and the cave still around the caver; restful and plain, nothing pitched and nothing that rocks or repeats; about 1.5 s

Stems: `kit` (onset); `breath` (body); `air` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -29.5 LUFS, 1518 ms, match -0.14), s2 (PASS, -29.5 LUFS, 1516 ms, match -0.16), s3 (PASS, -29.5 LUFS, 1517 ms, match -0.17), s1 (PASS, -29.5 LUFS, 1515 ms, match -0.16). Selected seed 4 (PASS; loudness -29.5 (mid -29.5); clap margin -0.14 pos 0.01).

Note: The pack set down, one long even breath out, and stillness, 1.5 s. One breath only, so it is rest and not sleep. The scorer says 'wind', which any breath of air is to it.

### run.hurt (current; `runtime/run/hurt_01.wav`)

Direction: Scraped and bruised by the cave: rock grinding on canvas, a body knocked against stone and a breath caught. It's combat.hurt's family, but slower and duller, since it follows a choice and not a blow.

Built: scraped and bruised by the cave: rock grinding slowly on canvas, a body knocked dully against stone and a breath caught after it; combat.hurt's family (the same body and the same breath) but slower and duller, with the grind in front, because it follows a choice and not a blow; about 540 ms

Stems: `grind` (onset); `knock` (body); `breath` (body); `kit` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -24.0 LUFS, 544 ms, match -0.03), s3 (PASS, -24.0 LUFS, 533 ms, match -0.01), s1 (PASS, -24.0 LUFS, 538 ms, match -0.09), s2 (PASS, -24.0 LUFS, 540 ms, match -0.11). Selected seed 4 (PASS; loudness -24.0 (mid -24.0); clap margin -0.03 pos 0.11).

Note: batch 001's combat.hurt made slower and duller: a grind of rock on canvas, a dull knock at about 195 ms and the same breath caught after it. Play 'Two hurts, and the coins both ways'.

### run.won (current; `runtime/run/won_01.wav`)

Direction: The deep letting go: the lamp's flame rising strong and steady, a long breath of air moving up through the cave from far above, and rock settling. A quiet triumph, never a fanfare, since the music carries the rest.

Built: the deep letting go: the lamp turned up, its flame rising strong inside a second and holding steady; then a long breath of air moving up through the cave from far above, swelling under the flame and falling away; and rock settling three times a long way off, a low knock and a few grains each time; a quiet triumph made of light and air, with nothing pitched and nothing that climbs, so it cannot be a fanfare; the music carries the rest; about 4.3 s

Stems: `lamp` (onset); `flame` (onset); `air` (body); `rock` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -23.5 LUFS, 4328 ms, match -0.03), s3 (PASS, -23.5 LUFS, 4330 ms, match -0.03), s2 (PASS, -23.5 LUFS, 4326 ms, match -0.06), s1 (PASS, -23.5 LUFS, 4327 ms, match -0.05). Selected seed 4 (PASS; loudness -23.5 (mid -23.5); clap margin -0.03 pos 0.23).

Note: Four seconds: the lamp turned up and rising strong inside a second, then steady; a long breath of air arriving from about a second in and at its height at two and a half; and rock settling far off at about 1.3, 2.1 and 3.3 s. It is mostly shaped noise by design, and the scorer says 'radio static', as it did for batch 001's hiss. The ear must judge whether it reads as light and air or as noise, with the music over it. The air's swell and the three knocks can each come up.

### run.lost (current; `runtime/run/lost_01.wav`)

Direction: The cave keeping the caver: the lamp's last sputter where it came to rest, then a long silence in the cave's own air, and one far drip at the end. Somber and still, never gory.

Built: the cave keeping the caver: the lamp's last sputters where it came to rest, four of them weakening, a soft choke and a faint wisp; then two and a half seconds of the cave's own quiet air; then one far drip and its room dying away; somber and still, nothing wet beyond that one drop, no voice; about 4.6 s

Stems: `lamp` (onset); `sputter` (onset); `choke` (body); `wisp` (tail); `air` (body); `drip` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -25.5 LUFS, 4703 ms, match -0.07), s1 (PASS, -25.5 LUFS, 4713 ms, match -0.07), s2 (PASS, -25.5 LUFS, 4710 ms, match -0.08), s3 (PASS, -25.5 LUFS, 4703 ms, match -0.12). Selected seed 4 (PASS; loudness -25.5 (mid -25.5); clap margin -0.07 pos 0.23).

Note: Four sputters, each weaker (at 0, 148, 352 and 519 ms), a soft choke at 640 ms and a faint wisp; then about two and a half seconds of very quiet air, about 19 dB under the lamp; then one far drip at about 3.2 s and its room dying away. Whether the quiet is long enough, and whether the drip lands, is for the ear. The air's level, the length of the quiet and the drip's level are each one number.

### ambience.middle (current; `runtime/ambience/middle_01.ogg`)

Direction: Flooded caves: water close by in the dark, a slow lap against a ledge, drips into pools near and far, and a trickle down the rock. The middle's music already holds an underground river in its base layer, so leave the river to it: no rushing water and nothing under 90 Hz. Seamless, and mono-compatible.

Built: flooded caves: water close by in the dark. Damp still air as one dark band; a thin trickle down the rock a little to the left, in clusters of beads with pauses; a slow lap against a ledge 9 times in the loop at uneven intervals; and drips into pools, 7 near and 5 far; no river, no rush and nothing under 90 Hz, all of which the music's base layer already holds; stereo with a common centre so it folds to mono cleanly; exactly 61 s, against the music's 67.2 s, so the two drift apart; the bed crossfaded over 2 s, everything else on the loop circle, events clear of the loop point

Stems: `air` (bed); `trickle` (bed); `laps` (events); `near` (events); `far` (events). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s2 (PASS, -32.0 LUFS, 61000 ms, match +0.10), s1 (PASS, -32.0 LUFS, 61000 ms, match +0.09), s4 (PASS, -32.1 LUFS, 61000 ms, match +0.07), s3 (PASS, -32.0 LUFS, 61000 ms, match +0.06). Selected seed 2 (PASS; loudness -32.0 (mid -32.0); clap margin +0.10 pos 0.27).

Note: Listen over several minutes at the level the game will use, under the music and alone. In 61 s there are nine laps (at 4.1, 12.7, 16.5, 25.0, 28.3, 35.5, 39.6, 47.8 and 52.7 s), seven drips close by and five far off, over one dark band of still air, with a thin trickle a little to the left that swells and nearly stops. The scorer's nearest wrong label is 'rain', at a margin of 0.10 in the cue's favour; an earlier, brighter bed read to it as river rapids and was darkened. If the trickle is too present, or reads as rain, its level is one number (its peaks are 7 dB under the nearest drips); so are the laps' and the drips'.

### ambience.deep (current; `runtime/ambience/deep_01.ogg`)

Direction: The deep: a vast still space, air moving faintly in a chamber too big to see, a rare far-off knock or trickle of stones, and a drip that takes a long time to land. The deep's music already holds the low pressure, the groaning rock and a rockfall, so keep this sparse, above 90 Hz and free of rockfalls. Nothing in it should pulse, since the Unlit's music breathes and beats over it. Seamless, and mono-compatible.

Built: the deep: a vast still space. Air moving faintly in a chamber too big to see, and seven things in 74 s: three times a drip that takes a long time to land, twice a far-off knock with its echo, twice a small trickle of stones; sparse, nothing under 90 Hz, no rockfall, and nothing that pulses or repeats at an even interval, because the Unlit's music breathes and beats over it; stereo with a common centre so it folds to mono cleanly; exactly 74 s, against the music's 64 s, so the two drift apart; the bed crossfaded over 2 s and every event on the loop circle clear of the loop point

Stems: `air` (bed); `drips` (events); `knocks` (events); `stones` (events). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s8 (PASS, -32.6 LUFS, 74000 ms, match +0.03), s7 (PASS, -32.6 LUFS, 74000 ms, match +0.02), s4 (PASS, -32.6 LUFS, 74000 ms, match +0.01), s3 (PASS, -32.6 LUFS, 74000 ms, match -0.07), s6 (PASS, -32.6 LUFS, 74000 ms, match -0.08), s2 (PASS, -32.6 LUFS, 74000 ms, match -0.09), s5 (PASS, -32.6 LUFS, 74000 ms, match -0.12), s1 (PASS, -32.6 LUFS, 74000 ms, match -0.15). Selected seed 8 (PASS; loudness -32.6 (mid -32.0); clap margin +0.03 pos 0.38) by designer override after inspecting the pictures.

Note: Sparse on purpose. In 74 s: three long drips (a tick at 8.1, 35.6 and 43.4 s, each landing a little over two seconds later), two far knocks (46.9 and 60.0 s) and two small trickles of stones (17.1 and 25.0 s), over hollow air. Seed 8 was chosen by the designer from eight candidates, not by the automatic ranking: when the ambience and the deep's music start together, its rock sounds are the furthest of the eight from the music's rockfall at 36.5 s. Listen for whether the tick before each landing reads as one drop falling a long way (it is one line to remove), and whether the knocks, which carry a little of the stone's own pitch into their room, read as knocks and not as notes; they were shortened once for that. The scorer says 'wind', at a margin of about zero, which is what still air is to it.

## QA method

- Loudness: one-shots by maximum momentary loudness (BS.1770 K-weighting, 400 ms window, no gating), zero-padded at the end when shorter than 400 ms so one window holds the whole clip; loops by integrated loudness with gating (pyloudnorm). Targets were set inside each band; the bands are treated as audition aims.
- True peak: 4x oversampled peak (polyphase FIR), hard ceiling -1 dBTP everywhere, per-cue headroom targets from the order applied as the working ceiling (minus 0.05 dB so dither cannot cross it). Headroom is reported per cue.
- Onset: first sample reaching 10 percent of the file peak. Lead silence and tail: relative to peak minus 60 dB. Endpoints: first and last sample of the quantised runtime file, flagged above 2 steps. DC: mean over full scale, flagged above 0.001. Clipping: samples at or above 0.9999. All values finite.
- Finishing chain v2 for one-shots: DC block, optional transient taming (one shared gain curve for mix and stems), loudness gain, trim at each file's own peak minus 60 dB plus a short tail, 0.3 ms and 6 ms raised-cosine edge ramps, mean removal windowed under those ramps so the endpoints stay at zero, true-peak ceiling gain. Loops: per-stem level plan, 2 s equal-power crossfade for beds, circular placement for events, master gain, true-peak ceiling gain, no fades.
- Loops: exact frame count, head/tail RMS over 3 s windows (aim within 1 dB), spectral similarity of head and tail, the sample step across the join relative to the RMS and to the 99.9th percentile of all sample steps, left/right correlation, side-to-mid ratio and mono fold-down loss; a seam-check file per loop.
- Stems: raw sum of the stem files compared with the master file (24-bit LSB) and the float sum before quantisation.
- Ogg Vorbis files: measured on the decoded audio; the stream is read page by page (one stream, every checksum recomputed, end-of-stream flag, final granule position against the decoded frame count) and the decoded file is set beside its 24-bit master (length, loudness, true peak, spectrum, seam step); see the table above.
- Reproduction: every selected cue rendered twice on this machine and compared by SHA-256 of the runtime file (16-bit WAV, or Ogg Vorbis with its recorded stream serial).
- Duplicates: SHA-256 equality, zero-lag correlation between all delivered one-shots, between loops on their first 10 s, and against batch 001's accepted one-shots (the byte copies under `review/reference/`).
- Second opinion: LAION CLAP text-audio similarity between each file and its design direction, minus the best match to the avoid list for that cue (the general list plus cue-specific negatives). Model and limits in `qa/report.json`. It is a ranker, not a listener.
- Tools: Python 3.12.11, numpy 2.5.2, scipy 1.18.1, soundfile 0.14.0 (libsndfile 1.2.2), librosa 1.0.0, pyloudnorm 0.2.0, matplotlib 3.11.1.

## Duplicates

Exact duplicate files: 0. Highest pairwise correlations within this delivery: run.card_gained / run.card_removed 0.096, combat.enemies_turn / status.bleed_tick 0.070, finds.wake / run.rest 0.069. Highest against the references: run.find / combat.hurt 0.109, combat.hit_blocked / ui.click 0.108, combat.guard_lost / cards.play_skill 0.105. Loops (first 10 s): ambience.middle / ambience.deep 0.005. (1.0 would be identical; under 0.5 is unrelated material.)

## Text-audio second opinion

22 of 35 files score closer to something on their avoid list than to their own direction. These are the first files to listen to critically, not verdicts:

- cards.discard#01: nearest avoid 'rattle', margin -0.20
- run.card_gained#01: nearest avoid 'slap', margin -0.20
- cards.added#01: nearest avoid 'rattle', margin -0.16
- run.mend#01: nearest avoid 'synthesizer', margin -0.15
- run.rest#01: nearest avoid 'wind', margin -0.14
- run.find#01: nearest avoid 'synthesizer', margin -0.14
- run.trim#01: nearest avoid 'electric spark', margin -0.12
- run.card_removed#01: nearest avoid 'slap', margin -0.10
- cards.used_up#01: nearest avoid 'zipper', margin -0.10
- run.lost#01: nearest avoid 'radio static', margin -0.07
- combat.lost#01: nearest avoid 'sparkle', margin -0.06
- status.footing#01: nearest avoid 'synthesizer', margin -0.06
- finds.wake#01: nearest avoid 'synthesizer', margin -0.05
- combat.heal#01: nearest avoid 'wind', margin -0.05
- enemies.guard#01: nearest avoid 'synthesizer', margin -0.04
- cards.gear#01: nearest avoid 'sparkle', margin -0.04
- run.hurt#01: nearest avoid 'synthesizer', margin -0.03
- run.won#01: nearest avoid 'radio static', margin -0.03
- combat.turn#01: nearest avoid 'sniffing', margin -0.02
- status.might#01: nearest avoid 'synthesizer', margin -0.01
- combat.guard_lost#01: nearest avoid 'synthesizer', margin -0.01
- enemies.arrive#01: nearest avoid 'helicopter', margin -0.00

## Deferred checks and known weaknesses

- No person has listened to this batch yet; every judgement above is instrumental. Material character, weight, whether a gesture reads in play, and whether a loop stays comfortable on long repeat are for John Horton's ears.
- The review page was exercised in an embedded browser served over HTTP; its file:// branch (plain audio elements, no mono fold-down) was checked by reading the code and resolving every relative link, not by playing from a file:// page. If anything fails when opened from disk, say which browser.
- The mono fold-down toggle for the loops needs the page served over HTTP (browsers do not allow Web Audio to read a file:// page); the fold-down numbers are in the loop table regardless.
- The similarity scorer was trained on real recordings; its scores for mechanisms, consoles, wet textures and quiet ambiences are weak evidence either way.
- Routing, gating by environment, transitions and runtime gains belong to Wickdown.

## Correction history

- Wickdown-Audio-Delivery-002-r01: initial delivery of order WD-AUDIO-002; no finishing corrections were assigned to this order.

## Reproduction

See `source/README.md`. Byte reproduction on this machine was verified for every file (`reproduction_identical` in `qa/metrics.csv`); on another machine it depends on the package versions in `source/requirements-lock.txt`, otherwise expect differences of at most one least-significant bit. An Ogg Vorbis file made with another libvorbis build may differ in its bytes while decoding to equivalent audio; compare the decoded audio with the 24-bit master in that case.
