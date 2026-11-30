# How the Prototype Was Drawn and Heard, Chapter 3

19 November 2026. After John's playtest, the question in `question.md` was sent, word for word, to the same instance that built the prototype, which still had its session. The harness's counters for the answer: 5 tool uses, and about 3 minutes. The session came to 632,888 tokens in all. It changed no file. What it said, word for word:

---

Here's how the game looks and sounds the way it does with no art or sound files. I changed no files to write this.

The short version: every picture is a grid of numbers that the program fills in when it starts. The darkness comes from drawing the cave fully lit, then multiplying it by a second picture of where the light falls. Every sound is a stream of numbers worked out while the game plays, 48,000 for each ear every second.

## Pictures

**What a picture is.** A picture is a grid of pixels, and each pixel is four numbers from 0 to 255: red, green, blue and alpha. Alpha is how opaque the pixel is, so 0 is invisible and 255 is solid. The game packs the four into one 32-bit number:

```cpp
uint32_t rgba(int r, int g, int b, int a) {
    return static_cast<uint32_t>(r) | static_cast<uint32_t>(g) << 8 |
           static_cast<uint32_t>(b) << 16 | static_cast<uint32_t>(a) << 24;
}
```

**Drawing a shape.** To draw a shape into the grid, the code asks every pixel one question: is your middle inside the shape? This is how a filled circle is drawn, from `art.cpp`:

```cpp
                float dx = x + 0.5f - cx;
                float dy = y + 0.5f - cy;
                if (dx * dx + dy * dy <= r * r) {
                    plot(x, y, c);
                }
```

**Icons** are a few such shapes, then an outline: every empty pixel that touches a filled one turns dark. That one rule is what makes them look like proper pixel art. This is the whole Stout Heart icon:

```cpp
        c.disc(5.5f, 6.0f, 3.3f, kRed);
        c.disc(10.5f, 6.0f, 3.3f, kRed);
        c.tri({2.3f, 7.0f}, {13.7f, 7.0f}, {8.0f, 13.6f}, kRed);
        c.disc(5.0f, 5.0f, 1.3f, kRedHi);
```

The `c.outline(kInk);` call that follows it adds the dark edge.

**The font** is typed straight into the source, with `#` for ink and `/` between rows:

```cpp
    {'A', ".###./#...#/#...#/#####/#...#/#...#/#...#"},
```

**The cave floor** is built in three layers:
- **Noise:** smooth random values, which give broad light and dark patches.
- **Cracks:** lines wherever a pixel is almost equally close to two of 22 random points.
- **Seven brown shades:** the noise picks one of them for each pixel.

Rounding straight to the nearest shade would leave hard bands. So each pixel's value is nudged by a fixed 4-by-4 pattern of offsets. That makes neighbouring shades interleave in a fine checker where they meet. The trick is called ordered dithering:

```cpp
            float dither = kBayer[y & 3][x & 3] * 0.55f;
            float level = v * static_cast<float>(shades) + dither;
```

**Getting it on screen.** When a picture is finished, it's copied to the graphics card once. A picture held there is called a texture:

```cpp
    SDL_UpdateTexture(t, nullptr, img.px.data(), img.w * 4);
```

All the small pictures (circles, letters, icons) share one big texture, called an atlas. That lets thousands of them be drawn in a few calls each frame instead of thousands.

**The creatures aren't pictures at all.** Each Pale Crawler is four circles from tail to head, and each circle is drawn four times. The last two layers are shifted toward the lamp, so the crawler always looks lit from where your light actually is:

```cpp
        disc(p, d + 2.0f, outline);
        disc(p, d, shade);
        disc(p + toLamp * (d * 0.12f), d * 0.78f, skin);
        disc(p + toLamp * (d * 0.26f), std::max(1.0f, d * 0.3f), shine);
```

Everything is drawn into a small 640-by-360 view, which is then scaled up to the window. Because of that, every pixel ends up the same chunky size and the look stays consistent. The view uses SDL's pixel-art scaling, which keeps pixels sharp:

```cpp
        if (!SDL_SetTextureScaleMode(scene, SDL_SCALEMODE_PIXELART)) {
```

## The lamp's light and the darkness

**Blend modes.** When you draw something on top of something else, a blend mode decides how the two combine. The game uses three:
- **Blend:** paint over, by opacity.
- **Add:** new + old. Adding light makes things brighter.
- **Multiply** (`MOD`): new × old, with colours as fractions from 0 to 1. Multiplying by white leaves a colour alone; multiplying by black gives black.

