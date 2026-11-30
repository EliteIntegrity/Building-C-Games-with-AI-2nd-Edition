# Wickdown Art Delivery 005

26 November 2026 · Order revision 1

## Game handoff

A fight or run checks a Choice at its front in `src/rules/Fight.cpp` or `src/rules/Run.cpp`. A legal choice resolves in the same call and adds Events to the front's list for callers to read through `events()`. `src/rules/View.cpp` limits the fight View to what the Light and relevant perks reveal, and the run's View comes from `src/rules/Run.cpp`.

In `src/rules/Turns.cpp`, ending your turn discards the cards that leave the hand, wakes the end triggers and settles your statuses. Then the eligible enemies act from left to right. Each clears its own Guard before acting and takes its end statuses afterward. If the fight continues, the next turn starts, clearing your Guard, lowering Light after the first turn, setting Stamina, drawing cards, planning enemy moves and waking the start triggers. A fight on its own can undo the last eligible choice that turn. `src/rules/Fight.cpp` restores the saved state and shortens the Event and Choice lists, with a check for any draw, randomness, raised Light or extra intention information. A run bars undo.

Records in `src/rules/Record.cpp` keep the version, seed and the choices that stood. The fight or run front replays those choices from the original setup using the rules' deterministic streams in `src/rules/Rng.cpp`. The resulting state is described in `src/rules/Describe.cpp` or `src/rules/RunText.cpp` and hashed with the shared hash function in `src/rules/Hash.h`.

Suggested handoff entry for the owner. Art Order 005 supplies the rebuilt game's 48 missing card paintings and nine missing creature paintings, with side-by-side review sheets. Review and import are the owner's next steps. The art checks cover the desktop package.

## Delivery

The 57 final PNGs use the exact CSV paths under `art/`. `PROGRESS.md` records their completion in CSV order. `previews/cards.png` shows 48 new cards in order and 25 retained cards in alphabetical order, separated by a gap. Each card is shown under its own frame guide at 216 by 162 pixels, with its name beneath. `previews/creatures.png` shows nine new 184-pixel previews and 15 retained creatures on the same dark field. The game supplies each creature's display size.

All paintings and revisions were made with the built-in OpenAI image tool, `image_gen.imagegen`, through Codex. The tool kept its model name and version undisclosed. The only image references were the approved paintings supplied with the order and the tool's own earlier outputs for the revisions. The card overlays were used on the review sheet. The final art is the painting alone.

## Art decisions

The warm cards keep the earlier amber lamplight and indigo cave shadows. The eight Dark cards use their own cool edges and glints. Familiar tools are distinguished by how and when they are used. Aimed Blow holds the pick at a target, Follow Through shows the same kind of pick carried on beyond the impact, and By Lamplight gives the strike one bright pool beneath a pegged lamp. Limelight uses a low, rectangular brass stage housing. Close the Shutter uses a tin case to distinguish both from Carbide Lamp. Blasting Charge shows a quiet ember and dust at a dark recess, and Magnesium Flash shows the moment of a photographic flash.

The creatures follow the retained cutouts' left-facing and left-lit convention. Pale Leech lies low to distinguish it from Blind Eel. Pale Twin stands erect with reaching forelimbs to distinguish it from Lamp Thief. The Moth Queen's body is posed as if perched. Her feet make the contact, and dusty pigment on her raised wings suggests the dust without a detached halo. The Last Lamplighter's pole and high lantern extend the old expedition silhouette above the Lost Prospector's pose. Its lantern supplies the second warm light.

The first Pale Leech tool call was rejected at output moderation and returned no image. A natural-history prompt succeeded. Both prompts are recorded. In visual review a later Pale Leech edit added gray haze and the first upright Pale Twin edit missed the opaque bottom row after preparation. The delivered edits address both. The first Crowbar revision retained a bend in the shaft, which the second revision corrected. All successful intermediate tool outputs are kept in `sources/`.

## Export and checks

The supplied `reference/Prepare.cs` is copied byte for byte as `sources/Prepare.cs`. It uniformly scales a centred integer 4:3 crop for each card. A separate 24-bit RGB save drops the alpha channel entirely. For creatures the same helper normalizes the matte, crops to the cleaned figure, uniformly scales with clearance and aligns its opaque base to the bottom edge. Painting proportions are preserved. The precise source crop and destination rectangle for each asset are recorded below.

The checks confirm exact paths, counts, PNG size and color type, card opacity and absence of a transparency chunk, creature corner transparency and opaque bottom contact, and the hashes of the originals, edit outputs and source order. The final sheets were visually checked against the frames and retained reference silhouettes. Quiet margins over low creatures leave room for their true shapes.

`sources/generation.json` holds exact prompts and tool output paths in CSV order. `sources/validation.json` records individual checks and final hashes. `SHA256SUMS.txt` covers the delivery other than the manifest itself. The unchanged preparation helper and the export, preview and verify scripts are in `sources/`.

## Exact common paragraph

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood.

## Per-painting record

### 1. single_jack

- Final file art/cards/single_jack.png
- Original sources/single_jack-original.png
- Reference from the order reference/cards/heavy_hammer.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 DA4E06B14CF33C9409E91192EB4E12E6F964F2B7FC51AF470C0DE4E7C612CE97

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Single Jack, an attack that strikes twice: a short-handled hammer, a single jack, swung in one fist against the rock, with two fresh pale marks on the stone from two quick blows. Smaller and quicker than heavy hammer, which is two-handed. One compact round-faced hand hammer in one fist, brushing a low ledge diagonally. Make the pair of fresh pale impact marks plainly visible side by side. One hand only. The head is smaller than the fist, a sharp contrast to Heavy Hammer. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

**Edit saved as sources/single_jack-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep a fully painted opaque landscape 4:3 canvas. Keep all essential action inside x=12–88% and y=22–92%. Correct the small hammer's construction. Show a real short-handled single-jack hand sledge with a compact double-faced steel head that crosses the wooden handle at a right angle. The handle emerges through a socket at the MIDPOINT of the cylindrical or octagonal head. View the head side-on so this T-shaped join is unmistakable. Keep one bare fist and canvas cuff, the little chips, and the two pale fresh marks side by side at the centre of the rock. One hammer, no second tool. Keep key shapes within the safe area.

### 2. double_jack

- Final file art/cards/double_jack.png
- Original sources/double_jack-original.png
- Reference from the order reference/cards/chisel_strike.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 F700BEFDC88C75F36190796337D957AB9F7F3E24816FCFF18B0FBA62D8E34BF7

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Double Jack, an attack that strikes twice, hard: a long steel drill set in a rock face, its head ringing under a long-handled two-hand hammer, with a second drilled hole already beside it. The long steel drill points horizontally into the rock from its empty neighbouring hole. Show the flat face of a hammer contacting the exposed back of the drill, with both hands on the hammer's long, straight wood handle. The central contact and empty hole are the focal point. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

**Edit saved as sources/double_jack-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep a fully painted opaque landscape 4:3 canvas. Keep all essential action inside x=12–88% and y=22–92%. Recompose the tool junction to show two clearly SEPARATE tools. The scene from the side: the wall is on the right. A steel drill rod sticks horizontally left out of the wall at mid-height; an empty round hole sits just above it. To its left, the separate squat steel sledge head has a flat right striking face aimed at the drill rod's blunt left end. Leave a narrow dark gap between that face and rod so viewers can tell the tools apart in the instant before contact. Hammer head horizontal, with its long wooden handle entering into the head's bottom at a right angle, sloping DOWN LEFT through both of the bare gripping hands. The hammer handle and drill NEVER meet along one straight line. No other tool. Low and central with quiet corners.

### 3. crowbar

