# The last stroke and the first call

This is the second part of block u09. It continues w27 on film slots
[17330, 17810) and cuts to the rooster on [17810, 18111). The outgoing
picture is held through 18110. There are 192 plus 120 exposures, with no
handles in the 781-frame silent print. The player uses the registered
[percussion set](../../units/percussion/readme.md) up to drawing 7116.

## What to look for

The near arm passes in front of the face. The hands exchange height but
keep their sticks. A low strike is followed by a few shorter arcs as the
second dancer's hips drop. In the pause, the player discards both sticks,
reaches under the loose body and lifts it. Four ends hang under two grips.
The crown hits the grass first. The arms remain raised over the heap. The
dotted marks beside a stick are exposure events. Do not carry one across a
change of direction.

On the cut a comb appears at the bottom, then one large eye and a sliver
of the other. The extended toes fold over the sloping rail before the bird
straightens and inflates its breast. The pupil disappears under a curved
lid during the last stretch. Three feather fans interrupt the pale neck.
Keep the contact at the rail while the tail falls away to the left.

## Rebuilding from the private packet

Work from the film root on the production Mac. Follow the resource and
privacy rules in the [editorial guide](../../../../engine/readme.md). Check
memory pressure and free space before running a command. Set `P` to the
film Python environment (3.11 or later, NumPy and headless OpenCV as pinned
in requirements.txt). Set `PACKET` to the verified w28-collapse-and-call
folder and `WORK` to the private handoff directory containing the preserved
baseline and takes. Use a fresh output directory for measurements. Do not
overwrite an earlier pass. The shared C++17 build already links Cairo and
libavutil. The latter also verifies the private geometry before projection.

```sh
set -eu
umask 077
export WORK
S=films/skeleton-dance/windows/w28
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w28.mp4"
SERIES="$WORK/takes/w28"
mkdir -p "$WORK/w28-study"
R="$(mktemp -d "$WORK/w28-study/rebuild-XXXXXXXX")"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" check-packet w28 --packet "$PACKET"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" story w28
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$S/prepare.py" "$PACKET" "$R/drawing"
export PLAYPHRASEME_W28_CURVES="$R/drawing/w28.curves"
timeout 1070 "$P" -B serial.py --wait 900 150 c++ -std=c++17 -Wall -Wextra -Werror -O2 \
  "$S/probe.cpp" $(pkg-config --cflags --libs cairo libavutil) -o "$R/probe"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$S/check-shot.py" "$PACKET" "$R/probe"
timeout 3350 "$P" -B take.py --wait 900 --source "$SOURCE" cycle w28 --packet "$PACKET" \
  --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$R/blocks"
```

The cycle prints its review folder. Set `MOVIE` to the matching
`print/picture.mp4` in that pass. Inspect the picture, movement, overlay,
cast nominations and both sides of the cuts on the 60 Hz clock. The
comparison has original and earlier colour above, current print and
half-opacity overlay below. The crop grid stays fixed at 488 × 360.
Only the actual contributor fills in the new editor.json after review.
Record findings against their original pass and repair them on a new one.

```sh
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$S/compare.py" \
  "$PACKET" "$FIRST" "$MOVIE" "$R/comparison.mp4"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$S/check-shot.py" \
  "$PACKET" "$R/probe" --earlier "$FIRST" --picture "$MOVIE" \
  --prior-contact "$SERIES/pass-0006/print/picture.mp4" \
  --prior-fold "$SERIES/pass-0007/print/picture.mp4" \
  --prior-tree "$SERIES/pass-0009/print/picture.mp4"
timeout 1100 "$P" -B take.py --wait 900 --source "$SOURCE" verify w28 --series "$SERIES"
```

## Division of the work

* **Measured.** The packet supplies the clock and grayscale exposures.
  The measuring scripts follow material boundaries and the valleys
  between them. They record the ordered knots, side counts, turns and
  run endpoints by exposure in the private inventory. Coordinates use
  thirty-seconds of a camera pixel in the curve book. A turn is a
  measurable mark. Its anatomical interpretation requires the adjacent
  drawings.
* **Authored.** Search windows, acting channels, hold ranges and depth
  decisions belong to this scene. The code draws the set, cut wood, pen
  edges, colour, illumination, contacts and sky. None of the source,
  earlier print, camera samples or masks is loaded by the C++ projector.
