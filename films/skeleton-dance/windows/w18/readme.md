# From a low row to partners

The first drawing of section 20 belongs here. Drawing 4594 is the end
of the last movement interval and belongs to w19. Only frames 10846
through 11495 go to the projector. The owner supplied the full film.
Keep the calibration, reference, builds, comparisons and prints private.

## Reading the movement

Four folded dancers rise over their feet and leap past the upper edge.
The two outside skulls turn in. The near hands meet below the far ones.
After a brief compression and recovery, each quarter turn of the ring
takes a dancer into a neighbour's former place. The near back crosses
a face on the far side. The circle opens into two pairs. A raised wrist
travels over the skull and the free hand drops to the hip. The ring and
the raised gestures return in the opposite order of poses. At the exit
the outside skulls turn towards the row at different rates.

The reference includes a high whistle, a brief space and a bouncing
higher phrase over short low accents. The formation looks like an answer
to the whistle. The movement uses the presentation sheet throughout.
The inversion comes later.

## Rebuild

Use the [film workflow](../../../../engine/readme.md) from the film
checkout. Set P to the private Python environment specified by
requirements.txt, PACKET to the supplied w18-the-ring folder and WORK to
the production directory. The private study includes joints.txt and details.txt, the
artist's picks for the distinct drawings. Preserve them alongside the
packet. The original viewing clip and the colour comparison alone cannot
replace the FFV1 samples or the measurements.

```sh
set -eu
umask 077
D=films/skeleton-dance/windows/w18
SOURCE="$PACKET/../source.webm"
export WORK
S="$WORK/w18-study"
FIRST="$WORK/baselines/w18.mp4"
SERIES="$WORK/takes/w18"
export PLAYPHRASEME_W18="$S/quartet.curves"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
timeout 325 "$P" -B take.py --wait 145 --source "$SOURCE" check-packet w18 --packet "$PACKET"
timeout 280 "$P" -B take.py --wait 145 --source "$SOURCE" story w18
if [ ! -f "$PLAYPHRASEME_W18" ]; then
  timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$D/survey.py" \
    "$PACKET" "$S/joints.txt" "$PLAYPHRASEME_W18"
fi
timeout 2600 "$P" -B take.py --wait 145 --source "$SOURCE" cycle w18 \
  --packet "$PACKET" --baseline "$FIRST" --series "$SERIES" --block 24
```

Inspect the new decoded print, the actor and part comparisons, returns,
both neighbours and the old control failures before writing the new
private editor record. Check the physical release from the grip and
the first moving interval after a shared drawing. Then run

```sh
timeout 370 "$P" -B take.py --wait 145 --source "$SOURCE" verify w18 --series "$SERIES"
```

## What the program measures

The editable inputs are the [procession stage](../../units/procession/readme.md)
and two private tables in the study. joints.txt marks the cranium, rib cage,
pelvis, two elbow and wrist chains and two knee, ankle and toe chains for each
role. details.txt records short corrections to the survey, for example the
faint digits reaching over a dark stone and the exclusion of a bright grave
edge next to a turning skull. Both use the original camera coordinates.

The survey checks the WebM and the decoded negatives. It registers repeated
drawings in the negative and uses the local crest and valley of the ink to
locate both edges of thin bones. Two unoccupied strips of the original set
help reject stationary scenery. It keeps joint picks, exposure registration
and the knots of visible loops in a checked binary book. The projector has
no video or image loader. Hidden details are not supplied. The common
stage reads its own camera table and landscape survey from WORK.

The phase, foreshortening between poses, layer switches and colour are
interpretations. The actor's index changes with each quarter turn of
the ring. A crossing of an arm does not exchange identities. Each segment
carries nearby knots with it. A hand uses the anchor on the shared grip
and a foot turns about the ankle. A return with the same negative holds
its geometry and light. The final look ahead is never projected as an
additional frame. The sky, trees and grave lights follow the stage's
own camera. No world offset is applied to the dancers.

## Local checks

For controlled retries, give the cycle an additional `--scratch` path
in a fresh private directory. Keep that same path and block size after an
interruption only while the program and private book remain identical.
Always rebuild the book from the current picks and retouches into a **new**
file after changing them. The projector checks its version, bounds and
checksum. Record the file digest with the private review. The general
film verifier binds program sources but cannot identify an external
change of measurements by itself.

In a fresh private directory named by OUT, use the same interpreter and
environment as above. The source inventory also needs faces.txt, the
reading of the sockets at each orientation. The scan counts are counts
of visible light or dark runs along a particular section, with both
endpoints recorded. The line can hit a neighbour at a crossing. An
uncertain projection of a finger cannot establish a concealed digit.

```sh
timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$D/features.py" \
  "$PACKET" "$S" "$OUT/landmarks.csv"
timeout 250 "$P" -B serial.py --wait 145 90 c++ -std=c++17 -O2 \
  -Wall -Wextra -Werror -Iengine "$D/study.cpp" $(pkg-config --libs --cflags cairo) -o "$OUT/study"
for view in set roles flat lit
do
  printf '10946 4374 0 2 %s.png\n' "$OUT/$view" |
    timeout 195 "$P" -B serial.py --wait 145 30 "$OUT/study" 2160 "$view" 15
done
```

The inspection reader takes global frame, drawing, zero-based step,
interval length and a fresh output path per line. Obtain the interval by
subtracting the two film columns in timeline.csv. For a single role use
bit 1, 2, 4 or 8 in place of 15. In the roles view the first is orange,
the second blue, the third green and the fourth pink. At a crossing the
individual layers show only the exposed parts. The two contours at a
shared wrist can be too close for the negative to identify the
individual fingers. Inspect their union as well.

For a synchronized comparison set TAKE to the selected pass's
`print/picture.mp4`. The upper left shows the original on its exposure
timing, the lower left shows the old print and the right shows the
decoded revision. The desk copy stays silent.

```sh
timeout 475 "$P" -B serial.py --wait 145 310 "$P" -B "$D/compare.py" \
  "$PACKET" "$FIRST" "$TAKE" "$OUT/comparison.mp4"
```

Two local regressions require the first **native** pass as well as the
earlier colour baseline. Set OLD to the first native picture and TAKE
to the new native picture. Run this separately from the package verifier.

```sh
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/check-edge.py" "$OLD" "$TAKE"
```

Frame 10866 must show a continuous tip without a separate spot of grave
light. At 11495 check both the visible ends of the raised fingers and ink
farther from the bone than the actual outline. Counting every dark pixel
as a detached mark also counts the real pen at the edge of the hand.

The later crossing uses a separate reading at eight exposures of the
same toe. Its fine upper line converges with the broader underside. The
local reading must still catch the split on the earlier drawing. Check
the complete ankle at the same time. The low row has an independent
control just outside the first temple, where grass can be mistaken for
bone. At frame 11494 count the three gaps on the second face across
the tooth line, including the shortest gap next to the cheek.

On a shared machine the [queue](../../../../readme.md) allows a single
wait of up to 900 seconds. Include the extra wait in the outer timeout
and keep the processing limit unchanged.
