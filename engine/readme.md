# Drawing and accepting a scene

Start with [the shot procedure](../docs/editorial.md). The worked example is
[Two cats and a visitor](../films/skeleton-dance/readme.md). The film owns
its [score](../films/skeleton-dance/story.json), [assignments](../films/skeleton-dance/units.json)
and [example checks](../films/skeleton-dance/review.json). The shared engine
owns the clock, drawing primitives, projector, comparison tools and assembly.

## Read the action

Frame 0 is a good first test. One cat holds a grin. The other wheels its
paws twice. A correct eye position can coexist with a missing swept ear.
Measure both ear tips, the areas around them, the nose and the grin.
On frames 13 and 33 the far eye is covered. The paw also has to cover
the moon behind it. Check the eye on the next pair of exposures.

At 128 the grin has gone. There is no bright line across the left cheek.
The lid is slanted. The dark wedge touching its outside is easier to
interpret from the approach and departure than from one noisy picture.
At 231 the fingertips have yet to roll over the stone. At 233 they grip
it. At 361 the jaw moves through the same light as the teeth. At 479
count four pale legs on each side at two heights. Inspect the set behind
each opening. Use the actor switches in the example to test it directly.

## One assignment at a time

Work from the project root. Use Python 3.11 or later with NumPy and headless
OpenCV. The projection tools need C++17, pkg-config, Cairo, libavutil,
libswscale, the x264 command line, ffmpeg and ffprobe. On the production
Mac the examples use GNU timeout. Choose a new folder on the same local
volume as temporary storage. Set `P` to the environment's Python executable.
Supply the owner's exact video privately as `.local/source.webm` or put
`--source "$SOURCE"` before the command name. The movie is never uploaded.

```sh
set -eu
umask 077
P="${P:-python3}"
R="$(mktemp -d "${TMPDIR%/}/picture-XXXXXXXX")"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$R"
timeout 120 "$P" -B engine/workflow.py plan
timeout 120 "$P" -B engine/workflow.py story pilot
timeout 120 "$P" -B engine/workflow.py briefs --out "$R/briefs"
timeout 300 "$P" -B engine/workflow.py rehearse --out "$R/split"
```

`plan` validates the edition, 7,936 exposure times, ledger and 19,861
output frames. `story` lists the action, listening note, interpretation
and visual direction. `briefs` makes ten inactive assignments. The owner
decides when and to whom they are given. `rehearse` launches ten short
parts of the example in a deliberately shuffled order. It compares each
raw 488 × 360 YUV picture with continuous playback and compares the
decoded luma of every part to the joined picture.

The CLI permits one media job per checkout. Never start another renderer
in a second checkout. Under rising memory pressure the guard stops its
own process group. Recheck system pressure and free memory before retrying.
Do not stop someone else's process. Use one stage and a single encoder.
A native part uses up to 180 raw frames at a time. Keep several GiB clear
for the build and extra room for comparisons. Commands refuse existing outputs.

## Own the motion and the drawing

Own one folder `films/skeleton-dance/units/uNN/`, one private output folder
and the half-open window on the assignment. Do not change the plan, common
engine or another scene to make the tests pass. Record a needed common fix
with the assembly owner. Inspect adjoining source positions without
delivering extra frames. A cut holds the outgoing drawing. A continuing
action needs a matching record from both owners.

Supply `program.hpp` with `assignment::Player(int height)` and
`playphraseme::Sheet& draw(const playphraseme::Cue&)`. See
[program.hpp](../films/skeleton-dance/program.hpp) and [scene.hpp](../films/skeleton-dance/scene.hpp).
The drawing returns an opaque surface at 61:45, valid until the next call.
Use the global frame, original drawing and fractional pose from
[clock.hpp](clock.hpp). Evaluate in absolute time. The same pose reached at
a cold start must give the same drawing. A hold has zero phase. Use
`track` and `motion` for controlled interpolation, with separate curves for
contact, weight, gaze and secondary motion. A layer change needs its own
event. Keep the camera and grain stable. Leave clearance between silhouettes.

## Define what can fail

Use a local `review.json`. The assembly owner names the subjects and their
local intervals in the plan before projection. Use the same names and
slots in `tracks`. Coordinates are on the 488 × 360 reference plane with
top-left origin. Boxes are `[left, top, right, bottom]` with exclusive right
and bottom. Never move one actor to improve the match.

