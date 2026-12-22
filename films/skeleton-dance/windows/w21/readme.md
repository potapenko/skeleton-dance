# The landing

Section 21 continues across slot 12848. This player owns [12848, 13486)
and source drawings [5134, 5389). It uses the packet clock, including
the uneven two- and three-slot intervals. Drawing 5388 stays up to the
cut. The new shot on 5389 belongs to the next window.

## Reading the movement

At entry the seated partner faces right. The two hands close over the
inverted carrier's ankles, with a glimpse of both shafts above the grip.
The rider's legs lead down towards the other figure's shoulders. Follow
the carrier's left-facing skull and flat crown as the ground comes up.
The arms sweep out to the sides. The jaw of the rider alternately shows
a dark opening and disappears behind the forearm. Follow the empty
sockets and nasal opening. There is no evidence of independently moving
pupils or glints.

There are two lengths of bounce. Their first five poses coincide. The
short version reaches a different crest. The long crest runs off the top
edge. The damaged left side of 5243 and 5244 has intact returns in the
short stroke at 5171 and 5172. Use those measured returns with the
position of the damaged exposures. The clouding is in the transfer and
does not indicate a pause.

At 5311 the carrier opens the hands to catch the feet above. Follow the
wrist from the opening through the second grip at 5314. Both rib cages
stay on the outside of the revolving ring. The feet turn towards the
centre. A half turn exchanges the bodies. The roll accelerates over
the fence. Its last turn lengthens at 5350. The upper grip opens first,
then the one below. The two skeletons recoil separately as the camera
comes to rest. At 5371 there is daylight under **both** feet of the
standing figure. The other figure pitches forward and lands on all
fours. The standing figure looks down, holds, opens its hands, then
reaches towards the pelvis. The back stays down through the cut.

The low clipped tune repeats with quicker runs. The rattle and two
separated accents sound like a comment on the rolling and release.
That is a reading of the action. No musical quotation is assumed.

## How the drawing is made

- `action.py` names the pose families and hand-marked search sites.
  Its stations are provisional axes of rotation in camera units.
  They are not a second translation of the camera.
- `survey.py` verifies the negative and clock, measures peg movement
  between returns and places each cel back at its own exposure.
  `accents.py` distinguishes scenery from bone near the rail, between
  long bones and under the fingers. Local axes guide readings where
  a fingertip is only one or two source samples across.
- `inventory.py` records ordered spans, origins and scan directions.
  Read the spans in thirds of a camera unit. A single projected run
  can contain several overlapping fingers. The count is a count of
  visible marks, with no inference of hidden anatomy.
- `curves.py` follows each visible surface and its interior loops,
  refines the two sides of a crossing separately, and assigns the
  visible piece to its actor. Ink between ribs and in eye sockets
  belongs to the figure. The space inside the wheel shows the set.
- `book.hpp` validates the private curves, clock and registration.
  `motion.hpp` moves their control points from the nearest measured
  pose towards the advancing joints. Tangents flatten at reversals.
  The wheel uses a common rotation about the opposed grips, then the
  local joint corrections. The contour changes as a discrete event
  when overlap changes. Only the grip is locked to the ankle. The
  wrist and fingertips can turn about it.
- `program.hpp` draws the registered stage, then the shapes as cubic
  paths in C++17 and Cairo. Head and jaw share a lamp. The direction
  of the bone gradients and colour are production choices. The player
  does not open the negative, sample a frame mask or use an earlier
  colour print. The inventory is a reading aid and is never loaded.

## Rebuild

Start in the film checkout. Set `P` to the project Python, `PACKET` to
the private assignment directory, and `WORK` to the private production
directory. Keep the supplied WebM beside the assignment directory and
the matching baseline in `baselines/w21.mp4`. Follow the shared CPU
reservation and keep all private paths outside the checkout.

```sh
set -eu
umask 077
export WORK
D=films/skeleton-dance/windows/w21
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w21.mp4"
SERIES="$WORK/takes/w21"
R="$(mktemp -d "${TMPDIR%/}/w21-XXXXXXXX")"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" check-packet w21 --packet "$PACKET"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" story w21
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/prepare.py" --packet "$PACKET" --out "$R/data"
cmp "$R/data/poses.bin" "$WORK/w21-study/current/poses.bin"
export PLAYPHRASEME_W21="$R/data/poses.bin"
timeout 1070 "$P" -B serial.py --wait 900 150 c++ -std=c++17 -O2 "$D/inspect.cpp" \
  $(pkg-config --cflags --libs cairo) -o "$R/inspect"
```

The optional inspector prints raw BGRA, with top-left origin, on the same
clock. The views are `set`, `partner`, `carrier`, `flat` and `lit`. Isolated
views show only the observed portions of the selected figure. Inspect
the other figure in place when checking contact. Use a short interval.

