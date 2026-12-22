# The bow · section 24

Use the owner's supplied edition of *The Skeleton Dance* (1929).
This part of block u08 owns [15708, 16309) on the 60 Hz picture clock.
The preceding loose bones and following split are both cuts. Keep the
last exposure through 16308. No extra picture or audio goes in the reel.

## Read the action

The player looks down towards the cat and takes the weight on the
foot at screen left. Four short pulling poses recur before the other knee rises.
The heel crosses the tail. A paw swings over the turned face and the
two front legs spread as the foot comes down. The face presses flat
against the ground. During the cry the body rises against the foot,
the tongue comes out and a fan of short lines springs off the rump.
The two eyes return to a narrow stare before the bow comes down.

Listen to the choppy introduction, sliding cry, two answering groups
and paired blunt accents in the private viewing clip. The cat seems to
protest. That reading does not imply continuous singing. The mouth
stays shut while the player draws the string. At the long left sweep
the tip actually clears it. On the return, the arm loops around the
rib cage. At drawing 6405 it is the forearm across the skull. The
hand and two lines of the bow are on the far right. Check 6501 too.
Return to the grip before the cut, without carrying the arc into the
next shot.

## Construction

All drawing coordinates are on the full 488 × 360 camera. The exposure
sheet supplies global time. The recurring 24-drawing strokes give way
to a different sweep and to two much shorter answers. Follow the lift
over the top edge of the frame. Do not replace drawing 6399 with 6393
or drawing 6403 with 6397. The compressed grip and finger turn differ.
At 6285 the first head shape recurs a half unit left and one unit
down. Keep the socket pair together. The high return at 6370, 6442
and 6466 is slightly above the first hand at 6346.

The program keeps the shared [procession set](../../units/procession/readme.md)
behind the performers. It uses the unmodified cue. The camera holds
on this part of the roll. The actor keys use the original screen
positions independently. The hand-authored curves and the choice of
attachment, axis, local width, depth and tangents are an interpretation
of the visible portions of the drawing. Behind an occluder, the short
continuation joins the visible parts. It does not establish hidden
anatomy. The width is evaluated around the moving axis, so the arm can
turn downwards through the mouth line without becoming a double image.

| Source | Responsibility |
| --- | --- |
| [program.hpp](program.hpp), [drawing.hpp](drawing.hpp) | Player, exposure returns, holds, changes of visibility, timed cubic geometry and drawing order |
| [stance.hpp](stance.hpp), [cage.hpp](cage.hpp), [skull.hpp](skull.hpp) | Heel and toe support, paired joints, near and far rib openings, socket angles, teeth and jaw |
| [cat.hpp](cat.hpp), [cry.hpp](cry.hpp) | Four braced paws, side turn, paw spread, changing eyes, mouth, tongue and radiating lines |
| [tail.hpp](tail.hpp) | Far elbow, moving grip, tail and lateral buckling at contact |
| [stroke.hpp](stroke.hpp), [bow.hpp](bow.hpp) | Near shoulder, coiling arm, hand turn, independent staff and hair |
| [light.hpp](light.hpp) | Shared ivory and skull fields, soft directional light on each surface and the whole coat outline |

## Inputs

Use the C++17 and Cairo [picture workflow](../../../../engine/readme.md)
from the film root. Keep the private inputs outside the checkout.
Set `PACKET` to `w25-the-bow`, `WORK` to the private production directory
and `P` to the Python executable with headless OpenCV and NumPy. The
WebM SHA-256 must be
`3800e7ff02f28aac8f9f093fd413ac76bca7350e7929cbd167e99d9188f3f00b`.
Use the assigned 601-frame first colour print. The two read-only set
files are `$WORK/lawn-study/survey.bin` and
`$WORK/procession-study/camera.bin`. Follow the shared rebuild guide
for these two camera inputs. Keep measurements, temporary files,
reviews and all movies private.

```sh
set -eu
umask 077
export WORK
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w25.mp4"
SERIES="$WORK/takes/w25"
D=films/skeleton-dance/windows/w25
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
timeout 1070 "$P" -B take.py --wait 900 --source "$SOURCE" check-packet w25 --packet "$PACKET"
timeout 1030 "$P" -B take.py --wait 900 --source "$SOURCE" story w25
```

