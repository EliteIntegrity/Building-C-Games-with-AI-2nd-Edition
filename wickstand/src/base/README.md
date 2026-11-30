# Base

`src/base` is the small math every other part builds on: 2D vectors, angles, limits and easing, hashed noise, seeded random numbers, and its own sine, cosine, arctangent and exponential, which give the same answers, to the last bit, on every build. Most of it came from the prototype's `mathx.h`. It's all headers but for `steady.cpp`.

## What It May Use

Nothing but the standard library. Every other part may use it.

## Its Front

All of its headers. None is in the contract, but base's math is what makes a run replay the same on every build, so change it only on purpose (see "Working on It").

## Where to Start Reading

`vec2.h` and `rng.h` are what the other parts use most. Then `steady.h`, and "The Same Run on Every Build" in `docs/ARCHITECTURE.md`, which says why base has math of its own.

## Its Files

- `vec2.h`: `Vec2`, a 2D vector, with what's done with them, such as `length`, `distance`, `normalized`, `fromAngle` and `angleOf`, for positions, speeds and directions.
- `angles.h`: `kPi` and `kTau`, `radians` for the design's degrees, and `angleDiff`, the gap between two angles.
- `easing.h`: `clampf`, `lerpf`, `smoothstep`, `easeOutBack`, `decay` and `approach`, for keeping a number between two others, blending, and curves that start or settle smoothly.
- `noise.h`: `hash3`, `hashUnit` and `wander`, numbers that look random but come from what they're made from, so the same inputs always give the same noise.
- `rng.h`: `Rng`, seeded random numbers by the PCG32 recipe, with a stream for each use of a seed, so that one use can't disturb another.
- `steady.h` and `steady.cpp`: `sine`, `cosine`, `arctangent` and `exponential`, built from plain arithmetic and square roots alone, which IEEE 754 defines exactly, so every build gets the same bits.
- `exact.h`: the guard against fast math. Every one of base's headers includes it, so any file that uses base fails to build if its compiler was told to take shortcuts with fractions, as by `/fp:fast`, `/fp:contract` or `-ffast-math`, even when the setting was given to one part alone, which the build's own check of its settings, in `CMakeLists.txt`, can't see (decision 28).

## Working on It

- **Base keeps the rules' habits,** under "The Same Run on Every Build" in `docs/ARCHITECTURE.md`, and the check of borders and habits holds it to them: from `<cmath>`, only `sqrt`, `fabs`, `floor`, `ceil`, `round` and `fmod`; each random draw in a statement of its own; and no `<random>`, unordered container or clock.
- **The look and the sound may use `<cmath>` freely,** since they never feed back into a run, but the rules must use base's `sine`, `cosine`, `arctangent` and `exponential` instead.

## Its Tests

`tests/base_tests.cpp` tests the vectors, angles, easing, noise and random numbers, and checks that the four functions in `steady.h` stay close to `<cmath>`'s. It also holds the answers they and the random numbers and noise gave on a Windows build, bit for bit, and the browser build must give the same ones. Change those answers only when a job changes base's math on purpose, never to make a build that differs pass. A check that fails prints its whole table as that build gives it.