- Final file art/cards/crowbar.png
- Original sources/crowbar-original.png
- Reference from the order reference/cards/brace.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 3AFDF1EE5CA3A90270510B55055F72CB68424E9567DA716AEE5A4921DB8FFD97

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Crowbar, an attack that leaves its target open: a long iron crowbar levering a slab of rock away from the wall, prying open a dark gap behind it. One long straight dark iron bar wedges under a flat limestone sheet. Rock profile side-on, with the thin widening black gap forming a strong horizontal silhouette. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

**Edit saved as sources/crowbar-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep a fully painted opaque landscape 4:3 canvas. Keep all essential action inside x=12–88% and y=22–92%. Straighten the awkward bent middle section of the main iron crowbar between the hands. The shaft is one continuous rigid straight iron rod diagonally under both hands, with only the distinct curved prying tip bent upward under the rock slab at right. Preserve pose, widening dark gap, color and texture. No extra tools.

**Edit saved as sources/crowbar-edited-2.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep a fully painted opaque landscape 4:3 canvas. Keep all essential action inside x=12–88% and y=22–92%. Replace the bent pry bar and the two-hand pose completely while retaining the rock and cave setting. ONE bare hand grips the left end of a long straight iron bar. From that one hand in lower-left centre, the straight iron shaft travels diagonally up-right in a single line across the picture into the gap beneath the heavy slab. Only the very short pry tip curves up inside the dark opening. Remove the second hand and forearm, repaint their area with rock shadow. Show a distinct triangular dark widening gap and one iron tool. Centre the contact and main hand inside the open part of the card.

### 4. follow_through

- Final file art/cards/follow_through.png
- Original sources/follow_through-original.png
- Reference from the order reference/cards/pick_swing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 5159B1F83A5CBB61D44BD8E797000B5EA25E210434C479FAA99EDCC516818296

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Follow Through, an attack that draws a card: the pick at the very end of its swing, carried low and on past the rock it struck, the arms stretched after it and the chips flying behind. Unlike pick swing, the blow is already done. One pick in both outstretched hands swept well clear of the struck ledge, its whole steel head low at lower centre. The gouge and a short trail of pale chips sit behind it, up and left, showing the swing has passed. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

**Edit saved as sources/follow_through-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep a fully painted opaque landscape 4:3 canvas. Keep all essential action inside x=12–88% and y=22–92%. Crop the caver through a recomposed close view of just the two outstretched canvas forearms entering from upper right and the two bare hands on one pick handle. Remove the visible head, face and body entirely. The one pick head has carried on past the pale chipped ledge at left and is shown diagonally low in the centre, with its whole steel silhouette comfortably ABOVE the bottom 12% of the image. Leave the chips flying behind to the left. Emphasize the long stretched arms and the pick's distance from the rock it already struck.

### 5. scree

- Final file art/cards/scree.png
- Original sources/scree-original.png
- Reference from the order reference/cards/rockfall.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 D71362F3E46325307C90F2F96BBDE66B51D54D9CB52577D6AADB5C5E6E95EA1B

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Scree, an attack that lands at random: a slope of loose scree sliding away under a boot, small stones bouncing off downhill in every direction. Small stones, not the roof falling in rockfall. Close downhill view. One leather boot at the upper middle starts a fan of many little angular sliding stones. No roof collapse or giant chunks. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 6. spit_and_grip

- Final file art/cards/spit_and_grip.png
- Original sources/spit_and_grip-original.png
- Reference from the order reference/cards/pick_swing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 AC981EAE34C7B7EBBA502EAD802CFBBDACBE86D1BD507193519D091DF0E3ED05

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Spit and Grip, which builds strength: two bare hands closing hard round a pick's worn wooden haft, knuckles tight, taking a fresh grip before the next blow. Almost horizontal worn pick haft crosses the middle, two bare fists clenched on the same shaft, both grips clearly visible. A quiet close-up of tension. The head can be outside the image. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 7. blasting_charge

- Final file art/cards/blasting_charge.png
- Original sources/blasting_charge-original.png
- Reference from the order reference/cards/chisel_strike.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 10C386AFEA401C24898C332B6246F92C158A46805642384619EEAD84FDCA97B5

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI.  Paint a nontechnical historical mining scene, focused on a tiny ember on a short shadowed cord at the mouth of an otherwise empty dark rock recess. A drifting veil of rock dust crosses the amber light. No visible charge, components, construction, ignition instructions, explosion, people or injury. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

**Edit saved as sources/blasting_charge-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep a fully painted opaque landscape 4:3 canvas. Keep all essential action inside x=12–88% and y=22–92%. Remove the entire foreground hand and sleeve. Paint the cleared region as dark rough limestone, continuing the cave floor and the faint veil of dust in warm light. Preserve the tiny ember on a short cord at the dark mouth of the recess as the sole focus. A plain nontechnical historical mining illustration of a quiet moment, no people, no blast, no construction, no exposed device or other objects.

### 8. shore_up

- Final file art/cards/shore_up.png
- Original sources/shore_up-original.png
- Reference from the order reference/cards/brace.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 676722A3AC96E008EB61EB67D8DD767B554D633588B3F88961AC849D381642CB

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Shore Up, a strong defense: a row of stout planks set flat against a cracked rock wall, held hard in place by two angled timber props. Planks across a whole wall, not the single prop of brace. Composition a broad wall of plank faces with two clearly distinct angled timber struts bracing them. No hands. Keep the junction of the two supports and plank faces central. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 9. abseil

- Final file art/cards/abseil.png
- Original sources/abseil-original.png
- Reference from the order reference/cards/rope_line.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 B4179CF0252808F93A4E14DED87D0C722626CCCF937CCECCBF7CACB046FD65DD

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Abseil, a defense that draws cards: a hemp rope running through bare hands and round the caver's hip as the caver lowers down a sheer rock face, boots set flat against the stone and the dark open below. Side-on view of a single cropped caver's hip, two bare hands and two boot soles against the wall, with the dark void to one side. A single clear rope forms the dominant diagonal; show the visual gesture of lowering without a diagram. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 10. boulder_wall

- Final file art/cards/boulder_wall.png
- Original sources/boulder_wall-original.png
- Reference from the order reference/cards/rockfall.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 BBD4CDE6426EDBCA4BD7825FE781085E11B8138303D22BF9D17D910FA3C143FF

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Boulder Wall, a great defense: a low wall of heavy boulders heaved together across a passage, with the last boulder being rolled into place by two hands. Close-up of the two bare palms rolling the last rounded pale boulder into a squat cairn-like barrier spanning the dark passage. The final stone and the fingers are central. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 11. catch_your_breath

- Final file art/cards/catch_your_breath.png
- Original sources/catch_your_breath-original.png
- Reference from the order reference/cards/lamp_oil.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 ADAC92BB902E1DA9CC8EDAE19E4CAD5AB480969DE0205448BE30029E06C66091

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Catch Your Breath, which heals: a dented tin water flask lifted from its canvas strap, the caver sitting back against the rock with one hand resting on a knee, and the lamp set down beside. One bare hand lifts a dull dented metal canteen by its top, canvas carrying strap clearly attached, other hand relaxed on one bent knee. Small wick lamp on a rock to the side, seated torso cropped. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 12. double_knot

- Final file art/cards/double_knot.png
- Original sources/double_knot-original.png
- Reference from the order reference/cards/rope_line.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 B19370381D10278B689E1AB08970D1DE02E933E88E6AC7F1D04CD5776992C6E1

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Double Knot, a defense made twice: two hands pulling tight two knots, tied one above the other, in a thick hemp rope round a spike of rock. Two clear knots separated vertically by a short stretch of rope; hands pull in opposite directions around a squat stone spur. Warm light, no diagrams. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 13. clove_hitch

- Final file art/cards/clove_hitch.png
- Original sources/clove_hitch-original.png
- Reference from the order reference/cards/belay_rig.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 E230E928DB8128F32DA9A08623BA93C5972319B6CE5D5E1067D4A66CDE330704

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Clove Hitch, a defense kept in the hand: a clove hitch, two neat crossed turns of hemp rope round a wooden stake, holding fast with no hands on it. One upright rough timber post, the central subject a taut hemp rope with a crossed turn forming a distinct X around the post. No hands. Keep it a natural painted detail, no diagram. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 14. hold_fast

