# Over the head

This scene covers the second half of section 20. It owns 701 silent pictures, film slots [11496, 12197). The first half second establishes the wrist order. The final second shows how the weight transfers. Keep the camera on the original 488 × 360 grid until the 6× projection.

## What moves

Use the four track names in the order the dancers appear across the **entry of this window**. These are local observation names. The pair in the centre keeps its order while the two outer dancers leave through opposite edges. The left outside dancer has turned sooner. At the handoff the right outside dancer is still turning from the rear. Check the skull first and then follow the hand past the nearer arm.

The two middle partners stop with heels together. The long and short bodies exchange roles without crossing the centre. During the high step the bent leg travels in front of the hanging wrist. Watch each hand again on the far side of the loop. On the next return the right partner curls the wrist over its head and strikes down. Both apertures of the other skull narrow and the jaw drops on the blow. The hand releases before the pelvis rolls up. The crown takes the weight, compresses against the grass and recovers. The two gripping hands meet separate ankles. They come together as both upper feet brace on the partner. The first pan follows the rebound.

The sound supplied with the assignment is a timing reference. A high phrase falls away briefly near the first rest. The alternation of high and low attacks accompanies the exchange of height. A contest becoming a balancing act is one interpretation. There is no retiming to the music.

## Construction

- The optical notebook reads only the checked private packet. Horizontal and vertical profiles record each resolved stripe and each interval between stripes in camera order. Both directions matter when a wrist turns edge on. The repeated positions, compressed features and partial exits have separate readings. A run is evidence of a visible mark. It cannot establish the number of fingers hidden in a closed fist.
- The still camera makes it possible to distinguish the two edges of a shank from the lip of a stone. Narrow streaks are measured between opposed troughs. Where a weak glint almost disappears, the neighbouring direction and a continuous pale ridge guide a new reading. The weak exposure at 4835 is constrained by the same step at 4627. The original slot remains in the film. The return is evidence for contours damaged by compression.
- Every private page contains contour knots and two short displacements per knot. The C++ player evaluates the visible side of each turn, fits cubic arcs to the resulting knots and paints cavities, outline and ivory. Each source time has zero drift. A local displacement estimate guides the short movement around each pose. The reach has a separate shoulder, elbow and hand constraint. The first contact and the blow have discrete changes of overlap. The projection can start inside a movement.
- The engraved sockets and teeth, the changing underside of the chest and all open gaps are part of one drawing at a time. Actor isolations show exposed parts only. A hidden fingertip is never extrapolated into a complete hand. The shared [procession stage](../../units/procession/readme.md) paints its own set with the original cue. The actor positions do not inherit its displacement.
- Ivory, the direction of moonlight, the amount of reflected light and the motion between sampled poses are artistic choices. The monochrome copy cannot recover the original colours. On some turns the two tooth rows meet in black and the outline alone cannot resolve the individual teeth. No separate eye glints are assumed in the dark sockets.

## Private inputs and rebuild

Use the checked w19 packet, the common master beside it, the allocated baseline and the private lawn and procession controls. Keep all of them outside Git. Use the interpreter, compiler and media tools in [the engine guide](../../../../engine/readme.md). Run from the film root, with `PACKET`, `WORK` and `P` set by the operator. The following variable names assume a new output location or an exact regeneration of the specified files.

```sh
set -eu
umask 077
export WORK
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w19.mp4"
SERIES="$WORK/takes/w19"
STUDY="$WORK/w19-study"
D=films/skeleton-dance/windows/w19
mkdir -p "$STUDY" "$WORK/takes"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" check-packet w19 --packet "$PACKET"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" story w19
```

Prepare the private profiles and curves once in an empty study directory. The player checks the whole curve book, page order and sizes. The profiles are for the contributor. Only the book is needed by the player in addition to `lawn-study/survey.bin` and `procession-study/camera.bin`. On a repeat build use a fresh directory and compare the new book with the preserved one. If the files differ, stop and check the dependencies.

```sh
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/measure.py" \
    --packet "$PACKET" --out "$STUDY/profiles-31.jsonl.gz" --inventory
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/measure.py" \
    --packet "$PACKET" --out "$STUDY/bows-31.bin"
```

Use a fresh scratch path for each new source revision. Reuse checked intervals only for an interrupted render with unchanged inputs and block size.

```sh
SCRATCH=$(mktemp -d "$STUDY/print-XXXXXXXX")
timeout 3350 "$P" -B take.py --wait 900 --source "$SOURCE" cycle w19 \
    --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$SCRATCH"
```

Inspect the new pass. Set `PASS` to that directory. The comparison shows the supplied negative at its recorded times, the earlier print and the candidate, in that order. It is silent. Review the source audio separately in the packet.

