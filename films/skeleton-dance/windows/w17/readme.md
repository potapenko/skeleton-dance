# The low row

The shot enters on the lifted knee at frame 9947. The last owned picture
is 10845. The lift with both sockets visible gives way to long lateral
swings, a descent, the four separate rises, a profile march, the spring
and a second descent. The camera comes to rest over the low line. The
recovery belongs to w18.

The four screen tracks run left to right. Follow the two entrances
in drawings 3653–3708 and the separation by 3758. The first pair
takes the outside positions and the second pair fills the centre.
The entrance identities on the four tracks are first, third, fourth,
second. A foot or hand reaching into the next lane does not change
this order.

## Performance

Read the supplied [score](../../../../story.md#the-quartet-enters--9142-10846)
against the original drawing numbers. The low phrase has short, higher
answers and a quick roll. A reading of those accents as cues for the four
rises is an interpretation. The drawings control the timing.

| Source drawings | Action and checks |
| --- | --- |
| 3975–4044 | The shin lifts across the hanging hand. The feet stretch past the next body on the big swing. Keep the two unequal arcs and the folded ends. The head remains nearly frontal. |
| 4045–4070 | The camera picks up speed. The ankles cross and the fists rise. The pelvis drops and the knees cover the lower ribs in turn. At 4069 the screen-right fist of the first dancer has a smooth face. Watch the broader dark line across the teeth at 4070. |
| 4071–4102 | The rightmost figure leads. Its raised wrist has a different trajectory. The others follow eight drawings apart. Keep the held upright bodies above the feet as the others catch up. |
| 4103–4165 | A heel rolls off, the head turns to screen left and the hands close over the hip bones. The knees pass the next dancer. The hands release and fan open as the row springs up. |
| 4166–4230 | A second profile march returns to the front. Two photographs at 4214 and 4215 carry the same planted action. |
| 4231–4333 | The lifted step comes back over a different section of the lawn. The crossed ankles have one fewer exposure. The raised knees and clenched hands keep moving even when all four heads are low. Observe 4334 from the next section. |

## Drawing

The program uses the common [cemetery and camera](../../units/procession/readme.md).
A camera cue moves that scenery alone. All four dancers have independent
measurements on the 488 by 360 screen plane. The player reads only the
private control polygons, joint locations and exposure map. The measuring
tools and film are unnecessary during playback.

[observe.py](observe.py) associates the returns of each dancer with a pose.
It locates the shoulder, elbow, wrist, hip, knee, ankle and toe in the
photographed position of that dancer. The private annotations identify
the part, its occlusions and the intended search area. The survey
retains the return positions on the original clock. A repeated gesture
does not advance the film clock by a fixed number of frames.

[profiles.py](profiles.py) measures the cheek contour, two apertures,
nose and tooth line in local coordinates. [trunk.py](trunk.py) follows
each side of the sternum and the links exposed between the jaw, chest
and pelvis. [extremities.py](extremities.py) measures the two sides of
each free end. The landmarks, narrow profiles and reading of obscured
tips are private picture inputs. A mark smaller than one source sample
does not establish a hidden finger or tooth. The survey records visible
separators separately from the opening. It cannot resolve every faint
line. No pupils or catchlights have been added inside the dark sockets.

The linkage, depth order, cubic tangents and lighting are authored in C++.
[motion.hpp](motion.hpp) binds each shaft to both ends, rotates the hand
around its wrist and carries the toe around the ankle. The lift is free
to stretch. A change of hand shape or visible count is a discrete event.
The palette uses warm ivory with a cooler lower shadow. The jaw and skull
share a single field through the turn. The dip on drawings 4015–4017
covers the whole photograph. Its cause is uncertain.

## Rebuilding privately

Use the environment in the [technical guide](../../../../engine/readme.md).
Export `P`, `WORK` and `PACKET`. Place the private annotation files beside
one another in `$WORK/w17-study`. Keep all measurements and media outside
the checkout. The standard projector also needs the read-only inputs
`$WORK/lawn-study/survey.bin` and `$WORK/procession-study/camera.bin`.

```sh
set -eu
umask 077
export WORK
W=films/skeleton-dance/windows/w17
SOURCE="$PACKET/../source.webm"
STUDY="$WORK/w17-study"
FIRST="$WORK/baselines/w17.mp4"
SERIES="$WORK/takes/w17"
R="$(mktemp -d "${TMPDIR%/}/low-row-XXXXXXXX")"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
timeout 350 "$P" -B take.py --wait 145 --source "$SOURCE" check-packet w17 --packet "$PACKET"
timeout 310 "$P" -B take.py --wait 145 --source "$SOURCE" story w17
timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$W/survey.py" \
  "$PACKET" "$STUDY/landmarks.txt" "$R/score"
export PLAYPHRASEME_W17="$R/score/quartet.bin"
timeout 315 "$P" -B serial.py --wait 145 150 c++ -O2 -std=c++17 -Wall -Wextra -Werror \
  "$W/check.cpp" $(pkg-config --cflags --libs cairo) -o "$R/check"
timeout 315 "$P" -B serial.py --wait 145 150 "$R/check" > "$R/points.txt"
timeout 2600 "$P" -B take.py --wait 145 --source "$SOURCE" cycle w17 \
  --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$R/blocks"
```

Use separate scratch space for any change to the projection. The
[checks](review.json) use local slots. Examine the parts, neighbouring
poses, combined frames and cast sheets in the new review. Follow the
[review procedure](../../../../docs/editorial.md). Only the contributor
who reviewed that print fills in its editor sheet. Verify the current
pass after recording those observations.

```sh
timeout 370 "$P" -B take.py --wait 145 --source "$SOURCE" verify w17 --series "$SERIES"
```

The private guide files are `landmarks.txt` (joint search areas),
`hands.txt` (order, bend and visible reach), `support.txt` (rolling toe
and heel landmarks), `folds.txt` (short sections through the most
compressed arcs), `grips.txt` (clenched hand search centres)
and `lift.txt` (the asymmetric pelvis at the first step).
Keep them together. They are required to rebuild the
survey from the original packet. The player can also read the checked
book directly from `$WORK/w17-study/score/quartet.bin`. Its companion
`features.json` indexes each pose by dancer and lists its recurrences.
The coordinates, size and order of the individual curves reside in the
book. The source guides and book stay with the private production.

## Focused replay

`check.cpp` draws each actor in isolation without lighting at twice the
camera scale. A disconnected island is allowed only if it and the main
component meet the same outside frame edge. The same test measures the lengthwise bounds of every shaft before
clipping, including the nearly end-on thigh at 4307. It checks each hip
root against the pelvis in isolation. A hand touching the thigh cannot
stand in for the joint. It also emits a table of
camera positions. Use the table to follow both dark sockets, nose,
crown, chin, arms and legs through all displayed slots. Inspect a flagged
joint at the actual crossing before assigning it to a drawing or a
foreground edge. From the same shell set `PASS` to the numbered directory
created by the last cycle.

```sh
timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$W/screen.py" \
  "$R/points.txt" "$FIRST" "$PASS/print/picture.mp4"
```

The reference grain and the double border of a dark outline in bright
grass can trigger a general edge detector on the wrong side of a bone.
Use the dark apertures inside each face, and test crown height separately
from the glint on the rail behind the third head. Track the reverse stretch
by the rib cage, away from the other dancer's hand. Check each raised
knee separately. The registered wide views still include the surroundings.
Measure the marker inside the common overlap of the last moving pose and
the stop. Its left boundary travels eleven and a half units between
drawings 4332 and 4333.

To make a local reference with all three views on the same clock,
choose an unused file outside the checkout. The left panel repeats the
actual original exposure for its assigned slots. The two other panels
run at the full picture rate. The added captions are outside the frame
and belong only to the comparison.

```sh
timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$W/comparison.py" \
  "$PACKET" "$FIRST" "$PASS/print/picture.mp4" "$PASS/comparison.mp4"
```
