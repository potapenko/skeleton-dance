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
the production directory. The private study includes joints.txt and
details.txt, the artist's picks for the distinct drawings. Preserve them
alongside the packet. The original viewing clip and the colour comparison
alone cannot replace the FFV1 samples or the measurements.

The low-row revision reads a version 2 book. Keep each book and its
tables with the corresponding take. The fourth take needs the previous
projector and version 1 book. For a separate rebuild, set
PLAYPHRASEME_W18 to a fresh absolute filename before the commands below.
Leave WORK on the common production directory for
`lawn-study/survey.bin` and `procession-study/camera.bin`.

```sh
set -eu
umask 077
D=films/skeleton-dance/windows/w18
SOURCE="$PACKET/../source.webm"
export WORK
S="$WORK/w18-study"
FIRST="$WORK/baselines/w18.mp4"
SERIES="$WORK/takes/w18"
export PLAYPHRASEME_W18="${PLAYPHRASEME_W18:-$S/quartet.curves}"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" check-packet w18 --packet "$PACKET"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" story w18
if [ ! -f "$PLAYPHRASEME_W18" ]; then
  timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/survey.py" \
    "$PACKET" "$S/joints.txt" "$PLAYPHRASEME_W18"
fi
timeout 3350 "$P" -B take.py --wait 900 --source "$SOURCE" cycle w18 \
  --packet "$PACKET" --baseline "$FIRST" --series "$SERIES" --block 24
```

Inspect the new decoded print, the actor and part comparisons, returns,
both neighbours and the old control failures before writing the new
private editor record. Check the physical release from the grip and
the first moving interval after a shared drawing. Then run

```sh
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" verify w18 --series "$SERIES"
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
help reject stationary scenery. A window in details.txt sets a local
exposure level and a rectangle or polygon on one drawing. The measured
signal inside supplies the edges. Short strokes then recover a faint
tip, separate adjacent fingers or remove a fragment of a marker. The
reach and weight of these strokes are hand readings.

The survey keeps joint picks, exposure registration and the knots of
visible loops in a checked binary book. The projector has no video or
image loader. Hidden details are not supplied. The common stage reads
its own camera table and landscape survey from WORK.

The recess in a socket or between ribs has a separate contour. A dark
area can span both dancers at a crossing. Carry each section with its
nearest exposed rim, after assigning the two sets of visible bones.
A closed loop between the ankle and the knee can contain lawn. Test
for ink inside that loop before covering it. Keep the outer stroke
separate from this underpainting, then put the lit bone on top.

The phase, foreshortening between poses, layer switches and colour are
interpretations. At 10847 the hands have begun to leave the knees.
Project the open hand contours at the intervening joint positions so
the ink at the old contact cannot stretch across the gap. The actor's
index changes with each quarter turn of the ring. A crossing of an arm
does not exchange identities. Each segment carries nearby knots with
it. A hand uses the anchor on the shared grip and a foot turns about
the ankle. The skull, rib cage and pelvis each follow their own centre
and the tilt of the body. This keeps the outer ribs from following an
elbow that passes behind them. Keep the two hand paths together while
they share a grip in both drawings. After the release, the raised arm
on the left passes behind the dropping one. On the right the outside
arm takes the first position in the pair of arm records at 4429.

At the crossing, the moving front outline separates the two skulls.
When the bodies draw apart, use the adjacent pose in which the back
of the far head is visible. The exposure sheet gives three samples
at 4416 and two at 4368. Inspect the whole interval on both visits.
A hold on the same negative keeps its geometry and light.
The final look ahead is never projected as an additional frame. The
sky, trees and grave lights follow the stage's own camera. No world
offset is applied to the dancers.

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
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/features.py" \
  "$PACKET" "$S" "$OUT/landmarks.csv"
timeout 1010 "$P" -B serial.py --wait 900 90 c++ -std=c++17 -O2 \
  -Wall -Wextra -Werror -Iengine "$D/study.cpp" $(pkg-config --libs --cflags cairo) -o "$OUT/study"
for view in set roles bone plate stroke flat lit
do
  printf '10846 4334 0 2 %s.png\n10847 4334 1 2 %s.png\n10946 4374 0 2 %s.png\n11115 4441 1 2 %s.png\n11495 4593 1 2 %s.png\n' \
    "$OUT/$view" "$OUT/$view-lift" "$OUT/$view-crossing" \
    "$OUT/$view-turn" "$OUT/$view-release" |
    timeout 950 "$P" -B serial.py --wait 900 30 "$OUT/study" 2160 "$view" 15
done
```

