# The first dare

Section 08 begins at slot 3979. This contribution ends immediately before
4630. Its 260 drawing positions occupy 651 silent 60 Hz slots. The incoming
cut is hard. The stars are still travelling on the last two frames.

## Rebuild

Use the project root and the [engine guide](../../../../engine/readme.md).
The owner provides the private production volume as `WORK`, the verified
`w07-the-first-dare` folder as `PACKET`, and the Python executable as `P`.
Use the project guard for one shared CPU slot. Export WORK for the C++
projector. No private path is compiled into the scene.

```sh
set -eu
umask 077
export WORK
SERIAL=serial.py
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w07.mp4"
SERIES="$WORK/takes/w07"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
timeout 320 "$P" -B take.py --wait 145 --source "$SOURCE" check-packet w07 --packet "$PACKET"
timeout 280 "$P" -B take.py --wait 145 --source "$SOURCE" story w07
```

The projector expects the preserved control points in
`$WORK/w07-study/dare.curves`. The private measurement kit beside it holds
the artist's reading of ambiguous contours, the individual spray and star
placements, and the source measurement routines. Both stay out of Git.
To reproduce the control points from the full WebM, choose a fresh private
directory and run the kit under the guard. The kit verifies the master and
the exact 284 camera samples with handles before fitting the owned poses.

```sh
R="$(mktemp -d "${TMPDIR%/}/w07-rebuild-XXXXXXXX")"
timeout 310 "$P" -B "$SERIAL" --wait 145 150 "$P" -B "$WORK/w07-study/rebuild/rebuild.py" \
    --source "$SOURCE" --out "$R/w07-study"
cmp "$R/w07-study/dare.curves" "$WORK/w07-study/dare.curves"
cmp "$R/w07-study/inventory.json" "$WORK/w07-study/inventory.json"
```

The following command uses the fresh book with the same production inputs
and pass history. For a normal projection with the preserved book, omit
the initial WORK override. Use one CPU job and a fresh scratch directory
per revision. Retry the identical revision with the same scratch directory.
Complete the review procedure before running verify.

```sh
WORK="$R" timeout 2600 "$P" -B take.py --wait 145 --source "$SOURCE" cycle w07 \
    --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$R/chunks"
timeout 370 "$P" -B take.py --wait 145 --source "$SOURCE" verify w07 --series "$SERIES"
```

## Direction

The opening tail curl precedes the rise. The narrow leg gaps widen above
the caps. A hooked lower jaw and the uneven lines of fur carry the two
rising calls. The second jet continues as the right hand comes forward.
During the pull, the left tail contracts while the raised fist retreats.
Count the rotating paws at the middle slab separately from the heel on the
left marker. The far eye only appears when the released nose whips back.

The camera, exposure boundaries, contour knots, openings, labelled anchors
and returns come from the supplied edition. Missing boundaries in black
against black, droplet overlap, the brief second eyelid and tooth divisions
in soft focus require interpretation. The geometry between anchors, lag of
the free end, lighting and pigments are animation choices. The pilot supplies
the set and its palette. Hiding one animal reveals that set through the
other's silhouette. Pass a `cats::Style` to `assignment::Player` to inspect
flat colour or to disable either actor. Full motion uses absolute cues so
that a cold restart inside a pull preserves the same pose.

## Check the grip in isolation

A second edge attached to the right wrist can disappear inside the combined
silhouette and still take a separate highlight. Check the left strip and
the isolated right outline on all 100 stretched drawings, including holds.
With the original WORK exported and the temporary R from above, run

```sh
timeout 310 "$P" -B "$SERIAL" --wait 145 150 clang++ -std=c++17 -O2 -Wall -Wextra -Werror \
    films/skeleton-dance/windows/w07/check-grip.cpp \
    $(pkg-config --cflags --libs cairo) -o "$R/check-grip"
timeout 310 "$P" -B "$SERIAL" --wait 145 150 "$R/check-grip"
```

Recheck the whole printed motion from the initial hook to the release.
The first shared-pose observation belongs to the separate join review.

## Check the coat and the small strokes

The opening profiles each show two whiskers. The tails rise in two
different pitches, with repeated groups of hairs in front of the twigs
and the moon. The spines flare independently. During recoil, distinguish
the tail from the vertical stems behind it. The free paw keeps four
unequal points and a small triangle of sky between its upper fingers.

The second reading stores a root, bend, tip and widths for each isolated
stroke. The coat, nose and these hairs take the same weak, broad reflection
from the moon. Colour is accumulated before rounding and applied once to
their coverage. There is no edge light on the coat. The actor check follows
the moving roots, tips and negative spaces at every real camera interval.
It catches the little island above the rising right tail that appeared in
an intermediate drawing when an old opening moved outside the silhouette.

Run the following from the project root, using the paths from Rebuild.
The final command reads the actual encoded picture. Use the same command
on the fourth print to see the original failures. The seventh print
also demonstrates the short edge of the slab caught on the left foot
and the small double point behind its ankle. Check all eight returns of
that fourth step at the same camera position.

```sh
W=films/skeleton-dance/windows/w07
timeout 310 "$P" -B "$SERIAL" --wait 145 150 clang++ -std=c++17 -O2 -Wall -Wextra -Werror \
    "$W/check-ink.cpp" $(pkg-config --cflags --libs cairo) -o "$R/check-ink"
awk -F, '$8 ~ /^owned/{print $2,$5,$6}' "$PACKET/timeline.csv" | \
    timeout 310 "$P" -B "$SERIAL" --wait 145 150 "$R/check-ink"
timeout 310 "$P" -B "$SERIAL" --wait 145 150 "$P" -B "$W/check-fur.py" \
    --packet "$PACKET" --picture "$TAKE"
```

Here TAKE names the chosen pass's print/picture.mp4. The negative is
sampled at the original 488 by 360 camera. The width of the opaque
tail is separate from its finer broken strokes at six times that scale.
Measure the upper cleft of the right paw just inside the ink. Check the
diagonal colour profiles on the paw and back separately, as well as the
held sky and the restart between 4626 and 4627. Repeat the visual comparison
on both arches and the hiss, through the recoil and across the join.