```sh
timeout 1070 "$P" -B serial.py --wait 900 150 "$R/inspect" flat 720 13440 13444 > "$R/clearance.bgra"
```

For a new authorised take keep the same history and baseline. Use an
unused scratch directory and reuse it only after an interruption with
the same inputs. Recheck resources before each stage. The cycle emits
the actual print, comparison sheets and an empty contributor record.

```sh
timeout 3350 "$P" -B take.py --wait 900 --source "$SOURCE" cycle w21 \
  --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$R/scratch"
```

Read all the comparisons, the moving print and both sides of each splice.
Follow the [review procedure](../../../../docs/editorial.md). Reopen a
defect on the affected pass, retain the old comparison and repeat. Write
only the fresh private contributor observations after this review.

```sh
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" verify w21 --series "$SERIES"
```

The common stage needs both the [lawn survey](../../units/lawn/readme.md)
and the [procession camera](../../units/procession/readme.md). Default
locations are `$WORK/lawn-study/survey.bin`, `$WORK/procession-study/camera.bin`
and `$WORK/w21-study/current/poses.bin`. Keep all three measurements,
the negative, outputs and reviews private. The original 488 by 360
grid limits the reading of teeth, far toe divisions and fingertips
behind another limb. Their exact hidden continuations are unknown.

## Reproduction details

The active pose book has SHA-256
`0b58fc6a4d531f5e1b6b7d9029358c69a3a348ba8d52f6490ea1e647737f21c3`.
The two shared inputs have SHA-256
`645e2bc05d7da2d297a677f1a3633414a8903f2314a39eec4a920159af61a5a9`
for the lawn and
`2e4f09677f3d5f12fbdb94c2da9b8bb81b8540acf59a4bf0fa51cd01c6742b8a`
for the camera. The packet checks the WebM, FFV1 planes, reference and
timeline independently. Compare the rebuilt file byte for byte with the
private original. A change of fit or tool version needs a fresh comparison.

The fine pen in `filaments.hpp` follows measured runs where the ivory
loses contrast against a moving stone or grass. In particular the upper
hands project five pale ridges together on drawing 5356. That count
describes the photograph. It cannot establish the number of hidden
fingers. The inner ridges are fainter than either edge. Recheck the
wrist, intervening dark runs and gap to the escaping feet separately.
On 5360 the dark end of the ribs is nearly end-on. Preserve the small
connection below it to the pelvis. Inspect both hands and the opposing
foot at the single airborne pose before the landing.

## Exposed foreground

`foreground.hpp` follows the near grass in the part of the roll that
crosses the raised heads. The dark group near roll position 594 and its
neighbouring lighter edges are visible at opposite ends of the camera
on the two high bounces. The foreground is drawn once behind the figures
in the coordinates of `stage.camera(cue)`. It neither moves the actors
nor starts on a particular pose. Compare drawings 5158–5162 and
5270–5274. The source still has linework in the lower strip when both
figures clear it. The first print lost that detail. The ground track
keeps the same threshold and covers the entire window.

## The wheel and the reach

Check the inner edge of each leg at camera row 249 on drawings 5321,
5329, 5337 and 5345. A strip of pale moving grass once passed as an
extra shin. Two independent bands, and the clear space between them,
are required on every return. At the final reach part of the arm shares
an outline with the head. Its light must carry the warm half-tone out
to the wrist even when the shoulder is within the head lamp.

The reference build used Python 3.12.10, NumPy 2.5.5, OpenCV 5.1.0,
Apple Clang 21.0.0 in C++17 mode, Cairo 1.18.4, FFmpeg and ffprobe 8.1,
libavutil 60.26.100, libswscale 9.5.100 and x264 0.165.3222. The
workflow uses GNU timeout and pkg-config on the production Mac.

## Openings during the roll

Check the rider's skull, ribs, and grip on either side of 12848. When
the view from 12845 moves with the set, the rider's ribs enter the far
side of the projected rail area at 12850. Compare the fence and post in
columns 8 through 93. Check the rider separately on the camera grid.

At the high crest look between the upper thighs, particularly on
5144, 5160 and 5288. The opening is clear on the unlit figure in all
three. The first has a dark background, the second exposes the corner
of a stone, the third shows its lit face. A single brightness test
would mistake the stone for a piece of bone. Check the absence of the
floating ink on all seven returns. The local readings in `gaps` pick
small spurious peaks on the grass and rail. If a picked region no
longer matches its original size range, the reader stops for inspection.

On 5313 the upper thigh belongs with the rider as the lower hand
closes on the ankle. Inspect each isolated view before the shot with
light. At 5322 and every half turn, the toe strokes below the upper
profile travel with the lower body. The illuminated area of those
toes in the combined view should appear in just one of the two
isolated views. Check three toe tips descending behind the forearm
at 5351 and both ends of the four-finger fan at 5383.
