# FrameRevival shot procedure

Use [the editorial contract](specs/editorial.md) and the active picture
specification. This is an adaptation of the owner's
[parts and whole review cycle](https://github.com/potapenko/imagegen-ui-redesign)
to animation. The approved source, the baseline render and the actual
moving revision are the evidence. Work locally. Keep reference pixels
and exports outside Git.

## 1. Take the assignment

Read the shot, the adjoining action and the owner of each boundary.
Reserve an exclusive output folder. The first frame belongs to the unit.
The exclusive end belongs to the next unit. Observe adjacent frames
without redrawing or delivering them twice. Use the global frame clock.
Work only in the assigned source directory and temporary workspace.
Coordinate a shared change before editing an engine file or a neighbour.

## 2. Describe the action before drawing

Use [the story contract](specs/story.md) and run `engine/workflow.py story`
with the assigned ID. For each beat write what happens on screen, what is
audible, a possible explanation and the detail that carries the idea.
Check the setup and the response. A musical quote or authorial intent
needs evidence. Keep unconfirmed readings as questions. The assembler
owns the score and the list of required performers.

Read the scene at speed. Then examine source drawings around every
anticipation, extreme and recovery. Inventory the set, light direction,
principal and secondary actors, mood, gaze, contacts and camera.
For each action name what would be lost by simplifying the silhouette.
Count separate dark and light runs across narrow limbs. Record the
locations of negative spaces and both edges of important overlaps.
Do not infer a surface from the colour or connectedness of an outline.

## 3. Build the first pass

Draw an independent set and preserve each actor's identity. Use global
time to evaluate position, bend, scale, expression and secondary motion.
Lock planted points to their support until release. Use separate shape
controls for foreshortening, an open mouth and the outline exposed by
a departing layer. Shade inside a surface. Keep crisp contacts and the
original gaps. Confirm the scene can be evaluated at an arbitrary frame.

## 4. Repeat until the shot reads correctly

1. **Parts.** Compare matched crops of the supplied source, the earlier
   version and the new one. Include both edges of any gap. Record the
   measured or visual difference, its effect and its owner in the code.
   Inspect the first and final frames of each section, a registered
   50/50 overlay, differences in both directions and each subject sheet.
   Recheck the poses wherever they recur.
2. **Whole frame.** At the same time inspect the complete view. Check
   composition, relationships, silhouettes, contrast and lighting. Look
   for issues beyond the initial report. Include the other performer.
3. **Motion.** Review the moving take at speed. Step through the lead-in,
   event and follow-through. Check occlusion order, the path of the feet,
   the response at the edge of the frame and what remains still.
4. **Repair.** Fix the shape, depth, material or channel that caused the
   issue. Re-render. Inspect fresh crops, their neighbours, the whole
   view and the motion again. Continue while material findings remain.
   Test the failed earlier take and make sure the new rule catches it.
   Check both sides of each material seam. Document uncertain readings.
5. **Prove it.** Supply original, prior pass and candidate in sync. Use
   the encoded candidate for the last pass. Check it at the delivery
   size and at viewing size. Verify the clock, all decoded frames and
   the declared boundary states. Keep the final comparisons available.
   Write a fresh observation of each beat, including what changes,
   who notices and what deliberately stays still.

### Gradients, lettering and motion

Decide what changes in space and what changes in time. A flash can start
in one exposure while the sky inside it stays smooth. Preserve intentional
ink boundaries, shadow edges, texture, stops and cuts. Check each layer
against the source before treating a discontinuity as a defect.

**Find the first bad stage.** Use the same framing and presentation time
for the unlit drawing, isolated material or set, lit uncompressed render,
decoded delivery file and resized screening. Check both a quiet area and
the edge of the light. Compare adjacent slots, changing scale, extrema,
holds, returns and encoder restarts. Inspect the actual assembly again
after scaling or encoding. A clean still cannot clear a moving sequence.

| Symptom | What to inspect and repair |
| --- | --- |
| Stripes along a curved lid | Many faint strokes can round opacity repeatedly. Evaluate the falloff from the local contour in floating point and apply one mask. Preserve the outline, pupil and reflection. |
| Broad diagonal steps on a dark actor, rings in a glow or stripes in the sky | A shallow ramp may span very few integer colour levels. Accumulate light before rounding. Check the joins between stops. If necessary distribute rounding error within that material before quantization. |
| Smooth render, bands or flicker on playback | Isolate colour conversion, range, chroma subsampling, inter-frame compression and display scaling. Inspect successive frames on each side of a flash and a block boundary. Verify the delivery format. |
| Letters close up, shimmer or dim early | Check individual strokes, enclosed spaces, overlapping lines and isolated background. Track brightness and visible area through the last held slot and the first fading slot independently for each layer. |
| A gesture hesitates or a planted point slides | Track a contact and a free tip relative to their support. Account for camera scale and rotation. Compare signed displacement per elapsed presentation time. Check a repeated position followed by a jump, a reversal or easing at every anchor against the source. Fix the attachment, timing or tangent. Restart the comparison at a cut. |

**Measure the field.** Stay inside the same material, clear of marks and
rim light. Average samples along an equal-tone line and measure channel
changes across it. Rotate the strip for a diagonal and follow the radius
for a curved field. Check luma and colour, the overall slope and local
grain separately. A flat fill can score well on a step test. Keep the
intended contrast and direction. Inspect the darkest areas at normal size.

**Keep the drawing clean.** If using dither, use the smallest spatial
variation that survives the actual encode. Balance rounding errors locally.
Keep the pattern repeatable at the same position and independent of time.
Test for visible grain, tiling and crawl as the camera moves. Protect
true black, gaps, ink and small highlights. Avoid global noise, blur and
temporal smoothing. Compare a cold start with continuous playback.

**Keep a failing example.** The following numbers belong to The Skeleton
Dance at 60 fps. Choose landmarks, tolerances and times for each new shot.

- On the card, check the openings of the two different musical S forms
  against the staff behind them. After the card faded the name held through
  925 and first dropped at 926. Check its remaining strokes through 935.
- Smoothing the sky on 1121 still left bands on other flashes after
  encoding. The opening used fixed dither at scales of one, two and four
  delivery pixels before drawing the ink. Its test measures the largest
  four-pixel change in the averaged profile and checks grain separately.
- Replacing overlapping washes on the owl's irises at 1144 and 1164
  removed horizontal stripes. The diagonal steps on the forehead and
  chest during the pullback have a different cause. Test both fields
  independently of the lids and each other.

Run the local test on the failed and repaired prints alongside prior checks.
Report the worst slot, visible effect, correction, recheck and any remaining
uncertainty. A package verifier may omit a shot's separate checks.

### Follow a material through the edit

A fixed background can pass the join test while every performer changes
colour. Run [the lighting check](../tests/shading.py) on the verified
silent assembly. Set `SCREEN` to the directory with `review.mp4` and
`joins.json`, `SOURCE` to the supplied film and `P` to the Python
interpreter used for projection.

```sh
timeout 1550 "$P" -B tests/shading.py --wait 900 --source "$SOURCE" \
  --assembly "$SCREEN"
```

The test checks the recorded movie hash and time base. It follows the
19 continuations across the 30 assignments and their internal shot
changes. It excludes cuts. For a closer look, repeat the command with
`--at 11496 --box 150 113 331 152`. The box uses the 488 by 360 camera
and excludes its right and bottom edges. The default grid has four
rows and four columns.

For each transition read three pictures before it and three after it.
Keep all six presentation times when trimming a clip. Repeating the
first picture to fill a timestamp gap can conceal the fault. Check each
position against an individual seek if a moving interval looks frozen.

The test samples three times the camera resolution. It compares the
interior of a colour range where it covers the same position in both
neighbouring frames. The warm range includes ivory and moonlight.
The two other ranges cover cool surfaces and deep shadow. A colour
range cannot identify a character. The last five pairs on each line
show the signed median change in Rec. 709 luma and in red minus blue.
The central pair spans the handoff. Check changes on either side too.

For this palette the test asks for inspection when the luma changes by
at least eight levels or the red minus blue difference changes by at
least ten. It omits intersections smaller than 32 camera pixels. A field
without enough common samples has no reading. If none of the three
fields can be read anywhere in the selection, inspect it manually.
Exit 3 signals a question, exit 1 covers a failed input check, and an
empty list of questions grants no approval.

On the third screening the moving highlights in the owl's eyes at 1281
and the approaching elbows at 6301 cross fixed cells as the camera
scale changes. Follow each part to check the illumination on its own
surface. At 11496 the branches remain still, yet the inner light on
the ribs changes abruptly. The right skull becomes warmer as the centre
of the group grows paler. Inspect each chest, forehead, jaw and thin end
separately on both sides of the join. Compare the source, unlit shapes,
uncompressed colour, native print and viewing copy. Confirm that the
earlier error still triggers the same test, then check the next hold
and release to rule out moving a flash a few frames later. Calibrate
the ranges and scales afresh for another film.

### Recheck the actual projection

A drawing can pass its own checks and lose a detail during colouring,
depth projection or encoding. Use [the camera replay](../tests/recheck.py)
on each changed print. Set `HISTORY` to the selected collection of
window histories, `PRINTS` to the colour or depth print collection,
`SOURCE` to the same supplied film and `P` to the project's Python
executable. Keep the signed history intact.

```sh
ID=w18
timeout 1550 "$P" -B tests/recheck.py "$ID" --wait 900 --source "$SOURCE" \
  --series "$HISTORY/$ID" --print "$PRINTS/$ID"
```

The replay uses the original exposure clock, every scheduled control
and the recorded returns. It reads the matching private reference packet.
Exit 1 covers a failed measurement or invalid input. Exit 3 marks
edge positions awaiting inspection even if all scheduled measurements
passed. Exit 0 means neither check raised a question. It grants no
approval. Inspect the subject and what shows through or behind it.
In the ring at 11071 and 11114, a bright
stone behind the head contributed to the measured outline. Compare
the stroke, the lit surface and the empty set separately. Never move
the head to compensate for a change in the stone.

The edge list identifies intermediate frames where a straight bright end
may have come away from the screen boundary. Positions run from the left
on horizontal sides and from the top on vertical sides. All distances
use the source grid. Inspect the neighbouring anchors too. A shape clipped
by the camera on one drawing must stay clipped at the screen edge while
the body moves through it. Compare the four heads on the leap at 10865
and 10867. A real release, a rounded end or another passing object can
also raise a question. Dark strokes and a movement at a splice still
require direct inspection. Check the actual joined film across the seam.

Run the same command on the earlier fault and the correction. Record
the observed difference and any remaining uncertainty in the private
review. This diagnostic cannot sign a take or validate the edition
against the current projection code. Keep the edition and motion checks.

### Trace a thin line through a crossing

Use [the stroke review](../tests/strokes.py) to find a bright stroke
that disappears or a dark space that fills in. Start with a small region
around one moving subject. Keep the same rectangle on both versions.
Use absolute frame numbers and the original camera grid. The stop frame,
right edge and lower edge are exclusive. Set `PACKETS` to the directory
with the supplied window packets and `CHECK` to a fresh private directory
outside the project. The tool acquires the film queue.

```sh
timeout 1550 "$P" -B tests/strokes.py w29 --source "$SOURCE" --wait 900 \
  --packet "$PACKETS/w29-run-home" --print "$PRINTS/w29" \
  --frames 18804 18816 --box 60 290 451 348 --sheet "$CHECK/gallop.png"
```

Read the photograph, the projected frame and the registered half overlay.
The last panel marks missing light in orange and filled ink in cyan.
The camera looks for contrast on *both* sides in four directions, allowing
one camera pixel for antialiasing. Check the two toes on 18809 near
(271, 315) and the upper edge of the sole on 18811 near (109, 322).
Follow each stroke through all returns. A break behind a nearer toe
belongs to the drawing. Extending the far shin over it would lose depth.

Run the second command separately. An intact pair of key drawings can
still produce a broken joint when the wrong leg owns half of a contour.

```sh
timeout 1550 "$P" -B tests/strokes.py w18 --source "$SOURCE" --wait 900 \
  --packet "$PACKETS/w18-the-ring" --print "$PRINTS/w18" --motion \
  --frames 10949 10953 --box 87 215 272 263 --sheet "$CHECK/ring.png"
```

Motion mode shows three actual frames of the print. They are the preceding
anchor, an intermediate and the following anchor. Orange marks light
present at both ends and absent in the middle. Cyan marks space between
two dark endpoints briefly filled by light. The earlier print joined
two knees on 10949 and separated the front thigh on 10950. Inspect each
side of the next crossing and the reverse turn too. A real moving limb
can pass through an otherwise empty area. The map cannot assign anatomy.
The test never compares across a cut or infers a missing neighbour at a
window boundary. Check those contacts on the assembled picture.

Exit 3 asks for a reading. Exit 1 indicates an invalid input or a failed
check. Exit 0 means no candidates in this particular pass. A sheet is
written only for candidates, up to four regions per class. Use `--limit 0`
for the full text list. The limit does not change the counts or exit
status. The camera thresholds here suit ivory on a dark field. Use the
original material and separate local controls to resolve each question.
Never repair from the map alone.

## 5. Hand off

Use the [technical workflow](../engine/readme.md). The local check verifies
that the files, revisions, observations, timings and boundaries agree.
It cannot look at the animation on the contributor's behalf. Never mark
a finding resolved just because a score rose. Keep the work open and
record the exact remaining discrepancy when it cannot be resolved.
State who actually performed the visual review. Never claim an independent
or owner sign-off without one.

The person assembling the film checks each package again against current
sources, reviews the two frames on each side of each splice and plays the
whole transition. A continuing action must agree in camera, actor identity,
contacts, movement and light on both sides. Do not interpolate across a cut.
Any material change reopens the affected units and their joins.
