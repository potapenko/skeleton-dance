# Depth on the film clock

This is the separate complete edition governed by [depth@2](../docs/specs/depth.md).
Start with the [31 section readings](../docs/depth-scenes.md). The
ordinary [night print](../colour/readme.md) and the approved drawing
histories remain available. Do not replace their records or render a
movie on top of a previous frame.

## What is measured and what is a choice

The original positions, scale changes and support contours come from the
existing C++ scenes and the verified calibration. The [camera](camera.hpp)
assigns each exposure a subject, a support and a background. The depths,
scattering and short camera excursions are interpretations for this edition.
A lightweight change of position may separate the oak and the tower.
Moving the talons relative to their perch would change the action.

The [plane stack](planes.hpp) uses the [midnight module](../films/skeleton-dance/units/depth/readme.md)
to register support and to sample isolated premultiplied paint. Native
surfaces are generated from geometry. The frame contains no earlier
image, trained weights or external artwork. The filter reads through a
full margin around every strip. It cannot sample a moving actor in front
of the set. A narrow gap limits the radius independently for its surface.

- [Opening](opening.hpp) places the disc behind the perch and calls the
  original wings and face on transparency. The same projection moves the
  church, its colour coverage, the hands and the bell. The grounded hound
  keeps the two lower openings and the original bank.
- [Three stones](cats.hpp) separates the rear growth and willow from the
  landing faces. The old timing of the sleeve, wrist and twig survives.
- [Rolling cemetery](rolling-yard.hpp) uses the paper displacement before
  wrapping it at 1,973 units. The original camera still carries the grass,
  catch marks and supports. The two calibrated origins differ. On the
  split the far growth also follows the measured vertical rise.
- [Cutaways](cutaways.hpp) keeps the moon still in both replies and the
  two intervals of empty ground after the dive and roll. The sight line
  across the far fence differs from the lip where fingers appear.
- [Percussion](percussion.hpp) exposes the taller cluster behind the low
  flower and the changing arches of ribs. Both performances hold the same
  camera. The [closing grave](last-grave.hpp) carries its own contact under
  the flexing cover. The iris and cards belong to the screen.
- [Player](player.hpp) selects each registered player at compile time,
  preserves the masking decisions of the colour pass and composes the
  result before native video conversion. The [empty view](empty.hpp)
  suppresses the cast for a geometry check. Fixed props remain present.

## Prepare

Use the [same prerequisites and selection](../readme.md) as the colour
edition. Set `P`, `SOURCE`, `CALIBRATION`, `SELECTION`, `COLOUR` and
`TRACK` to the Python executable, supplied WebM, isolated calibrated
books, checked selection, complete directory of matching colour prints
and approved Full Orchestra configuration. `COLOUR/w05/` for example
contains its own render record and silent picture. The artist's w11
book is supplied under its calibrated name `w11-study/solo.curves`.
Confirm it against the accepted colour binding. No path or private book
is part of this source distribution.

Choose a fresh private directory `R` outside Git. Use one CPU process
group with one encoder. Check pressure and disk space before each
stage. The printer and comparison commands acquire the project lock.
Only use the serializer for commands without their own lock.

```sh
set -eu
umask 077
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$R"
mkdir -p "$R/prints" "$R/panels" "$R/scratch"
timeout 250 "$P" -B serial.py --wait 145 90 c++ -std=c++17 -O2 -Wall -Wextra -Werror \
  depth/check.cpp $(pkg-config --cflags --libs cairo) -o "$R/test-planes"
timeout 190 "$P" -B serial.py --wait 145 30 "$R/test-planes"
timeout 560 "$P" -B serial.py --wait 145 385 "$P" -B depth/check-motion.py \
  --source "$SOURCE" --calibration "$CALIBRATION"
timeout 420 "$P" -B depth/edition.py --wait 145 --source "$SOURCE" \
  --calibration "$CALIBRATION" still 7775 --empty --out "$R/marker.png"
```

A still without `--empty` shows the full composition. The camera test
compares separately launched frames against an uninterrupted projection.
It also checks the bare stage on original held positions. The film
ledger and each calibration select the correct global cue after a restart.

## Local reprints

The [edition driver](edition.py) runs the original printer with a private
choice of player and encoder for each window. It binds each change to
that window's programme. The other windows retain their original
identities. The first [depth printer](print.py) remains available to
reproduce earlier exposures. Both printers check the original drawings
and the selected ordinary colour files.

- [The gust](retakes/w03.py) uses finer AVC residuals on w03. The
  overall sequence and picture headers stay the same for packet joins.
  Check the pre-compression drawing and colour witness digests for this
  window against the first depth pass. Only the codec decision changes.
