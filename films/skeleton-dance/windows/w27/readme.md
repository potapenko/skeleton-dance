# W27 · Return to the ribs

Silent picture for section 26 of *The Skeleton Dance*. The cut replaces a single
dancer with two players. The short window owns global frames [16759, 17330)
and drawings [6697, 6925). The pose on 6925 supplies a motion handle only.
The last blow, the scattered bones and the pause belong later in the shot.

## Action

Both feet of the player point out. The knees keep changing under a held
torso at the opening and again on 6877–6889. The player reaches from the
hip across the face. The forearm passes in front of both the eye sockets
and the arm already extended towards the leaning stone. Fingers change
length and order in projection as each wrist rolls. At 6714 and again on
6762 the original omits the high arm for one complete exposure. The other
hand stays on screen. The first crown tap at 6739 is darker than the next.
The lower edge of the open jaw is smooth for a few drawings here.

The first two taps on the head leave the back up. The elbows start to
fold on 6811. The second drop runs through 6834–6835. On 6858–6860 the
lower skull compresses, then recovers against the grass. The rear legs
stay upright. The continued playing looks incongruous once the instrument
has almost gone. That interpretation does not determine any pose timing.

The two figures and the impacts are measured on the returned view. No
drawing from the earlier rib performance supplies a strike. The separate
[percussion set](../../units/percussion/readme.md) receives the unmodified
film cue. The original recording supplies listening context only.

## Private inputs

Start in the film root. Set `P` to Python 3.12 with NumPy 2.5.5 and OpenCV
5.1.0 and `PACKET` to the verified w27 handoff. Keep `WORK` on the private
production volume. The measurement code uses FFmpeg and Python only at
survey time. Use the [engine dependencies](../../../../engine/readme.md)
to build the C++17 player. No source video or camera-derived path file
belongs in the source tree.

The six small survey inputs below accompany the packet privately in
`$WORK/w27-study`. The packet alone does not contain the contributor's
observations. Preserve all six when transferring the study.

| File | Role |
| --- | --- |
| `gestures.txt` | Orientation and identity of both arms and both sticks, including returns and the missing cel |
| `stations.txt` | Lower player's eight support states, contour gates and skull landmarks |
| `braces.txt` | Hip, arch, front pivots and wrist supports in the original plane |
| `regions.txt` | Interior indices from the survey at four samples per camera pixel, in the measured component order |
| `ridges.txt` | Subpixel edges at small obscured joints, the end of the spine and shaded ribs |
| `accents.txt` | Direction, position and extent of short ink marks near impacts |

## Projection

`measurements.py` decodes and checks the FFV1 negative. `rebuild.py` reads
the survey and separates the visible bone surfaces from the graveyard.
It follows each hand independently. The two arm drawings can be connected
by a single light sample. Stroke connectivity alone cannot establish limb
ownership. The line measurements are closed curves with interior openings.
The reference is 488 × 360, so the reconstruction cannot recover detail
that was never recorded.

`animation.py` computes the motion handles attached to each measured contour.
Joint centres carry the two sets of fingers and the ends of the sticks.
On the lower figure, the head travels with the sinking shoulder while
the forearms fold at the separately measured elbows. The hands on the grass
and the upright back legs carry the weight. The influence of these pivots,
the hidden paths between drawings, the contact shadows and the ivory colours
are reconstruction choices. The negative controls all exposure boundaries.

`program.hpp` evaluates the handles at the absolute film cue and draws
cubic paths with Cairo. It changes topology to the closer drawing as the
hand turns, keeping the missing cel and short impacts on exposure boundaries.
`relief.hpp` lights the live paths in the skull frame, with one tone field
across the jaw and teeth. Its edge term comes from the current drawing.
The shared stage is rendered independently. Use `Player::project` with
`View::solo`, `View::partner`, `View::unlit` or `View::set` for isolation.
Only `View::film` enters the projector.

## Repeated grip and recovery

For the W4 recheck, use the registered series. Keep the original
`takes/w27/pass-0001` and its comparison intact. The hand study on
drawings 6882 and 6888 separated patches of bright grass in the source
from the held grip. Only the source level of `arms-at-rest` changes from
161 to 164. The print level stays 151. The limits remain 0.84 overlap
and 1.7 camera pixels on the same box and matching exposures. A separate
scan below the palm tests the three fingers during the entire hold.
The private survey contains the old and registered readings plus the
missing-finger challenge. Head recoil and rib alignment are checked
separately at the first two taps and the second drop.

## Rebuild a private take

The production interpreter has one CPU lane. Check memory pressure and space
before projection. Use a new scratch directory after a code or survey change.
A retry of precisely the same code can reuse completed blocks of the same size.
The measurement builder refuses to overwrite an existing file.

```sh
set -eu
umask 077
export WORK
SOURCE="$PACKET/../source.webm"
D=films/skeleton-dance/windows/w27
STUDY="$WORK/w27-study"
FIRST="$WORK/baselines/w27.mp4"
SERIES="$WORK/registered/w27"
SCRATCH="$STUDY/scratch-new"
export FR_W27_CURVES="$STUDY/rebuilt.curves"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
timeout 330 "$P" -B take.py --wait 145 --source "$SOURCE" check-packet w27 --packet "$PACKET"
timeout 300 "$P" -B take.py --wait 145 --source "$SOURCE" story w27
timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$D/rebuild.py" "$PACKET" "$STUDY" "$FR_W27_CURVES"
timeout 2600 "$P" -B take.py --wait 145 --source "$SOURCE" cycle w27 \
  --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$SCRATCH"
```

For assembly use `$WORK/w27-study/w27-registered.curves` or export `FR_W27_CURVES` to
point at the identical regenerated file. The projector checks the path
record structure, length and checksum. Missing or different geometry stops
projection. The fixed comparison was supplied by the assembly owner.
Never replace it with the newest print.

Read every comparison and review the moving print, including the first
in-between. Run the four moving grip and mallet tracks in addition to the
shared proof. Set `PRINT` to the actual new picture. Record observations
only in that take's private editor sheet and keep any findings open through
the [next pass](../../../../engine/readme.md#director-notes-and-screenings).

```sh
timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$D/sweep.py" "$PACKET" "$STUDY" "$PRINT"
timeout 370 "$P" -B take.py --wait 145 --source "$SOURCE" verify w27 --series "$SERIES"
```

The contributor checks the approach to 17330. The assembly owner checks
both encoded sides and the first moving sample in the next submission.