## Private placement guide

The actor poses, attachments and timing are C++. [prepare.py](prepare.py)
measures small corrections to their cubic controls. Its input is the
verified FFV1 excerpt. It runs [fit.cpp](fit.cpp) on the unlit C++ keys,
compares the marks to the original at the same camera position and
fits endpoint and handle displacements. The fractional exposure and
the actual in-between shapes are evaluated in the C++ player. Nothing
sampled from the source image is used as a paint, opacity, texture or
set. The single correction book holds signed sixteenths of a camera
pixel per coordinate, indexed by key and part. Shared poses are measured
together. The small eye, nose and lip shapes on the steady cat
are protected from nearby moving edges. [guide.hpp](guide.hpp) rejects
a different book and checks the curve count on each page. The expected
SHA-256 is `c41a5669340d26befbb9d3311d399acd7811703dddf3703172c4d0e63e3e34fc`.

For the measured rebuild use Python 3.12.10, NumPy 2.5.5, headless
OpenCV 5.1.0, Cairo 1.18.4, Apple Clang, pkg-config and FFmpeg. Keep
the same build platform. The program itself needs no Python library or
source movie when drawing a frame. The workflow separately uses the
source to check its clock and the packet identity. The default placement
file is `$WORK/w25-study/bow.bin`. An isolated rebuild can select its
own `PLAYPHRASEME_BOW` without moving the two cemetery inputs.

```sh
mkdir -p "$WORK/w25-study"
R="$(mktemp -d "${TMPDIR%/}/w25-controls-XXXXXXXX")"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/prepare.py" \
  --packet "$PACKET" --out "$R/bow.bin"
shasum -a 256 "$R/bow.bin"
export PLAYPHRASEME_BOW="$R/bow.bin"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/continuity.py" --packet "$PACKET"
```

For the local assembly keep the checked book at the default path. To
install a new book for the first time use `ln "$R/bow.bin" "$WORK/w25-study/bow.bin"`.
For an existing book use `cmp` instead. Do not replace an earlier
measurement or share a scratch folder across geometry changes.

[continuity.py](continuity.py) streams the isolated unlit player, bow,
cat and combination from [the same C++ player](continuity.cpp). It
screens all 601 samples for loose marks and checks the two separate
pupil runs from the recovery to the cut. A detached wrist can be hidden
by the tail in the composite. An intact outline alone cannot establish
a correct grip, cheek or turn.

## Projection

Keep one CPU reservation at a time. Recheck memory and disk before
projection. Use a fresh scratch folder for each change. On an interruption
retain the same folder for the identical drawing, controls and block size.

```sh
SCRATCH="$(mktemp -d "${TMPDIR%/}/w25-XXXXXXXX")"
timeout 3350 "$P" -B take.py --wait 900 --source "$SOURCE" cycle w25 \
  --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$SCRATCH"
```

## Review

On the initial pose check the toes against the grass and the clenched
lower lip. Separate the thin opening under the palm from the black
tail. On the landing follow each extremity around the descending shin.
Compare the closed jaw, the tip of the nose and the narrow far socket
through each bow crossing. The existing small print does not resolve
a separate far pupil on the initial tilted cat or a reliable count of
small lower fangs under the tongue. Use the adjacent drawings.

The detector for the upper skull uses the connected bright crown.
The horizontal rail and the narrow bridge separating the sockets
need different readings. Check both dark apertures separately in the
second crop. On the raised knee, include the two entering shafts
without counting the headstone behind them. At the repeated leftward
lean compare the dimmer crown at 6429 to its own camera exposure.

Compare the source, unlit parts, earlier treatment, current lit print
and the overlays on the same clock. Review both ends, each return,
neighbouring intermediate poses and delivery-size decodes through block
restarts. Keep the earlier prints. Record observed faults with the
[findings procedure](../../../../engine/readme.md#director-notes-and-screenings).
Complete the new private editor sheet after inspection, then run

```sh
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" verify w25 --series "$SERIES"
```

The contributor's checks apply to this silent interval. The assembly
owner checks both adjacent prints and the finished screening.