- Final file art/cards/hold_fast.png
- Original sources/hold_fast-original.png
- Reference from the order reference/cards/sure_footing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 5D01B87495A7015D8494A7A43650290409C3784E848364AD0D8B71F44A8F3286

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Hold Fast, which gives footing and a defense: bare hands jammed into a crack in a rock face and a boot wedged in a hold below, the body pressed flat to the stone, with no rope. Close view of one hand and one boot wedged in vertically aligned rock holds. The second hand reinforces the first further along the crack. Show canvas close to limestone and no rope. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 15. take_cover

- Final file art/cards/take_cover.png
- Original sources/take_cover-original.png
- Reference from the order reference/cards/light_the_way.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 88D6A0FACCF71B7F8E70857E2A3C283D4840FD510C3D555E305DB3F81342E7F5

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Take Cover, a defense that unsettles every enemy: the caver ducked low behind a fallen slab, with the lamp's light thrown out over its top so that long shadows leap across the cave beyond. Frame the caver's crouched canvas shoulder and lowered head close behind one strong slab silhouette. A small amber cap lamp skims just above the slab, revealing long broken shadows beyond. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 16. aimed_blow

- Final file art/cards/aimed_blow.png
- Original sources/aimed_blow-original.png
- Reference from the order reference/cards/pick_swing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 6DF4D5B4FB5692C2508230C1DFFAA33338EA020F5C1FABBA0B12FD11937704BB

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Aimed Blow, an attack that needs good light: a pick drawn back and held steady, its point lined up on one bright spot of rock in a strong circle of lamplight. The entire steel pick head hovers motionless just away from the rock, aimed at a small round spot of warm light. No rock chips or impact. View across the gap, pick at centre-left, target at centre-right. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

**Edit saved as sources/aimed_blow-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep a fully painted opaque landscape 4:3 canvas. Keep all essential action inside x=12–88% and y=22–92%. Remove the caver's whole head, hat and face. Recompose from just the bare hands gripping the rigid shaft and the canvas forearms entering from left. Preserve the circle of lamplight on the stone. Aim the intact pick head at the spot but leave a distinct readable gap between tip and wall. Still air, no impact, chips, glow on the pick or flying particles. Strong angular pose and clean safe area.

### 17. by_lamplight

- Final file art/cards/by_lamplight.png
- Original sources/by_lamplight-original.png
- Reference from the order reference/cards/pick_swing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 6CA1A5A3EA1CBCD5057F6F9145251DD247C08716515135520AF5030857FD30EC

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. By Lamplight, an attack that strikes again in good light: the brass lamp hung bright on an iron peg in the rock, and a pick swinging in the pool of light beneath it. One small brass lamp visibly hung on an iron peg near the middle above a single coherent wooden-handled pick swinging in the pool below. Distinguish the two silhouettes and keep both clear of the upper corners. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

**Edit saved as sources/by_lamplight-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep a fully painted opaque landscape 4:3 canvas. Keep all essential action inside x=12–88% and y=22–92%. Bring the hanging lamp and its iron peg down and slightly left into the safe area. Put the whole bracket below y=24% and entirely between x=13% and x=85%. Make the lamp slightly smaller if needed; preserve the peg visibly holding its handle and preserve the pick's action just below, within one warm pool of light.

### 18. polish_the_glass

- Final file art/cards/polish_the_glass.png
- Original sources/polish_the_glass-original.png
- Reference from the order reference/cards/light_the_way.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 32F3FDC763821028F369A1FF577FB16DD300D5EEE06CE35D4BDA90A58EFEEDC7

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Polish the Glass, which brightens the lamp and guards: a rag rubbing soot from the glass of a hand lantern, the flame shining clearer through the cleaned half. Large glass chimney held in place by one hand, a rough rag wiped across it by the other. One side is still dull with soot, one side glows clear and warm. Keep rag and clean/sooty divide distinct. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 19. turn_up_the_wick

- Final file art/cards/turn_up_the_wick.png
- Original sources/turn_up_the_wick-original.png
- Reference from the order reference/cards/trim_the_wick.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 F82AB0255FBBF93C169017D2CEAD89A0111E8C3C9A577E53FFB665D23CE83C8D

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Turn Up the Wick, which brightens the lamp and stays in the hand: finger and thumb turning the small brass wheel beside the lamp's burner, and its flame climbing taller. No scissors: those are trim the wick. Macro view of bare finger and thumb pinching one small knurled brass wick wheel, tall orange flame completely visible nearby. Bring the entire flame tip below 25% frame height. No scissors or other tool. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 20. burn_the_oil

- Final file art/cards/burn_the_oil.png
- Original sources/burn_the_oil-original.png
- Reference from the order reference/cards/trim_the_wick.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 D809FB5DFD932063E7A538ED0986C16908184E56DC8547F77F88CA91A2D85317

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Burn the Oil, which spends light to draw cards: the lamp's flame burning too high, ragged and sooty, with a thick ribbon of black smoke streaming off it as it burns through its oil. One oil lamp stationary and centred low, its ragged orange flame entirely in frame and a strong dark S of soot rising against pale nearby stone. One main flame and one smoke ribbon, no other gear. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 21. magnesium_flash

- Final file art/cards/magnesium_flash.png
- Original sources/magnesium_flash-original.png
- Reference from the order reference/cards/flare.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 07F6B4C30612EC4D17082D5F824297F4F751B980C7474D553B7CF7B413BD2D0F

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI.  Historical, nontechnical illustration of the moment of a brilliant white photographic flash in a cave. One simple, otherwise featureless period metal pan seen in silhouette at arm's length, a white burst and one soft bloom of smoke, shadows on limestone. No visible powder, preparation, quantities, construction, explosion debris or injury. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 22. limelight

- Final file art/cards/limelight.png
- Original sources/limelight-original.png
- Reference from the order reference/cards/carbide_lamp.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 19BEA736303F691F9AA7465B356A17CB00BD1462B4C1EE8E90D5F4D4D6C8B3CE

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Limelight, which sets the lamp at its brightest: a brass limelight burner set on a rock, a small block of lime glowing white-hot in its hissing flame and flooding the cave with light, as theaters lit their stages a century ago. A real light of the period, never magic. Depict one antique brass theatrical light as a compact, understandable silhouette on a cave ledge, a small white-hot glowing lime block at its centre, powerful warm-white light on the rock and deep shadow beyond. Treat it as a finished period prop without engineering details. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

**Edit saved as sources/limelight-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep a fully painted opaque landscape 4:3 canvas. Keep all essential action inside x=12–88% and y=22–92%. Repaint the brass device as a stage light, distinctly different from a miner's carbide hand lamp. Show the white-hot small rectangular block of lime in a compact squat brass stand at the centre of a low, open-faced, rectangular theatrical housing. A bright warm-white flare from the glowing block falls across limestone. The boxy stand is smooth and simple; no round reflector, circular fuel reservoir, wick, cap, carry handle, fittings diagram or construction detail. Make the glowing solid block and distinct broad, low housing the strong shapes, within the central safe area, preserve thick old oil brushwork.

### 23. knife_in_the_dark

- Final file art/cards/knife_in_the_dark.png
- Original sources/knife_in_the_dark-original.png
- Reference from the order reference/cards/blind_swing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 6A2BE1FEE562ED456F4572B8F94FF909CC5161F4B3B8A9C98B1EC6CC588658C5

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Knife in the Dark, an attack stronger in the dark: a short knife held low in a fist in deep darkness, only its blade catching one cold glint. One plain short utility knife held low, palm down, in a closed fist. Cold sliver on its steel blade, faint canvas cuff, no figure or target. Compact central silhouette. For this Dark card, override the warm lighting in the common paragraph: deep blue-black, a faint cool edge or single glint, no warm flame.