The bone view isolates the light shape. The plate and stroke views keep
that shape on top and show each contribution to the visible ink
separately. Inspect the silhouetted lower ribs, the gaps between fingers,
the dark returns on the feet and the small tooth notches before looking
at the lit scene.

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
timeout 1230 "$P" -B serial.py --wait 900 310 "$P" -B "$D/compare.py" \
  "$PACKET" "$FIRST" "$TAKE" "$OUT/comparison.mp4"
```

The desk copy uses the same limited Rec.709 signal as the print.
If the local encoder leaves the primaries or transfer unspecified,
make the tags explicit in a second file. Check the decoded samples
and all 650 presentation times against the first copy before using it.

```sh
timeout 990 "$P" -B serial.py --wait 900 70 ffmpeg \
  -nostdin -xerror -n -v error -threads 1 -filter_threads 1 -filter_complex_threads 1 \
  -protocol_whitelist file -i "$OUT/comparison.mp4" -map 0:v:0 -an -threads:v 1 -c:v copy \
  -bsf:v h264_metadata=video_full_range_flag=0:colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1 \
  -color_range tv -color_trc bt709 -color_primaries bt709 -colorspace bt709 \
  -video_track_timescale 60000 -movie_timescale 60000 -movflags +faststart "$OUT/marked.mp4"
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

## Both sides of the low row

The first spread and the lift need two earlier native w18 passes as
well as both neighbours. Give RIGHT the latest complete native w19 print.
For the original regression use the fourth w17 pass on the left. Supply
a fresh directory name for the join sheets. Run from the film checkout
with the shared checks in tests/joins.py.

```sh
LEFT="$WORK/takes/w17/pass-0004/print/picture.mp4"
PRIOR="$SERIES/pass-0004/print/picture.mp4"
SIXTH="$SERIES/pass-0006/print/picture.mp4"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/check-ink.py" \
  "$PACKET" "$LEFT" "$PRIOR" "$TAKE" "$RIGHT" --sixth "$SIXTH" --sheets "$OUT/joins"
```

Read each row from left to right as the negative, the prior print, the
revision and the half overlay. Both print columns use the same neighbour
outside w18. Review the whole movement on both sides. The shared check
compares the change in each dancer's ink at 10846 and 10847 with the
same position in the original. It also checks the stationary trees and
stone at the continuations.

The clearance sheet compares the negative, the sixth native print
and the revision. Look between the left forearm and fingers on the
second dancer, then beside the rising opposite fist. Check the short
curve of the fourth pelvis where it meets the grass. At native size
a dark speck in the gap and a spur of ivory outside the hip can both
survive a successful finger count. Follow the neighbouring light marks
and the separate links of the spine through the first five drawings.

The additional lines follow individual marks. Intersect the tooth gaps
at the height of each mouth. Check that the five measured sites along
each lower rib arc belong to one unbroken pale curve. Read the toes at
their own exposures and the lifted hands across the finger creases.
The cuts report intervals along a line in camera steps. At the fourth
toe the longer cut includes two samples of grass above the ink. Keep
both readings. At the next drawing the far wrist turns into the darkest
part of the lawn. Inspect each finger against the adjacent exposures
even when the total area stays close.

The return sheets follow the shoulder where it passes the sloping
stone and the white lines across the rib cage. At frame 11276 the
sternum falls two camera units farther right than at 10936. Use its
own registered position and the same minimum coverage. At 11115 and
the returns in both directions, inspect the outside of the right cage.
The turn sheets include the intervening step and its neighbours.
The local test reports dark area, exposed bone and dark area more
than five camera units from bone. Check the actual curve as well.

Follow the far crown over the right shoulder at 10932. The previous
print leaves a crescent suspended in the sky. Compare all four forward
and four backward visits, including the two steps between drawings
4416 and 4417. At 11079–11084 follow the exposed end of each forearm.
The hand rising behind the head and the relaxed fingers beside the
hip have different paths. The lower wrist should not follow the
upper one when the hand opens.

The fifth print failed the existing arch check after encoding. Its
box covers the first dancer's raised arm and part of the face. Keep
the pale tip in the sky separate from the knuckle. Follow the three
descending marks at rows 69 and 73 above the crown, stopping before
the lighter sky to the right. At row 110 the three dark tooth gaps
also have separate centres. Check the outline and these small marks
on both sides of the gesture. Inspect all six visits to the arch
including the reverse steps. The camera readings in review.json use
the decoded 488 by 360 reduction of the full native print.