```sh
PRINT="$PASS/print/picture.mp4"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/check.py" \
    --earlier "$FIRST" --picture "$PRINT"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/compare.py" \
    --packet "$PACKET" --earlier "$FIRST" --picture "$PRINT" --out "$PASS/comparison.mp4"
```

Use `Player::inspect` with the original cue and `flat`, `set`, `first`, `second`, `third`, `fourth` or `grip` to examine the unlit and isolated views. The last group is the joint between the raised legs and the carrier's hands. The ordinary `draw` entry always projects the complete lit picture. Inspect all case sheets, the subject nominations, the exposure neighbours, the set and consecutive decoded pictures at both sizes. Revisit the first motion after each hold. Use the [shot procedure](../../../../docs/editorial.md) and write a fresh contributor record in the private review folder. No command can supply a visual verdict.

```sh
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" verify w19 --series "$SERIES"
```

The study was prepared on a little-endian host with Python 3.12.10, NumPy 2.5.5 and opencv-python-headless 5.1.0.95. The player used Cairo 1.18.4. The FNV-1a checksum in `score.hpp` protects the entire book, including the incoming velocities and the look-ahead at 4874. The SHA-256 of `bows-31.bin` is `cab5423d5d5ec84e4ca8754e097f15b869c1e6fa507dfd9490f69037b204a446`. Check the original assignment before regeneration. The projector has no decoder, plate, pre-rendered image, SVG or movie dependency.

## Calibration

The forehead crop ends before the bevel that crosses behind the skull. The shoulder enters the broad crop under the closed teeth, so the chin has its own smaller check. At y=147 the returning shank has two light samples on drawings 4658 and 4690 and only one above the same level on 4674 and 4706. Test all four crossings on each return, then check the double width on the first and third returns. Check the left-hand loop on all four returns too, including the two with lower correlation. At 12195 check the end of the higher foot against the earlier print and the finger and ankle positions independently. All measurements refer to the original grid.

At entry the second left arm disappears behind the near elbow for only part of its length. Compare the sloping light run above that elbow, the clear bevel outside the last rib, and the return of the three long finger crests at the right edge. Inspect two adjacent lines of the first skull's teeth. The higher scan alone passes even if the inner tooth line has become one dark bar. The score of the hand and the tooth line on drawings 4594–4595 is independent of how the shoulder-side crest is shaded.

Follow the withdrawal through drawing 4605. Measure the knuckles at 4596 and the return of the far wrist over the same light stone on 4599–4601. On the opposite side the forearm lies in a strip only a few camera samples wide. Read perpendicular to that moving bone. The light stone on either side of it belongs to the set.

At 4836 the left partner has recovered full contrast. The other forehead still reads below the usual bone range. Measure the light between its own socket shadows and brow. Check both heads from local slot 601 through 611 and the central strip of that forehead on 606 and 607. A test at 604 alone misses the defect on the following drawing.

Use the right partner at 4628 as a second reading of the gesture on 4836. The location of the cheek, the two gaps around the chin and the short collar ends can be read on the dim photograph itself. At y=151 look for a continuous ridge returning from the third rib to the sternum. A short loss there survives a test of the entire chest. At the same time the free wrist passes immediately above the knee. At y=215 four light crests can be separated on both exposures. The shorter inner return fades earlier on 4836. Do not extend a stroke below the last visible valley. At y=313 the trailing foot has two rims with a dark centre.

Recheck the passages on either side of the weak step. The hand stays behind the thigh while the knee travels in front of it. At 4837 the short arc of the lowest rib ends above a gap to the elbow. The grass seen through that gap must also stay clear on the opposite side at 4839. Do the same check on the moving wrist just past the pelvis at 4838. Recheck the dark toe channel when the ankle swings in.

## Motion at the strike

Inspect 12146 through 12154 at the delivery size. The hand crosses the crown on 12147. On the next sample a hard boundary between the wrist motion and the elbow motion used to cut across both the palm and the forearm. The reach now blends into the local movement on both sides of the arm. The correction falls away before it reaches the waiting partner. For each actual intermediate time, the notebook also checks the projected order of adjacent knots along their photographed tangent. Equal and opposite corrections keep their midpoint fixed wherever the estimated motion would fold the contour back on itself. These adjustments affect displacement only.

Check the forearm above the stone on 12148. There must be light across the whole span from x=180 through 201 in rows 101 through 110. A wider crop would count the stone instead of the missing arm. Look at both banks of the moving wrist too. Review the compressed brow, the hand releasing and the next sweep into the roll. Keep the hit on its own drawing.
