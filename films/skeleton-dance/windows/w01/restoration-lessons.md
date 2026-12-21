# Restoring lettering, light and motion

Start by describing what the audience should see change and what should
stay still. In this opening, the credits fade while the name remains
legible. Later the entire sky flashes. The flash has a sharp onset in
time. The light within each field varies smoothly across the picture.
Those are two different properties to protect.

## Before drawing

1. Read the supplied print in sequence with its sound. Use neighbouring
   exposures to distinguish drawing, occlusion, optical fade and damage.
   Record any uncertain reading. Keep an intentional break even if it
   lasts a single exposure.
2. Mark the start and exclusive end of each hold, change, cut and
   continuing action on the presentation clock. Identify which layers
   move together. Record the supporting surface for each contact.
3. Select one quiet view, the extremes, the first and last visible
   samples, and the return. Mark the narrowest openings and a blank
   region of the background. Keep the camera registration fixed.

## What to look for in the print

| Symptom | Check | Repair to try |
| --- | --- | --- |
| A word looks right from afar but loses a stroke or opening | Count separate marks and enclosed spaces at delivery size. Check the spaces against the isolated background. | Rebuild the individual paths, spacing and overlap. Keep the photographed asymmetry. |
| A hold shimmers or fades early | Follow each displayed sample of position, scale, brightness and visible area through the hold and its release. | Give the held layer its own exposure curve. Keep its value through the final held sample. |
| A moving part hesitates, then jumps | Track a landmark relative to its support and inspect the change in displacement before and after the jump. Compare the same instants in the source. | Fix the clock, attachment or curve tangent. Preserve real stops, contacts and reversals. |
| A dark field shows stripes or arcs | Compare the background alone, the uncompressed render and consecutive decoded frames. Measure across the contours away from ink. | Combine light in floating point, soften the highlight turn and distribute rounding error before the final colour conversion. |
| A seam appears only during playback | Check both sides of every block boundary, the first in-between and the exit from the hold. Render the same slots from a cold start. | Evaluate from absolute time. Match the support, direction and speed at a continuing join. Hold the outgoing drawing through a cut. |

## A quick motion check

Pick one planted point and one free tip. Express their positions in the
support's local coordinates, accounting for camera scale and rotation.
For a title, use the card as the support and track a letter corner and
the brightness inside a stroke independently.

For each pair of consecutive samples, divide the signed change in each
coordinate by the elapsed presentation time. Look for a repeated position
followed by a catch-up jump, a one-frame reversal or drift during contact.
For a fade, check the same pattern in brightness. Replay the lead-in,
event and recovery against the source. Start a fresh comparison at a cut.
An authored impact or flash may require exactly the jump you found.

## Four traps from the opening

**Lettering.** The two musical S forms have different tails. The staff
passes behind their openings. The six letters of SYSTEM can break up
while the whole card still scores well. Inspect the unlit drawing first,
then the isolated set and lit print. [The ink check](check-ink.py) tracks
54 constructed openings on the card and four on the surviving name.
The smallest widths remain uncertain in the original.

**Timing.** In pass 0001 the name started dimming on frames 924 and 925.
They still belonged to drawing 369. The first large drop belongs to
frame 926. [The exposure curve](program.hpp) preserves the plateau and
also keeps the last complete strokes through 935. The [visibility
control](review.json) checks the intervening samples. For a moving
gesture, inspect signed displacement and speed through the same interval.
A smooth curve can still start early or stop at every drawing.

**Banding.** In pass 0002, frame 1121 had broad horizontal shelves and
arcs at the right edge. Pass 0003 improved that frame while leaving
steps on other flashes after inter-frame compression. The [background
calculation](gradient.hpp) uses fixed spatial dither at several scales.
Keep its phase independent of time. Apply it to the wash before painting
foreground marks. Leave true black untouched. Check for grain, crawling
colour and new edges when the picture is reduced.

**False confidence.** The camera controls still passed on the banded
print. [The gradient check](check-gradients.py) averages along a blank
strip and measures the channel change over four native pixels across
it. It also samples across the side glow and checks grain separately.
That extra test rejects passes 0002 and 0003 and passes on 0005.
Run both local checks separately before sign-off. The shared `verify`
command checks the review package without running these two scripts.

## Handoff for the next shot

- Reuse the questions. Choose fresh landmarks, exposure times, crops,
  counts and tolerances from the next source and delivery format.
- Keep the earlier failure. Run the same check on both prints and show
  the failing instant with its neighbours, the registered half-opacity
  overlay, the surrounding picture and the action at normal speed.
- Compare continuous and cold-start renders before encoding. After
  encoding, inspect the actual delivery file at native and viewing size.
  A small codec difference is possible even on a stationary drawing.
  Check whether an edge moves or a field pulses.
- Record the old take, frame, visible fault, responsible layer, repair,
  recheck and uncertainty. Preserve prior controls. The assembly owner
  checks the live join again after any further scaling or encoding.

The [w01 rebuild](readme.md#rebuild) gives the local commands. Follow
the [editorial procedure](../../../../docs/editorial.md) and the
[handoff guide](../../../../docs/handoff.md) for production acceptance.