- On original drawings 1846–1853 the [left cat](retakes/w08.hpp) holds
  through the handoff. The two players share the same measured fur,
  lids and [tooth edge](retakes/pinch.hpp). The right paw, twig and
  departing star keep their own cues. The incoming player's dependencies
  include the preceding book and performer. The release is at 4640.
- At the next join the [two last strokes](retakes/w09.hpp) of the splash
  pass in front of the wood on drawing 2110. The trunk stays fixed.
  Both strokes have left by 5283. Neither the eye nor the grin moves
  at the handoff.
- On the solo's first passage, the dancer's [own material](retakes/w11.hpp)
  defines the ivory regions. Preserve their original warm pigment at
  the approved luminance. A wash matching the surroundings can discolour
  a narrow rib once the chroma samples are shared. Check the three
  exposed arcs at the exit independently of the moving background.

Keep a separate set of the earlier depth prints in `INITIAL`. To repeat
the counterexamples on a fresh setup, use the render command below for
w03, w07, w08 and w09 with `depth/print.py` and `--out "$INITIAL/$ID"`.
The ordinary colour input remains `COLOUR`. Use a new output directory
for the revised edition. Run the complete set of checks after rendering.


## Render and compare

Run the following for one window at a time from w01 to w30. Use its
actual two-digit ID in `ID`. Stop at a failed check. Preserve a rejected
pass and use a fresh output after a code change. When resuming identical
input, keep the block size and scratch path.

```sh
timeout 3350 "$P" -B depth/edition.py --wait 900 --source "$SOURCE" \
  --calibration "$CALIBRATION" render "$ID" --block 24 \
  --series "$SELECTION/$ID" --colour "$COLOUR" \
  --scratch "$R/scratch" --out "$R/prints/$ID"
timeout 1550 "$P" -B depth/compare.py --wait 900 --source "$SOURCE" \
  --prints "$R/prints" --panels "$R/panels" pair "$ID" \
  --colour "$COLOUR" --packages "$SELECTION"
```

[Projection](projection.py) binds the enabled sources, recipe, measured
inputs and ordinary print. The [printer](print.py) verifies the signed
series and replays its original camera against its own decoded drawing
samples. It then checks the new projection against each decoded block
and the complete print. A new position of the background is an intended
difference between editions. The original camera check still applies to
the underlying drawing. Keep the original controls and compare the
new materials, known bad examples and contact sites separately.

The [comparison](compare.py) pairs the source and earlier colour above
the equal blend and new depth. Its source exposures are held on the
actual time grid. Check it at speed. Inspect the edges at full resolution
on the silent print, including the first moving position after each join.

## Check the surfaces

Set `REJECTED` to the earlier colour-04 print directory, `TAKES` to the
original artist histories and `DARE` to the w07 packet. First reproduce
the known failures and recoveries on the ordinary colour edition. Then
inspect the same sites on the separate depth edition. Use the original
scripts and thresholds. Stop if any command fails.

```sh
check_depth_picture() {
  sysctl -n kern.memorystatus_vm_pressure_level
  memory_pressure -Q
  df -h "$R"
  timeout 660 "$P" -B serial.py --wait 145 490 "$P" -B "$@"
}
F=films/skeleton-dance
check_depth_picture colour/test-colour.py surfaces --prints "$COLOUR" \
  --rejected "$REJECTED" --takes "$TAKES" --packet "$DARE"
check_depth_picture "$F/units/owl/check-plumage.py" "$R/prints/w02/picture.mp4"
check_depth_picture "$F/windows/w03/check-light.py" "$R/prints/w03/picture.mp4"
check_depth_picture "$F/windows/w04/check-feather-light.py" "$R/prints/w04/picture.mp4"
check_depth_picture "$F/windows/w05/check-light.py" \
  "$TAKES/w05/pass-0003/print/picture.mp4" "$R/prints/w05/picture.mp4"
check_depth_picture depth/check-midnight.py --earlier "$TAKES/w05/pass-0005/print/picture.mp4" \
  --held "$COLOUR/w05/picture.mp4" --moving "$R/prints/w05/picture.mp4"
check_depth_picture "$F/windows/w07/check-fur.py" --packet "$DARE" \
  --picture "$R/prints/w07/picture.mp4"
check_depth_picture "$F/windows/w23/entrance.py" --outgoing "$R/prints/w22/picture.mp4" \
  --incoming "$R/prints/w23/picture.mp4"
check_depth_picture depth/check-retakes.py --source "$SOURCE" --calibration "$CALIBRATION" \
  --initial "$INITIAL" --revised "$R/prints" --colour "$COLOUR"
check_depth_picture depth/check-print.py --colour "$COLOUR" --prints "$R/prints"
```