### 24. strike_unseen

- Final file art/cards/strike_unseen.png
- Original sources/strike_unseen-original.png
- Reference from the order reference/cards/blind_swing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 1FF49A96E23EBBE593E103AF0F2C401C7C9720A4F19493D9AE35D6D0BE4B4383

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Strike Unseen, an attack that strikes three times in the dark: a short hammer's quick strokes in deep darkness, shown as three faint cool echoes of its head along one short arc, the last landing with a single small spark on the stone. One small hammer, its solid final head at the rock at centre-right with a tiny cool contact glint, and two much fainter successive head echoes along the same shallow arc behind it. No duplicate people or solid duplicate tools. For this Dark card, override the warm lighting in the common paragraph: deep blue-black, a faint cool edge or single glint, no warm flame.

### 25. feel_the_way

- Final file art/cards/feel_the_way.png
- Original sources/feel_the_way-original.png
- Reference from the order reference/cards/eyes_adjust.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 EABE21DC6D26EAF04D7712294A683B53144B6839D3BAD3CB05C1752C6467114B

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Feel the Way, which draws more in the dark: a boot easing forward in deep darkness, its toe just finding the edge of a drop, picked out by a faint cool edge of light. Boot toe at the clearly visible brink of the drop, seen low and from behind, with just a cool subdued trace on the toe and ledge. Dark open space forward, one boot is focal. For this Dark card, override the warm lighting in the common paragraph: deep blue-black, a faint cool edge or single glint, no warm flame.

### 26. hide_in_the_dark

- Final file art/cards/hide_in_the_dark.png
- Original sources/hide_in_the_dark-original.png
- Reference from the order reference/cards/embrace_the_dark.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 B788999D9D1E941C9B0E673513FCBC23F855B97EE61CAEE8B74A509E320D95E6

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Hide in the Dark, a defense stronger in the dark: the caver pressed into a deep niche in the rock in blackness, the cold lamp held against the chest, and only the edge of a canvas sleeve catching a faint cool light. Cropped canvas shoulder and bent arm pressed into a black rock niche, barely visible extinguished lamp against the chest. Faint cool rim on one sleeve; no face portrait or warm flame. For this Dark card, override the warm lighting in the common paragraph: deep blue-black, a faint cool edge or single glint, no warm flame.

### 27. night_work

- Final file art/cards/night_work.png
- Original sources/night_work-original.png
- Reference from the order reference/cards/blind_swing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 2D9496B7EC01E54380A66720973AB853587E825A240BDE0E70AC6BD0EDEA1B4C

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Night Work, which pays off in the dark: two hands working by feel in complete darkness, tightening a pick's head on its haft, their knuckles picked out by a faint cool edge. Two bare hands working on opposite sides of one real pick head at the join with its single straight haft, by touch. Cool knuckle edges are what read; a nearly black cave and no sparks. For this Dark card, override the warm lighting in the common paragraph: deep blue-black, a faint cool edge or single glint, no warm flame.

### 28. lights_out

- Final file art/cards/lights_out.png
- Original sources/lights_out-original.png
- Reference from the order reference/cards/embrace_the_dark.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 5A26110AF1745714EDE67A3A8241171660C32AEC23BAF5373811B0070BD7591B

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Lights Out, an attack on every enemy that puts the lamp out: the lamp dark, its last thread of smoke curling up, and beyond it a pick swept wide through the blackness in one faint cool streak. The simple silhouette of an extinguished brass wick lamp in the lower middle, thread of wheel-thin grey smoke, a single sweeping cool steel streak behind and above. No visible flame. For this Dark card, override the warm lighting in the common paragraph: deep blue-black, a faint cool edge or single glint, no warm flame.

### 29. snuff_the_wick

- Final file art/cards/snuff_the_wick.png
- Original sources/snuff_the_wick-original.png
- Reference from the order reference/cards/trim_the_wick.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 FCA3543218CA07FB6A6CF15558C688E886736660787A7C077D1470646DB53FE7

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Snuff the Wick, which puts the lamp out to draw cards: a small brass snuffer, a cone on a long handle, lowered over the lamp's flame, with the last of the light squeezed under its rim. One brass cone covering the top of the wick and attached to a long handle entering from one side. A narrow amber line under the cone, with the round lamp body low. Keep cone and tiny line well inside frame. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 30. close_the_shutter

- Final file art/cards/close_the_shutter.png
- Original sources/close_the_shutter-original.png
- Reference from the order reference/cards/carbide_lamp.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 FEEB4928CE5A0FE47BA81F87CABDAB8A0C2F8539A767642CAABDF94E7BF7FF52

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Close the Shutter, a defense that spends light: the sliding shutter of a tin bullseye lantern drawn across its round lens, cutting its warm beam to a thin sliver. The lantern's flat tin slider is halfway across one round lens, with light only through the remaining very narrow strip. Close view of an unmistakable operating hand, circular glass and straight shutter edge. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

**Edit saved as sources/close_the_shutter-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep a fully painted opaque landscape 4:3 canvas. Keep all essential action inside x=12–88% and y=22–92%. Replace the gold carbide-like body with a compact rectangular weathered grey TIN bullseye lantern. Canvas-sleeved bare hand slides a silvery flat metal panel over the circular glass lens from right to left. Only the narrow vertical crescent at the left edge remains open and casts a distinct slim amber stripe onto the nearby rock. Keep the round bullseye and hand around centre and leave the top quarter as cave shadow. Clearly a metal cover moving across a glass lens, with no exposed flame, gas reservoir, round reflector or added objects.

### 31. point_chisel

- Final file art/cards/point_chisel.png
- Original sources/point_chisel-original.png
- Reference from the order reference/cards/pick_swing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 121EC0EE1CF00F6F2F97272B2D04AFCDD5E45F9E3DB8AB6288848B02BEEF8ADE

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Point Chisel, a small attack that leaves a wound to bleed: a slim mason's point chisel scoring a sharp groove across the rock by hand, with a curl of grit falling from it. No blood. One short slender iron chisel pinched like a marking tool, its pointed end grazing a clean diagonal groove in rock. The groove is conspicuous and a few crumbs of chalky grit fall below. No hammer. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 32. splinter

- Final file art/cards/splinter.png
- Original sources/splinter-original.png
- Reference from the order reference/cards/pick_swing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 89B48C4F1E0538223A28602BB1CD4649A5726422387DDF92633235EEE57C6B51

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Splinter, an attack that wounds every enemy: a timber split by a blow, and a burst of long sharp splinters flying out in every direction. No blood. One split timber dominates, the two fibres pulling apart into long angular broken shards, sharp pale ends held together in the composition by the direction of impact. Cave ground, no hands required. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 33. handful_of_hooks

- Final file art/cards/handful_of_hooks.png
- Original sources/handful_of_hooks-original.png
- Reference from the order reference/cards/pick_swing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 1FA16B1279A4098A540C0341215EFC3F288994D8542D506A3E838445DB171C1F

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Handful of Hooks, which wounds at random: a handful of small iron hooks flung from an open palm, scattering through the lamplight. No blood. A single open palm below a compact arc of four or five small, separate iron hooks with no rope, all glinting in warm off-frame light. The hooks are the main silhouette. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

**Edit saved as sources/handful_of_hooks-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep a fully painted opaque landscape 4:3 canvas. Keep all essential action inside x=12–88% and y=22–92%. Lower the entire group of five free-flying hooks and open palm slightly so every hook is at or below y=26%, fully inside x=13 to 85% and above y=85%. Keep them separate and readable in the air, tight fan above the one open palm, preserve amber-on-shadow paint. Fill the top quarter with quiet dark cave. No additional hooks or tools.

### 34. hook_and_line

