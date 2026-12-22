# The Skeleton Dance · printing the night scenes

Use [picture D10](../docs/specs/picture.md) together with the
review procedure. The original black-and-white
copy controls the acting, camera and shutter. The first Restored-60fps
edition is the owner's colour reference. The new palette interprets that
reference. A 1937 production cannot establish lost colours from 1929.

## From a pose to the print

1. Read the original clock and the signed window. Verify the source,
   player, measured inputs, previous decisions and open notes.
2. Compile the same player, this time with [grade.hpp](grade.hpp)
   between its native Cairo drawing and the Rec. 709 converter. Work
   on a separate sheet so the colour pass cannot stain a saved set.
3. Set the light from the named scene, existing pigment, tonal value,
   position and measured camera. Evaluate colours continuously between
   the stops. Keep silhouettes, glints and gaps distinct. The source
   player's object order, drawing and coverage stay intact.
4. Encode once. At every slot compare the original drawing with the
   previous approved print and compare the new colour drawing with its
   decoded H.264 picture. These checks use 122 × 90 luma witnesses.
   They can reveal a changed pose or a dropped picture. They cannot
   certify a single tooth, a colour or a moving edge. Inspect the
   registered details and larger comparisons separately.

The programme never reads a previous movie as artwork. The original
WebM supplies presentation times. Previous prints are read only for
comparison, verification and history. The calibrated curves are private.

## The recipe

In [recipe.json](recipe.json), the ramp inputs increase from 0 to 255.
Each other row of pigments uses RGB values at the same tonal stops.
The five ramps describe air, stone, grass, the moon and the light of
morning. Ink and ivory retain the light already on the character.
The limit between materials is a smooth influence on the existing
pigment. A screen region alone cannot create a bone or fill a hole.

When the cats jump out of their coats, the right cat crosses the moon.
A colour key alone made the shoulder take on the disc's gold. The player
now projects the live contour into a temporary alpha channel using the
same cue, including the recoil and the return of the coat. Only uncovered
moonlight receives the gold. The same rule protects the skeleton during
the approach. When the thrown skull crosses the disc in the later shot,
its own trajectory and outline protect the ivory. No earlier frame or
hand-painted mask is needed.

Each row of `sections` gives the first **original drawing**, the set,
its horizon and four gains for sky, stone, grass and reflected light.
Consecutive actions on the same set share a recipe. Titles, protected
lightning and the rooster's sunrise retain their own colour pass.
Each pool has a centre, horizontal and vertical radii and a light
increment. Coordinates use the 488 × 360 camera grid. On the travelling
set the horizontal origin wraps over the 1,973-unit roll. The solo
camera reports movement from the mark at 1,350. The later camera reports
the left edge directly. Changing their signs would slide the light in
the opposite direction to the ground.

### A mark that travels with the scenery

Two light points, one weaker than the other, and a small sloping crest
are visible beside a distant slab. The marks sit about seven camera
units apart. The clearest views are on drawings 2733, 2749, 2758, 7658
and 7691. The object itself cannot be identified. On drawings 2754 and
3897 a jaw and a rib cage hide the marks completely.

The [set detail](marks.hpp) is registered once on the common roll at
(1486, 160). The colour printer extends the shared stage just after
painting the set and before any performer. It uses the same camera
transform as the stone. The signed actor drawings and their code stay
unchanged. Compare both dots, the dark gap and the upper stroke across
the 6902 join. Also check the returning view in the race home. An
entirely hidden pair must yield the same picture as a blank patch
behind the actor.

The broad light field is evaluated before rounding. The original
contours remain at native resolution. Check close-up surfaces, contours
against the sky, teeth, eyelids, fingers and spaces between legs at
normal speed and on adjacent pictures. Never use a whole-frame blur.

## Keep foreground light and depth independent

The same brightness can belong to the moon, an eyelid or a wall. An
overall colour transform flattened the owl's breast, tinted a glint,
lost contrast on the church roof and let a cat's tail join the sky.

- For the pullback, flight and grasp, draw the perch and sky on their
  own sheet. The camera used for the drawing supplies the centre,
  radius and held exposures of the disc. The bird, eyes, beak, moving
  twigs, reaching hand and flying shapes are drawn on transparency by
  the same C++ actors. Composite them after lighting the set. The two
  brief changes in the dark keep their original exposure.
