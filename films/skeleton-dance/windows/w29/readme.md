# Four dancers run home

This C++17 scene covers film frames [18111, 18989) in *The Skeleton
Dance*. The rooster cuts away. The four dancers check the sound, break
formation, collide and fall apart. Four skulls settle on one running
body. The camera follows it into the dive. Leave the last bones above
the open grave.

## Private inputs

Use the owner's verified WebM, its w29 packet and the fixed 878-frame
earlier print. Keep the packet, all curve books, intermediate builds,
visual evidence and renders private. Use the existing film clock and
the [procession](../../units/procession/readme.md) controls, including
the [lawn](../../units/lawn/readme.md). The procession camera runs
independently of the dancers' holds. The open grave has a fixed drawing
relative to the camera stop at 7588. The shot includes neither its
subsequent closure nor a dependency on the next window.

| Input | SHA-256 |
| --- | --- |
| Supplied WebM | `3800e7ff02f28aac8f9f093fd413ac76bca7350e7929cbd167e99d9188f3f00b` |
| Private FFV1 interval with handles | `9eef5deb17fbc8ee3ae5df6a88131c6491ef1b1194ebea686fbf25bda568d384` |
| Earlier print | `9e4456cc46790df7bcf35d04e5f808dd70795d5b9fb4d722c593424b4b6ad6ed` |
| `lawn-study/survey.bin` | `645e2bc05d7da2d297a677f1a3633414a8903f2314a39eec4a920159af61a5a9` |
| `procession-study/camera.bin` | `2e4f09677f3d5f12fbdb94c2da9b8bb81b8540acf59a4bf0fa51cd01c6742b8a` |
| `w29-study/score/run.curves` | `a195a8a59b19ccb32d70799f23b6baf8f1f1f09f61e9d0f17062166e4cbbe06d` |

The production reader uses `$WORK/w29-study/score/run.curves` by default.
The two shared books keep their normal names under `WORK`. The
calibration used Python 3.12.10, NumPy 2.5.5 and headless OpenCV 5.1.0.
Projection used Cairo 1.18.4, libswscale 9.5.100 and libavutil 60.26.100.
Check the regenerated book against the digest above before using a
different measuring toolchain.

## Rebuild

Use the compiler, Cairo, libavutil, libswscale, pkg-config, x264, FFmpeg,
ffprobe, GNU timeout and private Python described in the
[engine guide](../../../../engine/readme.md). Run from the film root.
Set `P` to that Python executable, `PACKET` to the private assignment
and `WORK` to the production directory with the two registered controls.
Set `OUTPUT` to a new absolute directory outside the checkout. Keep the
same scratch for a retry only when code, inputs and block size are unchanged.
Run one job at a time. The memory guard can stop a stage. Check pressure
and free space again before resuming.

```sh
set -eu
umask 077
export WORK
D=films/skeleton-dance/windows/w29
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w29.mp4"
SERIES="$OUTPUT/takes"
mkdir "$OUTPUT"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$OUTPUT"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" check-packet w29 --packet "$PACKET"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" story w29
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/prepare.py" \
  --packet "$PACKET" --out "$OUTPUT/score"
export PLAYPHRASEME_RUN_HOME="$OUTPUT/score/run.curves"
timeout 3350 "$P" -B take.py --wait 900 --source "$SOURCE" cycle w29 \
  --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" \
  --block 24 --scratch "$OUTPUT/blocks"
```

For a clean run `PASS` is `$SERIES/pass-0001`. On a restart or correction
use the current numbered pass. After measuring the candidate, inspect
the [parts, whole frames and movement](../../../../docs/editorial.md) and
record the actual contributor's observations in that pass's private
`review/editor.json`. Keep the earlier proofs and open notes. Only the
owner can approve the film.

```sh
timeout 1350 "$P" -B serial.py --wait 900 435 "$P" -B "$D/compare.py" \
  --packet "$PACKET" --baseline "$FIRST" --picture "$PASS/print/picture.mp4" \
  --out "$PASS/comparison.mp4"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" verify w29 --series "$SERIES"
```

The four quadrants show the original and earlier print above, the
registered half-opacity overlay and C++ print below. The source keeps
its photographed cadence. An exposure's original millisecond stamp
is rounded only after restoring its global offset.

## Measuring and acting

The survey separates the moving paper and pen marks from the lawn.
Returns are registered within the same photographed pose for measuring
faint features. A bright rail reappearing through a profile belongs
to the set. The contour inventory gives ordered knots, position, size,
turn directions and internal openings. The exposure list records reuse,
offset and the independent marks above the listening heads. The
projector reads only vector knots, exposure indices and motion controls.
It checks the drawing book before painting a frame.

The two exposures 7587 and 7588 show the same drawing. The measurement
of the arch uses both readings. For the final held contours, `held.py`
uses the clearer reading on the right handle of the w29 packet. The
profile, its sockets and jaw dividers have a separate pass beneath the
ribs. At that pose `handoff.hpp` follows the tangent lengths, pen widths,
toe tips and two light fields at the start of w30 at `e4f21fe`. The
player draws the hold at 18986–18988. It uses no neighbouring program
or drawing book. The movement resumes within the next window.

The cast starts in screen order. Use the contacts of the two closer
pairs of feet separately from the smaller, more distant ones. The rear
players show the backs of their heads as the outer ones run toward
the camera. After the collision the drawing no longer establishes which
loose bone belonged to which dancer. A shared layer carries the heap.
When the four skulls are again distinct, follow the one nearest the rib
cage, the next two and the leading head in that order. Do not assign
a hidden socket, reflected point or tooth to a worn or obscured edge.