- Final file art/cards/hook_and_line.png
- Original sources/hook_and_line-original.png
- Reference from the order reference/cards/barbed_hook.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 A2430C8DB0B5F161B249B10DB5649D5ADA8B0314A8C2B9EB56684309F7EDE46F

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Hook and Line, a defense that leaves a wound to bleed: a hand holding a coil of line close to the body, while its single iron hook swings out on the line toward the dark. No blood. One iron hook suspended from one visibly connected thin line, swinging away from a hand and held coil. The line has a clear clean arc through dark negative space. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 35. stone_saw

- Final file art/cards/stone_saw.png
- Original sources/stone_saw-original.png
- Reference from the order reference/cards/chisel_strike.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 00DE7D7B713B41D3EC58A6F44014EFBDF6ABD066BCACF88AEB2D0B9B30AAF17C

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Stone Saw, an attack that leaves a deep wound to bleed: a long two-handled steel saw cut deep into a block of rock, with pale wet grit running from the cut. No blood. One complete long handsaw with a straight steel blade and two vertical wooden handles, one on each end, across a cool damp limestone block. Pale wet cut, teeth entering straight in the kerf. Make the horizontal cut central and obvious. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 36. feather_and_wedge

- Final file art/cards/feather_and_wedge.png
- Original sources/feather_and_wedge-original.png
- Reference from the order reference/cards/chisel_strike.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 608108BF679F0957E807A41B198F33C1D5EE894CC3A09675E0526C8AA4983611

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Feather and Wedge, which leaves a wound to bleed and stays in the hand: a row of small iron wedges, each set between two thin iron feathers in a drilled hole along one line in the rock, and a crack starting to run between them. No blood. A low raking view of a straight row of small iron wedges visibly sitting in pairs of narrow feathers in the rock. One jagged hairline splits several holes, with no hammer or diagram. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 37. chip_away

- Final file art/cards/chip_away.png
- Original sources/chip_away-original.png
- Reference from the order reference/cards/heavy_hammer.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 71535C2F26D4DA959749994B1F41DBCD66F0C5F49EFB3BBA8940F80A358CCEC2

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Chip Away, an attack of small quick blows that leaves a wound to bleed: a small hammer tapping again and again at an edge of rock, with a little heap of chips building below it. No blood. One small plain hammer above a notch on a rock edge, one bare hand and a clearly distinct little pile of small chips directly beneath the point of repeated tapping. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 38. unseen_hooks

- Final file art/cards/unseen_hooks.png
- Original sources/unseen_hooks-original.png
- Reference from the order reference/cards/trotline.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 F0FD29AFCB1C9E863BBB7A12883413A1CEFC39D40B0F6519B2B82499B29D4642

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Unseen Hooks, which wound far more in the dark: small iron hooks hanging on short lines from the rock roof in blackness, at head height, seen only by faint cool glints on their points. Hanging, not strung across water like trotline. No blood. Several separate short hanging cords descend vertically from a shadowed cave roof. Three barely visible small iron hooks catch cool pinpoints near the middle; keep each point distinct, no water or cross-rope. For this Dark card, override the warm lighting in the common paragraph: deep blue-black, a faint cool edge or single glint, no warm flame.

**Edit saved as sources/unseen_hooks-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep a fully painted opaque landscape 4:3 canvas. Keep all essential action inside x=12–88% and y=22–92%. Bring the THREE dangling iron hooks into much closer view, enlarging their silhouette and cool tip edges enough to be readable on a 216 pixel thumbnail. Three vertical cords remain individually hanging from the rock ceiling. Keep the hooks between y=40 and 75%, centered in a tight cluster inside the frame opening. Preserve deep blue-black and small cool glints, no warm or extra details. No water. Dark card: override warm light with a cool edge and deep blue-black.

### 39. gaff_hook

- Final file art/cards/gaff_hook.png
- Original sources/gaff_hook-original.png
- Reference from the order reference/cards/barbed_hook.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 F9DEA6F56F3DEC06390E7D105714DC7495CC15BB0A600E2DA461148BD25C9D1D

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Gaff Hook, an attack that leaves a wound to bleed: a long wooden pole ending in a big smooth iron hook, reached far out across dark water to catch. A long pole, not the short haft of barbed hook. No blood. One long pole enters diagonally, with a single smooth iron hook seen in profile just above dark water. The bright curved silhouette and its dark reflection are central. Keep the far-reaching pole in evidence. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

**Edit saved as sources/gaff_hook-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep a fully painted opaque landscape 4:3 canvas. Keep all essential action inside x=12–88% and y=22–92%. Make a close view of the smooth iron gaff hook suspended just above the still dark water and its reflected curve. Enlarge the hooked end in the central right half, still fully inside x=85% and y=88%. The long slim wood pole runs diagonally in from the left edge through one visible bare gripping hand in a canvas sleeve. Crop out the entire head, fedora and rest of person; hands and gear close-up only. Preserve the amber streak on the water.

### 40. open_the_seam

- Final file art/cards/open_the_seam.png
- Original sources/open_the_seam-original.png
- Reference from the order reference/cards/pick_swing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 40B69B4E998262E9E11E4959D54180219E7979DEC28533980B63E2E0B613AF11

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Open the Seam, which leaves a great wound to bleed: a long natural seam in the rock wall cracked wide open, the pick still wedged in its mouth, with sand and water pouring from the crack. No blood. One wide diagonal natural opening in the rock with a single steel pick wedged crosswise in it, and a stream of pale wet grit pouring from the opening. Keep the crack and falling stream as the main shape. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 41. hobnail_boots

- Final file art/cards/hobnail_boots.png
- Original sources/hobnail_boots-original.png
- Reference from the order reference/cards/sure_footing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 D5D51C4581BECCDEE8AF05D9EAD3853070455206FCD92B29925989B3D7D747E3

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Hobnail Boots, Gear that gives footing every turn: a pair of heavy leather boots standing on a rock, one tipped on its side to show a sole studded with rows of iron hobnails. Not worn: sure footing shows boots planted on a ledge. One pair of worn brown leather boots, one upright and the other resting on its side with the dark sole facing the viewer. Several boldly readable rows of metal hobnails, no feet or legs. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 42. polished_mirror

- Final file art/cards/polished_mirror.png
- Original sources/polished_mirror-original.png
- Reference from the order reference/cards/pick_swing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 617D8FA00D82CA0BD5DEB0F5F055A427E5EF285148517BD9CD58749BE721BE55

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Polished Mirror, Gear that guards whenever the light changes: a small round mirror of polished metal in a brass frame, propped on a rock and throwing the lamp's light back as one bright spot. No face in it. A small circular polished-metal mirror on a rock, held by a plain brass rim, and a distinct warm reflected patch on the otherwise dark rock beside it. Keep both the circle and light patch within the safe area, no reflection of a person. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 43. smoked_goggles

- Final file art/cards/smoked_goggles.png
- Original sources/smoked_goggles-original.png
- Reference from the order reference/cards/blind_swing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 92A22FA2FEF24EE0267A84241F3772273D070C1A4F84047AD2C97771571F11C3

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Smoked Goggles, Gear for fighting in the dark: a pair of old goggles with round smoked-glass lenses and leather rims, laid on a rock in deep darkness, one lens catching a faint cool glint. Two dark round smoked-glass lenses and a faint outline of one aged leather strap on rock. One restrained cool reflection on one lens, nothing warm. Readable silhouette in deep shadow. For this Dark card, override the warm lighting in the common paragraph: deep blue-black, a faint cool edge or single glint, no warm flame.

### 44. ear_trumpet