The [midnight check](check-midnight.py) replays the fifth drawing's
buried ink and hard rail. An exclusion measured on that drawing removes
a passing reed from the stationary grass test. With the added camera
move, the reed enters the patch from farther right. First reproduce
the spurious reading with the old screen position. Then project just
the reed's original coverage using the known displacement. The tested
pixel values, 34 × 60 patch, coverage ceiling and 1.2 motion ceiling
stay fixed. A flash on either side must still fail.

Compare the [bare set](empty.hpp) with the finished exposure too.
The fade under the dancers and the change of light at dawn belong to
the final projection. Check the actual dark interval, its first return
and the changing light on a stationary morning support in the print.

### Preserve the aperture during motion

A cut made by the camera does not belong to a limb. In an in-between,
the [frame edge](retakes/frame-edge.hpp) identifies straight runs on the
photographed border, keeps their motion along the border and allows the
body to leave the picture. An ordinary curved end must clear the border
on its original trajectory. Apply this to the solo, high steps, side
exits and repeated reversals of the balancing pair. The [four-way leap](retakes/w18.hpp)
needs the arc visible in the adjoining drawing above a cropped chord.
Use its projected outline at the present phase. Keep the other knots,
hands and joints in the pose chosen by the performers.

#### Follow the four dancers through the turn

The [circle](retakes/w18.hpp) uses sixteen drawings for four places.
The performers change places on each quarter turn. Follow an individual
from hip to knee, ankle and toes. On the raised foot the tips turn with
their ankle even where the measured ends change order. At the central
crossing the rear ankle shares part of an outline with the near thigh.
Move the two sides of the thigh with its knee. Expose only the returning
wedge of the ankle below the pelvis. Inspect the dark gap above the lawn.

Follow the upper clasp through the nearer arm. The three finger ends
emerge together. Keep the ink at the lower wrist and the small curl on
the opposite side. On the release the rising hand carries its own end
while its partner drops. Compare the reverse visits at their measured
fractions. Their exposure lengths can differ.

Set `RING_PACKET` to the original w18 assignment and `ROUND_CROWNS`
to the previous registered depth prints, including the corrected jump.
Run the [turn comparison](check-feet-18.py) on both complete prints.

```sh
check_depth_picture depth/check-feet-18.py --packet "$RING_PACKET" \
  --earlier "$ROUND_CROWNS" --current "$R/prints"
```

