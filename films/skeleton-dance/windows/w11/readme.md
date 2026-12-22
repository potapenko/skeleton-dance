# Head first · w11

This window covers the first 511 slots of the lawn solo in *The Skeleton
Dance*. The cut at 6391 replaces the view through the pelvis with the back
of the inverted performer. Slot 6902 belongs to w12. The projector uses the
actual interval of each exposure, including the fraction of drawing 2757
on the last two slots. Drawing 2758 is a pose target only.

## What moves

The crown descends before the toes straighten. Brief impact strokes flank
the head. The spine gives way, the ribs rotate and the detached bones
fall over the face. The pile holds on 2565–2572. The hands hang behind the
outward knees as the rib cage rises. Both arms fold, the jaw opens, and
the head crosses the top edge on the jump. Watch both eye openings change
shape as the face comes up. The first landing goes into a deep crouch.
The hands open and the feet stay loaded. The face holds in left profile
before turning through front to the right.

The long walk uses alternating arms and bent knees. The heel rises before
the trailing toes leave the lawn. The same poses recur further along
the set. During the fast steps both fists draw in, the jaw stays open,
and the legs exchange support in four exposures. The torso turns first
and the feet settle into a wide left-facing hold. In the next movement
the forward hand reaches out, the trailing foot rolls and lifts, and the
camera reverses. The fence remains in view.

The private survey contains camera-space contours and the observed
placements of the recurring drawings. It is measured from the assigned
negative. The annotation files record both arms, both legs, small features,
occlusions and ambiguous readings. They are private production inputs.
No picture, frame mask or colour sample from the film is projected.

- [measurements.py](measurements.py) reads one short group of poses at a
  time. It registers repeated drawings by the performer, tracks stable set
  features separately and fits knots around both material and ink openings.
  The hand survey identifies the two sides of the toe fan. It also supplies
  narrow strokes that the negative resolves only at a few points.
  Negative stroke widths in `details.txt` mark the receding surface.
  Read the other two signed fields in the context of their files.
  In `reject.txt` a positive area locates an isolated shape approximately.
  A negative area gives the exact sample count on the threefold survey.
  The latter requires a unique match at the measured centre. When the
  rib cage turns or a hand crosses a slab, inspect both edges of the
  opening on the negative before marking the background. A thin phalanx
  can have a lower peak density than the field seen through the palm.
  In `bridges.txt` the width has a direction. A positive stroke follows
  a dim portion of a bone. A negative stroke keeps the narrow space
  between two bones open. The third finger at 6489, the lower ribs at
  6491 and the outstretched hand at 6579 illustrate the distinction.
  On the fast steps, the light through the jaw changes as a tree and
  two rails pass behind it. The survey in `apertures.txt` distinguishes
  the ink inside each mouth from the part open to the scene. The same
  comparison separates the fixed stone from the nape on 6519–6522.
  On 6602–6607 compare the spread fingers over the tilted stone with
  the same hand on 6682–6687. The thumb rises nearly straight up,
  the tip of the next finger points out and the lower three turn down
  at different distances from the wrist. Follow the four spaces between
  them as the surface behind them changes. On 6614 and 6647 the dim
  section of the lowest finger continues to its brighter tip. The turns
  on 6574 and 6837 also reveal a narrow bridge between each socket and
  the nose. The study records those ridges separately.
- [choreography.hpp](choreography.hpp) gives each chain two pivots and
  an independently carried extremity. Interpolation between photographs,
  depth changes at a crossing, gravity and distal lag are animation choices.
  Nothing adds a secondary displacement to a source anchor. The high knee
  can cross the other shin without moving that shin's toes. On a loaded
  foot the visible end can change from heel to toe. At that change the
  ankle carries the visible fan intact through the intervening slot.
  In the deepest crouch the right side of the picture shows the knee
  just above two toes. On 6508 the knee rises past the toes. The ball
  of the foot stays on the ground as the ankle begins to turn.
  At the spring both wrists turn over quickly. The fingers pass above
  the forearms as the two elbows rise.
