# A third performer

Window w09 owns film slots [5280, 5761) at 60 fps. The supplied drawing
numbers are 2110 through 2301. The last three samples share drawing 2301.
They have phases 0, 1/3 and 2/3. The next drawing belongs to w10.

[The player](program.hpp) uses the same C++ Scene as the
[study entry](../../program.hpp). It accepts the projector's global cue
even on a cold start at 5760. The study's local integer interface stops
at 479. Only the comparison with the first, 480-picture study holds that
print's last image for one extra slot.

## Performance

Watch the right paw crossing the eye twice. A thin division appears near
the end of the clenched row when the head tilts. The left grin stays
still. The right forepaws land first. Keep the repeated arches going as
the fingers emerge. [The two hands](hands.hpp) rise behind the cap.
One short tip ends each group at entry. Their bends and turning palms
differ as they fan and fold. The study takes over at contact, with the
hands in front of the cap. The knees rise to different heights while
the twig crosses the skull. The cats look up, open their mouths and shed
their coats. During [the recoil](recoil.hpp) the sleeve clears the thin
edge of each stretched throat. The coats start back down while the pale
feet stay put.

The presentation times are measured. The finger joints, changing tooth
division and poses are hand-authored readings of the supplied drawings.
Intermediate motion, materials and illumination are animation choices.
The isolated short mark above the right fingers on drawing 2190 lacks
a matching return on 2189. It supplies no extra digit. No private curve
pack is needed. The master, packet, baseline and all prints stay private.

## Rebuild and review

Use [the engine prerequisites](../../../../engine/readme.md) from the
root of a clean checkout. Set P, PACKET and WORK as in the private
assignment. Reserve one CPU job and check memory and free space before
starting. Use a new scratch path after each source change.

```sh
set -eu
umask 077
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w09.mp4"
SERIES="$WORK/takes/w09"
DIR=films/skeleton-dance/windows/w09
SCRATCH="$(mktemp -d "${TMPDIR%/}/w09-XXXXXXXX")"
timeout 160 "$P" -B engine/workflow.py --source "$SOURCE" check-packet w09 --packet "$PACKET"
timeout 120 "$P" -B engine/workflow.py --source "$SOURCE" story w09
timeout 2400 "$P" -B engine/workflow.py --source "$SOURCE" cycle w09 \
  --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$SCRATCH"
```

Set TAKE to the numbered pass reported by cycle, for example
`TAKE="$SERIES/pass-0001"`. Use the local serial helper for the two
additional tests. The workflow commands take the shared lock themselves.

```sh
timeout 160 "$P" -B serial.py 150 "$P" -B "$DIR/test-gestures.py" "$TAKE/print/picture.mp4"
timeout 160 "$P" -B serial.py 150 "$P" -B "$DIR/test-handoff.py" --source "$SOURCE" --take "$TAKE"
```

The gesture test checks both turns, the first spread and the exposed
throat edges in decoded pictures. Replay it on the earlier faulty take
to see the missing divisions, tips and light. The handoff test binds the current print
to its inherited controls, reprojects the final exposure and restarts
on its last sample. It compares both coats and the moving fork separately
from the stationary paws and hands. A duplicate of 5759 must fail.

Use [the original controls](../../review.json) through the window
workflow. Its seven extra observations at local 480 cover both pairs
of leg and ankle sections, jaw material and both sides of the jaw seam.
Keep all review sheets, earlier passes and recorded findings. Follow
[the editorial procedure](../../../../docs/editorial.md) before writing
the new private editor.json. Then run the contributor check.

```sh
timeout 180 "$P" -B engine/workflow.py --source "$SOURCE" verify w09 --series "$SERIES"
```

The assembly owner still checks 5278–5281 and 5759–5762 in the actual
joined print. Neither adjacent window contributes pictures to this file.