This compares 169 readings on 96 frames. Check the same seams, tips
and toes on the decoded film, especially 10949–10957, 10963–10965,
11074, 11077, 11248 and 11262–11263. Keep the first jump comparisons
on their original pair. Repeat the aperture and [local checks](../films/skeleton-dance/windows/w18/readme.md#local-checks)
on the new print with both neighbours.

The rear arm at the left crossing comes into view in stages. Both
ends appear at the edges of the passing arm. Between exposures the
near wrist changes its angle and uncovers a different length of the
far forearm. Keep the near outline unbroken and the two lights apart
by the actual ink width. Check the descent from the shoulder, the
oblique stroke from the hand and the position where each meets the
nearer bone. Use the same grip when the turn reverses.

Keep the first high step at `1318ef9` in `FIRST_RING`. With the
subsequent arm repair run the same checks plus the 42 registered
intermediate contacts. Include 10932–10939, the one-third phases
at 11017 and 11018, the two intervals at 11052 and 11053, and the
reverse turn at 11273–11280. Use both preceding prints as controls.

```sh
check_depth_picture depth/check-feet-18.py --packet "$RING_PACKET" \
  --earlier "$ROUND_CROWNS" --current "$R/prints" --before-arm "$FIRST_RING"
```

The right crossing has two exposed ends between 4370 and 4371.
Both belong to the arm behind the nearer dancer. The old cut on
each side of the passing wrist travelled with the arm and opened
onto the stone. Follow the shoulder and the end by the ribs as
a single shaft. At the next turn, the hand disappears behind the
crossing. Preserve the emergence of the little joint on 4372 and
the gap to the fingers. Inspect the reverse passage as well.

Set `LEFT_RING` to the complete left-arm correction at `efd4443`.
Keep the original high step and left-arm comparison above. Compare
both arms on the latest print with the same negative registration.
The 24 photographed visits retain their clearance. Of 24 intermediate
positions, six already carry the correct overlapping shaft. The other
18 need the exposed end behind the arm. Check all 34 visible contacts
through both directions, including 10937, 10939, 11017–11020, 11060,
11273 and 11275.

```sh
check_depth_picture depth/check-feet-18.py --packet "$RING_PACKET" \
  --earlier "$ROUND_CROWNS" --current "$R/prints" \
  --before-arm "$FIRST_RING" --before-right "$LEFT_RING"
```

#### Check the lit stone behind the figure

At the ring the [reclining tablet](retakes/tablet.hpp) has a bright
bevel behind the thumb, head and elbow. Restore that surface on the roll
at each of its returns. The dark inset and the toe of the pedestal remain
distinct. The near tree overlaps the far eye on the march. Check both
the eye and the opening of sky. The [material pass](retakes/performer-light.hpp)
uses real actor coverage to protect the landing head, the two rims of a
toe and the ankle crossing. It leaves the openings on the set.

Keep the earlier cropped depth movies in `FIRST_EDGES`. Compare the
actual prints at full height and on the camera grid. The original tests
for the contact and the landing light remain in force.

```sh
for ID in w11 w18 w19 w20 w21
do
  check_depth_picture depth/check-aperture.py "$ID" --earlier "$FIRST_EDGES" \
    --current "$R/prints"
done
```

Also run the [registered replay](../docs/editorial.md#recheck-the-actual-projection)
on each earlier failure and its revision. Use the same measured levels.
Inspect every reported edge on the real negative and projection. A
closing hand can have a visible, moving edge. An amputated shape that
returns inside the picture with a flat end is a failure.

### Read the exposed profile

On the return at 10869 the width of the original cut is a poor
estimate of the full crown. Join each neighbouring arc at its two
exposed temples. Follow the actual shape down to the sockets.
The [aperture check](check-aperture.py) reads the width three camera
units below the four individual crests against 10868 and 10870.
On the first return the domes narrowed to steep points. When comparing
against that return, the check also requires every packet outside
10869 to match.

In [the high steps](retakes/w19.hpp) a sharp end of the upper cut
can introduce a corner at the temple. Distribute the change in
velocity along the outline. Height alone can select part of the eye
inside that outline. A separate check protects the unbroken sky
beside the right head on 4600. In [the acrobats](retakes/w20.hpp)
the original unlit study still draws the moved closure. Check the
first movie with its own study, expose the mismatch against the
repaired movie, then compile the study with the same aperture as
the new movie. [The balance check](check-balance.py) uses the
performer's original point, wrist and movement tests in all three
comparisons. Inspect any remaining mismatch on the actual picture.

Use the first solo correction in `TEMPLE`, the earlier short crowns
in `NARROW`, the first high-step correction in `STEPS` and the w20
reference packet in `BALANCE`. These earlier depth registers remain
separate from the colour pass. On 6467 the top used to meet the
frame, but a recess developed just inside it. Check the side against
its own chord and protect the socket below.

```sh
check_depth_picture depth/check-exits.py w11 --earlier "$TEMPLE" --current "$R/prints"
check_depth_picture depth/check-aperture.py w18 --earlier "$FIRST_EDGES" \
  --current "$R/prints" --pointed "$NARROW"
check_depth_picture depth/check-exits.py w19 --earlier "$STEPS" --current "$R/prints"
check_depth_picture depth/check-balance.py --source "$SOURCE" --calibration "$CALIBRATION" \
  --packet "$BALANCE" --earlier "$FIRST_EDGES" --current "$R/prints"
```

### Keep the ivory light through the turn

At 11496 the four dancers still occupy the same light as the ring.
Two depart sideways. The inner pair straighten and take turns
stretching to the frame. On the last lift the inverted crown
is close to the ground while the standing partner reaches both ankles.
The [turning light](retakes/turn-light.hpp) follows these positions
in camera units. It eases out of the four pools by 11529 and into
the two lights of the travelling pair from 12168 to 12196.

Use the existing even-odd bone fill. Ink, sockets and the openings
between ribs retain their own layers. The incoming shadow follows
the light direction through that fill. The middle passage measures
nearby coverage along both axes. Thin fingers see light from both
sides. Combine the washes before rounding once, with a fixed spatial
phase on the hold. Only [w19](retakes/w19.py) depends on this light.

Use the third screening's depth prints from `c930cf8` as `TURN_BEFORE`.
Keep w18, w19 and w20 in that directory. The new directory needs
only w19. Set `TURN_BASELINE` to the original w19 comparison baseline,
`$WORK/baselines/w19.mp4` in the artist's handoff. The
[local check](check-turn-light.py) reads the neighbouring prints
directly, without making another assembly.

```sh
check_depth_picture depth/check-turn-light.py --source "$SOURCE" \
  --earlier "$TURN_BEFORE" --current "$R/prints"
check_depth_picture "$F/windows/w19/check.py" --earlier "$TURN_BASELINE" \
  --picture "$R/prints/w19/picture.mp4"
```

First recover the six changes in [common material](../tests/shading.py)
on the earlier entry. Follow each forehead and chest separately at
half and full height. Read the two former inner strokes across the
ink at native size on every new picture. On the straightened pair
check the next movement after 11539–11547. Repeat the original
[hand, jaw and toe readings](../films/skeleton-dance/windows/w19/readme.md),
the aperture and exit tests above and the signed camera replay.
Compare the unlit figures and empty set on the same clock. Inspect the
compressed step, the strike and both sides of the final lift in motion.
Run the whole-film lighting review again when a new assembly is made.

### The laugh and the turn under the bow

On the two approaches and withdrawals in [the laugh](retakes/w24.hpp),
the crown crosses the upper border at an angle. Carry both sides
through the first row along their measured tangents. At a change of
drawing, compare the two projected sides at the same height before
joining the visible temples. Keep the light field, sockets and teeth
on their original registrations. The [laugh check](check-laugh.py)
compares both sides on twelve photographs and their intermediate
positions. For the compression test, the uncompressed reference
includes the same air and night lighting as the movie. The marks
test still reads the unlit shapes.

On [the bow](retakes/w25.hpp) the light behind the two front paws is
fixed to the grass. One dark point turns down from the rear pad below
the pale claw on drawing 6299. The pad rolls behind the other leg.
Carry the point on the pad's own curve until the overlap hides it.
The [paw check](check-paw.py) follows both tips, replays the four
original isolation sweeps and checks the unchanged encoder blocks.

Use the earlier depth register with the broad dome and the rounded
pad in `BEFORE_TURN`, the original w24 artist study in `LAUGH`, its
assigned first colour movie in `FIRST_LAUGH` and the w25 packet in
`BOW`. Also run the original [laugh](../films/skeleton-dance/windows/w24/readme.md)
and [bow](../films/skeleton-dance/windows/w25/readme.md) controls.

```sh
check_depth_picture depth/check-laugh.py --source "$SOURCE" --calibration "$CALIBRATION" \
  --earlier "$BEFORE_TURN" --prints "$R/prints" --study "$LAUGH" --baseline "$FIRST_LAUGH"
check_depth_picture depth/check-paw.py --source "$SOURCE" --calibration "$CALIBRATION" \
  --earlier "$BEFORE_TURN" --current "$R/prints" --packet "$BOW"
```

### The lift and the last run

The [last lift](retakes/w28.hpp) crops the pelvis and upper ribs.
The next pose shows the tips of the releasing hand. Keep their
freedom to turn. The head should clear the top before the ribs. Follow
its side tangents as the dome comes into view. The [open hands](retakes/open-hand.hpp)
are behind the moving ankles. A bright stone can erase the low side
of a finger in a threshold survey. Follow all four ends from the palm
through the turn. On 17744 the leg also reveals the striker's own
forehead. Inspect both sides of the socket as the leg passes.
The spot of bone between the dark openings near the far cheek follows
the skull. Check that it disappears behind the ankle without leaving
a chip in the eye or against the sky. On the last sweep, follow the
thin strip above the shin. It too carries the dark colour of the eye.

At dawn keep the lower and left cuts on the gate. The rising wing,
toes and first narrow curl have different trajectories. The small
lobe above the far eye travels with the comb. The branch behind the
bill stays with the distant hedge.

The [morning scramble](retakes/w29.hpp) has exposed
runs at opposite sides of the sheet. The same right profile returns
on different registrations. Resolve the contact after both the head
and the body have moved. On three exact half-steps the left player
returns from outside the frame. A stroke can contain both the near
shoulder and part of the rear player's wrist. Use the neighbouring
drawing with the complete socket for that pair and reverse the
corresponding motion controls. Preserve the separate finger groups,
both long toe ends, holes and ink. The two players at screen right
keep their original drawing and the background has one continuing
camera. In [the descent](retakes/w30.hpp) the
arched spine and the raised limbs pass through the top independently
of the head entering the grave. The [common calculation](retakes/cropped-path.hpp)
uses the actual closure on each sheet and preserves motion along
its edge. Check the measured positions, their neighbours and the
separate change of ownership as the hand opens.

#### Follow the gallop and push-off

The eight [running poses](retakes/w29.hpp) return across drawings
7497–7565. The toes against the grass, the raised fan behind a shin
and the ends of the nearer foot have different lengths. A rail or
blade of grass can share the brightness of the ankle. Keep the set
visible through a real gap. Carry the two edges of a toe through the
same joint motion as its root. The last crouch and push use separate
outlines. Hold the support from 18951 through 18954 and follow the
release at 18955 while the ground is still travelling.

Set `SECOND_SCREEN` to the checked prints at `d4caeb8` and `RUN_HOME`
to the w29 reference packet. Use the unchanged colour and calibration
from that screening. Run the [foot comparison](check-feet-29.py)
on the complete 878-frame print with 24-frame blocks.

```sh
check_depth_picture depth/check-feet-29.py --packet "$RUN_HOME" \
  --earlier "$SECOND_SCREEN" --current "$R/prints"
```

The test reproduces the lost divisions on the earlier print and
checks 340 spans across the 195 affected positions. Inspect the
two ink minima at x158 and x408 on 18806, the crossing near x271
on 18809 and the short outer tip near x433 on 18811. The faint
return on 18939 ends before the ankle. Compare the neighbouring
exposures, the [stroke review](../docs/editorial.md#trace-a-thin-line-through-a-crossing)
and the [original w29 controls](../films/skeleton-dance/windows/w29/readme.md#local-controls).
For the unlit study compile the inspection player with
`-Iengine -include depth/retakes/w29.hpp`. Keep the earlier pair
for the isolated rail comparison. Recheck the actual cut from w28
and the held chest and first moving profile in w30.

#### Follow both feet into the dive

After the last push, the grass, tree and fence cross the space
between the trailing legs. The far heel meets the right edge at
18960. Its inner toe can turn independently of that edge. Keep the
short hook of ink at the end of the dimmer foot on 18961–18965.
The two visible ridges on that foot and three on its neighbour
change order and length as the feet swing up. Follow the low rail
on 18971 through the opening behind the heels. On 18980 the shortest
of the three lines ends above the other two. The folded foot passes
behind a continuous horizontal bone on the last turn.

Keep `GALLOP` on the complete first correction at `37bb2a0`.
Set `FLIGHT` to the new prints directory. The two comparisons share
the same signed drawing, colour, calibration and exposure table.

```sh
check_depth_picture depth/check-feet-29.py --packet "$RUN_HOME" \
  --earlier "$SECOND_SCREEN" --current "$GALLOP" --flight "$FLIGHT"
```

The first comparison still protects 662 packets against the earlier
screening. The second protects 840 against the gallop print and repeats
the 340 sections on the new picture. The flight contributes 61 sections
on 30 frames. Read both original exposures of each position. Include the
half-step before the feet change order and keep the three held pictures
at 18986–18988 with the incoming drawing. Compare the actual join, the
unlit shapes, the separate set and the decoded neighbours at both sizes.

#### The shared step over the top of the frame

On 7587 and 7588 the same drawing passes from the run to the descent.
The two books contain the same 78 paths. The [shared step](retakes/shared-step.hpp)
finishes the visible parts in those drawing coordinates before either
player applies the stage light. Its identity belongs to w29 and w30.
The two photographed exposures show three lights across the hanging
foot at y48 and three through x358. At x361 the shortest has already
ended. Follow the diagonal from the raised ankle, the narrow dark
spaces and the lower group of three, including its unequal lengths.
At the upper aperture check where the oblique bone actually touches
the frame. A moving cut on that bone would leave a strip of sky.

Keep 18986–18989 together. At 18990 the far leg continues up as the
body drops. The crossing foot turns through a smaller angle. Read
18991 against the next drawing and check the hand, ribs and grave
through the descent. The thin shafts must survive the length of the
movement as well as a section across their ends.

Keep `FLIGHT` on the run at `740d7fd` and `SECOND_SCREEN` on the
complete screening at `d4caeb8`. The original flight and fall checks
protect different sides of the hold. Repeat those checks on their
matched pairs, then pass the new print directory as `SHARED` to the
[join comparison](check-shared-step.py). The remaining names below
are defined in the closing grave section.

```sh
check_depth_picture depth/check-shared-step.py --packet "$LAST_BONE" \
  --run "$FLIGHT" --dive "$SECOND_SCREEN" --current "$SHARED" \
  --screen "$FIRST_SCREEN" --lit "$LIT_ROLL" --cover "$FIRST_RETURN"
```

Compare every packet before the three outgoing positions and from
19013 on. In the first group of the descent, check the decoded body
outside the upper motion and the whole image from 18991. Repeat the
earlier hand, fixed rail, rib and cover readings on this print.

#### The inside of the cage and the closing grave

The [inside of the cage](retakes/rib-shadow.hpp) travels with the
white arcs. The dark material is visible before, during and after
the hold across 18988–18989. The thin returns lie behind the bright
arms. Keep the real opening to the right of the ribs clear. During
the dive the cage ends at the moving lip. Use the earlier three depth
prints with the missing fingers, forearm and interior in `FIRST_FALL`.
Compare the original, those earlier prints, the new projections and
the unlit actors. At the bottom of the cage check the thin return
and the separate channels of ink above and below it. A bright cover
showing through the ribs can match the brightness of the return.

The [three morning reflections](retakes/dawn-rail.hpp) move on the
fence. The first rail turns at the post, the next ends in a short
bright crosspiece against the trunk and the last has two pale ties
over separate rails. The [two closing windows](daybreak.py) use
the same paper and the same smooth falloff at each joint. The small
catch at the very end of the fence keeps its own shape. Inspect the
travelling junctions, the hold across the splice and the still rail
behind the knocking hand. No time-varying sparkle is added.

Use the intermediate depth prints from `bebb65f` for the isolated
comparisons. `FIRST_LIFT` holds w28 with both hands restored.
`BEFORE_RAIL` holds w29 and w30 with the complete cast on the prior
light. Compare all unaffected packet hashes at that light. Then
compare both programmes before compression over the entire last
run and descent. The [rail comparison](check-rail.py) follows each
moving reflection using the calibrated roll. Every sample outside
their optical bounds must match on the camera grid in all three
YUV planes. The decoded pictures receive another comparison allowing
for compression. The closed iris and card have no moving set.

At the end of the pull the whole field grows brighter, including
the distant horizon. Keep the ordinary frame-to-frame alarm on both
editions. A change above that level is a field exposure only if the
old joint, the new joint and the unaffected slat all brighten together
on the photographed return. Check their local differences separately.

Use the pair from `c165017` for `LIT_ROLL`. This keeps the light
comparison independent of the subsequent repair of fine strokes in
w30. The [stroke comparison](check-strokes.py) then compares that
last window with the first complete screening. Follow every visible shaft
between its own endpoints, including the shorter one overlapped by
the wrist. Inspect the long verticals above and below the far rim,
both sides of the horizontal rib and all three tips at the near lip.
In the earlier impression two short ink caps broke the upper rib.
A single sample across the middle of that rib would pass.

Stationary highlights on the root, the moving lid and the back edge
of the grave must never be carried with the wrist. The lower streak
of light on the exposed root appears under cover of the two crossing
hands. It remains in place after they pass. At the heel the little
chip of the edge stays with the stone. Compare the entering foot,
the diagonal crossing and the release before watching the iris.

`FIRST_RETURN` is the w30 projection at `0400af0`. Retain that
intermediate to check the cover separately. At the bend on 7599,
the original scanned outline contained both the outer elbow and
a horizontal stretch of the lid. The two edges cross, then separate
again. The elbow must continue down its own tangent. The little
rectangle between the rising fingers is on the distant stone.
Compare each finger with the edge as the contact changes. There
is a short clearance on 7607. It closes during the next downward
motion. The leftmost tip is in shadow on 7609. The last three
small ends reappear before the plate shuts. Check the original
controls again and compare the unchanged packets after this action.

Set `FIRST_SCREEN` to the prints of the first whole depth screening
at `d1ebd9f` and `LAST_BONE` to the verified w30 packet. On the way
down, two groups of narrow shafts cross the illuminated rails and a
marker. A common brightness can hide a severed finger or bind part
of the scenery to an elbow. Follow each stroke from its own base to
its last visible light. On 7597 the third arc is faint and short.
At x191 there are three, at x199 only two. An upright on the other
side of the wrist is visible against the dark tree. On 7601 the
two lit ends divide beyond the broad base. Count them there.

On the first turn the tips lag the spine. Check all three steps from
19014 to 19017 for a reversal. The narrow ends then gain on the wrist
as the lid rises. Inspect the body, empty surface, unlit foreground
and joined picture on the same clock. The [fall check](check-fall.py)
uses the new film for the connected shafts, crossing light and
repeated rib and lid tests. Preserve the comparison between the two
earlier prints for the separate change to the cover. The opening
transfer and all complete blocks from 19037 must survive the later
change to the hands byte for byte.

```sh
check_depth_picture depth/check-exits.py w28 --earlier "$COLOUR" \
  --first-depth "$FIRST_FALL" --first-lift "$FIRST_LIFT" --current "$R/prints"
check_depth_picture depth/check-exits.py w29 --earlier "$COLOUR" \
  --first-depth "$FIRST_FALL" --before-rail "$BEFORE_RAIL" --current "$R/prints"
check_depth_picture depth/check-exits.py w30 --earlier "$COLOUR" --current "$R/prints"
check_depth_picture depth/check-dive.py --source "$SOURCE" \
  --earlier "$FIRST_FALL" --before-rail "$BEFORE_RAIL" --current "$R/prints"
check_depth_picture depth/check-rail.py --source "$SOURCE" --calibration "$CALIBRATION" \
  --earlier "$BEFORE_RAIL" --current "$LIT_ROLL"
check_depth_picture depth/check-strokes.py --earlier "$LIT_ROLL" \
  --before-cover "$FIRST_RETURN" --current "$FIRST_SCREEN"
check_depth_picture depth/check-fall.py --packet "$LAST_BONE" \
  --lit "$LIT_ROLL" --before-cover "$FIRST_RETURN" \
  --earlier "$FIRST_SCREEN" --current "$SECOND_SCREEN"
```

Retain the [last stroke](../films/skeleton-dance/windows/w28/readme.md),
[four dancers](../films/skeleton-dance/windows/w29/readme.md) and
[last bone](../films/skeleton-dance/windows/w30/readme.md) checks. To
view the revised unlit release, compile the w28 probe with
`-Iengine -include depth/retakes/w28.hpp`. Supply the same private
curves, shots and reference movies. The two chest bindings include
the shared drawing. Recheck the three-frame hold and the subsequent
descent together after any change to it.

### Light on the travelling stone

The obelisk has a long diagonal on its front and an almost uniform
light side. The first application of air rounded a faint wash onto the
side before the night palette could see it. The hue differences turned
into horizontal stripes. The [new calculation](rolling-yard.hpp)
interpolates the stops and blends them with the isolated stone in
floating point. The rounding phase belongs to the paper. No actor or
moving foreground enters the calculation.

For this comparison set `FIRST_ROLL` to the two retained depth projections
with the original wash, w11 and w12. These are the earlier registered
movie files from before the stone correction. Keep their receipts.
The [native test](check-roll-light.py) measures across the bands during
travel, checks the face's slope separately and follows the light through
a long stop. In the quartet a thin hand-drawn highlight crosses the side.
Inspect it separately from the plain stone in the solo.

```sh
check_depth_picture depth/check-roll-light.py --colour "$COLOUR" \
  --earlier "$FIRST_ROLL" --current "$R/prints"
```

The changed surface is part of w11–w12, w16–w21, w24–w26 and w29–w30.
Their print identities include the shared source. Recheck motion across
all four groups and compare neighbouring frames before signing the ledger.

The two sides of the roll also have independent material and foot
checks. Set `SOLO_LIGHT` to the private w11 study's original
`check-light.py` as described in the [solo guide](../films/skeleton-dance/windows/w11/readme.md).
Run that unchanged detector on the first depth prints too. The moving
rib had lost its warm centre at 6900. Its intervening shadows remain
open in the corrected print.

```sh
check_depth_picture "$SOLO_LIGHT" "$R/prints/w11/picture.mp4" "$R/prints/w12/picture.mp4"
check_depth_picture "$F/windows/w12/check-step.py" --picture "$R/prints/w12/picture.mp4"
check_depth_picture "$F/windows/w12/check-fingers.py" "$R/prints/w12/picture.mp4"
```


## Assemble

```sh
timeout 3550 "$P" -B depth/edition.py --wait 900 --source "$SOURCE" \
  --calibration "$CALIBRATION" assemble --packages "$SELECTION" \
  --colour "$COLOUR" --prints "$R/prints" --screen "$R/silent"
timeout 2100 "$P" -B depth/compare.py --wait 900 --source "$SOURCE" \
  --prints "$R/prints" --panels "$R/panels" assemble --out "$R/comparison.mp4"
timeout 600 "$P" -B tests/joins.py --source "$SOURCE" \
  --assembly "$R/silent" --out "$R/check-joins"
```

Review the original, colour, depth, overlays, whole film and each cut
and continuation. Record the actual observations in the private ledger
only after that viewing. Follow the [editorial procedure](../docs/editorial.md).
A typed approval cannot be produced by a scoring program.

```sh
timeout 3550 "$P" -B depth/edition.py --wait 900 --source "$SOURCE" \
  --calibration "$CALIBRATION" check --packages "$SELECTION" \
  --colour "$COLOUR" --prints "$R/prints" --screen "$R/silent"
timeout 3360 "$P" -B sync-print.py --wait 900 --config "$TRACK" \
  --picture "$R/silent/review.mp4" --out "$R/full-orchestra.mp4"
```

The check verifies packet identity in all 30 pieces. The last command
takes the existing stereo performance without changing the silent H.264.
Keep both files locally. No director approval or distribution follows.
