# The long stride

The solo continues from the left-facing reach at film frame 6902 to the
airborne pose at 7539. The owl enters at 7540 in the following shot.
This folder supplies the silent C++ player and its local controls.

## Build privately

Use a clean copy of this film project, the libraries in the
[engine guide](../../../../engine/readme.md) and the owner's matching
private packet, stride study and shared lawn survey. Work from the project root. Set `P` to the
Python interpreter with NumPy and headless OpenCV, `PACKET` to
`w12-the-stride`, `STUDY` to the private `w12-study` and `WORK` to the
coordinator's production directory. Keep originals, studies, takes and
temporary outputs outside the checkout. Use the local CPU queue and check
memory pressure and free space first. Set `SERIAL` to the approved
one-job helper. The workflow commands use their own lock.

```sh
set -eu
umask 077
export WORK
export PLAYPHRASEME_LAWN="$WORK/lawn-study/survey.bin"
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w12.mp4"
SERIES="$WORK/registered/w12"
R=$(mktemp -d "${TMPDIR%/}/stride-XXXXXXXX")
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$R"
timeout 160 "$P" -B engine/workflow.py --source "$SOURCE" check-packet w12 --packet "$PACKET"
timeout 120 "$P" -B engine/workflow.py --source "$SOURCE" story w12
timeout 160 "$P" -B "$SERIAL" 150 "$P" -B "$STUDY/rebuild.py" --packet "$PACKET" --out "$R/stride.bin"
export PLAYPHRASEME_W12="$R/stride.bin"
timeout 2400 "$P" -B engine/workflow.py --source "$SOURCE" cycle w12 \
  --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$R/blocks"
```

With the bounded waiting helper, increase the outer helper timeout by
150 seconds. To use the existing study directly, set `PLAYPHRASEME_W12`
to `$STUDY/stride.bin`. Omit `--out` to check reproducibility without
keeping another copy. The private study includes the two measurement
scripts and the `input` directory with joint bindings, local readings
and pencil corrections. Its rebuilder checks the lossless clip, decoded
camera samples and resulting geometry with SHA-256. The player checks
the geometry before loading a pose. It never opens the source film,
a reference picture or an earlier print.

Keep the same series and baseline throughout a repair. Reuse scratch
only for the same program and block size. Inspect the decoded movie,
parts, overlays, unshifted whole pictures, neighbouring frames and
motion as described in the [editorial guide](../../../../docs/editorial.md).
Enter observations only in the new private editor sheet, then run

```sh
timeout 180 "$P" -B engine/workflow.py --source "$SOURCE" verify w12 --series "$SERIES"
```

## Read the layers

- [Score](score.hpp) binds 255 exposures to 116 contour drawings. The
  first walking phrase repeats after 32 exposures. The high steps repeat
  the torso before they repeat the legs. Keep the two thigh crossings
  separate. At 2932–2934, check the return 64 drawings later and both
  adjacent poses before interpreting the faded outlines.
- [Dancer](dancer.hpp) places the measured exterior, openings and fine
  pen marks on the same articulated pose. The joint guides, interpolation,
  reduced swing at crossings, colour and light are reconstruction choices.
  The sole takes the photographed motion relative to the passing lawn.
  One coat of ivory runs from the brow through both tooth rows.
- [Shared lawn](../../units/lawn/program.hpp) uses one registered roll of scenery
  for the entire solo from w11 through w12. Its stage checks the scenery
  embedded in the stride study against the separate, pinned lawn survey.
  Both files are required even for a cold start inside a stride. The camera motion,
  silhouette groups, markings on the turf and broken light on the bark
  come from correspondences in the original. The cemetery planes, shading,
  stone bevels, fine branches and lights are drawn in code. There is no
  independent motion added to a distant marker.
- [Player](program.hpp) accepts the shared global cue. Use
  `assignment::View::Pencil` for the unlit performer or
  `assignment::View::Scenery` for the unobstructed set. The default is
  the colour print. At the pause the open jaw stays still. The two pale
  socket drawings at 2888–2889 are deliberate. Keep the clipped crown
  through the outgoing exposure.

Fine divisions in the open teeth, side-on toes and covered hands can
fall below a camera pixel. The private inventory marks uncertain readings.
The colour treatment does not establish the historical colours.

## Test the weight transfer

The high, crossed knee alternates between the two legs. Matching screen
roles instead of physical legs made the planted toes float at 7321, 7401
and 7481. Check these in-betweens and their six surrounding anchors with
the [contact test](check-step.py). It measures the row of the lowest
visible toe and its area in the ground strip. Run this alongside the
editorial rules. Use the actual silent candidate as `TAKE`.

```sh
timeout 160 "$P" -B "$SERIAL" 150 "$P" -B films/skeleton-dance/windows/w12/check-step.py --picture "$TAKE"
```

To reproduce the earlier failure, replace `--picture "$TAKE"` with
`--pencil "$STUDY/inspection/early-step"`. Expect all three losses.
The contact test does not judge the upper-body turn or the lighting.

## Registration of the comparison

Keep the original failed series at `takes/w12`. Use `registered/w12`
for the W4 recalibration agreed after the first joint screening. The
held crown uses the largest connected light component in its original
box because the rail and a sliver of stone fall inside it. The hand
comparison begins at row 138, below the separate stone edge. It retains
the palm and all five tips. Both keep the same light levels, exposure
selection, overlap and edge limits. The private inspection compares
both selectors on the same source, baseline, discarded and new print,
including missing-material probes. Keep the other controls intact.

Run [the five-finger test](check-fingers.py) on the same silent picture
with the same single-job helper. Supply the movie as its one argument.
It checks the four hanging digits and the higher hooked thumb on both
open-hand accents. It repeats the W4 negative probe, deletes one finger
at a time and joins adjacent pairs in memory. A whole-palm match alone
missed a removed digit on the first accent.