**The core idea** is to draw the whole cave fully lit, then multiply it by a second picture called the light map. The light map is white where light falls and nearly black everywhere else. Each frame the map is redrawn in four steps.

1. **Clear it to the cave's faint blue-black.** This is why the dark is never quite pure black.

2. **Add the lamp as three soft glows**, with Add blending: a wide orange haze, a warm pool of light, and a hot centre.

   ```cpp
           glow(lamp, radius * 1.2f, hex(0x7a3c14));
           glow(lamp, radius, hex(0xffcc90), true);
           glow(lamp, radius * 0.45f, hex(0x30261a));
   ```

   A glow is one white circle whose alpha fades out from the middle (`d` is distance from the middle, 0 to 1). The soft kind fades all the way. The pooled kind stays solid to half its radius, then fades, which gives the lamp its clear circle:

   ```cpp
               float edge = std::max(0.0f, 1.0f - d * d);
               float soft = edge * edge;
               float pool = 1.0f - smoothstep(0.5f, 1.0f, d);
   ```

3. **Cut the shadows.** For each stalagmite near the lamp, two triangles run from across its middle to far past the light's edge, filled with the dark colour. Thin triangles at each side, fading to clear, soften the edges.

   ```cpp
           Vec2 n1 = c + side * p.radius;
           Vec2 n2 = c - side * p.radius;
           Vec2 f1 = lamp + fromAngle(a + half) * far;
           Vec2 f2 = lamp + fromAngle(a - half) * far;
           glows.tri(n1, f1, f2, solid, solid, solid);
           glows.tri(n1, f2, n2, solid, solid, solid);
   ```

4. **Add the small lights**: sparks, glowcaps, glowing fungus, and the flash of each hit.

**Multiplying it over the cave** is two lines. One runs once at startup, the other every frame:

```cpp
        SDL_SetTextureBlendMode(light, SDL_BLENDMODE_MOD);
```

```cpp
    SDL_RenderTexture(r, light, nullptr, nullptr);
```

The light map is only 320 by 180 and gets stretched smoothly over the view. That softens shadow edges for free.

**Things that glow in the dark** are added after the multiply, with Add, so the darkness can't hide them: spark cores, fungus, and creatures' eyes. An eye's brightness rises as the creature comes toward the edge of your light:

```cpp
        float shine = smoothstep(outer, radius + 10.0f, d);
```

**The shrinking and the flicker.** The light's reach shrinks from 150 to 58 pixels over the ten minutes, plus 20 for each Bright Lamp upgrade. Two slow random wobbles make it flicker, and the flicker deepens as the run goes on (`u` goes from 0 to 1):

```cpp
    float wobble = wander(clock * 7.0f, 11u) * 0.6f +
                   wander(clock * 19.0f, 23u) * 0.4f;
    // The flame gutters more as the oil runs low.
    float flicker = 1.0f + wobble * (0.012f + 0.035f * u) - 0.06f * hurtGlow;
```

The rules use that same reach to decide where creatures appear and how fast crawlers move. So the light is part of the game, not just decoration.

## Sound

**What sound is.** A sound is a list of numbers between -1 and 1, each telling the speaker where to be at that moment. The game sends 48,000 of them a second for each ear. SDL asks for more whenever its buffer runs low by calling our `feed` function on its own thread:

```cpp
    SDL_AudioSpec spec{SDL_AUDIO_F32, 2, kRate};
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
```

**A note** is a wave that repeats. Its phase climbs from 0 to 1 and starts again, and the faster it climbs, the higher the pitch. Each playing sound is called a voice, and its pitch can glide from one frequency to another (`u` is how far through the sound it is):

```cpp
    float freq = v.freq0 * std::pow(v.freq1 / v.freq0, u);
    v.step = freq / kRate;
```

Each sample, the voice steps its phase on, reads the wave there, and mixes in noise (plain random numbers) if it has any:

```cpp
        v.phase += v.step;
```

```cpp
        float x = v.tone > 0.0f ? waveAt(v.wave, v.phase) * v.tone : 0.0f;
        if (v.noise > 0.0f) {
            x += whiteNoise(seed) * v.noise;
        }
```

The result is then scaled by an envelope, a loudness that fades in and out so the sound doesn't click:

