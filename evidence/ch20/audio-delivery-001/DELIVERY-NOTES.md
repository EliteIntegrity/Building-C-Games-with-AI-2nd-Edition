# Wickdown-Audio-Delivery-001-r01 - delivery notes

Order WD-AUDIO-001 revision 1, batch 1, delivery revision 1. Produced 2026-11-12.
Producer: Sound Engineer (Claude Fable 5.2, model id claude-fable-5-2, running as Claude Code in the Claude desktop app, with the sfxlab procedural synthesis toolkit) for John Horton.

Scope: 22 cues from `cues.csv`: 22 new sounds (20 one-shots, 2 loops), one selected file per row (variant `01`); no variation bank.

**Auditioned by a person: not yet.** No person has listened to this batch yet. Every check in this folder is instrumental (measurement, pictures, similarity scoring). John Horton is the listening reviewer; Wickdown verifies technical integration. No Wickdown sound has been auditioned yet: WD-AUDIO-001 is the first order and this is its first delivery (r01). Delivery is not acceptance.

## What this batch is

Twenty-two new sounds for the twenty-two cue ids of order WD-AUDIO-001, one file each (asset id `cue_id#01`):
twenty mono one-shots and two loops, the lamp's hiss (mono) and the upper-cave ambience (stereo). No variation
bank, no music, nothing beyond `cues.csv`. Everything is procedural synthesis as `HANDOVER.md` describes it:
mathematics computing samples from models of materials and gestures, driven by a seeded generator. No
recordings, sample libraries, stock sounds, other games' sounds or generative-audio models were used, and
nothing was imitated. Each file is a recipe (a function in `source/recipes/wickdown.py`) plus an integer seed,
and each was rendered twice here to prove it reproduces byte for byte. `provenance.csv` records the origin of
every file, layer by layer, for the author and for the book.

The palette is the caver's kit of a century ago and nothing else: steel on stone, hemp rope and timber, canvas
and leather, brass, stiff worn cards on a canvas-covered table, grit, a little water, cave animals made
strange, and the lamp. There is no tone, no chime and no voice anywhere in the batch, by construction: every
sound is shaped noise, short damped resonances of modelled materials, or both. No filter sweeps either:
everything that swells does it by level and by mixing in a second fixed band. The one thing whose pitch moves
is the low thump under a blow or a footfall, a damped resonance that falls a little as it dies, as a struck
mass does.

## Choices made, disclosed as the order asks

1. **Loop lengths.** The order gives windows. The hiss is 32 s (1,536,000 frames, window 20 to 40 s) and the
   ambience 72 s (3,456,000 frames, window 45 to 75 s). The ambience is near the top of its window on
   purpose: its events are rare, and the longer the loop, the longer before a drip or a tap comes round again.
2. **Where the loops' 24-bit masters are.** The brief asks for a 24-bit WAV master "beside" each Ogg file, and
   also says the game copies `runtime/` into `assets/sounds/` as it stands. I have put every master under
   `masters/` at the same path (`masters/lamp/hiss_01.wav`, `masters/ambience/upper_01.wav`) and kept
   `runtime/` to exactly the twenty-two files the game loads. If you want the two WAV masters physically next
   to the Ogg files, say so and r02 will move them; nothing else would change.
3. **Ogg Vorbis at quality 5.** The loops are encoded by libvorbis (inside libsndfile, the audio library this
   toolkit already uses) at Vorbis quality 5, from the floating-point mix. The stream headers confirm the
   setting: nominal 96 kbps for the mono hiss and 160 kbps for the stereo ambience. One trap is recorded in
   the code for whoever reads it later: libsndfile's own "compression level" runs opposite to Vorbis quality
   and agrees with it only at 0.5.
4. **Repeatable Ogg files.** libsndfile gives every Ogg stream a random serial number, so two encodings of
   the same audio differ in a few hundred bytes. The pipeline replaces the serial with a recorded value and
   recomputes each page's checksum; the audio packets are untouched. Both loops then reproduce byte for byte,
   like the WAV files.
5. **The hiss master sits 0.4 dB high.** Vorbis returns this kind of noise about 0.4 dB lower than it was
   given. What the game plays is the decoded file, so the hiss master is levelled at -38.6 LUFS and the
   decoded file measures -39.0. Every figure quoted for a loop is measured on the decoded audio.
6. **Asset ids from the first batch.** Records, stems and seeds are keyed by `cue_id#01`, and stems sit under
   `stems/<cue_id>/01/`, so that when batch 002 or a later order brings second variants the layout does not
   change.
7. **No rooms on the one-shots.** The brief asks for close, physical sounds, and the game has an ambience and
   music that carry the space. Every one-shot is dry. Only the far events inside the ambience loop have rooms.
8. **Who produced it.** This delivery was produced by Claude Fable 5.2. The toolkit and pipeline it reuses were
   written earlier (recorded producer Claude Fable 5.1); the Wickdown recipes and the Ogg and loop-window
   extensions of the pipeline were written for this order. `source/NOTICES.md` says which is which.

## The lamp

The four lamp cues and the hiss share one generator, three fixed bands of noise at fixed levels (the hiss of
burning vapour, a softer breath under it, a little of the flame's low roar), so the lamp has one voice
whatever it is doing.

- **lamp.hiss** is that voice held steady, with tiny slow wavers of about half a decibel at two unrelated
  rates and a fine unsteadiness. No events, nothing periodic.
- **lamp.up** is the wheel's small brass tick, a soft warm whoof, and the lamp's own hiss rising over 400 ms
  and brightening as a higher band joins it (two fixed bands; nothing sweeps).
- **lamp.down** is three small irregular sputters in the first 140 ms over the hiss, which then drops 8 dB and
  stays down. It is heard once a turn, so it is short and soft.
- **lamp.flicker** is the hiss wavering at a flame's pace for a quarter of a second with one small soft spit.
- **lamp.out** is built as the direction says: the hiss flares unsteadily for 88 ms and is choked in 8 ms,
  with a soft low puff, a short dry snuff and one tick of cooling brass. Then a breath of near silence: the
  file is more than 50 dB under its peak from about 129 to 163 ms. Then a thin wisp, one narrow airy band,
  which wavers and thins to nothing over about 800 ms (it is 20 dB under its own start by about 565 ms).
  The game stops the hiss loop as lamp.out starts; the flare at the front of the file covers that join, so
  the loop does not need a fade.

## The game's timings

Measured on the delivered files, with the level taken in 20 ms windows:

- **cards.play_attack** peaks at about 39 ms. It is 10 dB down at 100 ms, 14 dB down at 125 ms and 21 dB down
  at 150 ms; 96 percent of its energy is spent before 100 ms. The hit that lands 100 to 150 ms after it has
  the room the brief asks for.
- **enemies.attack** peaks at about 84 ms, holds within 3 dB of that until 150 ms, and is 16 dB down at
  190 ms, where the hit lands; 91 percent of its energy is spent before 150 ms.
- **cards.draw** is 94 ms long, so five of them 110 ms apart do not overlap: 16 ms of silence separates each
  from the next. Nothing in it is hard (a soft slide with a 6 ms rise, then a dull pat), so the five run
  together as a hand being dealt. One draw measures -35.5 LUFS; the five together measure -29.5.
- **A turn's start** (five draws with lamp.down starting on the first) measures -26.4 LUFS.

The scenes on the review page play exactly these combinations, pre-rendered so the timings are exact.

## The level plan

Relative levels are baked into the files, as the brief asks: the interface quietest, cards and the lamp
modest, the blows loudest. Targets were set inside each band and every file landed on its target (the table
below has the measurements). From quiet to loud, in LUFS: draw -35.5, click -34, pick-up -33.5, flicker -31,
shuffle, play_skill, lamp.down and step -29.5, coins -28, play_attack -27.5, guard and lamp.up -26,
bleed -25.5, lamp.out -24, enemies.attack -23, blocked -22, enemies.die -21, hit -20, hurt -19,
hit_heavy -17. The hiss is -39 and the ambience -32.6, both integrated. Nothing was normalised to a common
peak, and the low end is kept modest everywhere except hit_heavy and enemies.die, as the brief asks.

## How the blows reach their level

The order's bands for the blows are loud for sounds this short under their peak ceilings (the hit must
average about 17 dB under its ceiling over 400 ms). A single sharp contact cannot do that; what can is a dull
dense body under the contact. So each blow is three things: the contact (steel, or timber for the block), a
dry crack that breaks into splinters, and a dull dense body held for 45 to 95 ms and then dying. The body's
own peaks are rounded with a soft saturation, applied to that layer only, never to a contact or a crack; this
is recorded per layer in the stem plan. The bodies are kept dull on purpose (the hit's body is rolled off
above 1.5 kHz), so a blow reads as a blow and not as a report. combat.hit_heavy is the same family with the same
steel lower, a bigger crack, a longer and lower body, a low thump at 68 Hz and a little grit falling after.
combat.hurt is a dull thump through leather with a short sharp breath caught after it: the breath is filtered
air with no pitched source, so there is no voice in it. combat.blocked is resonant wood and a creaking rope,
with no low thump and no breath, so the two cannot be confused.

