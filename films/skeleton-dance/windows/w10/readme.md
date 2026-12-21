# Through the mouth

The player owns [5761, 6391) at 60 Hz, source drawings 2302 through
2553. The next frame is a cut. Supply an unmodified checkout with the
shared engine and the approved cat study two directories above this one.
There is no media or drawing pack dependency at projection time.

## Performance

* [The player](program.hpp) asks the approved cat scene for the entry
  pose. A cast-free instance of the same scene supplies the painted set,
  paper and moving twig. The branch is behind the falling coats. The
  advancing forehead eventually passes in front of the branch. The last
  view of the clearing has a held fork.
* [Flight](flight.hpp) keeps the exposed paws planted while the sleeves
  catch the shoulders and fall. Near and far hocks fold before the jump.
  The forepaws sweep around, the tail uncoils and the trailing feet
  separate. The last foot at screen right leaves later than the left one.
* [The visitor](visitor.hpp) starts with the pilot's grip. The hands stay
  in stone coordinates during the two looks. The elbows own the wrists
  throughout the crossing. The fingers, ribs, feet and upper arms fall
  into shadow. The brighter forearms turn over one another. Hands move
  first at the final push. The feet remain behind the approaching head.
* [Timing and bone surfaces](bone.hpp) and [the face](expression.hpp)
  preserve the looks, held exposures, long calls and shorter replies.
  [The rush](rush.hpp) carries two separate sockets and the nasal notch.
  [The teeth](enamel.hpp) change apparent width, number, lean and spacing.
  Both rows share the head's field, including the moving chin.
* [The passage](passage.hpp) holds the darkness, then opens through the
  rib cage. The foreground arcs, short vertebral processes, pelvic arch,
  folds of the legs and toes each have their own rate of enlargement.
  The opening exposes the actual set at its original scale.

The edition, timing and local landmarks come from the supplied pictures.
The curves, joint constructions, depth ordering, interpolated trajectories
and moonlight are hand-authored. The tiny marks near the corners of the
teeth and the strands in a moving tuft can merge on the camera grid.
The construction makes no claim about hidden roots or historical colour.
For an isolated drawing supply a second constructor argument of type
`cats::Style`. Use `flat` to suppress the light, and the `left`, `right`
and `visitor` switches to inspect each performance or the set.

## Rebuild

Start at the project root. Follow the [technical guide](../../../../engine/readme.md)
for the local C++17, Cairo, FFmpeg, x264, Python and memory requirements.
Set `P` to that Python executable and `PACKET` to the private
`w10-through-the-mouth` folder. Its parent holds the supplied WebM.
Set `WORK` to the private production directory with the matching
`baselines/w10.mp4` and a takes directory. A clean source checkout uses
the same pinned packet and baseline. Reuse the existing series for
repairs. Run one CPU stage at a time.

```sh
set -eu
umask 077
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w10.mp4"
SERIES="$WORK/takes/w10"
timeout 160 "$P" -B engine/workflow.py --source "$SOURCE" check-packet w10 --packet "$PACKET"
timeout 120 "$P" -B engine/workflow.py --source "$SOURCE" story w10
timeout 2400 "$P" -B engine/workflow.py --source "$SOURCE" cycle w10 \
  --packet "$PACKET" --baseline "$FIRST" --series "$SERIES" --block 24
```

Keep the failed passes. Inspect the synchronized print, the previous
attempt, both sides of the entry, the cut and the complete performance.
Follow the [editorial procedure](../../../../docs/editorial.md). Write
observations on the new private editor sheet after inspection. Verify
the latest proof with the following command.

```sh
timeout 180 "$P" -B engine/workflow.py --source "$SOURCE" verify w10 --series "$SERIES"
```

This produces the silent picture only. The assembly owner checks the
neighbouring prints on the common clock. Keep the source film, comparisons
and personal observations outside the checkout.

### Entry regression

Build [entry.cpp](entry.cpp) with C++17 and the Cairo flags in a private
temporary folder. Use the same local resource guard for compiling and
running it. This compares the complete 5761 drawing with the approved
pilot, then compares 5762 from both a cold start and sequential playback
at 2928 by 2160. The eyes, grip, feet and uncovered moon must stay
identical. Both coats and the gust must move. The right coat crosses the
lunar edge, so the test also removes the right cast member and checks
the underlying light. Run the comparison again on the decoded print
with allowance for compression.
