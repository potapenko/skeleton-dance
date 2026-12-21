# Two cats and a visitor

An eight-second C++17 scene study for FrameRevival by PlayPhrase.me.
It covers 01:28 through the instant before 01:36 in the owner's supplied
copy of *The Skeleton Dance* (1929). See the [study contract](../../docs/specs/cats.md).

The latest private print is `Second-Pass/transfer/cats-2160p60.mp4`.
Its matching review uses the same camera and both preserved sound choices.
The previous review print is `Second-Pass/Cats-Checked-2160p60.mp4`.
In `Second-Pass/Cats-Checked-Overlay-60fps.mp4` the top row pairs the
source with the first C++ study. The bottom row pairs the 50/50 overlay
with the current revision. Each view uses the same unshifted camera.
Use [the story](story.json) to read the exchange before editing it.
The source stays quiet through the first 3.3 seconds of the study. In
100 ms bins, the rise is clear by the 3.4-second bin. This listening
note belongs to the historical recording. It does not change the clock.
The [engine guide](../../engine/readme.md) explains the complete review
cycle, assignment boundaries and local tests.

The first print is preserved as `Cats-Cpp-2160p60.mp4`. In
`Cats-Comparison-HD-60fps.mp4`, the top row shows the supplied copy and
the earlier Moonlight ink preview. The bottom row shows the new drawing
with flat colours and the lit C++ scene. The four views share one clock.
Each panel retains its 61:45 composition. The reference holds each
original exposure until the next measured position.

## What makes the scene editable

[Scene](scene.hpp) draws the same set behind both cats. It places a
visitor between them and a swaying twig in front of his head. Switch
off any one actor and the objects behind it remain intact. The player
has no movie reader. All of the shapes, gradients, timing and motion
live in C++. It needs no SVG files, model weights, plate images or sound.

| File | What to edit |
| --- | --- |
| [clock.hpp](clock.hpp) | Measurement of 192 exposure positions plus the next boundary. Local frame 118 is full-film frame 5398, source drawing 2157. |
| [cemetery.hpp](cemetery.hpp) | Continuous sky, warm moon, bark, grass, stone faces and their bevels. The set is painted once. The foreground twig bends with time. |
| [cat.hpp](cat.hpp) | Separate performances for the first exchange, then a shared bounce. The head, body, paws and tail have individual channels. |
| [spring.hpp](spring.hpp) | Five arch poses, separate lids and nose bridges, attached tails, gaps under the knees and the recoil. |
| [wind.hpp](wind.hpp) | The moving branch and its changing overlap with the skull. |
| [coat.hpp](coat.hpp) | Stretched pale figures, tufts of hair, airborne black coats and their return. |
| [visitor.hpp](visitor.hpp) | Finger curls, grip, shoulders, spine, skull, legs and vault. The wrists keep their support while the elbows move. |
| [scene tools](../../engine/scene.hpp) | Tapered paths, light inside a silhouette and cubic movement between measured or drawn poses. |
| [press](../../engine/press.hpp) | Native Rec. 709 conversion and a small luma record for the encode check. |

The drawing plane measures 488 × 360 units. The lit print is evaluated at
six times that size in both directions. A local frame resolves to the
source drawing at its left boundary and a phase within the exposure.
Each motion channel is evaluated at that fractional position. The
Hermite curves have a zero tangent on holds and reversals. A tail can
lag the spine while the support paw stays on the stone. A sudden change
of layer order, such as fingers curling over the slab, has its own cue.

At native resolution, the rim follows the current silhouette. Two
transmission lengths control how fast the reflected light falls off
inside the fur. An opening between limbs reveals the actual set and
resets the light on the next surface. Smaller review sizes use three
inward samples to approximate the same light.

## Action map

| Local frame | Source drawing | Action |
| ---: | ---: | --- |
| 0 | 2110 | One cat grins while the other swings its paws. |
| 13 | 2115 | The near paw hides the far eye. The gesture repeats at 33. |
| 78 | 2141 | Both settle low on their respective markers. |
| 118 | 2157 | The backs arch. Check the two openings under each body. |
| 128 | 2161 | The left cheek is unmarked. Follow the lid into and out of this pose. |
| 198 | 2189 | Fingers appear above the centre marker. |
| 231 | 2202 | The fingertips have yet to roll over the edge. |
| 233 | 2203 | The fingers curl down the front of the slab. |
| 246 | 2208 | The original shot continues through the change of action. |
| 323 | 2239 | The visitor reaches full height before the vault. |
| 348 | 2249 | The skull passes behind the branch. |
| 358 | 2253 | The feet swing onto the stone and the body folds. |
| 411 | 2274 | The two coats lift away from the cats. |
| 478 | 2301 | Last original exposure in the excerpt. The excerpt stops before 480 during a continuing action. |

