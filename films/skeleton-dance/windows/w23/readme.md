# The mallets travel from ribs to skull

Window w23 covers [14069, 14747) on the film clock, 678 pictures at
60/1. Camera exposures [5622, 5893) belong to section 22. Use the
[percussion yard](../../units/percussion/readme.md) with the unmodified
global cue. The lower player faces right. The standing player is looking
down over the ribs. At entry the hands are separating vertically. The
cut follows the last tap, before any release or change of camera.

The arms alternate, come together and then open into a wide sweep.
At 14169 and 14179 look for the small fingertips under the round end
of the far stick. The next pose turns this end down over the ribs.
The near hand rolls the stick across the rib cage, past the cheek and
back. At 14299–14338 check the hand and the striking end independently.
The high hand holds its stick upright through this movement. After the
pair of taps on the skull, the hands rest while the lower head continues
to nod. The high and low sounds suggest a played instrument. The source
edition controls the movement.

## What drives the picture

- The private study records joint centres, grip directions, thicknesses,
  holes, tooth marks, timing and the order of returning poses. It reads
  the supplied camera plates, including the surrounding drawings. Its
  private annotations and pencil repairs are specific to this edition.
- The drawing pack contains closed cubic paths, articulation points and
  indices into independent pose sequences. The projection needs that
  pack and the C++ sources. It reads no images or movies. Cairo fills
  the paths on the 488 by 360 camera plane at the requested resolution.
- The forearm bends between elbow and wrist. The club turns about the
  grip, including the short view of its end as the two hands pass.
  Transverse bone width is independent of axial stretch. The shin bends
  toward a fixed support while the vertebrae take up the movement of the
  pelvis. These are choices for the intervals between filmed drawings.
- The photographed double position of the far wrist on 5816 occupies
  just that exposure. The horizontal break across 5671 and the low
  density on 5832 obscure parts of otherwise returning poses. The
  visible supports and adjacent returns determine those contours.
  On 5677 I read the small round spot apart from the two tapered
  marks as wear. Its origin remains uncertain.
- On 5631 and 5643 the player turns under the passing arm. Follow
  the outline above the arm and the chest below it independently.
  A small dark wedge opens below the shoulder. On 5644 and 5654 the
  upper rib turns up at the bottom of this wedge. Keep that short
  return separate from the narrow mark beside the cheek.
- A stationary light gives a soft rim to the projected surfaces. The
  forehead, tooth rows and chin share an ivory field. Follow the light
  across the lower forehead and planted hands at the entrance. Only
  the ribs under the working hand lose some direct light on the downstroke.
  The ground and the contact shadows stay stationary. Hiding the actors
  leaves the entire yard.

This is the silent window for assembly. The later film-wide colour
pass works from C++ drawings. It has its own screening under
[picture D10](../../../../docs/specs/picture.md).

## Private rebuild

Use the environment and tools in the [engine guide](../../../../engine/readme.md).
From the film root, export the verified assignment folder as `PACKET`,
the private production folder as `WORK` and the supplied Python executable
as `P`. Check pressure and free space before each processing stage.
The paths below are private. Keep them outside Git.

The camera study used Python 3.12.10, OpenCV 5.1.0, NumPy 2.5.5
and FFmpeg 8.1. The projection used Apple Clang 21.0.0 in C++17
mode and Cairo 1.18.4. The hashes in [validate.py](validate.py) pin
the measurements and the result independently of the software versions.

```sh
set -eu
umask 077
export PACKET WORK P
D=films/skeleton-dance/windows/w23
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w23.mp4"
SERIES="$WORK/takes/w23"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" check-packet w23 --packet "$PACKET"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" story w23
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/validate.py" --packet "$PACKET" --rebuild
```

