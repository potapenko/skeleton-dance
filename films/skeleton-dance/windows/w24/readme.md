# The laugh

Section 23 starts on drawing 5893. The last exposure, 6276, belongs
to this scene through film frame 15707. There is a cut at each end.
Use the half-open interval [14747,15708) and the original 488 × 360 camera.
This is one silent picture assignment for The Skeleton Dance (1929).

## Reading the action

The knees open while the elbows tuck in. As they exchange positions the
jaw drops between two tilted sockets. The right thigh on screen crosses
in front of the wrist. The opposite knee passes behind the left hand,
then swings across the forearm. The shoulders grow to fill the corners.
The flowers, leaning stones and tree stay fixed.

Read the two approaches separately. The close views use three drawings.
Each has 13 upper teeth and 15 lower teeth, including a very narrow end
at screen right. The lower facets visible on the approach belong to the
fronts immediately below them. The two rows close with small triangular
spaces between them. On the later visit the open jaw holds through three
successive exposures, 6045–6047. The repeated upright pause near the end
of the shot is longer. Both are in the source exposure table.

When the collar bones lift, five ribs on either side change from a single
chest into a fan of separate pieces. The wrist, two ranks of finger bones
and the spreading toes separate in turn. The legs fold and the jaw snaps
shut. The skull lifts clear of the same standing body twice. The clipped
toes on the standing figures and the far digit behind the knee do not
establish the shape of the concealed ends. The two rising and sinking
phrases and the clipped sounds later in the passage suggest a laugh.
The picture clock follows the drawings.

## What the program uses

* The measured inputs are the approved w24 packet, the lawn survey and the
  procession camera. The set has its own registration for this view.
  Follow the [lawn](../../units/lawn/readme.md) and
  [procession](../../units/procession/readme.md) guides for those inputs.
  No other window's player or curve book is required.
* `survey.py` checks the negative, matches each recurrence to its source
  drawing and records its displacement. The median of the registered
  returns helps distinguish a fine line from damage. Each exposure keeps
  its own position. A repeat changes no joint angle. Read the two hands
  separately when clear of the wrists. The last release has almost one
  camera unit of local vertical displacement.
* `body.py`, `extremities.py`, `face.py` and `dentition.py` nominate the
  individual visible pieces. `creases.py` measures the hooks at the
  temples and the inward pen strokes above the teeth. Their ends can
  be lost to the enclosing outline even with both tooth rows intact.
  `anatomy.py`, `contours.py` and `shade.py` recover the ordered contours,
  openings and the reverse faces of the ribs. On a foreshortened toe or
  jaw edge the local light can fall below the level of the lawn. Measure
  across the shaft between the two dark flanks. The numeric nominations
  refer to connected light regions on this
  specific transfer. They cannot be transferred to a different negative
  or another decoder without a fresh reading. The private inventory
  records the positions, sizes, tilts and exposures. The curve book
  contains only names, timing, placements and closed paths.
* The C++17 player constructs cubic arcs, coordinates the two tooth rows
  with their jaws, pivots long bones about the moving joints and draws
  the contacts in depth order. A cheek stroke is pinned to the plate at
  its outer end. Its free end can turn up as the mouth opens. The upper
  ribs pass behind the moving shoulders. Their dark sides meet the back
  of the jaw. The lower rib follows the underside of the shoulder as it
  leaves the camera. On the loaded step the upper end of each thigh rolls
  against the pelvis. Fit that contact without dragging the knee or the
  planted end. The later release has intentional space between bones.
  On the first small grin one continuous contour runs from the dome
  to the chin. The two short teeth on the left come away from it on
  opening. The dark surface inside the mouth stays behind those teeth.
  On 5916 the continuous chin covers the upper rib. Keep its outside
  edge separate from the tooth motion when the drawn jaw changes again.
  Motion between source drawings is inferred.
  The attachment points, depth changes, pen width and lighting are
  authored. The skull, lower jaw and both tooth rows pass through one
  light in head coordinates. The material study and the set can each be
  projected alone. The player reads no camera images or audio.

## Private rebuild

Use the repository root, the shared CPU queue and the interpreter selected
for the picture. The calibration was made with Python 3.12.10, NumPy 2.5.5,
OpenCV 5.1.0 and the local FFmpeg. See [the engine guide](../../../../engine/readme.md)
for the print dependencies. Set `PACKET` to the verified w24 assignment,
`WORK` to the private production directory and `P` to that Python.
Keep all generated material outside the checkout. Choose an unused study
directory on a fresh rebuild. Keep the previous print and review series.