- Final file art/cards/ear_trumpet.png
- Original sources/ear_trumpet-original.png
- Reference from the order reference/cards/pick_swing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 8676811759EDBBBB7FE74BDDCA0F5AB0292747F84368DD0B3774A89AD858A5A7

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Ear Trumpet, Gear for hearing what the dim hides: a dented brass ear trumpet held to the ear by one hand, its wide bell turned toward the dark beyond the lamp's reach. One big dented brass horn seen from the side, widening toward the cave opposite the caver's ear. One hand holds it just to the ear, which is the only small visible part of the head. No bowl or lantern. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 45. rock_sack

- Final file art/cards/rock_sack.png
- Original sources/rock_sack-original.png
- Reference from the order reference/cards/pick_swing.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 E9F37BE2F1556AB766A9E1AA7A53AAF5ABA2C05E27ECD759C93F501B2B1A5C45

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Rock Sack, Gear that hands you a rock to throw each turn: a canvas sack slung at the hip, its mouth open on fist-sized throwing stones, and a hand reaching in for one. A coarse bag hanging by a canvas strap at a cropped hip, turned so its open mouth clearly shows a few rounded stones and one bare hand reaching toward them. No loose pile outside the bag. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 46. padded_harness

- Final file art/cards/padded_harness.png
- Original sources/padded_harness-original.png
- Reference from the order reference/cards/belay_rig.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 E3C5B73C8F8C21EF45AD8EB28E6D560531C0AA704DEE0CB617678665098F2507

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Padded Harness, Gear that guards you when you're hurt: a thick padded harness of quilted canvas and leather, its shoulders scuffed and gouged by rock, laid out on a rock. Lay out one thick, quilted canvas harness with broad padded shoulders and a few soft leather straps. A simple inverted U silhouette opposed to the rock, wear showing where the shoulder pads scrape. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 47. leather_apron

- Final file art/cards/leather_apron.png
- Original sources/leather_apron-original.png
- Reference from the order reference/cards/brace.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 6592DCDFD1897E04DAAA2C1D001557A94483EA835F022BA3A3036118CD13FCC3

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Leather Apron, Gear that guards a little with every card played: a heavy, scarred leather work apron hung from an iron peg in the rock, its pockets full of tools. Hang one long brown leather apron, visible neck loop over a peg, with a broad scarred body and one pocket with a few period iron tools. Place the neck loop and pocket comfortably inside safe area. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

**Edit saved as sources/leather_apron-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep a fully painted opaque landscape 4:3 canvas. Keep all essential action inside x=12–88% and y=22–92%. Reframe about 25% smaller and shift the apron down just enough that the entire iron peg and neck loop sit below 24% and above 44% from the top. Keep the pocket and leather hem above 91% and the whole apron centered. Preserve the few useful worn hand tools, scarred leather and ochre light. Quiet rock in the top quarter.

### 48. tin_whistle

- Final file art/cards/tin_whistle.png
- Original sources/tin_whistle-original.png
- Reference from the order reference/cards/light_the_way.png
- Export 8-bit RGB PNG. Source 1448x1086; crop x=0, y=0, w=1448, h=1086; destination x=0.000, y=0.000, w=1024.000, h=768.000.
- Pixel check passed. 1024x768; clear=0; opaque=786432; edge-alpha=0; opaque bottom pixels=1024; transparent corners=False.
- Final SHA-256 04DF42B3513171ADFA525B24D5D70D6DA80FEA188B6AFDBC454BB3025BB28CAD

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Landscape 4:3 close-up production illustration, fully painted and opaque to every edge. The supplied approved Wickdown painting is a style and materials reference; make a distinct NEW illustration. Circa-1920 canvas sleeves and bare hands where people appear. Keep all essential shapes within the middle x=12%-88%, y=22%-92% of the canvas. Compose the centre of interest near x=50%, y=57% with enough headroom above flames, tools and hands for the card overlays. No borders, guide, text, number, badge or visible UI. Tin Whistle, Gear that unsettles every enemy each turn: a small tin whistle on a leather cord, held to the lips under the cap's shadowed brim, while pale shapes shrink back into the dark beyond it. A plain thin tin whistle at shadowed lips, its leather cord curving down. Minimal cropped mouth and chin of the caver, pale shapes in very distant shadow so the whistle stays the only focal point. Keep amber light and broad blue-black shadows; do not add a visible lamp unless the subject calls for one.

### 49. dust_beetle

- Final file art/creatures/dust_beetle.png
- Original sources/dust_beetle-original.png
- Reference from the order reference/creatures/pale_crawler.png
- Export 8-bit RGBA PNG. Source 1254x1254; crop x=34, y=737, w=1162, h=495; destination x=16.000, y=601.418, w=992.000, h=422.582.
- Pixel check passed. 1024x1024; clear=763432; opaque=278432; edge-alpha=6712; opaque bottom pixels=2; transparent corners=True.
- Final SHA-256 96744EC2EE84951DD2DFF4087419B37EA318DA00F334347FC67944BD07FCC089

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Square 1:1 portrait of the entire isolated side-facing sprite on genuine transparent background. Head faces LEFT. Warm oil lamplight from LEFT. No ground, floor, rock prop, background, shadows on ground, text or matte. Lowest opaque feet or body lie along a single horizontal base, complete silhouette with small clear margin around it. Transparent through the spaces between limbs. The supplied approved subject is for brushwork and scale comparison only; paint the NEW creature below. A Dust Beetle, from the dry upper caves: a pale, eyeless cave beetle with a domed shell dulled by dust, short spiny legs and small pincer jaws open to nip. It can curl up tight under its shell to guard. Small: they come in threes, so it's among the smallest creatures, and wide rather than tall. An intact dust-matte ivory dome, short spiny feet low and forward pincers pointing LEFT. A low compact beetle silhouette, clean ground contact on several feet.

### 50. silt_crab

- Final file art/creatures/silt_crab.png
- Original sources/silt_crab-original.png
- Reference from the order reference/creatures/cave_spider.png
- Export 8-bit RGBA PNG. Source 1536x1024; crop x=34, y=145, w=1455, h=782; destination x=16.000, y=490.843, w=992.000, h=533.157.
- Pixel check passed. 1024x1024; clear=763820; opaque=276192; edge-alpha=8564; opaque bottom pixels=50; transparent corners=True.
- Final SHA-256 9070B5D665A5A7512C2B9F2EFC8D7E6739A59167788D413A44B69B63F12D8616

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Square 1:1 portrait of the entire isolated side-facing sprite on genuine transparent background. Head faces LEFT. Warm oil lamplight from LEFT. No ground, floor, rock prop, background, shadows on ground, text or matte. Lowest opaque feet or body lie along a single horizontal base, complete silhouette with small clear margin around it. Transparent through the spaces between limbs. The supplied approved subject is for brushwork and scale comparison only; paint the NEW creature below. A Silt Crab, from the flooded middle: a pale, eyeless cave crab with a broad shell crusted in silt, one claw far bigger than the other and raised to snap, and wet silt clinging to its legs, as if it has just dug itself out. Medium, wide rather than tall. Strong unequal claws, giant nearer claw raised toward LEFT. Broad squat pale silt-crusted body over short articulated legs, several fully opaque foot contacts low. No puddle or floating dirt.

### 51. pale_leech

- Final file art/creatures/pale_leech.png
- Original sources/pale_leech-original.png
- Reference from the order reference/creatures/tunnel_worm.png
- Export 8-bit RGBA PNG. Source 1983x793; crop x=46, y=309, w=1892, h=310; destination x=16.000, y=861.463, w=992.000, h=162.537.
- Pixel check passed. 1024x1024; clear=940069; opaque=105092; edge-alpha=3415; opaque bottom pixels=115; transparent corners=True.
- Final SHA-256 18776D7F211FBCE6AFCC66A1C4ACB4526F4E9FAE4819A54B9C270C332640798D

