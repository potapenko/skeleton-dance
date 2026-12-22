# Midnight

The Skeleton Dance, window w05, section 6, assembly block u02.
The picture owns slots [2898, 3599) at 60/1 and drawings [1158, 1438).
Both transitions are cuts. The last exposure remains on screen through 3598.

## Rebuild

Read the [window contract](../../../../docs/specs/windows.md) and use the
[engine guide](../../../../engine/readme.md) from the same revision.
From the project root use the private production paths assigned to this
window. Set `PACKET` to the w05 reference packet, `WORK` to the private
production directory and `P` to the Python 3.11+ interpreter with OpenCV
and NumPy. The verified reference, earlier print and history stay outside
Git. Keep existing passes. Use a new scratch directory after a code edit.

```sh
set -eu
umask 077
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w05.mp4"
SERIES="$WORK/takes/w05"
timeout 160 "$P" -B engine/workflow.py --source "$SOURCE" check-packet w05 --packet "$PACKET"
timeout 120 "$P" -B engine/workflow.py --source "$SOURCE" story w05
timeout 2400 "$P" -B engine/workflow.py --source "$SOURCE" cycle w05 \
  --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24
```

On revisions of the oak and church, keep the third pass as a separate
counterexample. Set `TAKE` to the new pass directory and `SERIAL` to
the coordinator's bounded launcher for private media checks. Run the
[native light test](check-light.py) before watching and annotating the
print. Never wrap the workflow itself in another media lock.

```sh
timeout 310 "$P" -B "$SERIAL" 150 "$P" -B films/skeleton-dance/windows/w05/check-light.py \
  "$SERIES/pass-0003/print/picture.mp4" "$TAKE/print/picture.mp4"
```

The test compares four-pixel changes across the direction of the wash,
contrast across each full strip and local grain. It samples adjacent frames,
block restarts and the final hold. Keep the dark lower bars, luminous upper
bays and distinct edge of the passing wing in the visual review. Check
the actual picture at full size and again at the smaller screening size.
After the review, run the local handoff check.

```sh
timeout 180 "$P" -B engine/workflow.py --source "$SOURCE" verify w05 --series "$SERIES"
```

## Drawing and timing

The projector compiles [program.hpp](program.hpp) with the engine clock.
The player draws on Cairo surfaces without reading media or external artwork.
Each channel uses the drawing offset from 1158. The clock supplies the fraction
of the current exposure. Positions, intervals and changes of outline are based
on the supplied camera view. The contours, value fields and in-between motion
are hand-authored. Colours are inferred from the approved studies.

- [Night](night.hpp), [church](church.hpp) and [yard](yard.hpp) paint the
  independent set. The two belfry openings show the moon behind the beams.
  Check both pairs of front lancets, the corner growth and receding windows.
  The marks on the stones preserve their grouping. No inscription is certain.
- [Oak](oak.hpp) follows the split reflection over the bends in the bark
  and around the hollow. Its contour also hides the moving shoots. The
  smaller cut tree stands behind it. Check the narrow gaps among its
  stems and the short low shoot to the left.
- [Light](light.hpp) combines the reflected colour and shadow within the
  individual painted surface before rounding. The small rounding offsets
  are fixed in camera space and never move on a hold.
- [Chimes](chimes.hpp) separates the steady hand from the reversing hand.
  The bell winds up from rest, then repeats its elastic throw every 64
  drawings. The stem bends ahead of the rim. The clapper turns out of view.
- [Gust](gust.hpp) moves the forks and four seed heads on the observed
  sixteen-drawing cycle. The short twig dips in the notch. Follow the
  crests along the middle shoot and the inner leaf over the moon on the
  upper one. Check their separation at both changes of direction.
- [Flock](flock.hpp) follows the little silhouettes. The repeated wave starts
  22 drawings later. Their identities behind the spire and in the web are
  inferred at overlaps. [Dive](dive.hpp) animates the final two passes with
  separate crown, shoulder, wrist, tip, lid, pupil, tooth and foot controls.
- [Spider](spider.hpp) follows the gaze, the rebounds and the free legs.
  Follow the silk up past the moon as the spider turns. Some leg ends and
  bristles merge with one another or with the grass. The elastic response
  and exact concealed attachments are reconstruction choices.

For drawing checks construct the player with a second argument of type
`assignment::View`. Set `flat` to true for monochrome. Set individual
layers to false to inspect the same instant with that part removed.
`lower` and `upper` refer to the two exit edges. Turning off every moving
layer leaves the complete empty set. The production projector uses the
default fully lit view and always produces a silent picture.