## Compile and inspect a pose

From the repository root on the production Mac, use Apple Clang with
C++17, Cairo, pkg-config and GNU timeout. The examples create a fresh
private work folder and do not open windows.

```sh
set -eu
umask 077
B="$PWD/films/skeleton-dance"
W="$(mktemp -d "${TMPDIR%/}/cats-check-XXXXXXXX")"
timeout 60 clang++ -std=c++17 -O2 -Wall -Wextra -Werror "$B/main.cpp" \
  $(pkg-config --cflags --libs cairo) -o "$W/cats"
timeout 10 "$W/cats" --clock
timeout 20 "$W/cats" --start 118 --height 2160 --png "$W/Arch.png"
timeout 20 "$W/cats" --start 118 --view set --png "$W/Set.png"
timeout 20 "$W/cats" --start 118 --hide left --png "$W/One-cat.png"
timeout 20 "$W/cats" --start 118 --sky 4d9ca4 --png "$W/New-sky.png"
timeout 20 "$W/cats" --start 118 --light-x 22 --png "$W/Other-key.png"
timeout 20 "$W/cats" --start 348 --view flat --png "$W/Vault.png"
timeout 60 clang++ -std=c++17 -O1 -Wall -Wextra -Werror tests/cats.cpp \
  $(pkg-config --cflags --libs cairo) -o "$W/test"
timeout 30 "$W/test"
```

The optional flags take a local frame number, one RGB hex colour,
a horizontal key-light coordinate and the actor names `left`, `right`
or `visitor`. Repeat `--hide` to remove more than one actor. Use a fresh
PNG filename. Without `--png` or `--clock`, the player writes raw BGR0
frames to a pipe on this Mac. Use `--start` and `--count` for a subset.

## Build both movies

Use Python 3.11 or later, FFmpeg and ffprobe, the libswscale and libavutil
headers, and the x264 command-line encoder for the large prints. The
[local wrapper](render.py) checks the original clock, builds the native
programs and verifies both previous AAC choices. It reads these private
inputs on the production Mac.

- `.local/source.webm` inside FrameRevival
- `~/Movies/FrameRevival/The-Skeleton-Dance-Moonlight/Review/Moonlight-Cats-8s.mp4`

The two audio choices are the orchestral performance and the historical
recording from that preview. The wrapper copies the AAC packets, preserves
their selection and checks payloads and times. It opens no music session.

```sh
set -eu
umask 077
P="$PWD/.local/transfer-env/bin/python"
B="$PWD/films/skeleton-dance"
R="$(mktemp -d "$HOME/Movies/FrameRevival/Cats-XXXXXXXX")"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "${TMPDIR%/}"
FIRST="$HOME/Movies/FrameRevival/The-Skeleton-Dance-Scene-Cats/Cats-Cpp-2160p60.mp4"
PREVIEW="$HOME/Movies/FrameRevival/The-Skeleton-Dance-Moonlight/Review/Moonlight-Cats-8s.mp4"
timeout 1200 "$P" -B engine/workflow.py render pilot --out "$R/print"
timeout 300 "$P" -B engine/workflow.py viewing-copy --picture "$R/print/picture.mp4" \
  --earlier "$PREVIEW" --out "$R/Cats-Checked-2160p60.mp4"
timeout 1800 "$P" -B "$B/render.py" --height 1080 \
  --compare "$R/Cats-Checked-2160p60.mp4" --first-pass "$FIRST" \
  -o "$R/Cats-Checked-Overlay-60fps.mp4"
timeout 600 "$P" -B engine/workflow.py inspect pilot --baseline "$FIRST" \
  --candidate "$R/Cats-Checked-2160p60.mp4" --print "$R/print" --out "$R/Acceptance"
```

Omit `--first-pass` for the earlier Moonlight and flat-colour layout.
Use the same filesystem for temporary storage and the new destination.
Allow about 17 GiB free for the larger proof. Run one stage at a time.
The native painter closes before x264 opens. The wrapper uses a tighter
memory limit for measured low-memory stages under a macOS warning and
stops its own process group if pressure rises. It refuses a collision
and links the result only after a full decode, timestamp checks and a
comparison to each frame's pre-encode luma. For the compact pair use
`--height 1080` for the movie and `--height 540` for the comparison.

## Limits

The exposure times are measured. The poses, proportions, colours,
background forms and order of overlapping parts are hand-authored from
the supplied passage. Intermediate positions are computed. Expect small
differences in the tails, claws, facial expressions and airborne fur.
The faint stone marks are decorative. Their text cannot be established
from this copy. This exercise demonstrates a programmed shot and makes
no claim of automatic scene understanding or historical colour recovery.
The MP4 is a raster projection. This study leaves the full Moonlight
transfer, all prior prints and the separate sound work untouched.