| Private input | SHA-256 |
| --- | --- |
| Supplied `source.webm` | `3800e7ff02f28aac8f9f093fd413ac76bca7350e7929cbd167e99d9188f3f00b` |
| Packet `original.mkv` | `cb3ecc1dc0a4950d9290f276e2cab857e017e989a9a007e963288e1b5509934b` |
| `lawn-study/survey.bin` | `645e2bc05d7da2d297a677f1a3633414a8903f2314a39eec4a920159af61a5a9` |
| `procession-study/camera.bin` | `2e4f09677f3d5f12fbdb94c2da9b8bb81b8540acf59a4bf0fa51cd01c6742b8a` |
| Rebuilt `w24-study/bones.bin` | `9b2f7da083add3a7cbdec9d1e8eb341c49403e821cd3137567b9b7c784e33a04` |

```sh
set -eu
umask 077
export WORK
D=films/skeleton-dance/windows/w24
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w24.mp4"
SERIES="$WORK/takes/w24"
STUDY="$WORK/w24-study"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
timeout 1080 "$P" -B take.py --wait 900 --source "$SOURCE" check-packet w24 --packet "$PACKET"
timeout 1030 "$P" -B take.py --wait 900 --source "$SOURCE" story w24
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/prepare.py" --packet "$PACKET" --out "$STUDY"
```

For a second build use a fresh destination, then compare its two files
with the production study. Set `PLAYPHRASEME_LAUGH` to the absolute path
of the new `bones.bin` to test that copy. The player checks the whole
book before drawing. Keep `WORK` unchanged for the shared set.

```sh
R="$(mktemp -d "${TMPDIR%/}/w24-review-XXXXXXXX")"
timeout 1070 "$P" -B serial.py --wait 900 150 c++ -std=c++17 -O2 -Wall -Wextra -Werror \
    "$D/test.cpp" $(pkg-config --libs --cflags cairo) -o "$R/test"
printf '5929 0\n5931 0\n5932 0\n' > "$R/poses.txt"
for mode in unlit scenery isolated print
do
    timeout 1070 "$P" -B serial.py --wait 900 150 "$R/test" 720 "$mode" \
        < "$R/poses.txt" > "$R/$mode.bgra"
done
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/motion-test.py" \
    --player "$R/test" --inventory "$STUDY/inventory.json"
```

Each diagnostic record is a source drawing followed by the zero-based
step on its exposure. Output is packed BGRA at the chosen height and
61:45 aspect ratio. Inspect the unlit drawing first. Use the actual
exposure clock to review the changing toe contacts, both approaches
and the return to an upright hold. Record the issues before looking
at scores. Repeat the earlier controls on each repair.

For the private review, append `--negative "$STUDY/negative"` to the
motion test to require the original nine faults to fail. The directory
contains camera-registered, unlit C++ observations named by global frame.
Keep it with the earlier private studies, outside the source package.

Test both sides of the jaw as it advances and withdraws. The return of
each upper rib can become exposed above the rib for just one slot. Look
at the free end, its dark underside and the shoulder separately. The
contact test uses the exposed grey of the isolated stage, the ink
width over the arc and the lateral movement of the jaw contour. Add
`--negative "$STUDY/negative-contacts"` for the seven interrupted or
crossed contours from the earlier private trials.

```sh
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/contact-test.py" \
    --player "$R/test" --inventory "$STUDY/inventory.json" --out "$R/contacts.json"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/stride-test.py" \
    --player "$R/test" --inventory "$STUDY/inventory.json" --out "$R/stride.json"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/chin-test.py" \
    --player "$R/test" --inventory "$STUDY/inventory.json" --out "$R/chin.json"
```

The stride test covers the earlier moving intervals while the hips are
still in view and the first exposed rib before the full enlargement.
Add `--negative "$STUDY/negative-rush"` to replay the rejected contact
drawings from the next colour print.

The chin test works at 2928 × 2160. It reads the inside of the short
grin, the lower edge as the face approaches, and the small corners
where the passing jaw exposes the back of a rib. The two openings under
the lower arch remain visible. To replay the earlier faults, append
`--negative "$STUDY/negative-chin"`. The private crops contain the
rejected unlit drawings from pass-0006 and the trial that covered too
much of each lower opening. Filenames give the global frame and part.

