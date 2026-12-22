# Acrobats · w20

Project global slots [12197,12848) at 60 Hz. Use original exposures
[4874,5134). Drawing 5134 is a motion target only. Neither adjoining
exposure belongs in this movie. Keep this assignment silent.

The grip is closed on entry. The legs extend over the inverted partner
as the supporting head lifts and flattens. A shorter bounce interrupts
the longer cycle. At 5055 the free hands spread to catch the other feet.
A second grip makes the pair into a wheel. Its outline repeats after
half a revolution, with the partners exchanged. The upper grip opens
first. After the release the right dancer lands, folds and overturns.
Watch the fingers of the left dancer pass across the shins before
closing at the next boundary. The camera holds twice during the action
and reverses as the partners set off again.

## Inputs

Keep the verified FFV1 negative and timeline from the assigned packet.
The private `w20-study` directory holds the operator's `survey.txt`
(anatomical landmarks), `set.txt` (places where exposed stone, rail,
tree or grass meets an actor) and `marks.txt` (readings of fine surviving
strokes). The last two also identify fine parts isolated for hand work.
These field notes and the resulting drawing data must stay with the
private project. The source tree alone cannot reproduce the film.

`survey.py` checks the original and clock. It measures the two sides of
each visible band, registers repeated drawings using filtered graphite
detail and separates the paper, ink pockets and internal openings.
Only the same original pose supplies a return. The hand survey guides
the search. A hidden joint does not add a bone. `features.py` records
individual light and dark runs, their positions and widths on both
performers. A scan crossing a contiguous hand does not establish the
number of hidden fingers. The negative does not resolve all the tooth
separations or a pupil inside a black eye socket.

The projection reads only joint controls, curve knots and registration
from the checked private book. `score.hpp` follows the two identities
through the wheel. `motion.hpp` uses the actual intervals of the film
clock. Each intermediate drawing has one visible set of strokes.
Rotations around the measured joints transport the closer pose, sharing
a displacement field through contact and separating on release. The
intermediate bends and timing of changes in overlap are inferred.
`figures.hpp` constructs cubic paths, including
interior openings. `light.hpp` shades the projected enamel in the same
field across the skull, teeth and jaw. The stationary rounding pattern
applies only to enamel. The shared [procession](../../units/procession/readme.md)
paints the cemetery before either figure. No screen coordinate of a
performer is compensated a second time for camera travel.

## Rebuild

Use the [production environment](../../../../engine/readme.md) with
C++17, Cairo, FFmpeg, libswscale, libavutil, x264, Python 3.12,
NumPy 2.5.5 and headless OpenCV 5.1.0. Use an existing production
volume with the private field notes, the lawn survey, the procession
camera and the fixed previous print. Run from the film checkout with
`P`, `PACKET` and `WORK` set by the coordinator. Use a fresh private
directory for `R`. The CPU lane is shared. Run each stage in order and
check memory and free space before heavy work.

```sh
set -eu
umask 077
export WORK
W=films/skeleton-dance/windows/w20
SOURCE="$PACKET/../source.webm"
D="$WORK/w20-study"
FIRST="$WORK/baselines/w20.mp4"
SERIES="$WORK/w20-study/registered/w20"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" check-packet w20 --packet "$PACKET"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" story w20
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$W/features.py" "$PACKET" "$D" "$R/transects.jsonl"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$W/survey.py" "$PACKET" "$D" "$R/balance.bin"
export PLAYPHRASEME_BALANCE="$R/balance.bin"
timeout 3350 "$P" -B take.py --wait 900 --source "$SOURCE" cycle w20 \
    --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$R/scratch"
```

The normal book is `$WORK/w20-study/balance.bin`. Compare a rebuild
with that copy before reusing a print. To inspect individual figures,
compile `study.cpp` with C++17 and Cairo under the same CPU guard.
Pass a scale from 1 to 6, a visibility value (1 for the incoming rider,
2 for the incoming carrier, 3 for both), and 0 for flat or 1 for lit.
Standard input is the 261 integer slot offsets from `timeline.csv`,
relative to 12197 through the first unowned exposure, then the global
slots to study. Standard output is raw BGRA on a plain field.

Use `TAKE` for the exact pass directory printed by the cycle. Inspect
the synchronized desk print at speed, then step the joins, grip changes,
faces, foot clearances and every nominated part and whole-frame view.
The centre of the wheel exposes the actual moving set. In the difference
panel a bright rail can also pass the paper threshold. Check its position
against the isolated stage and original. Record the actual observations
in the private editor sheet before verification.

```sh
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$W/compare.py" \
    "$PACKET" "$FIRST" "$TAKE/print/picture.mp4" "$R/comparison.mp4"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" verify w20 --series "$SERIES"
```

The original assessment stays under `$WORK/takes/w20`. For assembly,
use the [registered selection](../../../../readme.md#selecting-recalibrated-takes)
with `--registered w20 "$WORK/w20-study/registered/w20"`. Keep the
original and the registered series together. Only the selector for
the negative at the first low wrist changes. The far finger measures
124 on the individual exposure, with a neighbouring valley at 117.
The original selector used the brighter reading of the repeated pose.
Use the midpoint of the local peak and valley on the individual
drawing. Preserve the print selector, three distinct bands and the
one-pixel limit on each edge. Keep the original negative control
and inspection of all fourteen returns with the private film.

The contributor check covers this window. Final splice agreement needs
the actual prints on both sides and the assembly screening.

## Additional controls

Build the diagnostic once for this exact revision and compare every
decoded slot with the interior of the unlit drawing. The proof also
reports frame-to-frame changes and checks each recurring support wrist.
The row of dark runs next to the spread fingers and the narrow toes
must stay distinct. A missing pale hand can leave the larger silhouette
score almost unchanged.

```sh
timeout 1070 "$P" -B serial.py --wait 900 150 c++ -std=c++17 -O2 -Wall -Wextra -Werror \
    "$W/study.cpp" $(pkg-config --cflags --libs cairo) -o "$R/study"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$W/check-print.py" \
    "$PACKET" "$R/study" "$TAKE/print/picture.mp4"
```