The study directory `$WORK/w23-study` must contain the private scripts
`build.py`, `bezier.py`, `measure.py`, `isolate.py`, `retouch.py`, `grips.py`,
`phrasing.py` and `ledger.py`, the measured `swing.txt` and `ticks.txt`
and the observation ledger `counts.json`. The ledger records the
visible runs and occlusions along the measured strips. The rebuild
checks all eleven inputs, the original camera stream and the timeline.
It compares a fresh pack with the expected digest before installing
a missing `poses.bin`. Only `poses.bin` is needed by the compiled
player. The C++ loader rejects changed bytes at startup.

## Projection and review

Choose fresh temporary storage for the probe. Set `REVISION` to a new
local tag for each distinct projection. Preserve the earlier print
and scratch directory. Resume only the same revision, packet, private
inputs and block size.

```sh
R="$(mktemp -d "${TMPDIR%/}/mallets-XXXXXXXX")"
SCRATCH="$WORK/w23-study/blocks-$REVISION"
timeout 1070 "$P" -B serial.py --wait 900 150 c++ -std=c++17 -O2 -Wall -Wextra -Werror \
  "$D/study.cpp" $(pkg-config --cflags --libs cairo) -o "$R/study"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/continuity.py" \
  --packet "$PACKET" --study "$R/study"
timeout 3350 "$P" -B take.py --wait 900 --source "$SOURCE" cycle w23 \
  --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$SCRATCH"
```

The probe takes `global-frame drawing step interval` on each input line
and writes BGRA samples. Modes are `set`, `player`, `partner`, `sticks`,
`near`, `far`, `flat`, `flat-yard` and `lit`. Inspect both sides of moving
overlaps, the incoming join with w22 and the separate views at the cut to w24.
Check the gradual fields on both crowns and the clearing before and
after encoding. Compare the complete movement with the original.

The first crown check uses the largest connected patch of bone
above the arm. On 5631 the sloping edge of the marker contributes
three isolated highlights in the same crop. Inspect 5629–5633 to
see the arm pass in front of that edge. Keep the full crop on the
review sheet. On the other head turn inspect both sides of 5643,
including the brief exposure of the dark area below the shoulder.

Set `PASS` to the numbered directory created by the cycle. The private
comparison shows source and earlier colour above, a half-opacity overlay
and the decoded candidate below. The source follows its original
exposures. The delivered picture and this comparison are silent.

```sh
timeout 1160 "$P" -B serial.py --wait 900 240 "$P" -B "$D/comparison.py" \
  --packet "$PACKET" --baseline "$FIRST" --candidate "$PASS/print/picture.mp4" \
  --out "$PASS/comparison.mp4"
```

Inspect the registered sheets and actual movies. Follow the
[editorial procedure](../../../../docs/editorial.md). Record the
contributor's observations in the new private `review/editor.json`.
Keep open findings with the series across repairs. A local verification
does not establish the assembled joins or director approval.

Set `OUTGOING` to the neighbouring w22 `print/picture.mp4` used for
the entrance check. Keep each `render.json` beside its own movie.
The check reads the last two pictures of w22 and first six of w23.
It measures the flower and stone separately from the bones. Compare
the two crowns, lower jaw, supporting legs, feet and hands away from
the ink. Each patch has to hold its own colour through the first four
incoming frames. Follow both heels, both sets of toes and the clipped
hand through the next two frames as well. The rear feet overlap, so
the edge of the nearer foot cannot establish the far contact.
At 488 by 360 compare the three tips on the nearer foot again. A thin
line can survive at full resolution and disappear when two rows are
averaged. Across columns 298 through 307, count the bright intervals
above the local midpoint. Also check the dark return on row 317
throughout the picture.

At a height of 265 camera units the six lower rib returns present
eight bright runs. The left two turn back into the section. Compare
their widths on seven horizontal cuts through the clear cage before
the hand covers it. A brighter exposure of the same position once
widened the light strips and closed part of the first gap. The exposed
entrance drawing supplies those curves. Inspect the crossed grips,
drop and three later passes over the same arches in the movie.

```sh
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/entrance.py" \
  --outgoing "$OUTGOING" --incoming "$PASS/print/picture.mp4"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" verify w23 --series "$SERIES"
```