The C++ motion guides constrain joints, grips, the swing of the feet
and the changing arc of the spine. The photographed poses set the
extremes. A change in the overlap order has its own drawing. Neither
the motion between anchors nor the light falling across a bone is a
measurement of the original artist's physical parameters. `Player::study`
accepts `flat`, `solo1` through `solo4`, `roll` and `set` to inspect the
geometry, individual visible parts, the paper roll alone or the set
including the open grave.
The solo studies follow the visible parent contours of the separate
dancers. After reassembly the four views isolate the head positions
within the unlit stack. An aperture can include part of an adjoining
neck, especially where two heads have one outer contour.

At the turn, use the independently observed roots and tips in
`turns.py`, `swing.py` and `wrists.py`. Each finger follows the local light
crest between ink edges. On the far pair, check that the film resolves
a crest at the candidate position. Keep a covered digit hidden. Wrist
positions in the book constrain the hand between drawings only where
there is a measurement on both ends of the movement.

## Local controls

Run the following with the same environment and the newly measured
book. The census records ordered crossings on both sides of a nominated
part in camera coordinates. Count a digit from the original outline and
its return. A single line can meet a different arm or more than one rib.
The number of line crossings alone cannot settle that reading. The
unlit test keeps the dim outer hands, long toe divisions, right crown,
open rail, swept wrist, star at the trunk, trailing foot and area above
the lid under separate observations. Compare saved earlier unlit folders
by passing their paths to `retakes.py` before the latest one.

```sh
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/census.py" \
  "$PACKET" "$OUTPUT/sections.csv"
timeout 1070 "$P" -B serial.py --wait 900 150 c++ -O2 -std=c++17 -Wall -Wextra -Werror \
  "$D/measure.cpp" $(pkg-config --cflags --libs cairo) -o "$OUTPUT/measure"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/expose.py" \
  "$OUTPUT/measure" "$PACKET" "$OUTPUT/unlit"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/retakes.py" "$OUTPUT/unlit"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/fingers.py" \
  --picture "$PASS/print/picture.mp4" --out "$OUTPUT/fingers.csv"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/sockets.py" \
  --score "$OUTPUT/score" --baseline "$FIRST" --picture "$PASS/print/picture.mp4" \
  --out "$OUTPUT/eyes"
```

The finger check looks for independent light runs below the eight
wrists on the returned lean and under the four receding wrists at
18418. Inspect the adjacent frames for a stray reflection or a break
in a forehead against the fence. Check the receding shin through all
five returns at the edge. The last command follows all four white crowns
and dark sockets on every slot [18611, 18932) through the stamp and gallop. Check the first
launch and subsequent rotations separately as the sockets move underneath
the cranial vault. Read the projected heel relative to the rolling grass
and the final skull relative to the fixed lip. Inspect the incoming printed
frame 18989 and the first in-between at 18990.

For the join between the two final prints, set `NEXT` to the incoming
w30 picture. The check compares each of the last three decoded pictures
with 18989 in eight regions and checks that the profiles move at 18990.
Inspect the upper legs and the three near tips separately from the
arched spine. Verify that the dark gaps reach the same rib edges.
Compare the three remaining head regions independently in `ink.csv`.
The columns in `ink.png` show the negative and its measured regions,
then the print and its regions. Green marks the bone. Red marks adjacent
ink and blue marks dark openings. The first moving frames cross these
fixed regions before the negative switches to the next drawing.

```sh
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/join.py" \
  --packet "$PACKET" --picture "$PASS/print/picture.mp4" --next "$NEXT" --out "$OUTPUT/hold"
```

The crossing tests in `fingers.py` also examine the seven light patches
between the domes and fence at 18494–18511. At 18521 a band of shade
reduces the brightness of a rear skull. Follow its pale upper arch and
dark socket independently. The local shadow uses a separate elliptical
wash clipped to the moving bone surface.

For a comparison on a busy machine the two colour inputs can be scaled
separately into private FFV1 streams first. Use the same field size and
area sampling as in `compare.py`. Set `CACHE` to a new private folder.
Repeat the pressure and disk check before starting each job.

```sh
mkdir "$CACHE"
scale='scale=976:720:flags=area:out_color_matrix=bt709:out_range=tv,format=yuv420p,setsar=1'
for name in prior take
do
  input="$FIRST"
  if [ "$name" = take ]; then input="$PASS/print/picture.mp4"; fi
  timeout 1070 "$P" -B serial.py --wait 900 150 ffmpeg -nostdin -v error -xerror -n \
    -filter_threads 1 -filter_complex_threads 1 -threads 1 -i "$input" \
    -an -vf "$scale" -threads:v 1 -c:v ffv1 -level 1 -g 1 -slices 1 \
    -fps_mode passthrough -color_range tv -color_primaries bt709 \
    -colorspace bt709 -color_trc bt709 "$CACHE/$name.nut"
done
timeout 1380 "$P" -B serial.py --wait 900 435 "$P" -B "$D/compare.py" \
  --packet "$PACKET" --baseline "$CACHE/prior.nut" --picture "$CACHE/take.nut" \
  --out "$CACHE/comparison.mp4"
```

### Contact before the collision

At 18521 inspect the shaded arch and socket. At 18522 trace the dark
separating edge where the nearer vault covers part of that eye. One
contour crosses in front of the other. The transparent triangular
wedge on the earlier print indicated a fill-order error. To compare
this contact with the preserved faulty pass, set `EARLIER` to that
pass's full-size picture. Both pictures must start at 18111.

```sh
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/contact.py" \
  --before "$EARLIER" --after "$PASS/print/picture.mp4" --out "$OUTPUT/contact"
```
