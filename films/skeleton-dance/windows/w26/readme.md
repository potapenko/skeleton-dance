# The split

Section 25 owns [16309, 16759) on the 60 Hz clock. Keep the 12 drawings
before and after [6517, 6697) out of the print. The violinist still leans
over the cat at 6516. Cut straight to both palms on the knees. At 6696
the left hand has gone partway through the top edge. Hold that last
drawing for two slots. At 6697 the two players and a raised mallet
replace the soloist.

## Reading the beat

The performer brings the knees and palms together, reverses the overlap
and pulls outwards. The long diagonal resting on the left foot passes
over the one resting on the right. The arm from the left of the screen
stays in front at 6521, goes behind the other at 6523 and returns to
the front at 6524. On the release the hand at screen left stays with
the shoulder at screen right until the hands pass the belt. Read the
return at 6577–6581 from that second shoulder. The low grip separates
before both arms rise. The knees then swivel under a high, rolling
pelvis. The fingers graze first one side of the hip and then the other.

The first wide cross lasts through 6528. Each return has its own
registration. The first lift continues through a right-facing profile,
a kick, splayed toes, a left-facing profile and a high closed grin.
The arms open, descend and find the knees again. The second lift stops
on the high grin. The abrupt darkening at 6651–6652 also affects the
field. Compare the other exposures of the same clasp to read the ink.
The isolated dark stroke across the left shin at 6600 is absent at
6696 and on either side of 6600. I read it as damage.

The listening reference contains rising and falling tones against
short repeated attacks. There is a brief dip between the two groups.
The stretching motion seems to answer the high slides. This reading
does not set the pose times.

## Owners

* [Blocking](blocking.py) names the search regions, the two shoulder
  chains, the two planted ankles and the unrolling fingers. The signs
  and extra searches through the turns are artistic decisions.
* [Calibration](prepare.py) measures shaft profiles and closed contours
  in the supplied negative, and measures the registration of returns.
  The private landmark book retains the two sockets, the nose, the
  opposing tooth profiles and the exposed strips of the cage and pelvis.
  Only the projected edges are evidence. There are no visible pupils or
  glints. At worn bridges and overlaps count the distinct marks first.
* [Motion](book.hpp) reads the private numeric controls and evaluates
  positions at absolute time. [Articulation](articulation.hpp) carries
  each bow between its hinges. Fingers turn around their palm. The
  aperture of the mouth changes with the observed drawing. One field
  of [enamel](enamel.hpp) lights both tooth rows.
* [The player](program.hpp) paints the [moving set](../../units/procession/readme.md)
  before the dancer. The set uses the [lawn](../../units/lawn/readme.md)
  and its own vertical movement. The dancer is already in camera space.
  The measured set height changes from +11.5625 at 6517 to −6.3125
  at 6556–6558 and settles at +12.1875 from 6575.

## Rebuild

Use Python 3.12 with NumPy 2.5.5, OpenCV 5.1.0, FFmpeg and ffprobe.
The projector uses C++17, pkg-config, Cairo 1.18.4, libavutil,
libswscale and the x264 CLI. Use the film project root. Supply the
owner's packet as `PACKET`, private production root as `WORK` and
interpreter as `P`. The previous print is the fixed w26 baseline.
The read-only stage inputs are `lawn-study/survey.bin` and
`procession-study/camera.bin` under `WORK`. Follow the stage guides
above if they need to be rebuilt. Choose a fresh private directory
`R` for a clean test and retain a single series for later corrections.

```sh
set -eu
umask 077
export WORK
D=films/skeleton-dance/windows/w26
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w26.mp4"
SERIES="$R/takes"
SCRATCH="$R/blocks"
export PLAYPHRASEME_SPLIT="$R/measurements/split.bin"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$R"
timeout 1070 "$P" -B take.py --wait 900 --source "$SOURCE" check-packet w26 --packet "$PACKET"
timeout 1030 "$P" -B take.py --wait 900 --source "$SOURCE" story w26
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/prepare.py" \
  --packet "$PACKET" --out "$R/measurements"
timeout 3350 "$P" -B take.py --wait 900 --source "$SOURCE" cycle w26 \
  --packet "$PACKET" --baseline "$FIRST" --series "$SERIES" --block 24 --scratch "$SCRATCH"
```

The book contains 41 blocking keys, one registration for each of 180
source exposures, the articulation profiles and separate private curves.
The production player defaults to `$WORK/w26-study/split.bin`. It rejects
a different checksum or length. Keep the edition, book, measurements
and review outputs private. The projector needs neither FFV1 nor OpenCV.

## Inspect

Build [the observation bridge](inspect.cpp) under the same CPU reservation.
Feed it lines of four integers, one per observation. Each line gives the
global slot, drawing, step since the anchor and length of its exposure
in slots from timeline.csv. The output is tightly packed BGRA on a
little-endian machine. Select `flat`, `torso`, `bone`, `set` or `picture`.
Check a cold start at an intermediate pose. Compare both sides of a
24-slot encoder boundary and the held final pair. Inspect the moving
picture and the automatic nominations in the review directory. Mark
uncertain observations as such.

The following example uses the first completed print. Point `PASS` to
the actual latest pass. The silent comparison has three columns in order
from left to right, original exposures, previous colour print and current
projection. Review the individual measurements, interiors of the head and
set, the moving comparison and both cuts before writing any observation.
Follow the [editorial loop](../../../../docs/editorial.md) for repairs.

```sh
PASS="$SERIES/pass-0001"
timeout 1070 "$P" -B serial.py --wait 900 150 c++ -O2 -std=c++17 \
  "$D/inspect.cpp" $(pkg-config --libs --cflags cairo) -o "$R/inspect"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/comparison.py" \
  --packet "$PACKET" --baseline "$FIRST" --picture "$PASS/print/picture.mp4" \
  --out "$R/comparison.mp4"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" verify w26 --series "$SERIES"
```

## Timing and calibration checks

The reference starts on a millisecond timebase. In this packet drawing
6505 starts at 271313 ms, or 16278.78 on the picture clock. Counting
pictures from 16279 after rounding loses the zero tick expected by the
trim. The comparison explicitly pads the origin before trimming and
checks its left column against the exposure sheet through slot 449.
Passing a frame count alone cannot detect an early cut to the mallets.

The [controls](review.json) use local slots. At the clasp the surrounding
grass can be as bright as the fingers. Locate the stacked plates and
measure the leading palm separately. Measure the crossing at the belt
before the long digits reach the lawn. A separate patch catches a
second break in the outgoing finger. At the extreme right reach the
fingers pass in front of pale stone. Follow their edges. Inspect the
wider case even when a small crop passes. Check the two rib and spine
returns, both cropped fingertip passages and the two movements of
the forward-facing toe fan.

Private inputs use these SHA-256 digests.

| Input | Digest |
| --- | --- |
| Owned source edition | `3800e7ff02f28aac8f9f093fd413ac76bca7350e7929cbd167e99d9188f3f00b` |
| Packet original.mkv | `7a790be563f791e0c1d64a65f723958e2d2689acb341b0de9740959902dab1aa` |
| lawn-study/survey.bin | `645e2bc05d7da2d297a677f1a3633414a8903f2314a39eec4a920159af61a5a9` |
| procession-study/camera.bin | `2e4f09677f3d5f12fbdb94c2da9b8bb81b8540acf59a4bf0fa51cd01c6742b8a` |
| w26-study/split.bin | `684ce5c915a811d7e03e1c0513003e4235a88dfffcc377075006dd7dbea7e362` |
