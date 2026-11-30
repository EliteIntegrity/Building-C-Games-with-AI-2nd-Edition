Chapter 20's contract is in place: the sound part, in `src/sound`. `Sound.h`
is what the screens tell to play, as they tell a Canvas what to draw.
`Mood.h` says how the music and the lamp follow the Light, and `Cues.h`
names every cue. John's Sound Engineer and Composer made the sounds and
music, which are in `assets`, and SDL3_mixer 3.2.4's source is in
`third_party/SDL3_mixer`. Don't add any sound files of your own.

- Make every test pass, the contract's included. Build SDL3_mixer with
  the game, with only its WAV and Ogg Vorbis decoders, and keep our
  warning rules to our own code.
- Write the real sound behind `MixerSound.h`, and `moodAt()` behind
  `Mood.h`.
- Play each cue at its moment: on the card table as the playback plays
  out its event, on the run's screens as each choice is made, and for the
  buttons everywhere. Today `Cues.h` says which event plays which cue only
  in its comments, so put that in one function the screens share, with
  tests that hold it to those comments.
- Play each place's ambience and music, with the layers following the
  Light: the shown Light in a fight, and the lamp's level elsewhere.
- Keep the two volumes between runs, and let the title screen change them
  until Chapter 29's settings screen.

Sound never changes a game, so nothing in the rules may know it exists.
Run `.\check.ps1` before you finish, and tell me what you built, what you
chose and anything you'd like decided.