## The loops

Both loops are seamless by construction, not by editing: beds are generated two seconds longer than the loop
and crossfaded into their own start, every slow movement is periodic on the loop and symmetric about the loop
point, and the ambience's events sit on the loop circle clear of the loop point. Each decoded Ogg file was
checked for exact length (decoded frames equal to the master's), level and spectrum against its master, the
step across the loop point against the file's own ordinary sample steps, and the level and spectrum of its
first and last three seconds. The ambience is stereo with a common centre, so it folds to mono cleanly (the
table has the correlation and the fold-down loss). Its air sits between 90 and 800 Hz, kept out of the sub
range; in 72 seconds there are three far drips, two groups of distant echoing taps that never fall into a
rhythm, and five small trickles of grit.

## What to play first

On the review page, the scenes. "The lamp's life" and "The lamp going out, twice" are the signature; "An
attack card, then the hit" and the two "An enemy lunges" scenes are the two timings; "A hand dealt" and "A turn's start" are
what is heard every turn; "The level ladder" is the whole balance in one pass; "A busy moment" is the worst
pile-up the brief describes, and its summed peak (in the scenes table below) is what the game's own volumes
must leave room for, since the order puts combat.hit_heavy's own peak target at the -1 dBTP ceiling.

## What the scorer says, and how far to trust it

The text-audio similarity scorer is a second opinion only. It hears every one-shot looped once a second for
ten seconds, which is where labels such as "rattle" for a single card and "marching" for three footsteps come
from. It is also noisier than its two decimal places suggest: the same shuffle scored with and without the
inaudible 16-bit dither got different nearest labels ("synthesizer" at 0.18 with it, under 0.13 without),
so differences of a few hundredths are inside its own noise. Its hints were still used where they agreed with
the physics: the
blows' bodies were made duller and their cracks crunchier after it heard "gunshot", the drops in the bleed
became ticks with a short damped ring after it heard a synthesizer, the flame's flutter was slowed after it
heard an electric spark, the deck taps were softened after it heard plastic chips, and the coins were lowered
and roughened after it heard sparkle. What it still says is listed per file below as the first things to
listen to, not as verdicts.

## Who listened

Nobody has listened to these files. The producer cannot hear and worked from measurements, loop checks and
spectrogram pictures of every candidate (the final round has eighty-six candidates for the twenty-two cues,
after eight rounds of changes to the recipes). The review page exists so that John can. Delivery is not
acceptance.

## Room left for batch 002

The choices here were made with the rest of the library in view. The blows use one family of parts (contact,
crack, body), so `combat.heal`, `combat.guard_lost` and the status cues can be told from them by having none
of those parts. The lamp's voice is one generator, so `run.trim` and the lamp rolling away in `combat.lost`
can use it. The card sounds are one deck on one table (slide, pat, snap, edge), ready for `cards.discard`,
`cards.added` and `ui.put_back`. The ambience's bed and far-event method will carry the flooded middle and
the deep with different contents. Nothing in this batch is so bright, so low or so long that those have
nowhere to sit.

## What is in the folder

- `runtime/` - exactly the 22 files the order lists, at the order's own paths and nothing else, so the folder can be copied into the game's `assets/sounds/` as it stands: 20 one-shots as 48 kHz 16-bit mono PCM WAV (TPDF dither, seeded) and 2 loops as Ogg Vorbis at quality 5: `runtime/lamp/hiss_01.ogg` (mono, 1,536,000 frames, 32 s), `runtime/ambience/upper_01.ogg` (stereo, 3,456,000 frames, 72 s).
- `masters/` - one 48 kHz 24-bit PCM WAV per runtime file, undithered, at the same path (for a loop the same name with `.wav`). Masters are the final processed audio: a one-shot's runtime file is its master dithered to 16 bits, a loop's runtime file is its master encoded as Ogg Vorbis, nothing else. The loops' 24-bit masters are kept here and not inside `runtime/`, so that `runtime/` holds only what the game loads.
- `stems/<cue_id>/<NN>/<stem>.wav` - 24-bit stems per asset (named material, onset, body and tail layers for one-shots; named environment layers for loops) that start at sample zero, have the master's length, and received the identical finishing chain; their raw sum reconstructs the master (error per file in `qa/metrics.csv`).
- `manifest.csv` (asset_id, cue_id, variant, work_type and baseline_sha256 columns), `provenance.csv`, `seeds.json` and `master-bus.json` (keyed by asset_id), `SHA256SUMS.txt` (every delivered file except itself, nested checksum lists included).
- `qa/metrics.csv`, `qa/report.json` (headroom margins, loop seam metrics, duplicates against the references), `qa/waveforms/`, `qa/spectrograms/`, `qa/candidates-considered.json`.
- `review/hiss_01_seam_check.wav` (mono), `review/upper_01_seam_check.wav` (stereo) - one seam-check file per loop: the last 3 s of the decoded runtime file followed by its first 3 s (288,000 frames), exactly as a decoder returns them, written as 16-bit PCM, no fades or processing. Review aids, not runtime assets.
- `review/scenes/` - 19 pre-rendered scenes: the delivered files summed at unity gain at the game's own timings (and over the delivered loops where a scene has a bed), so the timings are exact however the page is opened. Review aids, not runtime assets; listed below.
- `review/index.html` - offline listening page (relative links, no embedded audio, no remote dependencies, no autoplay): per-cue playback and repeats, the scenes, a loop selector with loop playback, a second loop under the first, a mono fold-down (over HTTP) and each loop's 24-bit master beside its Ogg file for comparison; `review/LISTENING-NOTES.md`.
- `source/` - the reproduction snapshot with its own README.

## Results at a glance

| cue | type | check | band (LUFS) | measured | headroom target | true peak | margin to -1 dBTP | window (ms) | length | onset ms | endpoints (steps) |
|---|---|---|---|---:|---:|---:|---:|---|---:|---:|---:|
| ui.click | new | PASS | -36 to -30 | -34.0 | -12 dBTP | -13.23 | 12.23 | 30-120 | 42 | 0.5 | 0 |
| ui.pick_up | new | PASS | -36 to -30 | -33.5 | -12 dBTP | -15.41 | 14.41 | 60-200 | 133 | 1.06 | 0 |
| cards.draw | new | PASS | -38 to -32 | -35.5 | -14 dBTP | -17.47 | 16.47 | 50-180 | 94 | 1.46 | 1 |
| cards.shuffle | new | PASS | -32 to -27 | -29.5 | -10 dBTP | -13.85 | 12.85 | 400-900 | 625 | 0.6 | 0 |
| cards.play_attack | new | PASS | -30 to -25 | -27.5 | -9 dBTP | -11.08 | 10.08 | 120-320 | 236 | 0.29 | 1 |
| cards.play_skill | new | PASS | -32 to -27 | -29.5 | -10 dBTP | -11.16 | 10.16 | 100-300 | 180 | 0.42 | 1 |
| combat.hit | new | PASS | -22 to -18 | -20.0 | -3 dBTP | -4.34 | 3.34 | 150-450 | 217 | 0.67 | 1 |
| combat.hit_heavy | new | PASS | -19 to -15 | -17.0 | -1 dBTP | -2.20 | 1.20 | 300-700 | 402 | 0.52 | 1 |
| combat.hurt | new | PASS | -21 to -17 | -19.0 | -3 dBTP | -5.01 | 4.01 | 200-500 | 284 | 0.62 | 0 |
| combat.blocked | new | PASS | -24 to -20 | -22.0 | -6 dBTP | -6.76 | 5.76 | 150-400 | 242 | 0.25 | 1 |
| combat.guard | new | PASS | -28 to -24 | -26.0 | -9 dBTP | -12.06 | 11.06 | 200-500 | 357 | 0.23 | 1 |
| status.bleed | new | PASS | -28 to -23 | -25.5 | -8 dBTP | -9.13 | 8.13 | 250-600 | 506 | 0.65 | 1 |
| enemies.attack | new | PASS | -25 to -21 | -23.0 | -6 dBTP | -7.71 | 6.71 | 150-400 | 258 | 0.12 | 0 |
| enemies.die | new | PASS | -23 to -19 | -21.0 | -5 dBTP | -5.87 | 4.87 | 500-1200 | 813 | 0.38 | 1 |
| lamp.up | new | PASS | -28 to -24 | -26.0 | -8 dBTP | -14.17 | 13.17 | 300-800 | 648 | 0.73 | 1 |
| lamp.down | new | PASS | -32 to -27 | -29.5 | -10 dBTP | -14.61 | 13.61 | 300-700 | 471 | 0.23 | 1 |
| lamp.out | new | PASS | -26 to -22 | -24.0 | -6 dBTP | -8.03 | 7.03 | 500-1200 | 1008 | 0.6 | 0 |
| lamp.flicker | new | PASS | -34 to -28 | -31.0 | -12 dBTP | -16.59 | 15.59 | 150-500 | 269 | 0.62 | 1 |
| lamp.hiss | loop | PASS | -42 to -36 | -39.0 | -12 dBTP | -27.38 | 26.38 | 20000-40000 | 32000 | 0.0 |  |
| run.step | new | PASS | -32 to -27 | -29.5 | -10 dBTP | -10.11 | 9.11 | 400-900 | 684 | 0.17 | 1 |
| run.coins_in | new | PASS | -30 to -25 | -28.0 | -9 dBTP | -10.12 | 9.12 | 300-800 | 517 | 1.0 | 0 |
| ambience.upper | loop | PASS | -34 to -30 | -32.6 | -9 dBTP | -19.49 | 18.49 | 45000-75000 | 72000 | 0.0 |  |

Smallest margin to the -1 dBTP hard ceiling across every file in this delivery: 1.20 dB (combat.hit_heavy). There is no blanket safe gain increase; the per-cue margins are in the table and in `DELIVERY.json`.
Status is the worst of the automated checks: PASS, WARN (a suggested band or target missed, explained below) or FAIL (a hard rule broken; none in this delivery unless listed).

## Loops

| loop | frames | integrated LUFS | true peak | L/R correlation | mono fold loss | head vs tail 3 s | spectral similarity | seam step vs p99.9 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| lamp.hiss (mono) | 1536000 | -39.0 | -27.38 | n/a | n/a | -0.02 dB | 0.9977 | 0.392 |
| ambience.upper | 3456000 | -32.6 | -19.49 | 0.814 | -0.42 dB | -0.11 dB | 0.9973 | 0.03 |

Beds are generated 2 s longer than the loop and crossfaded (equal power) into their own start; event layers are placed circularly so every tail wraps. The join is therefore part of the synthesis. Play the seam-check files and the loops themselves on repeat at low and normal levels; the numbers above cannot replace that.

## The Ogg Vorbis files against their masters

Every figure for an Ogg file in this document is measured on the decoded audio (decoded by libsndfile), because that is what the game plays. This table sets the decoded file beside its 24-bit master.

| file | size | nominal / average bitrate | decoded frames | master frames | loudness, decoded minus master | true peak, decoded minus master | spectral similarity | seam step, master | seam step, decoded |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `runtime/lamp/hiss_01.ogg` | 282 KB | 96 / 72.3 kbps | 1536000 | 1536000 | -0.42 dB | -0.73 dB | 0.99991 | 0.366 | 0.392 |
| `runtime/ambience/upper_01.ogg` | 1010 KB | 160 / 114.9 kbps | 3456000 | 3456000 | -0.12 dB | -0.25 dB | 0.99994 | 0.116 | 0.03 |

Encoder: libvorbis inside libsndfile 1.2.2 (vendor string `Xiph.Org libVorbis I 20200704 (Reducing Environment)`), compression level 0.5, which is Vorbis quality 5 (nominal bitrates read from the streams' own headers: 96 kbps for the mono lamp.hiss, 160 kbps for the stereo ambience.upper), fed the float mix in 16384-frame blocks. Each file is one stream whose page checksums were recomputed and compared, with the end-of-stream flag set and a final granule position equal to the decoded frame count, so a decoder that honours the granule position returns exactly the master's length. libsndfile gives every stream a random serial number; it is replaced by a recorded value (`ogg_serial` in `seeds.json`) and the page checksums recomputed, which is what makes the files byte-repeatable; the audio packets are untouched. "Seam step" is the sample step across the loop point divided by the 99.9th percentile of all sample steps: at or under 1 the join is no larger than the signal's own ordinary movement. A perceptual codec does not keep the waveform of noise, so the sample-by-sample error of a hiss is large by design (it is in `master-bus.json`); the length, the level, the spectrum and the seam are what must survive, and those are the columns above.

## Scenes

The order's timings are tight (a hit 100 to 150 ms after its swing, 190 ms after a lunge, five draws 110 ms apart), and a browser opened from disk cannot place two files that precisely. Each scene is therefore pre-rendered: the delivered runtime files summed at unity gain at the stated offsets, over the delivered loops at the stated gains where a scene has a bed. Nothing is processed; a scene that would exceed 0.98 of full scale is scaled down and says so. The summed peaks show what a busy moment adds up to before the game's own category volumes and the music.

| scene | what it tests | length | summed true peak | max momentary | scaled |
|---|---|---:|---:|---:|---:|
| The lamp's life (`review/scenes/lamp-life.wav`) | the hiss loop running, the flame turned up, then guttering down turn by turn, flickering in the Dim, and going out: the game's signature in one pass. The hiss steps down 3, 6 and 10 dB as an illustration of the game levelling it from the Light, and stops where lamp.out starts. | 12.6 s | -8.0 dBTP | -24.0 LUFS | no |
| The lamp going out, twice (`review/scenes/lamp-out-alone.wav`) | the hiss at a low level, as it would be at 1 Light, stopped as lamp.out starts; then the same again from full level: the choke, the wisp and the silence after it. | 6.4 s | -8.0 dBTP | -24.0 LUFS | no |
| The Dim (`review/scenes/the-dim.wav`) | the hiss low, with the flicker at 0.8, 4.1 and 9.0 s (the game plays it every 2.5 to 6 s between 1 and 3 Light): it must unsettle without nagging. | 11.0 s | -16.5 dBTP | -30.9 LUFS | no |
| The four lamp cues, dry (`review/scenes/lamp-four.wav`) | up, down, flicker, out, with no hiss under them: one lamp, four states. | 4.6 s | -8.0 dBTP | -24.0 LUFS | no |
| An attack card, then the hit (`review/scenes/attack-then-hit.wav`) | cards.play_attack with combat.hit landing 125 ms later, three times: the swing must leave room for the blow. | 2.9 s | -4.4 dBTP | -19.3 LUFS | no |
| The hit at 100 ms and at 150 ms (`review/scenes/attack-then-hit-100-150.wav`) | the two ends of the game's range: the hit 100 ms after the swing starts, then 150 ms after. | 2.0 s | -4.3 dBTP | -19.3 LUFS | no |
| An attack card, then the heavy hit (`review/scenes/attack-then-heavy-hit.wav`) | cards.play_attack with combat.hit_heavy 125 ms later, twice. | 2.4 s | -2.3 dBTP | -16.6 LUFS | no |
| An enemy lunges and the blow lands (`review/scenes/lunge-then-hurt.wav`) | enemies.attack with combat.hurt 190 ms later, twice: the lunge must peak before the hit and get out of its way. | 2.1 s | -5.0 dBTP | -17.6 LUFS | no |
| An enemy lunges and Guard takes it (`review/scenes/lunge-then-blocked.wav`) | enemies.attack with combat.blocked 190 ms later, twice. | 2.1 s | -6.5 dBTP | -19.5 LUFS | no |
| Hurt against blocked (`review/scenes/hurt-against-blocked.wav`) | hurt, blocked, hurt, blocked, 900 ms apart: clearly unsafe, clearly safe. | 3.3 s | -5.0 dBTP | -19.0 LUFS | no |
| Hit against heavy hit (`review/scenes/hit-against-heavy.wav`) | the pick, then the hammer, twice: one family, more weight. | 3.8 s | -2.2 dBTP | -17.0 LUFS | no |
| A hand dealt (`review/scenes/hand-dealt.wav`) | cards.draw five times 110 ms apart, three hands: a hand being dealt, not a rattle. | 3.5 s | -17.5 dBTP | -29.5 LUFS | no |
| A turn's start, from the second turn on (`review/scenes/turn-start.wav`) | five draws 110 ms apart with lamp.down starting with the first, twice: the two things heard every turn, together. | 3.1 s | -13.5 dBTP | -26.4 LUFS | no |
| Shuffle, deal, play (`review/scenes/shuffle-and-deal.wav`) | the deck shuffled, a hand dealt, a card picked up, a skill played, then an attack and its hit. | 4.7 s | -4.4 dBTP | -19.3 LUFS | no |
| Rapid clicks (`review/scenes/rapid-clicks.wav`) | ui.click eight times 90 ms apart, then four pick-ups 250 ms apart: the interface under a hurried hand. | 2.3 s | -13.2 dBTP | -27.0 LUFS | no |
| The level ladder (`review/scenes/level-ladder.wav`) | every one-shot once, 1.3 s apart, from the quietest target to the loudest: the interface quietest, cards and the lamp modest, the blows loudest. Nothing is turned up or down. | 25.5 s | -2.2 dBTP | -17.0 LUFS | no |
| A fight in the upper caves (`review/scenes/a-fight.wav`) | over the ambience and the hiss: a turn's start, a skill and the guard it gives, an attack and its hit with the bleed, a heavy attack, an enemy blocked, an enemy that lands, a last hit, the creature going down, and the coins. | 12.2 s | -2.5 dBTP | -13.5 LUFS | no |
| A busy moment (`review/scenes/busy-moment.wav`) | five cues stacked inside 300 ms over the ambience and the hiss at unity (the swing, the heavy hit, the bleed, the creature going down, the lamp guttering), twice: the worst pile-up the brief describes. The summed peak is what the game must leave room for. | 2.6 s | -1.4 dBTP | -11.7 LUFS | no |
| Between fights (`review/scenes/walk-and-coins.wav`) | over the ambience and the hiss: two short walks and the coins. The quiet end of the game. | 5.2 s | -9.4 dBTP | -24.2 LUFS | no |

## Deviations and exceptions

- Nobody has listened before delivery; the producer cannot hear and worked from measurements, loop checks and spectrogram pictures of every candidate. The text-audio similarity scorer is advisory; its nearest wrong labels are listed per file and its limits are stated in the notes.
- The loops' 24-bit WAV masters are under masters/ (masters/lamp/hiss_01.wav, masters/ambience/upper_01.wav), not physically beside the Ogg files inside runtime/. The brief asks for a master 'beside' each Ogg file and also says the game copies runtime/ as it stands; runtime/ therefore holds exactly the twenty-two files the order lists and nothing else. If the masters are wanted inside runtime/, r02 moves them.
- The order gives each loop a length window; the lengths built are 32 s (1,536,000 frames) for lamp.hiss and 72 s (3,456,000 frames) for ambience.upper.
- Every figure for the two Ogg Vorbis files is measured on the decoded audio. Three decoders were run on them, libvorbis (through libsndfile), ffmpeg's own Vorbis decoder, and the one in the Chromium browser used to test the review page, and all three return exactly the master's frame count. The game's own decoder was not available to test: Wickdown should confirm that it reports 1,536,000 and 3,456,000 frames, since a seamless loop depends on the decoder honouring the stream's final granule position.
- The lamp.hiss master is levelled at -38.6 LUFS, 0.4 dB above the -39 LUFS aimed at, because Vorbis at quality 5 returns this noise about 0.4 dB lower than it was given; the decoded runtime file measures -39.0 LUFS.
- The pipeline's check on the step across a loop point was refined for this order. It used to fail any loop whose seam step exceeded the file's own RMS level; a bright hiss moves about one RMS between neighbouring samples everywhere, so one hiss candidate failed it at random (seam step 1.39 times RMS, yet only 0.69 times the 99.9th percentile of that file's own sample steps). The check now also passes a seam step no larger than that percentile. The delivered hiss passes the old rule as well, and low-band ambiences are judged exactly as before.
- The toolkit was extended for this order: Ogg Vorbis runtime files with a 24-bit WAV master, loop lengths chosen inside a window, a mono loop, pre-rendered review scenes, and the project's own texts. To prove the earlier projects are untouched, one NetHook delivery (004, thirty files with six loops) and one Vertical Extremes delivery (006, twenty files with one loop) were rebuilt from their seeds with the changed code: every runtime file, master and stem came out byte for byte identical to what was delivered. The toolkit's bench render from the first commission also still gives its four recorded hashes.
- The source snapshot was tested on its own: copied out of the delivery folder and run with nothing else on the path, it rebuilt all 22 runtime files, the 22 masters, the 65 stems, the 19 scenes and the two seam-check files byte for byte identical to the ones delivered here.
- The source snapshot contains Wickdown's recipes only (recipes/wickdown.py imports numpy and the sfxlab toolkit and nothing else). The two pipeline modules are named after the project they were first written for (sfxlab/nethook.py, sfxlab/nethook_delivery.py) and contain that project's scorer captions and review-page texts as inert strings; they are declared tools, and no cue recipe, seed or audio of any other project is used.
- The scenes under review/scenes/ are review aids: each is the exact sum of the delivered files at unity gain at the stated offsets, over the delivered loops where it has a bed. In scenes with the lamp's hiss the level steps are illustrations (the game sets the hiss level from the Light); the hiss is stopped with a 15 ms fade where lamp.out starts.
- The review page was exercised over HTTP in the Claude desktop app's built-in browser (Chromium) only; from disk it falls back to plain audio elements, which is why the timings that matter are pre-rendered as scenes. The page plays the delivered Ogg files directly, so it needs a browser that plays Ogg Vorbis; the loops' 24-bit masters can be looped from the page for comparison, which needs a browser that plays 24-bit WAV. No other browser was tested.
- This delivery was produced by Claude Fable 5.2 (model id claude-fable-5-2). The toolkit modules it reuses were written for earlier commissions (recorded producer Claude Fable 5.1); source/NOTICES.md says which code was written when.
- review/*_seam_check.wav are review aids (the exact last 3 s then first 3 s of each runtime loop), hashed like every other file; they are not runtime assets and not counted as outputs.
- review/scenes/ holds 19 pre-rendered scenes (sums of the delivered files at the game's timings), hashed like every other file; they are review aids, not runtime assets, and not counted as outputs.

## Cue notes and selection

Each cue lists what was built (stems in playing order), the seeds tried and why the delivered seed was chosen. Levels inside a recipe are per-layer gains after peak normalisation; the finishing chain then sets loudness and the true-peak ceiling.

### ui.click (planned; `runtime/ui/click_01.wav`)

Direction: A small dry brass-and-leather tactile click, like a strap buckle or a field-case catch. No pitched tail. Safe under rapid repeats.

Built: a strap buckle or field-case catch: a brass tongue rasping over its plate and snapping home, then seating a hundredth of a second later, on leather; brass first, leather under it; about 50 ms; no pitched tail by construction (the brass modes die in 8 ms); the quietest thing in the set and safe under rapid repeats

Stems: `strap` (onset); `catch` (onset). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -34.0 LUFS, 42 ms, match +0.13), s3 (PASS, -34.0 LUFS, 42 ms, match +0.14), s1 (PASS, -34.0 LUFS, 40 ms, match +0.11), s2 (PASS, -35.1 LUFS, 39 ms, match +0.12). Selected seed 4 (PASS; loudness -34.0 (mid -33.0); clap margin +0.13 pos 0.24).

Note: Listen for brass first and leather under it. The brass is two tiny contacts about 13 ms apart; if it reads as a double click rather than one catch, the second contact can be dropped in one line. The scorer's nearest wrong label is 'computer mouse click', which any small click is to it; its own caption still scores higher.

### ui.pick_up (planned; `runtime/ui/pick_up_01.wav`)

Direction: A stiff card lifted off a canvas table: a short dry slide with a soft upward flick. Paper and card, not plastic.

Built: a stiff card lifted off a canvas table: a short dry slide, then a soft papery flick at 82 ms as it comes away; paper and card on cloth, nothing hard and nothing compact in it, about 130 ms

Stems: `card` (onset); `canvas` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s1 (PASS, -33.5 LUFS, 133 ms, match -0.08), s4 (PASS, -33.5 LUFS, 134 ms, match -0.11), s2 (PASS, -33.5 LUFS, 134 ms, match -0.13), s3 (PASS, -33.5 LUFS, 134 ms, match -0.14). Selected seed 1 (PASS; loudness -33.5 (mid -33.0); clap margin -0.08 pos 0.12).

Note: Nothing hard or compact is in this file: a slide, then a papery flick. The scorer's nearest wrong label is 'plastic', and it gave that label most strongly to the canvas layer on its own, so it is the label it uses for any short friction and not evidence of plastic. Listen for paper and card.

### cards.draw (planned; `runtime/cards/draw_01.wav`)

Direction: One worn card slid off a deck onto a table. Very quiet and short, so five in a row read as a hand being dealt, not a rattle.

Built: one worn card slid off the deck and landing on the canvas: a soft slide and a dull pat 52 ms later, nothing hard, about 95 ms, so five of them 110 ms apart run together into a hand being dealt and cannot rattle; the quietest of the card sounds

Stems: `card` (onset); `canvas` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s2 (PASS, -35.5 LUFS, 94 ms, match -0.16), s4 (PASS, -35.5 LUFS, 94 ms, match -0.21), s3 (PASS, -35.5 LUFS, 94 ms, match -0.23), s1 (PASS, -35.5 LUFS, 94 ms, match -0.23). Selected seed 2 (PASS; loudness -35.5 (mid -35.0); clap margin -0.16 pos 0.05).

Note: The quietest single file in the set, by the order's own band, because the game plays five in a row. On its own it measures -35.5 LUFS; five of them 110 ms apart measure -29.5. The scorer says 'rattle' because it hears every one-shot looped once a second; the file is one slide and one pat. Listen to the 'A hand dealt' scene rather than to the single file.

### cards.shuffle (planned; `runtime/cards/shuffle_01.wav`)

Direction: A small deck of stiff, slightly damp cards riffled and squared. Close and dry.

Built: a small deck of stiff, slightly damp cards riffled and squared: an irregular flutter of soft dull card edges over a paper bed, the halves pushed together, and two uneven dull taps of the deck on the canvas-covered table; close and dry, no room, about 690 ms

Stems: `riffle` (onset); `square` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -29.5 LUFS, 625 ms, match -0.11), s1 (PASS, -29.5 LUFS, 613 ms, match -0.17), s3 (PASS, -29.5 LUFS, 642 ms, match -0.19), s2 (PASS, -29.5 LUFS, 632 ms, match -0.23). Selected seed 4 (PASS; loudness -29.5 (mid -29.5); clap margin -0.11 pos 0.07).

Note: Listen for a flutter of soft edges and two dull pats, not clicks. The riffle is about fifty soft card edges at irregular intervals. The scorer's nearest wrong labels are 'synthesizer' and 'plastic chips' with margins inside its own noise; the deck taps were softened and dulled after it first heard chips.

### cards.play_attack (planned; `runtime/cards/play_attack_01.wav`)

Direction: The swing before the blow: a short air movement of a pick or hammer drawn back and brought round. Its weight is early, and it leaves room for the hit that follows.

Built: the swing before the blow: the hand tightening on the haft, then the air moved by a pick or a hammer with its weight early (the level peaks near 50 ms and has fallen 14 dB by 115 ms), and the sleeve following through; it carries no impact of its own, about 230 ms

Stems: `grip` (onset); `air` (body); `weight` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s2 (PASS, -27.5 LUFS, 236 ms, match -0.10), s3 (PASS, -27.9 LUFS, 236 ms, match -0.10), s4 (PASS, -27.5 LUFS, 236 ms, match -0.11), s1 (PASS, -27.5 LUFS, 236 ms, match -0.13). Selected seed 2 (PASS; loudness -27.5 (mid -27.5); clap margin -0.10 pos 0.08).

Note: A swing with nothing landing in it. It peaks at about 39 ms and is 14 dB down at 125 ms. The scorer says 'whip crack', which a fast swish of air is to it; there is no crack in the file. Listen to it with the hit behind it in the scenes.

### cards.play_skill (planned; `runtime/cards/play_skill_01.wav`)

Direction: A decisive card laid down with a soft snap, and a hint of kit being handled: rope, strap or chalk. Not a hit.

Built: a decisive card laid down: a soft snap and a dull pat on the canvas, then a hint of kit handled, a hand on the rope coil and a strap shifting; no low end and no hard contact, so it is plainly not a hit; about 200 ms

Stems: `card` (onset); `kit` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s2 (PASS, -29.5 LUFS, 180 ms, match -0.00), s4 (PASS, -29.5 LUFS, 178 ms, match -0.02), s3 (PASS, -29.5 LUFS, 180 ms, match -0.03), s1 (PASS, -29.5 LUFS, 178 ms, match -0.03). Selected seed 2 (PASS; loudness -29.5 (mid -29.5); clap margin -0.00 pos 0.17).

Note: A soft snap and a pat, then a hand on the rope coil. No low end by construction, so it cannot be a hit. The scorer's nearest wrong label is 'slap' at a margin of zero.

### combat.hit (planned; `runtime/combat/hit_01.wav`)

Direction: A pick or chisel striking a creature: hard steel into chitin and hide over stone, a short crack and a dull body behind it. Solid and physical, never gory.

Built: a pick or chisel striking a creature: hard steel, a dry crack of shell that breaks into splinters, and a dull dense body of hide over stone with a little grit after; the body is dull and the crack is a crunch, so it is a blow and not a report; dry by construction, nothing wet and nothing gory; about 250 ms

Stems: `body` (body); `steel` (onset); `crack` (onset); `stone` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s3 (PASS, -20.0 LUFS, 217 ms, match -0.01), s4 (PASS, -20.0 LUFS, 208 ms, match -0.02), s1 (PASS, -20.0 LUFS, 227 ms, match -0.05), s2 (PASS, -20.0 LUFS, 218 ms, match -0.03). Selected seed 3 (PASS; loudness -20.0 (mid -20.0); clap margin -0.01 pos 0.26).

Note: The first of the blows to listen to critically. The scorer's nearest wrong label is 'gunshot', and scoring the layers separately put that label on the dull body, at the same strength as the cue's own caption; the body was then made duller (rolled off above 1.5 kHz) and the crack broken into splinters. A dense body of about a tenth of a second is what the order's loudness band needs under its -3 dBTP target; if the blow reads as too long or too much like a burst, a shorter body at about 2 dB less loudness is a one-line change.

### combat.hit_heavy (planned; `runtime/combat/hit_heavy_01.wav`)

Direction: A heavy hammer blow landing: the same family as combat.hit, but with more weight, a low thump and a little grit falling after.

Built: a heavy hammer blow of the same family as the lighter hit: the same steel lower, a bigger dry crack breaking into splinters, the same dull body lower and longer, a low thump at 68 Hz with the ground under it, and a little grit falling after and fading; no gore; about 440 ms

Stems: `body` (body); `steel` (onset); `crack` (onset); `low` (body); `stone` (body); `grit` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s1 (PASS, -17.0 LUFS, 391 ms, match +0.03), s3 (PASS, -17.0 LUFS, 357 ms, match +0.01), s2 (PASS, -17.3 LUFS, 382 ms, match +0.03), s4 (PASS, -17.0 LUFS, 402 ms, match -0.02). Selected seed 4 (PASS; loudness -17.0 (mid -17.0); clap margin +0.03 pos 0.27) by designer override after inspecting the pictures.

Note: Same family as the hit: listen for more weight, not just more level. Seed 4 was chosen by eye over the automatic choice because seed 1 had one late grain of grit standing alone at about 315 ms. The low thump at 68 Hz is this cue's by the brief; on small speakers it will mostly be the body that carries it.

### combat.hurt (planned; `runtime/combat/hurt_01.wav`)

Direction: A blow taken through leather and canvas: a dull body thump and a sharp breath caught. Breath only, no voice or words.

Built: a blow taken through leather and canvas: a dull body thump with the slap and creak of the jacket, and a short sharp breath caught straight after that stops dead, the pack settling behind it; the breath is filtered air with no pitched source, so there is no voice in it; about 290 ms

Stems: `impact` (body); `kit` (onset); `breath` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -19.0 LUFS, 284 ms, match +0.02), s3 (PASS, -19.0 LUFS, 289 ms, match +0.00), s1 (PASS, -19.4 LUFS, 284 ms, match -0.01), s2 (WARN, -21.6 LUFS, 287 ms, match +0.03). Selected seed 4 (PASS; loudness -19.0 (mid -19.0); clap margin +0.02 pos 0.19).

Note: Listen for whether the breath reads as a breath: it is filtered air through two fixed resonances, 115 ms long, drawn in fast and stopped dead, lowpassed at 5 kHz so it is a gasp and not a hiss. There is no pitched source in it, so it cannot be a voice. If it reads as a hiss or as steam, it can be shortened or darkened.

### combat.blocked (planned; `runtime/combat/blocked_01.wav`)

Direction: A blow caught on a braced timber and taut rope: a woody knock with a rope's creak. Clearly safe, clearly different from combat.hurt.

Built: a blow caught on a braced timber and a taut rope: a woody knock with a dry upper knock on it and the rope creaking straight after; resonant wood and rope where the hurt is dull body and breath, no low thump and no breath, so the two cannot be confused; about 250 ms

Stems: `timber` (body); `rope` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s3 (PASS, -22.0 LUFS, 242 ms, match -0.02), s4 (PASS, -22.0 LUFS, 242 ms, match -0.04), s2 (PASS, -22.6 LUFS, 242 ms, match -0.02), s1 (PASS, -22.2 LUFS, 241 ms, match -0.07). Selected seed 3 (PASS; loudness -22.0 (mid -22.0); clap margin -0.02 pos 0.12).

Note: Wood and rope where the hurt is body and breath. The scorer's nearest wrong label is 'drum', which a woody knock is to it. Play 'Hurt against blocked'.

### combat.guard (planned; `runtime/combat/guard_01.wav`)

Direction: Bracing: boots set on grit, a rope hauled taut, a timber wedged. Quick and purposeful.

Built: bracing: a boot set on stone and grit, the rope hauled taut and creaking, and a timber wedged home with one firm knock; three unequal gestures run together in under half a second, quick and purposeful, not a rhythm; about 400 ms

Stems: `boots` (onset); `rope` (body); `timber` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s1 (PASS, -26.0 LUFS, 357 ms, match -0.12), s4 (PASS, -26.0 LUFS, 354 ms, match -0.10), s3 (PASS, -26.0 LUFS, 358 ms, match -0.12), s2 (PASS, -27.5 LUFS, 355 ms, match -0.12). Selected seed 1 (PASS; loudness -26.0 (mid -26.0); clap margin -0.12 pos 0.04).

Note: Three unequal gestures in 350 ms: boot, rope, wedge. The scorer cannot name it (its own caption scores 0.04) and says 'drum' for the wedge's knock. Listen for whether it reads as one purposeful movement.

### status.bleed (planned; `runtime/status/bleed_01.wav`)

Direction: A chisel's bite that keeps working: a short scrape and a small wet trickle after it. Restrained, not gory.

Built: the chisel's bite that keeps working: one small steel contact, a short grained scrape, then a small thin trickle with three quiet drops in it, thinning out over a third of a second; restrained on purpose: small clear drops, each a tick with a short damped ring, nothing thick, nothing splashing and nothing that sounds like a tone; about 480 ms

Stems: `chisel` (onset); `trickle` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s2 (PASS, -25.5 LUFS, 506 ms, match -0.20), s3 (PASS, -25.5 LUFS, 383 ms, match -0.23), s1 (PASS, -25.5 LUFS, 409 ms, match -0.26), s4 (PASS, -25.5 LUFS, 400 ms, match -0.26). Selected seed 2 (PASS; loudness -25.5 (mid -25.5); clap margin -0.20 pos -0.03).

Note: The file to listen to most critically for 'restrained, not gory'. The trickle is a thin grained run of liquid with small beads in it and three quiet drops, each a soft tick with a damped ring of about 18 ms; an earlier round used small sine bubbles, which the scorer heard as a synthesizer, and they were replaced. The scorer's nearest wrong label is now 'squelch', its word for anything wet, and it has no words for a chisel: its own caption scores below zero. If the trickle is too wet or too present, it can come down or lose its drops.

### enemies.attack (planned; `runtime/enemies/attack_01.wav`)

Direction: A cave creature lunging: claws or wings scrabbling and a rush of air, peaking within 150 ms, since its hit lands at 190 ms.

Built: a cave creature lunging: claws scrabbling on rock and wings beating, quickening into a rush of air that peaks at about 112 ms and is cut short, leaving the 190 ms mark clear for the hit; no call, no voice; about 250 ms

Stems: `claws` (onset); `wings` (body); `air` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s2 (PASS, -23.0 LUFS, 258 ms, match +0.05), s3 (PASS, -23.0 LUFS, 257 ms, match +0.05), s1 (PASS, -23.0 LUFS, 256 ms, match +0.01), s4 (WARN, -25.0 LUFS, 256 ms, match +0.07). Selected seed 2 (PASS; loudness -23.0 (mid -23.0); clap margin +0.05 pos 0.28).

Note: Claws, wings and a rush of air, peaking at about 84 ms and 16 dB down at 190 ms. No call and no voice. One generic cave animal; batch 002's enemies can be told apart by changing the proportions of the three.

### enemies.die (planned; `runtime/enemies/die_01.wav`)

Direction: A creature collapsing onto gravel: a slump, a scatter of small stones and a last rattle, then stillness.

Built: a creature collapsing onto gravel: a dull slump with one dry clack of shell and the gravel giving, a scatter of small stones thinning out, a moment of near stillness, a last short dry rattle at about 650 ms that slows as it fades, and dust settling into stillness; no cry, nothing wet; about 900 ms

Stems: `slump` (body); `gravel` (body); `stones` (body); `rattle` (tail); `dust` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -21.0 LUFS, 813 ms, match -0.03), s3 (PASS, -21.0 LUFS, 924 ms, match -0.00), s2 (PASS, -21.0 LUFS, 855 ms, match -0.04), s1 (PASS, -21.4 LUFS, 858 ms, match -0.02). Selected seed 4 (PASS; loudness -21.0 (mid -21.0); clap margin -0.03 pos 0.20).

Note: Slump, scatter, a moment of near stillness, a last rattle at about 640 ms, stillness. The rattle is nine dry ticks in about 100 ms, slowing and fading, each at its own pitch; listen for whether it reads as one flurry. If it reads as clicks, it can be made softer or shorter.

### lamp.up (planned; `runtime/lamp/up_01.wav`)

Direction: An oil lamp's flame catching and growing: a soft whoof and a brightening hiss. Warm.

Built: the flame catching and growing: the wheel's small brass tick, a soft warm whoof, and the lamp's own hiss rising over 400 ms and brightening as a higher band joins it, then easing back so the loop under it takes over; warm, nothing sharp; about 640 ms

Stems: `flame` (body); `lamp` (onset); `hiss` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -26.0 LUFS, 648 ms, match +0.01), s1 (PASS, -26.0 LUFS, 648 ms, match -0.01), s2 (PASS, -26.0 LUFS, 648 ms, match -0.01), s3 (PASS, -26.0 LUFS, 648 ms, match -0.03). Selected seed 4 (PASS; loudness -26.0 (mid -26.0); clap margin +0.01 pos 0.08).

Note: Warm by construction: the whoof is 140 to 950 Hz and the brightening band stops at 9 kHz. The scorer's nearest wrong label is 'sparkle' at a margin of about zero, and it put that label on the small brass tick of the wheel when the layers were scored separately.

### lamp.down (planned; `runtime/lamp/down_01.wav`)

Direction: The flame guttering lower: a sputter and a small drop in the hiss. A warning, quieter than lamp.up.

Built: the flame guttering lower: three small irregular sputters in the first 140 ms over the lamp's own hiss, which then drops 8 dB and stays down before fading; a quiet warning heard once a turn, so it is short and soft, about 480 ms, and quieter than lamp.up

Stems: `hiss` (body); `sputter` (onset); `flame` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s3 (PASS, -29.5 LUFS, 471 ms, match -0.08), s1 (PASS, -29.5 LUFS, 465 ms, match -0.13), s2 (PASS, -29.5 LUFS, 461 ms, match -0.13), s4 (PASS, -29.5 LUFS, 468 ms, match -0.14). Selected seed 3 (PASS; loudness -29.5 (mid -29.5); clap margin -0.08 pos 0.10).

Note: Heard every turn after the first, so it is 470 ms and soft. The scorer says 'radio static', which is what any hiss is to it. Listen for whether the drop in the hiss reads as a warning; the drop is 8 dB and can be made deeper.

### lamp.out (planned; `runtime/lamp/out_01.wav`)

Direction: The flame snuffed: a sharp choke, then a thin wisp and silence. The most important sound in the game, since the Dark changes everything.

Built: the flame snuffed: the lamp's own hiss flares unsteadily for 88 ms, then is choked in 8 ms with a soft low puff, a short dry snuff and one tick of cooling brass; a breath of near silence; then a thin wisp that wavers and thins to nothing, and silence. The game stops the hiss loop as this starts, and the flare at the front covers the join; about 1 s

Stems: `flare` (onset); `choke` (body); `lamp` (body); `wisp` (tail). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s1 (PASS, -24.0 LUFS, 1008 ms, match -0.06), s4 (PASS, -24.0 LUFS, 1045 ms, match -0.09), s3 (PASS, -24.0 LUFS, 1044 ms, match -0.11), s2 (PASS, -24.0 LUFS, 1033 ms, match -0.10). Selected seed 1 (PASS; loudness -24.0 (mid -24.0); clap margin -0.06 pos 0.11).

Note: The most important sound in the batch. The construction is exact (flare 0 to 88 ms, choke in 8 ms, near silence from about 129 to 163 ms, wisp from 165 ms), but whether the choke feels sharp enough and the wisp thin enough is for the ear. The wisp's level (about 13 dB under the flare), its length and the length of the silence are each one number. Play 'The lamp going out, twice' and 'The lamp's life'.

### lamp.flicker (planned; `runtime/lamp/flicker_01.wav`)

Direction: A brief unsteady flicker and spit of the flame. Quiet, so it unsettles without nagging.

Built: a brief unsteady flicker and spit: the lamp's own hiss wavering irregularly for a quarter of a second, at a flame's pace, with one small soft spit of fuel in it; quiet and short, because in the Dim it comes every few seconds; about 300 ms

Stems: `hiss` (onset); `spit` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s3 (PASS, -31.0 LUFS, 269 ms, match -0.10), s2 (PASS, -31.0 LUFS, 285 ms, match -0.09), s4 (PASS, -31.0 LUFS, 293 ms, match -0.11), s1 (PASS, -31.0 LUFS, 284 ms, match -0.14). Selected seed 3 (PASS; loudness -31.0 (mid -31.0); clap margin -0.10 pos 0.18).

Note: Quiet, 270 ms, the hiss wavering at a flame's pace (9 and 15 times a second) with one soft spit. The scorer's nearest wrong label is 'electric spark', which it gave to the wavering hiss rather than to the spit; the flutter was slowed and the spit dulled after an earlier round. Listen for flame, not electricity, in 'The Dim'.

### lamp.hiss (planned; `runtime/lamp/hiss_01.ogg`)

Direction: The steady breathy hiss of a pressure lamp, with tiny slow wavers. A bed to sit under everything, seamless.

Built: the steady breathy hiss of a pressure lamp: three fixed bands of noise (hiss, breath and a little of the flame's low roar) at fixed levels, with tiny slow wavers of about half a decibel at two unrelated rates and a fine unsteadiness; no events, nothing periodic, nothing that signals; mono; exactly 32 s; the slow wavers are periodic on the loop and symmetric about the loop point, and the beds are crossfaded over 2 s

Stems: `hiss` (bed); `breath` (bed); `flame` (bed). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s1 (PASS, -39.0 LUFS, 32000 ms, match -0.02), s2 (PASS, -39.0 LUFS, 32000 ms, match -0.01), s3 (PASS, -39.0 LUFS, 32000 ms, match -0.03). Selected seed 1 (PASS; loudness -39.0 (mid -39.0); clap margin -0.02 pos 0.37).

Note: A steady hiss is 'radio static' to the scorer, though its own caption scores highest of all the cues (0.37). What matters is the character over a minute and whether the tiny wavers are too much or too little; the game sets its level. The Ogg file has no holes in its spectrum at quality 5 (tested against Gaussian statistics) and is about 0.4 dB under its master, which the master allows for.

### run.step (planned; `runtime/run/step_01.wav`)

Direction: Two or three footfalls on stone and grit, with kit shifting: a rope coil, a tin cup. A short walk, not a march.

Built: a short walk: three footfalls on stone and grit at uneven intervals, each lighter than the last, with the canvas pack riding through it, the rope coil shifting and the tin cup knocking once; kit on a person, not a march; about 700 ms

Stems: `boots` (onset); `kit` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s3 (PASS, -29.5 LUFS, 684 ms, match -0.08), s4 (PASS, -29.5 LUFS, 709 ms, match -0.10), s2 (PASS, -29.5 LUFS, 706 ms, match -0.10), s1 (PASS, -29.5 LUFS, 709 ms, match -0.11). Selected seed 3 (PASS; loudness -29.5 (mid -29.5); clap margin -0.08 pos 0.14).

Note: Three footfalls at uneven intervals (0, about 261 and about 538 ms), each lighter than the last, with the pack riding through. The scorer says 'marching' because it hears the file looped; within the file nothing repeats evenly.

### run.coins_in (planned; `runtime/run/coins_in_01.wav`)

Direction: A few old coins dropped into a leather pouch and the drawstring pulled.

Built: a few old coins dropped into a leather pouch and the drawstring pulled: three dull coins muffled by the leather, each at its own random pitch, the pouch gathered in the hand, then the cord running through the neck and the pouch cinched shut; small money, nothing bright and nothing that pays out; about 540 ms

Stems: `pouch` (onset); `coins` (onset); `cord` (body). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s4 (PASS, -28.0 LUFS, 517 ms, match -0.10), s3 (PASS, -28.0 LUFS, 516 ms, match -0.11), s1 (PASS, -28.0 LUFS, 511 ms, match -0.12), s2 (PASS, -28.0 LUFS, 514 ms, match -0.13). Selected seed 4 (PASS; loudness -28.0 (mid -27.5); clap margin -0.10 pos 0.08).

Note: Dull money: the coins' rings are 20 ms long and sit between 1.3 and 2.6 kHz, lowered and roughened after the scorer heard 'sparkle' in an earlier round; it now says 'synthesizer' at a margin inside its own noise. The loudest part of the file by measurement is the drawstring, not the coins, because a 20 ms coin cannot carry the band; if the cord is too present it can come down a few decibels at the cost of the band.

### ambience.upper (planned; `runtime/ambience/upper_01.ogg`)

Direction: Dry upper caves: still air, grit settling, a rare far drip and distant echoing taps. Sparse, with room for silence. Seamless, and mono-compatible.

Built: dry upper caves: still air as a quiet coherent low band, grit settling now and then, a rare far drip through a long stone room, and twice in the loop a few distant echoing taps that never fall into a rhythm; sparse, with long stretches of nothing but air; stereo with a common centre so it folds to mono cleanly; exactly 72 s; the bed is crossfaded over 2 s and every event sits on the loop circle clear of the loop point

Stems: `air` (bed); `drips` (events); `taps` (events); `grit` (events). Per-part gains and placements are in `master-bus.json`.

Seeds tried: s2 (PASS, -32.6 LUFS, 72000 ms, match -0.03), s1 (PASS, -32.6 LUFS, 72000 ms, match -0.07), s3 (PASS, -32.6 LUFS, 72000 ms, match -0.07). Selected seed 2 (PASS; loudness -32.6 (mid -32.0); clap margin -0.03 pos 0.36).

Note: Still air is 'wind' to the scorer. The bed sits between 90 and 800 Hz, with a very slow swell of about one decibel; events are far and few (three drips, two groups of taps, five trickles of grit in 72 s). Listen over several minutes at the level the game will use, and for whether the taps are eerie or merely odd; their level against the bed is one number.

## QA method

- Loudness: one-shots by maximum momentary loudness (BS.1770 K-weighting, 400 ms window, no gating), zero-padded at the end when shorter than 400 ms so one window holds the whole clip; loops by integrated loudness with gating (pyloudnorm). Targets were set inside each band; the bands are treated as audition aims.
- True peak: 4x oversampled peak (polyphase FIR), hard ceiling -1 dBTP everywhere, per-cue headroom targets from the order applied as the working ceiling (minus 0.05 dB so dither cannot cross it). Headroom is reported per cue.
- Onset: first sample reaching 10 percent of the file peak. Lead silence and tail: relative to peak minus 60 dB. Endpoints: first and last sample of the quantised runtime file, flagged above 2 steps. DC: mean over full scale, flagged above 0.001. Clipping: samples at or above 0.9999. All values finite.
- Finishing chain v2 for one-shots: DC block, optional transient taming (one shared gain curve for mix and stems), loudness gain, trim at each file's own peak minus 60 dB plus a short tail, 0.3 ms and 6 ms raised-cosine edge ramps, mean removal windowed under those ramps so the endpoints stay at zero, true-peak ceiling gain. Loops: per-stem level plan, 2 s equal-power crossfade for beds, circular placement for events, master gain, true-peak ceiling gain, no fades.
- Loops: exact frame count, head/tail RMS over 3 s windows (aim within 1 dB), spectral similarity of head and tail, the sample step across the join relative to the RMS and to the 99.9th percentile of all sample steps, left/right correlation, side-to-mid ratio and mono fold-down loss; a seam-check file per loop.
- Stems: raw sum of the stem files compared with the master file (24-bit LSB) and the float sum before quantisation.
- Ogg Vorbis files: measured on the decoded audio; the stream is read page by page (one stream, every checksum recomputed, end-of-stream flag, final granule position against the decoded frame count) and the decoded file is set beside its 24-bit master (length, loudness, true peak, spectrum, seam step); see the table above.
- Reproduction: every selected cue rendered twice on this machine and compared by SHA-256 of the runtime file (16-bit WAV, or Ogg Vorbis with its recorded stream serial).
- Duplicates: SHA-256 equality, zero-lag correlation between all delivered one-shots and between loops on their first 10 s (this order includes no earlier files to compare against).
- Second opinion: LAION CLAP text-audio similarity between each file and its design direction, minus the best match to the avoid list for that cue (the general list plus cue-specific negatives). Model and limits in `qa/report.json`. It is a ranker, not a listener.
- Tools: Python 3.12.11, numpy 2.5.2, scipy 1.18.1, soundfile 0.14.0 (libsndfile 1.2.2), librosa 1.0.0, pyloudnorm 0.2.0, matplotlib 3.11.1.

## Duplicates

Exact duplicate files: 0. Highest pairwise correlations within this delivery: cards.play_attack / combat.hit 0.150, ui.click / cards.play_skill 0.141, cards.play_skill / combat.hit 0.133. Loops (first 10 s): lamp.hiss / ambience.upper 0.001. (1.0 would be identical; under 0.5 is unrelated material.)

## Text-audio second opinion

18 of 22 files score closer to something on their avoid list than to their own direction. These are the first files to listen to critically, not verdicts:

- status.bleed#01: nearest avoid 'squelch', margin -0.20
- cards.draw#01: nearest avoid 'rattle', margin -0.16
- combat.guard#01: nearest avoid 'drum', margin -0.12
- cards.shuffle#01: nearest avoid 'synthesizer', margin -0.11
- run.coins_in#01: nearest avoid 'synthesizer', margin -0.10
- lamp.flicker#01: nearest avoid 'electric spark', margin -0.10
- cards.play_attack#01: nearest avoid 'whip crack', margin -0.10
- run.step#01: nearest avoid 'marching', margin -0.08
- lamp.down#01: nearest avoid 'radio static', margin -0.08
- ui.pick_up#01: nearest avoid 'plastic', margin -0.08
- lamp.out#01: nearest avoid 'balloon pop', margin -0.06
- ambience.upper#01: nearest avoid 'wind', margin -0.03
- enemies.die#01: nearest avoid 'squelch', margin -0.03
- combat.hit_heavy#01: nearest avoid 'gunshot', margin -0.02
- combat.blocked#01: nearest avoid 'drum', margin -0.02
- lamp.hiss#01: nearest avoid 'radio static', margin -0.02
- combat.hit#01: nearest avoid 'gunshot', margin -0.01
- cards.play_skill#01: nearest avoid 'slap', margin -0.00

## Deferred checks and known weaknesses

- No person has listened to this batch yet; every judgement above is instrumental. Material character, weight, whether a gesture reads in play, and whether a loop stays comfortable on long repeat are for John Horton's ears.
- The review page was exercised in an embedded browser served over HTTP; its file:// branch (plain audio elements, no mono fold-down) was checked by reading the code and resolving every relative link, not by playing from a file:// page. If anything fails when opened from disk, say which browser.
- The mono fold-down toggle for the loops needs the page served over HTTP (browsers do not allow Web Audio to read a file:// page); the fold-down numbers are in the loop table regardless.
- The similarity scorer was trained on real recordings; its scores for mechanisms, consoles, wet textures and quiet ambiences are weak evidence either way.
- Routing, gating by environment, transitions and runtime gains belong to Wickdown.

## Correction history

- Wickdown-Audio-Delivery-001-r01: initial delivery of order WD-AUDIO-001; no finishing corrections were assigned to this order.

## Reproduction

See `source/README.md`. Byte reproduction on this machine was verified for every file (`reproduction_identical` in `qa/metrics.csv`); on another machine it depends on the package versions in `source/requirements-lock.txt`, otherwise expect differences of at most one least-significant bit. An Ogg Vorbis file made with another libvorbis build may differ in its bytes while decoding to equivalent audio; compare the decoded audio with the 24-bit master in that case.
