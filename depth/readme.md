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