## Print and recheck

Run the assignment from the film root, one command at a time. Check memory
and available space before a new job. If a job cannot start because the
shared lane is busy, keep only one request in that lane. A stopped print
can reuse the scratch directory for the same sources, curves and block
size. Use fresh scratch for changed code.

```sh
SCRATCH="$R/blocks"
timeout 1080 "$P" -B take.py --wait 900 --source "$SOURCE" check-packet w24 --packet "$PACKET"
timeout 3350 "$P" -B take.py --wait 900 --source "$SOURCE" cycle w24 \
    --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$SCRATCH"
```

Use the new pass directory printed by the cycle for `PASS`. Check the
actual silent file with the same shared set and the same actor book.
Choose a new private folder `CHECK` for each inspection.

```sh
MOVIE="$PASS/print/picture.mp4"
mkdir "$CHECK"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/readback.py" \
    --inventory "$STUDY/inventory.json" --baseline "$FIRST" --movie "$MOVIE" --out "$CHECK/features.json"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/persistence.py" \
    --player "$R/test" --inventory "$STUDY/inventory.json" --baseline "$FIRST" \
    --movie "$MOVIE" --out "$CHECK/marks.json"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/field-test.py" \
    --player "$R/test" --inventory "$STUDY/inventory.json" --baseline "$FIRST" \
    --movie "$MOVIE" --out "$CHECK/fields.json"
timeout 1510 "$P" -B serial.py --wait 900 590 "$P" -B "$D/compare.py" \
    --packet "$PACKET" --baseline "$FIRST" --picture "$MOVIE" --out "$CHECK/comparison.mp4"
```

The columns in the silent comparison show the photographed exposure,
earlier colour print and new print, from left to right. The first column
uses the measured source clock including the fractional offset at entry.
The curve study tests the changing gaps in both rows along the actual
tooth centres. The mark check follows light and ink through every output
slot. The field test samples uncompressed and decoded gradients separately
and checks both sides of compression restarts.

The first full-resolution C++ print raised six further issues. The pen
stopped short of the nose and a jaw shadow extended over the lower teeth
on the left. The turning foot lost part of its rear toe and the bent
knee hid too much of a fingertip. At full release the last small tooth
merged into a jaw rail. On the opening in between two close drawings
the lawn showed briefly between the ribs and the shoulders. Preserve
the original C++ print in the series. The fixed baseline remains the
earlier colour print. Replay the new controls on both H.264 files. They
are also part of the camera comparison.

At 14834 the next moving comparison exposed a gap under the descending
shoulder, just before the close approach. On 5926 a rib was continuous
with a shoulder, so its dark reverse had been missed. The same screening
revealed lost support at the turning hip on 14791. Replay those later
controls against the corresponding earlier print.

At native size the moving chin on 14751 had followed the upper teeth.
The lower rim almost vanished. It became too thick on closure at 14761.
At 14953 a strip of lawn appeared between the chin and the chest. I
also found much smaller openings where the dark returns on 5924 and
5927 met the light contours. Preserve pass-0006 to repeat these tests.
Check the early grin, the turn through 5916 and both approaches again.

```sh
PRIOR="$SERIES/pass-0001/print/picture.mp4"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/ink-test.py" \
    --prior "$PRIOR" --movie "$MOVIE" --out "$CHECK/ink.json"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/ink-test.py" \
    --group rush --prior "$SERIES/pass-0003/print/picture.mp4" \
    --movie "$MOVIE" --out "$CHECK/rush.json"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$D/ink-test.py" \
    --group chin --prior "$SERIES/pass-0006/print/picture.mp4" \
    --movie "$MOVIE" --out "$CHECK/chin.json"
```

Read the [editorial procedure](../../../../docs/editorial.md) and
[handoff](../../../../docs/handoff.md). Review the current parts, two-way
differences, overlays, complete frame and neighbouring actions. Register
an open finding against its actual global film frame before making a repair.
Retain the previous take. Fill the new `review/editor.json` by hand with
the contributor's own observations and any remaining uncertainty. Only
then check the latest pass.

```sh
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" verify w24 --series "$SERIES"
```

The assembler checks both cuts again on the joined film. A local picture
review carries no authority to publish or to sign for the director.
Keep this silent window for the separate [edition colour pass](../../../../colour/readme.md).
The edition needs its own screening after grading.
