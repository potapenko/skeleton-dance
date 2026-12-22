# Four faces

The rolling and catching action occupies frames 8501–8820. A cut at
8821 replaces the clearing with the closer slab. The last empty frame is
9141. The handles show the stripped owl and the wider cemetery respectively.
The film clock supplies the unequal two and three slot exposure intervals.

## Rebuild

Use the [film toolchain](../../../../engine/readme.md), the owner's private
w15 packet and its matching master, and the preserved earlier colour print.
Set `P`, `WORK` and `PACKET` as in the assignment. The extraction needs
the packet's lossless grayscale file. The player itself opens only a file
of signed spline coordinates. Preserve the following environment variable
in every shell running the projector, including diagnostic builds.

```sh
set -eu
umask 077
SOURCE="$PACKET/../source.webm"
SCENE=films/skeleton-dance/windows/w15
FIRST="$WORK/baselines/w15.mp4"
SERIES="$WORK/takes/w15"
mkdir -p "$WORK/w15-study" "$WORK/takes"
export PLAYPHRASEME_W15_CURVES="$WORK/w15-study/garden.curves"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
timeout 160 "$P" -B engine/workflow.py --source "$SOURCE" check-packet w15 --packet "$PACKET"
timeout 120 "$P" -B engine/workflow.py --source "$SOURCE" story w15
timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$SCENE/fit.py" "$PACKET" "$PLAYPHRASEME_W15_CURVES"
shasum -a 256 "$PLAYPHRASEME_W15_CURVES"
timeout 2400 "$P" -B engine/workflow.py --source "$SOURCE" cycle w15 --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24
```

When the processing slot is shared, use `take.py --wait 145` in place
of `engine/workflow.py` for the same four window commands. Allow the
extra queue time in the outer timeout. Keep a distinct `--scratch` directory
per projection revision and use the same block size for retries.

The expected SHA-256 of the private curve file is
`22a8c1adbf7feabc3aa4720cbd5c084476d50cc9a4017af6ad35a838738ce65f`.
The projector checks the complete file before using it. The fitter checks
the source planes, leaves an identical file alone and refuses to replace
a different construction. Keep drawings and media outside Git.

Inspect the numbered pass, fill its private editor sheet after viewing
the silent print and comparing the reference and the earlier print, then
run the contributor check from the project root.

```sh
timeout 180 "$P" -B engine/workflow.py --source "$SOURCE" verify w15 --series "$SERIES"
```

## Reading the movement

The crown and small background contours come from offline measurements.
Cairo builds the stone planes, stage lighting, vertebrae, rib loops, arm
tapers, fingers, apertures, dental cuts, jaw hinges and impact accents.
The camera is fixed within each shot. Only empty views contribute to the
landscape measurements. The surviving engraving is too faint to transcribe
with confidence. It appears as the original groups of interrupted strokes.

The head flattens on drawings 3406, 3422, 3438, 3454 and 3470. Its face
turns relative to the volume. The first contact is cropped on the right. The
second lands farther in. After the fifth, the head exits above. A neck
tip leads the shoulders and suspended arms out of hiding. The returning
head bends the neck and presses the shoulders down. The torso rises again
before it all slips below the back edge. No legs are exposed.

The first quartet appearances start on 3530, 3546, 3562 and 3578 in the
order upper right, lower left, lower right, upper left. The four return
together on 3594. The two drawings of each jaw state change together,
eight times from 3599 to 3628. The last closed drawing rests before the
withdrawal. The lower chain runs horizontally to the slab. Its linked
bones have no separately visible fingertips. Each upper chain descends
at an angle. The narrow corner of each cheek passes the bevel.

Pass `true` as the second argument of `assignment::Player` for the flat
drawing. The optional third argument selects visible performers by bit.
Use 0 for the set, 1 for the throw and catch, 2 and 4 for the upper
left and right, 8 and 16 for the lower left and right, or 31 for all.

## Local movement check

In addition to the standard case sheets, decode the two submissions with
the same camera grid. Use the current numbered print as `MOVIE`. The
following checks the empty intervals, the presence of the rolling head,
both openings through the release from the hold, and the precise alternating
bite on each face. A clock discrepancy in the older print should be visible.
Use the review sheets to inspect the clipped and turning faces separately.

```sh
timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$SCENE/check-motion.py" "$PACKET" "$FIRST" "$MOVIE"
```

The curve rebuild used Python 3.12.10, NumPy 2.5.5 and
opencv-python-headless 5.1.0.95. Projection used C++17 and Cairo 1.18.4.
Changing the curve fitting libraries can change a knot at the limits of
subpixel precision. Verify the private digest before projecting.