| Field | Required interpretation |
| --- | --- |
| `cases` | Each ID names one visual question. Use a held pose or action, a crop, material, source and print thresholds and 3–12 sorted neighbouring slots including the event. Bracket the event except at the endpoints. Cover each named part and every section. |
| `tracks` | Name the subject, interval, overlapping case and crop. Use `dark` for ink, `light` for exposed bone and `linework` for contours against a similar tone. The comparison ranks small patches, the weakest overall match and the strongest changes through time. |
| `checks` | Declare a specific failure and its tolerance before reviewing. Cover every story beat. Calibrate from the original camera and state why a feature matters. |
| `repeat` | Search each original exposure in a fixed crop. Apply named checks to every matching source pose. A missing expected recurrence fails. |
| `baseline_sha256` | Pin an established prior print. The pilot uses the first 2160-line C++ version. |

The controls use separate source and print cutoffs. `shape` reports overlap
and symmetric 95th-percentile contour distance, including holes. `centre`
tests displacement and area. `tip` tests a two-dimensional extreme, while
`extent` measures just the axis of travel. `bands` counts visible runs on
a scan line and checks their endpoints. `connected` checks that the selected
points share a nonempty component. `quiet` limits variation inside an
unmarked surface. `material` checks an interior colour span and a minimum
level. Use `seam` to compare the median red minus blue values across
two bands of the same material. Include both sides of a jaw. For
`visibility`, provide a half-open local `interval` in place of `frames`
to test every displayed slot for a disappearing feature, including the
in-betweens. State a plausible area range, and split the interval around
intentional occlusions. A pixel on this grid
spans six native pixels.

## Make and compare real prints

The pilot can be rendered without the music session. The baseline must
have the same duration and composition. Set `FIRST` to the preserved
first pilot. Use the private temporary workspace for a rehearsal only.
Use a new permanent local directory instead for an actual handoff.

```sh
timeout 1200 "$P" -B engine/workflow.py render pilot --out "$R/print"
TAKE="$R/print/picture.mp4"
timeout 600 "$P" -B engine/workflow.py inspect pilot --baseline "$FIRST" \
  --candidate "$TAKE" --print "$R/print" --out "$R/review"
```

The pilot's viewing copy can be made with `viewing-copy --picture "$TAKE"
--earlier "$PREVIEW" --out "$R/watch.mp4"`. Use the matching earlier
eight-second preview. The command checks video and audio packet payloads
and clocks. When inspecting that copy retain the silent print directory.
A pilot inspection without `--print` is diagnostic only.

For a full unit run `story u03`, `render u03` and `inspect u03` with the
assigned unit ID. Omit `--print`. The silent candidate must have the
matching `render.json` beside it. Keep each package under `$PACKAGES/uNN`.
Use the matching previous picture for the baseline. Keep both files
available after inspection. Renders, packages and notes stay outside Git.

## Read the evidence and repeat

- Compare each `-parts.png` with the `-whole.png` and `-sequence.png`
  sheets. The lower row starts with a 50/50 blend. Orange marks source-only
  material, cyan marks print-only material and grey marks their overlap.
- Inspect `section-*-ends.png` and `cast-*.png`. White squares locate dense
  differences outside a one-camera-pixel fringe. A square can contain a
  prop or background. Read both sides in the actual moving shot.
- Review the encoded movie at speed, then step through the events, largest
  movements and recoveries. Check the foreground first. Review the lighting,
  background and composition again at normal and delivery size.
- Diagnose defects at their owner in the code. Rebuild, repeat all affected
  comparisons and the full playback. Check the old fault against the same
  rule. Keep a new evidence directory per pass. An inspection with a failed
  measurement still writes the evidence and exits unsuccessfully.
- Write `editor.json` only after review. Fill every part, movement, actor,
  boundary and performance observation, name the contributor, list
  uncertainties and retain real problems under `unresolved`. Do not change
  `proof.json`, copy observations or generate a verdict. A pass establishes
  consistency of the local handoff. Artistic and owner approval remain separate.

```sh
timeout 180 "$P" -B engine/workflow.py verify pilot --package "$R/review"
timeout 35 "$P" -B tests/test-editorial.py
```

## Assembly owner

Recheck each verified submission and bind the continuing action at 10,846.
The four performers keep their identities, planted points and velocities.
Camera and lighting must agree. Record the same observed agreement on both
sides. Every other external boundary in this division is a cut. Inspect
all internal joins too. After the private review copy exists, inspect the
last two and first two pictures, watch the moving transition, record these
observations in `joins.json` and review the whole movie before setting
`state` to `reviewed`. A changed project, movie or review requires a fresh
check. Only run these commands for an authorized complete production.

```sh
timeout 4800 "$P" -B engine/workflow.py assemble --packages "$PACKAGES" --out "$R/film"
timeout 800 "$P" -B engine/workflow.py check-joins --assembly "$R/film"
```