* **Inferred.** Attachments guide each intermediate pose. The two grips
  have separate channels. The nearest drawing supplies visible topology
  during an overlap. An opening or join is never dissolved. A hidden
  finger, the far edge of the wattle against the dark wood and any detail
  lost below the original sampling grid cannot be recovered with certainty.

The comparison and shot test both operate on decoded frames. Run one
command at a time. A queue timeout means another job still owns the CPU.
An interrupted cycle can reuse the same scratch directory only while its
projector, input and 24-frame block size remain unchanged. Use a new
scratch directory when the projection changes.

The local probe takes a height and a view number. Views 0–4 give the lit
picture, unlit geometry, lead only, partner only and scenery. Supply rows
of global slot, drawing, step and exposure duration on standard input.
It emits one BGR0 plane per row. Use the file selected by the environment
above or place the same verified book at `$WORK/w28-study/w28.curves`.
Keep all media, curves, reviews, scratch blocks and executable files private.

## Enamel at the continuing join

Use the registered print of w27 as the lighting reference. Keep the
rejected first print of w28 and the original comparison baseline separate.
The w28 light uses a different enamel on each performer. The warm focus
travels with the cranium. The edge response integrates the current ink
coverage horizontally and vertically, without sampling the set. The
rooster has a separate dawn treatment from exposure 7117.

```sh
LEFT="$WORK/registered/w27/pass-0001/print/picture.mp4"
OLD="$SERIES/pass-0001/print/picture.mp4"
timeout 1070 "$P" -B serial.py --wait 900 150 "$P" -B "$S/check-join.py" "$LEFT" "$OLD" "$MOVIE"
```

The test decodes seven frames per side at camera scale and takes RGB
medians on the eroded interiors. Inspect the direct step from 17329 to
17330 and the nearest four pictures per side. The old print must reject
both the dimmer lower forehead and the brighter rear legs. Inspect the
moving hand, teeth and two hinges at the same time. The comparison is
only valid with the 571-frame w27 and the 781-frame w28 on this grid.

## The two planted supports

On the low-contrast exposures the supporting fingers beneath the second
skull can be as dark as the surrounding grass. The broad enamel measurement
alone broke one or two of the three strokes. The two gaps at the end of
the player's left foot also closed intermittently. Measure each group with
its own vertical profile. Keep the shorter lower fingertip, longer crossing
finger and two unequal toe valleys. Stop these controls at drawing 7021,
where the support folds.

The local shot test includes a vertical run count at each contact throughout
[17330,17570). The optional `--prior-contact` input replays the sixth pass
with the same readings. It is for the regression test only. Neither that
movie nor the w27 print is needed to draw the scene.

## The first buckle and the lift

The first change of support on 7021 lowers the hand and opens the jaw.
The lower fingertip bends down and the other fingers spread out. On 7028
the bent finger turns under the palm. A scan across the old position
would count grass. Read the opening in the new position and inspect the
change of direction on 17587–17588. After the last stroke the player
slides one foot to screen left. Both feet carry the raised body. The toes
on the right briefly disappear behind the descending stick and the leg
that kicks up at the impact.

Use the seventh print as the negative control for the spreading fingers,
the toes during collapse and the tips at the end of the slide. Inspect
the neighbours on each side of the crossing too. The private comparison
movies are test inputs only. The projection uses the same single curve
book at every entry point.

On 7040–7071 the long diagonal finger lies above a short horizontal one.
The lower tip is much dimmer than the long finger, especially on 7048.
Check its light independently of the grass and ribs. On the approach
to 7072 the torso starts to lift while the lower fingers still touch
the ground. The open hand takes the next drawing at 17698. Look at
17696–17700 in order to catch a premature turn or a sliding heel.

When the wrists take the weight, the visible palm can share an ink edge
with the rib it grips. Follow that edge while the elbow straightens. On
7074 two long fingers turn below the short ones. On 7075–7076 inspect the
row of tips under each wrist and the strip of open ground between the
forearms. The hand test reads the long tips and the two rows separately.
The player's thigh reappears from behind the hanging feet in two short
intervals. Compare the exposed ends with the knee and hip on both sides of
each crossing. At the high hold the left elbow is in front of the light
on the tree and its forearm ends behind the feet.

Use the ninth print to check the two exposures of the glint on the
central tree. The small gap under the raised spine opens on 7076,
closes as the ribs pass and opens again below the arm on 7078. The
sloping light remains with the set. Check the top of the marker in the
same way. On 7077 real bone crosses the area, so a permanent cutout
at that position would also be wrong.