- [program.hpp](program.hpp) curves the stroke through each contour, keeps
  the hollows of the face dark and shares one ivory light across the
  teeth and jaw. The impact marks use the exposure clock. Four pairs
  appear on 6399, spread on 6401 and reach the lower edge on 6404.
  They disappear on 6406. The shaft in shadow follows the rotating
  arm, including the narrow bridge below the elbow. Behind the last
  tooth on the rise, a short ink return moves with the skull. The gap
  at the front of the mouth stays open to the scenery. Across the
  clearing, one vertical gradient follows the crown and one shadow
  follows each contour. Both use the [incoming solo's light](../w12/dancer.hpp).
  At the roll, the upper toe has a separate half-tone. Reflected light
  on the lower toe follows the joint until the toes turn down. The [common
  stage](../../units/lawn/program.hpp) owns the complete lawn, pan and
  light behind both segments. The actor's survey records local support
  motion.
- [review.json](review.json) uses local slot numbers. Its measurements are
  on the unchanged 488 × 360 film plane. A scan can miss a digit beyond
  the scan line. Always inspect both sides of the gap in the decoded print.
  In particular, revisit 6399, the pile hold, 6458 and the gaps in the
  crouch. Inspect the toe turns on 6573, 6633, 6653, 6713, 6733 and
  6885. Look along the raised toes at camera height y = 304 on 6597
  and 6639, then again on 6677 and 6719. The short third tip recedes
  into half-tone. Follow the two spaces as the ankle rolls forward.
  Check the folded knee and both tooth rows each time the four
  running poses return. Compare the outgoing heel on 6897–6901 with
  the fence and the next drawing in the negative. The grass above the
  raised knee must move with the set through the seven returns of 2703.
  On 6754 the lower edge of the jaw crosses the sloping marker. The
  marker is visible through the mouth on the following exposure.
  At the exit compare drawings 2756–2759. The arm covers and uncovers
  the marker while the point of light at the right end of the rail stays
  in view. Follow it in the bare set at the same times. The five exposed
  ribs on 6901 must leave room for the lawn between their lower arcs.
  The rear fingers frame an opening through which the grass moves.
  The near hand changes its visible count as the fingers curl together.
  Check the thin parts on the decoded picture at both delivery size
  and the original camera size.

## Offline reproduction

Use the dependencies in the [engine guide](../../../../engine/readme.md).
Start at the project root. The coordinator supplies an authorized packet
directory in `PACKET`, the production directory in `WORK`, and the private
Python executable in `P`. The assignment, the original WebM beside it,
the preserved 511-frame baseline, and the two private studies are needed.
Keep the same branch and the one-job CPU guard. Use one command at a time
after checking memory pressure and available disk space.

```sh
set -eu
umask 077
export WORK
export PLAYPHRASEME_LAWN="$WORK/lawn-study/survey.bin"
STUDY="$WORK/w11-study"
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w11.mp4"
HERE=films/skeleton-dance/windows/w11
SERIAL="$PWD/serial.py"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" check-packet w11 --packet "$PACKET"
timeout 1050 "$P" -B take.py --wait 900 --source "$SOURCE" story w11
(cd "$STUDY" && shasum -a 256 -c inputs.sha256)
```

To measure a fresh book, use the same private `guide.txt`, `cleanup.txt`,
`bridges.txt`, `reject.txt`, `toes.txt`, `details.txt` and `apertures.txt`.
Check their hashes before use. Keep the [common lawn](../../units/lawn)
unchanged. The commands below create a private working directory outside
Git and leave the original book in place.

```sh
NEW=$(mktemp -d "${TMPDIR:-/tmp}/w11-rebuild-XXXXXXXX")
export PLAYPHRASEME_W11_CURVES="$NEW/solo.curves"
timeout 1070 "$P" -B "$SERIAL" --wait 900 150 "$P" -B "$HERE/make-curves.py" \
    --packet "$PACKET" --study "$STUDY" --out "$PLAYPHRASEME_W11_CURVES"
(cd "$NEW" && shasum -a 256 -c "$STUDY/rebuilt.sha256")
```

The actor survey contains 103 distinct drawings including the outgoing
target and 205 placements. The SHA-256 of the rebuilt book must be
`2685f4ee070903502e0d46947e1f201ac26e42541ee9bad941e17f38b607fd08`.
The C++ reader also checks the book before drawing the first frame.

The first print is immutable. Use a fresh recovery directory for each
changed projection. Reuse a recovery directory only for identical code
and block size. For a separate reproduction use a fresh private series.
The workflow reserves the CPU itself.

```sh
SERIES="$NEW/takes"
timeout 3350 "$P" -B take.py --wait 900 --source "$SOURCE" cycle w11 \
    --packet "$PACKET" --baseline "$FIRST" --series "$SERIES" \
    --block 24 --scratch "$NEW/chunks"
```

For a separate diagnostic player, give `assignment::Player` a second
argument. Use `assignment::View::monochrome` for contours, `::bones` for
isolated lit material, or `::set` for the uninterrupted pan without the
performer. The default always prints the complete colour scene.

Check the landmarks, unlit and lit views, earlier footage, registered
comparisons, holds, all intermediate motion and the exits from the holds.
Review the actual encoded output at delivery and screening sizes. Follow
[the review procedure](../../../../docs/editorial.md) before recording
individual observations in the new private editor sheet. Verify with
`timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" verify w11 --series "$SERIES"`.
Use the private study's `check-light.py` on the two decoded prints at 6902.
Its instructions and earlier failure are in `$WORK/w11-study/rebuild.md`.
It measures the palm, forearm, ribs, pelvis and crown separately and follows
the light across the widths of the forearm and three rib arcs.
The assembly owner also checks the cut, the pan through 6902 and full
playback after the two windows are joined. Contributor verification does
not grant publication or director approval.