**First attempt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Square 1:1 portrait of the entire isolated side-facing sprite on genuine transparent background. Head faces LEFT. Warm oil lamplight from LEFT. No ground, floor, rock prop, background, shadows on ground, text or matte. Lowest opaque feet or body lie along a single horizontal base, complete silhouette with small clear margin around it. Transparent through the spaces between limbs. The supplied approved subject is for brushwork and scale comparison only; paint the NEW creature below. A Pale Leech, from the flooded middle: a long, flat leech, thin as a ribbon, pale as wax and a little translucent. Its tail lies in a loose coil on the ground, and its front rises in a swaying curve toward the caver, its round sucker mouth open to latch on and drink. Medium, long and low. Clearly flat ribbon-like body, unobscured coil grounded along bottom and waxy sucker carried toward LEFT. Mouth simple and circular rather than fanged, slight translucence painted in the waxy colors of an opaque silhouette.

Image tool rejected the output as moderation category 'other' and returned no image.
Request ID f5b4865e-09bc-4cb9-9bf2-c1e764aee04d

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Paint a single pale cave leech as a non-graphic natural-history game sprite. An ivory, ribbon-flat freshwater invertebrate with waxy painterly shading, lying in one loose sideways coil; its narrow front rises in a graceful S toward the left. Show a small plain circular sucker at the tip, like a smooth cup. No teeth, prey, feeding, injury or people. The attached approved creature is for brushwork only. Broad warm amber oil lamplight comes from the LEFT. Whole animal on a truly transparent background, square 1:1 canvas, no rock or ground, no cast shadow, no labels, no atmospheric effects. Keep the complete silhouette clean, with its lowest opaque length of coiled tail poised to rest on the bottom edge and no cropped anatomy.

**Edit saved as sources/pale_leech-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep an isolated figure on a genuinely transparent square canvas. Give the pale cave leech a true long and low ribbon silhouette, so it cannot read as a snake or an eel. Keep its small round smooth left-facing sucker, ivory waxy shading and one loose grounded coil. Recompose as one flat narrow strip of animal spreading nearly horizontally, head and S-rise only a little higher than the low coil, anatomy almost three times as wide as high. Whole sprite LEFT-facing, isolated with genuine alpha transparency, no ground, no halo and no detached specks. Warm light from left, compact horizontal base.

**Edit saved as sources/pale_leech-edited-2.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep an isolated figure on a genuinely transparent square canvas. Remove the gray veil completely. Make one intact isolated pale cave invertebrate with crisp genuine alpha transparency all around and through the loop in its tail. Revise the silhouette to occupy a proportion of about 2.5 times wider than it is high. Keep most of the flattened ribbon body lying in a slightly open horizontal loop to the right, with the front gently rising into a small, low S on the left and a smooth circular sucker facing left. The body is fully opaque ivory paint with lamplight shading. Keep a long flat opaque tail contact along the ground boundary WITHOUT depicting any ground. No particles, smoke, background color, white or gray matte, translucency outside its edges or shadow patch. Empty alpha around entire sprite. Canvas may be square with wide transparent margins above.

### 52. stone_eater

- Final file art/creatures/stone_eater.png
- Original sources/stone_eater-original.png
- Reference from the order reference/creatures/rock_mimic.png
- Export 8-bit RGBA PNG. Source 1254x1254; crop x=4, y=382, w=1245, h=831; destination x=16.000, y=361.870, w=992.000, h=662.130.
- Pixel check passed. 1024x1024; clear=524028; opaque=519527; edge-alpha=5021; opaque bottom pixels=67; transparent corners=True.
- Final SHA-256 86A95374C7174C940C9DAEEA6D701837EA7DEEBC1ADC79B143F84E98AE0642F4

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Square 1:1 portrait of the entire isolated side-facing sprite on genuine transparent background. Head faces LEFT. Warm oil lamplight from LEFT. No ground, floor, rock prop, background, shadows on ground, text or matte. Lowest opaque feet or body lie along a single horizontal base, complete silhouette with small clear margin around it. Transparent through the spaces between limbs. The supplied approved subject is for brushwork and scale comparison only; paint the NEW creature below. The Stone Eater, from the deep: a squat, heavy, eyeless creature like a giant pale cave toad, its skin crusted with grit. Its wide mouth is lined with flat grinding plates, gravel spills from its jaw, and its belly bulges with swallowed stones. Large, broad and low. Very squat toad profile with heavy pale belly and wide flat jaw pointed LEFT. Thick flat grinding plates and a little gravel at the lip, short sturdy legs visibly supporting its weight. No ground or detached debris.

### 53. pale_listener

- Final file art/creatures/pale_listener.png
- Original sources/pale_listener-original.png
- Reference from the order reference/creatures/wick_moth.png
- Export 8-bit RGBA PNG. Source 1254x1254; crop x=28, y=59, w=1211, h=1116; destination x=16.000, y=109.820, w=992.000, h=914.180.
- Pixel check passed. 1024x1024; clear=741849; opaque=291301; edge-alpha=15426; opaque bottom pixels=3; transparent corners=True.
- Final SHA-256 2A9DED2154C3EFBB359911C7E11FF30FD0160517BA2F669446046E242364AF2D

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Square 1:1 portrait of the entire isolated side-facing sprite on genuine transparent background. Head faces LEFT. Warm oil lamplight from LEFT. No ground, floor, rock prop, background, shadows on ground, text or matte. Lowest opaque feet or body lie along a single horizontal base, complete silhouette with small clear margin around it. Transparent through the spaces between limbs. The supplied approved subject is for brushwork and scale comparison only; paint the NEW creature below. The Pale Listener, from the deep: a gaunt, eyeless cave creature on long thin legs, with huge thin ears like a bat's, both turned toward the caver, for it hears every move the caver makes. Its mouth is open in a shriek, and a long thin tail is raised behind it to lash. Medium. Four clearly animal legs, upright batlike paper-thin ears angled LEFT, very long tail lifted in a separate clean curve to the right, open dark mouth with no eyes. Lean and eerie, with warm left lamplight on pale bones and skin, no injury.

### 54. cave_shade

- Final file art/creatures/cave_shade.png
- Original sources/cave_shade-original.png
- Reference from the order reference/creatures/lamp_thief.png
- Export 8-bit RGBA PNG. Source 1774x887; crop x=82, y=153, w=1634, h=655; destination x=16.000, y=626.350, w=992.000, h=397.650.
- Pixel check passed. 1024x1024; clear=839414; opaque=202161; edge-alpha=7001; opaque bottom pixels=1; transparent corners=True.
- Final SHA-256 CC3AE774E6E9CCF842BAB812600ACD64178E5ABECF1CDEB55C56A3A526CF11B2

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Square 1:1 portrait of the entire isolated side-facing sprite on genuine transparent background. Head faces LEFT. Warm oil lamplight from LEFT. No ground, floor, rock prop, background, shadows on ground, text or matte. Lowest opaque feet or body lie along a single horizontal base, complete silhouette with small clear margin around it. Transparent through the spaces between limbs. The supplied approved subject is for brushwork and scale comparison only; paint the NEW creature below. The Cave Shade, from the deep: a lean, low, eyeless hunter whose dark hide is almost the color of the cave, so that only its pale claws, its teeth and the lamplight along its back stand out. It grows stronger as the light fails. An animal that hides in the dark, not smoke or a ghost like the Unlit. Its hide is dark, but its outline is solid, so it cuts out cleanly. Medium, long and low. A solid four-legged animal in a low stalking profile headed LEFT. Maximum clarity of feet, dark leathery skin and back silhouette against true transparency. Faint warm rim falling from left over the ridge of the back, pale claws and teeth. No wisps, glow, vapour or shadow outside the silhouette.

### 55. moth_queen