```cpp
        y *= v.env * v.gain;
```

**A filter** keeps some frequencies and drops others. Noise on its own is a hiss. These three lines split it into low, middle and high parts:

```cpp
            v.low += v.coef * v.band;
            float high = x - v.low - v.damping * v.band;
            v.band += v.coef * high;
```

Sweeping the filter while noise plays makes recognisable sounds. Keeping a middle band that falls from 2,600 Hz to 600 Hz in 0.17 seconds is the pick's whoosh:

```cpp
            Voice v = hiss(Filter::Band, 2600.0f * p, 600.0f * p, 0.17f, 0.3f);
```

**Each sound is a recipe** of a few numbers. A cave drip is a pure tone falling from 1,500 Hz to 520 Hz in 0.08 seconds, with most of it sent to the echo:

```cpp
            Voice plink = tone(Wave::Sine, 1500.0f * p, 520.0f * p, 0.08f,
                               0.16f);
            plink.attack = 0.001f;
            plink.curve = 1.2f;
            plink.echo = 0.9f;
```

**The cave's echo** is a ring buffer holding about a thirtieth of a second of sound. Each sample, the oldest value comes out and goes back in, a little quieter and duller. Four of these side by side for each ear, plus two that smear the result, is a well-known design called Freeverb:

```cpp
        float out = buf[static_cast<size_t>(pos)];
        store = out * (1.0f - damp) + store * damp;
        buf[static_cast<size_t>(pos)] = in + store * feedback;
```

**Small touches and safety rails:**
- **Rising chimes:** spark chimes climb a five-note scale as you gather sparks in a row. Twelve steps double the pitch, so the pitch is `std::exp2(step / 12.0f)`.
- **Locking:** the game and SDL's sound thread run at the same time. So the game queues its sounds behind the stream's lock (`SDL_LockAudioStream`).
- **No pile-ups:** no sound plays more than three times from one batch, so a dozen deaths at once doesn't become a wall of noise.
- **Gentle peaks:** a smooth curve leaves quiet sounds alone and bends loud ones down under 1, rather than clipping them harshly:

  ```cpp
                  l = clampf(l * (27.0f + l * l) / (27.0f + 9.0f * l * l),
  ```

I tuned the volumes by measuring them, because I couldn't hear them. Measuring is how I found the cave's background drone was about seven times louder than I meant.

## What I'd do differently if we kept it

There's a real case for keeping everything code-made. It gave a consistent look fast, and a browser build would have nothing to download except the code.

**Pictures**
- **Use drawn art for the characters.** I'd have the caver and the creatures drawn as PNG files, with proper animation frames. SDL 3.4 loads PNGs itself (`SDL_LoadPNG`), so that needs no new library.
- **If they stay code-drawn,** I'd draw each creature once at startup into a set of frames. Right now every crawler is rebuilt from about 30 small shapes every frame.
- **Gather the colours.** The hex colours are scattered through `painter.cpp` and `hud.cpp`; they belong in one palette table that's easy to tune.
- **Improve the font.** It has capitals only. I'd add lowercase letters, or use a real font through SDL_ttf with your OK.
- **Split `painter.cpp`.** At about 1,100 lines, it should become world, light and effects.

**Light**
- **One number for what you can see.** The rules use the light's full reach, but the drawn light fades out at roughly three-quarters of it. Making those the same number would stop the picture and the game drifting apart.
- **More shadows.** Only stalagmites cast them now; the chamber wall and big creatures could too.
- **Brighter than bright.** Multiplying can only darken, so the lamp can never glare. That would need an extra glow pass, or shaders, which complicate the browser build.
- **Check it on a real graphics card.** I only ever saw the software renderer's frames. Your graphics card should look the same, but someone should look, especially at the scaling and the rock texture.

**Sound**
- **Recipes as data, and someone listening.** I'd move the recipes out of the `switch` into a table, with a small preview program, so someone can listen and tune them without rebuilding the game. They need human ears, which I didn't have.
- **Drop the quietest sound, not the newest.** When 48 sounds are already playing, a new one is currently dropped.
- **Distance.** Sounds only pan left and right. Far-off ones should also be quieter and duller.
- **Browsers.** They block sound until the player presses something. In the web build, sound should start on the title screen's first key press.
- **Some recordings.** Synthesized sound has charm, but a few recorded sounds, like footsteps on grit, would give it more body.