- For the church, isolate the projected building through the depth
  model. Preserve the open gaps of the tower and the contour of the
  slate. Carry the red, green and blue gradients through separate
  continuous curves. Two nearby plaster colours can have nearly equal
  luma but different channel slopes. Keep enough light across the
  distant fence to read its three rails. Place the live clock, moving
  wind, reeds and animals on top.
- In the cat scenes let the same field of light continue behind both
  cats and through their openings. Preserve a greater share of the
  original midtone luminance at the height of the actors. Check the
  thin whiskers, clear sky beside the elbow, contact under the heel and
  six transverse cuts through the tail. A bright patch painted inside
  a hole would slide with the cat.

On a separated shot, the ungraded witness sees both sheets in their
original order before the light pass. A later layer must never tint a
previously opaque actor. The small synthetic test covers full opacity,
uncovered pixels, the moon's held position, opposing plaster slopes,
separation of ink from sky and rejection of the wrong camera grid.

### Replay the native material regressions

When changing the colour of these sets, run the following check on the
production machine after the new shots are encoded. Set `REJECTED` to
the earlier failed colour directory containing the same underlying
drawings and `PACKET` to the verified first cat packet. Use the
existing take history for the earlier breast, wall and ground faults.
The checks compare direct 2160p pictures on the original timeline.
The negative control must reproduce the named fault. A missing film
or a program failure cannot stand in for that observation.

```sh
timeout 1250 "$P" -B serial.py --wait 900 315 "$P" -B colour/test-colour.py surfaces \
  --prints "$PRINTS" --rejected "$REJECTED" --takes "$HISTORY/takes" --packet "$PACKET"
```

Inspect both the decoded detail and the neighbouring shots in motion.
Keep the other scene tests, including the printed title, contacts and
hands, in their assignment procedures. For a join, pair each example
with the preceding frame from the same printing. Mixing a new
background with a rejected actor changes the ink measurement.

## Try a single exposure

For a first projection you need only the film source, its measured
calibration and a private Python environment with the listed packages.
Run in the film root. Set `FRAME` to a new PNG path outside the project.
The player starts cold at the global picture slot, including a position
between two exposures. This example covers the two cats and a visitor.
It needs neither a signed take nor an earlier colour movie.

```sh
timeout 1120 "$P" -B colour/print.py --wait 900 --source "$SOURCE" \
  --calibration "$CALIBRATION" still 5641 --out "$FRAME"
```

## One checked window

Run in the film root, on the single CPU lane. Use the supplied private
Python interpreter as `P`, the original WebM as `SOURCE`, and the
unpacked private calibration directory as `CALIBRATION`. The production
owner supplies the verified series, including any approved replacement.
Keep output, previous versions and recovery files outside the checkout.

```sh
set -eu
umask 077
ID=w09
SERIES="$HISTORY/takes/$ID"
mkdir -p "$PRINTS" "$SCRATCH"
timeout 320 "$P" -B serial.py --wait 145 150 "$P" -B colour/test-colour.py
timeout 3350 "$P" -B colour/print.py --wait 900 --source "$SOURCE" \
  --calibration "$CALIBRATION" render "$ID" --series "$SERIES" \
  --scratch "$SCRATCH" --out "$PRINTS/$ID" --block 24
```

The render command locks the same CPU lane as the other picture tools.
A change to the programme, colour settings, measured book or reference
changes the recovery identity. Leave completed outputs intact. If the
process is stopped by memory pressure, allow it to release the lane and
resume with identical inputs. A completed unit contains `picture.mp4`
and `render.json`. A rendered unit is still subject to picture review.

## Project a screening

Use the private verified selection from the main instructions.
For a shorter screening add the same inclusive `--range w07 w10` to
both commands. Each unit in the range needs a current graded print.

```sh
timeout 3550 "$P" -B colour/print.py --wait 900 --source "$SOURCE" \
  --calibration "$CALIBRATION" assemble --packages "$SELECTION" \
  --prints "$PRINTS" --screen "$SCREEN"
```

Compare every transition with both sides of the photographed action.
Reopen any damaged contour, flash, gradient, expression or timing change.
Use the encoded join tests and the [acceptance cycle](../docs/first-wave.md).
Enter observations only after viewing the actual screening. An earlier
approval does not transfer to new colour.

```sh
timeout 3550 "$P" -B colour/print.py --wait 900 --source "$SOURCE" \
  --calibration "$CALIBRATION" check --packages "$SELECTION" \
  --prints "$PRINTS" --screen "$SCREEN"
```

Keep the silent picture. Make a separate listening copy
with Full Orchestra. Select Native 03 separately for comparison.