- Final file art/creatures/moth_queen.png
- Original sources/moth_queen-original.png
- Reference from the order reference/creatures/wick_moth.png
- Export 8-bit RGBA PNG. Source 1254x1254; crop x=11, y=116, w=1233, h=1042; destination x=16.000, y=185.668, w=992.000, h=838.333.
- Pixel check passed. 1024x1024; clear=454273; opaque=583899; edge-alpha=10404; opaque bottom pixels=1; transparent corners=True.
- Final SHA-256 BE5B52D65B4DDE8261D052BF233E8B0C92281262F2066AD74A0941F1EFCACDF6

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Square 1:1 portrait of the entire isolated side-facing sprite on genuine transparent background. Head faces LEFT. Warm oil lamplight from LEFT. No ground, floor, rock prop, background, shadows on ground, text or matte. Lowest opaque feet or body lie along a single horizontal base, complete silhouette with small clear margin around it. Transparent through the spaces between limbs. The supplied approved subject is for brushwork and scale comparison only; paint the NEW creature below. The Moth Queen, the Wick Moths' mother, a hard fight in the upper caves: a huge, heavy moth far bigger than the Wick Moth in wick moth, with the same pale, softly patterned wings. She rests on a rock with her broad wings raised and spread, with feathery antennae, a thick furred body and a faint haze of pale dust shaken from her wings. Large and wide. Same pale dusty body and soft wing pattern as the reference Wick Moth, but massive, furry and very broad. Three-quarter side silhouette head clearly LEFT, broad raised wings held in readable separation, grounded feet as if resting on rock. Include no rock in the cutout, just the perched pose. Suggest dusty wings with pigment inside the clean silhouette, with no detached haze flecks.

**Edit saved as sources/moth_queen-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep an isolated figure on a genuinely transparent square canvas. Retain the pale patterned wings, raised side-on pose, thick furry body and feathery antennae. Reframe so both wing pairs and every tip are COMPLETE with at least 8% visibly transparent clearance around the top and both sides. Lay the raised wings splayed slightly outward so the overall silhouette is wide. Keep the Queen's head looking LEFT and the heavy body perched with feet at the same bottom level. No separate rock, ground, cast shadow or floating dust. Show the dusty effect in pigment on her wings. True transparent alpha.

### 56. pale_twin

- Final file art/creatures/pale_twin.png
- Original sources/pale_twin-original.png
- Reference from the order reference/creatures/lamp_thief.png
- Export 8-bit RGBA PNG. Source 1254x1254; crop x=227, y=27, w=583, h=1197; destination x=266.526, y=16.000, w=490.947, h=1008.000.
- Pixel check passed. 1024x1024; clear=890780; opaque=148502; edge-alpha=9294; opaque bottom pixels=143; transparent corners=True.
- Final SHA-256 674775858C8314429707047F7B59B70EA2671324A224BEFFE744BD9B5262B663

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Square 1:1 portrait of the entire isolated side-facing sprite on genuine transparent background. Head faces LEFT. Warm oil lamplight from LEFT. No ground, floor, rock prop, background, shadows on ground, text or matte. Lowest opaque feet or body lie along a single horizontal base, complete silhouette with small clear margin around it. Transparent through the spaces between limbs. The supplied approved subject is for brushwork and scale comparison only; paint the NEW creature below. A Pale Twin, one of a pair met as a hard fight in the deep: a tall, thin, eyeless creature, pale as a cave fish, standing on long hind legs with its very long forelimbs reaching toward the caver, unnaturally still. The game shows both of a pair with this one painting, so it should look like one of two. When its twin falls, it wails. Still an animal, a cave creature made strange, not a person. Medium, tall and thin. One complete nonhuman cave animal, no clothes or tools. Tall thin silhouette oriented LEFT on two long bent hind legs, elongated forelimbs distinct and reaching left, clean planted foot. Empty opaque skin where eyes would be; pale cave-fish coloration. One creature only, the game duplicates it.

**Edit saved as sources/pale_twin-edited.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep an isolated figure on a genuinely transparent square canvas. Repose this animal so it is visibly TALL, unusually STILL and slim rather than crouched. Stand it up on thin planted digitigrade hind legs with a tall upright narrow ribcage and a thin straight neck, angled to face LEFT. Raise both very long narrow forelimbs into a restrained forward reach at chest height, with distinct arms and relaxed hooked fingers. Keep the eyeless ivory cave-fish skin and animal head and have no visible accessories. Make the silhouette taller than it is wide with plenty of clearance around the hands, head and complete feet. Transparent square canvas, amber left lamplight; no ground, halo or loose fragments.

**Edit saved as sources/pale_twin-edited-2.png**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Edit the supplied painting for Wickdown with the following targeted correction. Retain the approved palette and visible brushwork. Keep an isolated figure on a genuinely transparent square canvas. Preserve the distinct tall thin, LEFT-facing, erect animal stance and forward-reaching forelimbs. Correct the two feet: make both feet planted with SOLID broad completely opaque bottoms on the very same horizontal plane. Give the feet flattish soles along the common floor level, with their toes slightly forward. Do not paint floor, shadows, glow or fog. Keep whole head, forelimbs and feet away from source canvas edges, with real transparent alpha all around the isolated creature. Warm left lamplight, eyeless pale animal, no clothes or gear. Retain the artist's hard silhouette and painterly shading.

### 57. last_lamplighter

- Final file art/creatures/last_lamplighter.png
- Original sources/last_lamplighter-original.png
- Reference from the order reference/creatures/lost_prospector.png
- Export 8-bit RGBA PNG. Source 1254x1254; crop x=267, y=0, w=716, h=1242; destination x=221.449, y=16.000, w=581.101, h=1008.000.
- Pixel check passed. 1024x1024; clear=795939; opaque=237335; edge-alpha=15302; opaque bottom pixels=25; transparent corners=True.
- Final SHA-256 D7461AD949959A0FF1F687AFB4C708C71B98A9DC7A708EC1F5E0B8EF0D1E345B

**Exact first successful prompt**

Use case: stylized-concept. One production painting for Wickdown, an eerie but non-gory cave-exploration card game circa 1920. Cohesive old exploration-book gouache and oil illustration: broad visible dry-brush strokes, simple strong silhouette, restrained warm ochre/amber/brass highlights and deep desaturated blue-black shadows, ivory limestone tones. Painted rather than photographic, not a render. Full bright warm oil lamplight modeling the subject, shadows still readable at thumbnail scale. No words, letters, numerals, signature, watermark, border, frame, UI, cartoon, anime, chibi, pixel art, modern materials, neon, sparkles, magical effects, fantasy armor, gore or blood. Square 1:1 portrait of the entire isolated side-facing sprite on genuine transparent background. Head faces LEFT. Warm oil lamplight from LEFT. No ground, floor, rock prop, background, shadows on ground, text or matte. Lowest opaque feet or body lie along a single horizontal base, complete silhouette with small clear margin around it. Transparent through the spaces between limbs. The supplied approved subject is for brushwork and scale comparison only; paint the NEW creature below. The Last Lamplighter, a boss at the bottom of the cave: the first expedition's lamp keeper, changed by the deep into something tall and gaunt, far taller than the human-sized Lost Prospector in lost prospector. It wears the rotted remains of a canvas coat and holds up a long iron pole with a great brass lantern blazing at its top, and it keeps that light high and grows stronger in it. Its face is lost in the lantern's glare. Eerie, with no wounds and no gore. Its lantern is the one light in this order besides the caver's lamp: a real oil flame, warm and never magic, lighting the figure from above as the caver's lamp lights it from the left. Very large: a boss, as large as unlit, and tall rather than wide. Full-length tall gaunt left-facing ex-expedition figure in a worn canvas coat with intact skin, both feet fully visible, carrying a single long slim iron pole with a clearly suspended brass oil lantern at the top, raised high. Cap and face disappear in the lantern glare. One warm highlight from lantern above and one warm key from the left, no painted glow outside the cutout, no ground. The whole silhouette including lantern top and feet must fit with margin.

## Verification

All 48 RGB cards and 9 RGBA creatures passed.
Verified 57 first outputs, 19 edits and 49 order hashes.
Final revisions selected for 13 cards and 3 creatures.

