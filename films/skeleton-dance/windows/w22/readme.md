# First strikes

This player owns 583 silent frames of *The Skeleton Dance* (1929), from
13486 through 14068. It uses the film clock for the cut at 5389 and the
continuing gesture into drawing 5622. Only the left side of that join is
in the print. The next drawing supplies a tangent, never an extra frame.

## Read the action

The player first pulls the other skeleton up by the hips. Both feet stay
down. The hand slides past the tail, the fingers wrap the two thighs and
the bones come free on 5418. The short lower legs remain upright. The
second dancer falls back onto them. The player turns to face us with an
open jaw and sticks out on either side. Watch the knees and wrists together.

The descending end reaches the back of the skull at 5478. It reaches the
raised ridge at the neck on 5479 and remains there on 5480. The precise
junction is covered. At 5481 there is no longer a doubt that the end is
over the ribs. It slides left, then leaves as the other hand takes the next
stroke on 5485. That end clears the back at 5487. The return through
5575–5579 has the same near stroke but a different far wrist. The short
roll before it repeats the arms on 5569 and 5570 with a wider stance.
The last crossing sets up another downward swing. The historical pitched
taps help locate this passage. The drawings control the contacts.

## Source and private inputs

The public files contain the player, the measurement process and the review
questions. The supplied WebM, packet, camera annotations, fitted curves,
prints and observations must stay private. Use the contributor's verified
w22 packet with its original FFV1 camera samples and film timeline. The
[percussion yard](../../units/percussion/readme.md) is the only shared set.
The player needs no video, image file, stored coverage plane or SVG at run
time.

Export WORK to a private production directory. Only
`$WORK/w22-study/first-strikes.curves` is needed to project this window.
To rebuild the book, place the seven annotation files from the private
handoff in `$WORK/w22-study`. They are `joints.txt`, `lower.txt`,
`overlaps.txt`, `trails.txt`, `touches.txt`, `extremities.txt` and
`occlusion.txt`. They describe screen-space attachments, exceptional
ownership at crossings, candidate motion marks and the narrow extremities.
The marks cannot be recovered from a catalogue title. P points to the
production Python 3.12 with headless OpenCV 5.1.0 and NumPy 2.5.5.
Use FFmpeg with FFV1, a C++17 compiler, Cairo, libswscale, libavutil,
pkg-config and the single-threaded x264 workflow in the
[technical guide](../../../../engine/readme.md).

From the project root, reserve one CPU job at a time. Check memory pressure
and free space before each stage. Set PACKET to the first-strikes packet
containing packet.json, original.mkv and timeline.csv. Its parent holds
the supplied source.webm.

```sh
set -eu
umask 077
export WORK
D=films/skeleton-dance/windows/w22
STUDY="$WORK/w22-study"
SOURCE="$PACKET/../source.webm"
SERIES="$WORK/takes/w22"
FIRST="$WORK/baselines/w22.mp4"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" check-packet w22 --packet "$PACKET"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" story w22
BOOK="$STUDY/first-strikes.curves"
OUT="$BOOK"
if test -e "$BOOK"; then
    OUT="$(mktemp -d "$STUDY/rebuild-XXXXXXXX")/first-strikes.curves"
fi
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/curves.py" \
    --packet "$PACKET" --study "$STUDY" --out "$OUT"
if test "$BOOK" != "$OUT"; then
    cmp "$BOOK" "$OUT"
fi
```

The builder refuses to overwrite a book. With a book already in place
the commands compare a separate rebuild byte for byte. The player checks
the format, clock, exposure ranges and hash before drawing.

For a new take reserve a fresh SCRATCH on the private volume. Keep the
same directory on a restart with the same projection code and inputs.
The earlier colour file is always the baseline. Never replace it.

```sh
timeout 3350 "$P" -B take.py --wait 900 --source "$SOURCE" cycle w22 \
    --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" \
    --block 24 --scratch "$SCRATCH"
```

Inspect the latest review against the original, the earlier print and
actual motion. Write fresh observations to its editor.json. Keep each
failed version, finding and new recheck. After inspection run the local
verification command.

```sh
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" verify w22 --series "$SERIES"
```

## Drawing and movement

- camera.py checks the decoded planes against the master sample. poses.py
  distinguishes twos, the longer grips and the two versions of the sweep.
  A similar position above the waist cannot establish a leg pose.
- calipers.py measures local flanks from each exposure. curves.py records
  the enamel boundaries and the comic ink separately. On worn toe and
  finger lines the measured widths and tips in the private annotations
  take precedence over a simple luma cutoff. Visible portions of an
  occluded shape stop where they disappear. The exposed crossings
  determine which figure owns each mark.
- score.hpp reads only the private knots, handles and joint coordinates.
  gesture.hpp moves the nearest drawing with the elbow, wrist, grip and
  free end. Bends at the knees control the height of the pelvis. The
  screen-space amount of flexion and the short arc through each reversal
  are animation choices. Each original anchor keeps its measured contour.
- The same stage paints the clearing on every frame. The support and
  player can be checked separately with View::Partner and View::Player.
  View::Flat shows them together. View::Set shows the empty yard.
  The two arms cross in projection and a shaft can disappear behind a
  palm for one exposure. Preserve that event even during an isolated test.
- lighting.hpp evaluates light inside the curves. The same head field
  covers both parts of the jaw. A short roll comes from the generated
  silhouette. Fixed rounding variation follows camera coordinates.
  The comparative warmth, contact shadows and direction of light are
  choices made for the colour print.

## Local regression check

Use the actual silent MOVIE from the selected pass. This independent
measurement compares the previous colour treatment with the same film
positions. It checks the opening between the upright legs, the repeated
run count through the rib cage, the foreground fingers, the lit forehead
and the steady field behind the hands. It does not judge the performance.

```sh
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/check.py" \
    --packet "$PACKET" --baseline "$FIRST" --movie "$MOVIE"
```

The first ridge has a narrow hold at drawings 5479 and 5480.
Correlate the hand separately there. The repeat control on the lower
chest finds many more returns than the grip control. At 5575 and 5576
the upper hand differs. Inspect both variants at the photographed
anchors and across the first moving interval after each hold. Recheck
the opposite leg and the two bent forearms on 5418–5425. The near arm
runs in front of the far fingers. Keeping the wrist crease prevents
them reading as a single bright shape.
