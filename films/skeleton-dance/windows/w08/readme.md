# The answer • w08

The picture starts at global slot 4630 and ends just before 5280. It contains
260 photographed positions and 650 silent pictures. Both boundaries continue
the same shot. The twelve context drawings on either side stay outside the edit.

## Rebuild

Use the standalone project root, its [build requirements](../../../../engine/readme.md)
and the supplied private w08 assignment. The measured book was rebuilt with
Python 3.12.10, NumPy 2.5.5 and headless OpenCV 5.0.0. `P` names this Python
interpreter. `WORK` is the private production directory and `PACKET` is
the verified w08 folder beside `source.webm`. Set a separate study path for
a clean reproduction. Keep all output outside Git.

```sh
set -eu
umask 077
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
SOURCE="$PACKET/../source.webm"
STUDY="$WORK/w08-study"
export W08_CURVES="$STUDY/answer.curves"
timeout 160 "$P" -B engine/workflow.py --source "$SOURCE" check-packet w08 --packet "$PACKET"
timeout 120 "$P" -B engine/workflow.py --source "$SOURCE" story w08
timeout 160 "$P" -B serial.py 150 "$P" -B films/skeleton-dance/windows/w08/rebuild.py \
  --packet "$PACKET" --out "$STUDY"
```

The measurement tool checks the intact lossless original. It decodes into a
temporary directory and saves the private vector book only after checking its
SHA-256. An existing different book is never replaced. The player also checks
the complete byte sequence and curve structure on every cold start. Without an
explicit `W08_CURVES`, it looks under the exported `WORK` directory.

With the coordinator's unchanged comparison and a private series, use the
[editorial loop](../../../../docs/editorial.md). Keep previous passes.
Never re-use a scratch directory across revisions.

```sh
SERIES="$WORK/takes/w08"
FIRST="$WORK/baselines/w08.mp4"
timeout 2400 "$P" -B engine/workflow.py --source "$SOURCE" cycle w08 \
  --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24
```

Review the encoded performance, the previous print, local and whole
comparisons, timing and both joins before completing the new contributor
sheet. Keep unresolved issues open. Run the handoff check afterwards.

```sh
timeout 180 "$P" -B engine/workflow.py --source "$SOURCE" verify w08 --series "$SERIES"
```

## Drawing notes

- The source fixes the visible contour, recurring expressions, order of
  occlusions, holds and contacts. The long pull has eight five-drawing rests
  and then a four-position cycle. Follow each wrist across the centre stone.
  The twig moves independently and skips a position at drawing 1989.
- `measurements.py` isolates visible boundaries with separate local levels
  for fur, eyes, teeth and the pale drops. It uses matching exposures only
  for held parts. The environment estimate helps locate edges during
  measurement. It is absent from the book. Contours store ordered subpixel
  knots on the 488 × 360 camera, plus eye and grip registration.
- `movement.hpp` constrains the face, fist, moving wrist and planted feet.
  A topology change uses the nearer measured contour. The two edges share
  one lighting group during the pull. The timing of the free end and the
  bends through overlapping dark wood are animation judgments.
- The two bursts of stars, their short trails and the diverging strokes
  of the reply are hand-shaped. Their arcs are distinct from the fall of
  the pale spray and the expanding dark ring. Where the ring covers the
  performer it shares an outline with the remaining visible coat. The
  covered features return in their photographed order.
- At 2000 the leading droplet crosses the left lid. The tail rises over
  the tree at 2003 while the feet keep their earlier contacts. The last
  pale streaks on the back and hind leg depart after 2013. Follow the
  smaller mouth mark through the next turn and the narrow opening under
  the bent leg throughout the repeated pull.
- The left eye stays clear in drawing 2102. A streak crosses it at 2103.
  Keep the nose on the turning cheek and the elbow on the arm. Check both
  connections on every intervening frame, including 5264. The top ear
  remains solid as the dark stroke passes over the head. The last faint
  mouth marks belong to the face and move with it.
- The pilot supplies the cemetery, colour, paper and the returning arm
  cycle. On its first turn the far opening stays under the arm until 2108.
  A tail correction carries the first bend into the shared pose at 2110.
  Pass a `cats::Style` with `flat` and the individual cast switches to the
  player for unlit inspection. The print uses the default lit style.
- The shutter does not resolve every tooth separator or every individual
  hair against the trees. The dark spot in the eye at 2076 is preserved
  only on that drawing. No native 2160-line detail or hidden anatomy can
  be inferred from the source. No sound or publication is part of this take.
