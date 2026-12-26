# The Skeleton Dance (1929) · Rebuilt in C++

**A FrameRevival project by PlayPhrase.me** · 5 min 31 s · 2928 × 2160 · 60 fps

**Midnight at the church** · 00:50 · [How the bell tower and bats move](films/skeleton-dance/windows/w05/readme.md)

https://github.com/user-attachments/assets/e6e7b3c5-8558-4892-922c-0247a896ad53

**The rib xylophone** · 03:55 · [How the mallets meet the ribs](films/skeleton-dance/windows/w23/readme.md)

https://github.com/user-attachments/assets/713a93e1-930e-45f8-903f-036b4b2d5307

*Two silent excerpts from the finished film, each 6.7 seconds at 1464 × 1080 and 60 fps.*

[Film source at `c930cf87`](https://github.com/potapenko/skeleton-dance/tree/c930cf8700728e1fa0147f3a08c574dcd96adcaf) · [Run the two studies](#play-the-studies) · [Read the scene notes](story.md) · [Earlier restoration on YouTube](https://www.youtube.com/watch?v=LheOiBCPY3U)

## What changed

In our first restoration we worked on the photographed frames. We steadied
the image, cleaned the ink, added colour and built a 13-track GarageBand
arrangement around the 1929 recording.

For this edition, Eugene Potapenko directed Astra 6.3, the project's AI
coding agent, in rebuilding the entire film as a C++17 animation. We used
the black-and-white print to measure poses, silhouettes and timing.
The C++ players draw the characters and sets with Cairo. You can follow
the code all the way from the first flash of lightning to the last bone
dropping into the grave.

A small mistake in the cats' scene explains why we took this approach.
An early colour pass left a bright patch between a cat's legs. The sky
should continue through that opening. Giving the cat and the sky separate
layers lets the paw move while the landscape behind it stays put.

## How the film moves

- **Timing.** We placed 7,936 source frames on a 60 fps timeline. The
  renderer draws the intervening movements, holds a pose when the original
  holds it and respects the cuts. The result has 19,861 frames.
- **Depth.** The church, tree, fence and distant ground occupy different
  planes. Gentle parallax separates them. A foot planted on a gravestone
  moves with that stone. Colour, light, depth and the movement between
  photographed poses are our interpretation of the drawings.
- **Review.** We divided the film into 30 passages and checked the joins
  on one clock. A half-opacity overlay reveals a shifted eye. A difference
  map can flag a missing toe. Playing the adjacent poses tells us whether
  another leg was supposed to hide it.
- **Sound.** We rebuilt the full orchestral performance and sound effects
  in Logic Pro. The project has 183 instrument parts and 115 effects
  across 14 sections. The film uses the Full Orchestra R04 mix, which
  contains no audio from the 1929 recording.

The source link above points to the exact revision used for this film.
The default branch also includes a later lighting study.
The two examples below run from this repository. Rendering the complete
film also requires private measurements and production files.

| Explore | Start here |
| --- | --- |
| The exact moment the cats react | [Eight acting beats](story.md#eight-second-study) · [Paws and expressions](films/skeleton-dance/cat.hpp) |
| The owl's breath and feathers | [Owl study](films/skeleton-dance/units/owl/readme.md) · [Facial construction](docs/form.md) |
| What happens between two drawings | [Exposure clock](engine/clock.hpp) · [Motion curves](engine/scene.hpp) |
| How the cemetery gains depth | [Camera](depth/camera.hpp) · [Planes](depth/planes.hpp) · [Depth projection](depth/readme.md) |
| How we test a missing detail | [Shot review](docs/editorial.md) · [Stroke checks](tests/strokes.py) |
| How we divided the film | [The 31 sections](docs/depth-scenes.md) · [All 30 assignments](docs/first-wave.md) |

## Play the studies

Build the cats and the owl as two standalone, silent eight-second
studies. Neither needs the reference film, calibration data or an audio
session. Compare the first study with [the cats in the finished film](https://github.com/potapenko/skeleton-dance/blob/8ae84681ad02ddc03f9bf0ab159831585cf0b23c/readme.md).
Watch how long the hands have been on the stone before the cats notice.

On a Unix-like machine with C++17, make, pkg-config and Cairo installed,
start in this directory. The optional movie step needs Python 3.11 or
later and an FFmpeg build with libx264. Keep a single build job.

```sh
make check
make still
make movie
make owl-still
make owl
```

The checks exercise holds, actor isolation, openings, light, ears, eyes,
contact and finger timing. The still is `build/profile.png` at frame 128.
The silent performance is `build/cats.mp4`, 976 × 720 at 60 fps. The
build refuses to overwrite a movie or still. Use `make BUILD=take2 still`
for a new pass. Allow 2 GiB of temporary space for the eight-second movie.
The owl targets produce `build/ruffle.png` and `build/owl.mp4` with the
same movie dimensions. Each study runs without the original film.

## Follow the evidence

- [Restoration comes first](agents.md#restoration-comes-first)
- [Rules for this project](docs/specs/readme.md)
- [The eight-second stage and the production print](films/skeleton-dance/readme.md)
- [Technical workflow](engine/readme.md)
- [Shot review](docs/editorial.md)
- [How to take over a scene](docs/handoff.md)
- [Authoring data](films/skeleton-dance/story.json)
- [Measured controls](films/skeleton-dance/review.json)

For the automated camera comparisons install the versions in
`requirements.txt` in a private environment. Run `make checks PYTHON=/path/to/python`.
Comparison with the historical film requires the exact privately supplied
source. In this project `.local/source.webm` is the default input. Other
production steps can also require previous prints and an audio reference.
The historical source is the [black-and-white copy on Wikimedia Commons](https://commons.wikimedia.org/wiki/File:The_Skeleton_Dance_%281929%29.webm).

<details>
<summary><strong>Production workflow for contributors with the private materials</strong></summary>

## Rebuilding the opening in production

The [first twelve assignments](docs/first-wave.md) cover frames 0 through
7539, just over two minutes. Every player runs on the same 60 fps clock.
The first seven end at 4629 during the cats' exchange. Keep the next frame
with w08, including the moving tail and the stars. Four subsequent groups
cover [7540, 19861). Use the [release order](docs/first-wave.md#remaining-groups)
for the named scenes and their neighbours.

In the film checkout, set `P` to the private Python executable, `PACKETS`
to the folder containing the source and assignment directories, and `WORK`
to the unpacked private calibration directory. A production review also
needs the original baselines and take histories. Keep those outside Git.
The source archive contains neither private measurements nor screenings.

Use `SERIAL="$PWD/serial.py"` for the calibration commands. The workflow
already locks the same CPU lane. Run its commands directly.
For an isolated check, `timeout 315 "$P" -B "$SERIAL" --wait 145 150 COMMAND`
waits up to 145 seconds for that lane, then allows 150 seconds for the job.
Without `--wait` a busy lane returns `waiting_resource` immediately. Finish
the running job before retrying on this machine, including in another copy.
Never run the workflow itself inside the guard.

On a busy Mac, use `take.py` directly for a window's `check-packet`,
`story`, `cycle`, `note` or `verify` commands. It waits in the same queue and calls
the same film functions after acquiring the projector. The wait expires
before any pass folder is opened. A busy response leaves your work in
place. Reuse the same scratch directory only for identical inputs.

```sh
timeout 320 "$P" -B take.py --wait 145 --source "$SOURCE" check-packet "$ID" --packet "$PACKET"
timeout 2600 "$P" -B take.py --wait 145 --source "$SOURCE" cycle "$ID" \
  --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$SCRATCH"
```

Use the absolute paths from the assignment. `ID` is the window ID, for
example `w08`. Set `SCRATCH` to a separate private recovery path. Export
the required controls below. After reviewing the resulting print and
updating its editor sheet, verify it with
`timeout 370 "$P" -B take.py --wait 145 --source "$SOURCE" verify "$ID" --series "$SERIES"`.
Never start a duplicate of a running cycle.

When several contributors are projecting full scenes, a short wait can
expire before the next opening. Both commands allow up to 900 seconds
of queue time. This preserves one waiting request through a longer job.
Check progress every two or three minutes. The queued process owns no
picture slot while waiting. The runtime limit starts after acquisition.
Include the wait in the outer timeout. For example, a 150-second isolated
job can use `timeout 1070 "$P" -B serial.py --wait 900 150 COMMAND`. A
window cycle can use `timeout 3350 "$P" -B take.py --wait 900` followed
by the same source and cycle arguments. Keep one pending request per
contributor, with the original guards, checks and recovery folder.

To record a finding on the print you reviewed, use
`timeout 325 "$P" -B take.py --wait 145 --source "$SOURCE" note "$ID" --series "$SERIES" --id "$ISSUE" --frame "$FRAME" --text "$OBSERVATION"`.
Give the actual global frame, a unique short issue ID and the visible
problem. If a new pass starts during the wait, the command leaves both
takes unchanged. Inspect the newer take before reporting the issue there.

Run these commands in the film checkout with its matching calibration
files. The hound in w06 needs the measured header at compile time. The
first cat scene reads `$WORK/w07-study/dare.curves` at launch. Its reply
has a separate set of contours. Both solo passages share the
[travelling background](films/skeleton-dance/units/lawn/readme.md).
The [procession camera](films/skeleton-dance/units/procession/readme.md)
tracks that set through the quartet, balance and return to the grave.
The [percussion yard](films/skeleton-dance/units/percussion/readme.md)
is a second C++ setting shared across the two rib passages.

```sh
set -eu
umask 077
export WORK
SOURCE="$PACKETS/source.webm"
SERIAL="$PWD/serial.py"
export CPLUS_INCLUDE_PATH="$WORK/w06-study/include${CPLUS_INCLUDE_PATH:+:$CPLUS_INCLUDE_PATH}"
export W08_CURVES="$WORK/w08-study/answer.curves"
export PLAYPHRASEME_LAWN="$WORK/lawn-study/survey.bin"
export PLAYPHRASEME_PROCESSION="$WORK/procession-study/camera.bin"
export PLAYPHRASEME_W11_CURVES="$WORK/w11-study/solo.curves"
export PLAYPHRASEME_W12="$WORK/w12-study/stride.bin"
timeout 120 "$P" -B engine/workflow.py --source "$SOURCE" windows
timeout 120 "$P" -B engine/workflow.py --source "$SOURCE" story w12
```

Find the contributor's instructions next to each scene program in the
film checkout. Follow the [review procedure](docs/editorial.md) after a
new rendering. The original detector for w12 also measured the fence
and a stone. Keep the earlier results under `takes/w12`. Use
`registered/w12` for the corrected series and check the five fingers
and planted foot separately. A new drawing or reading reopens that
scene and its joins.

## Selecting recalibrated takes

Keep the original series when a measurement has picked up a different
object. A pale patch of ground once joined a hand, and a fence entered
the region for a skull. Recheck the source, the earlier film, the new
film and a deliberately damaged sample as required by
[W4](docs/specs/windows.md). The director or coordinator records the
affected region and agrees on a separate series for that reading.

Use [select-takes.py](select-takes.py) after the contributor checks.
It accepts a single ordered range or all thirty windows. Give one
`--registered WINDOW PATH` for each agreed replacement. The directory
must bear the window ID. Every other window comes from `--takes`.
No replacement is selected by timestamp or an automatic search.

For the first twelve windows the skull and the hand in w12 have a
separate registration. Use a new selection and screening directory on
the production volume. Run these commands from the film checkout.

```sh
set -eu
umask 077
D="$WORK/selection-01"
R="$WORK/screening-01"
timeout 1500 "$P" -B select-takes.py --wait 900 --source "$SOURCE" \
  --takes "$WORK/takes" --registered w12 "$WORK/registered/w12" \
  --range w01 w12 --out "$D"
timeout 1700 "$P" -B engine/workflow.py --source "$SOURCE" assemble \
  --range w01 w12 --packages "$D" --out "$R"
```

Keep the selection private and read-only in use. It contains hard links
to the verified files on the same volume. Opening a finding belongs in
the contributor's original series. Never edit a file through the selection.
A missing comment, a new pass, an altered review or a changed file
requires a new selection. Inspect actual movement and both sides of
every cut. Fill in the observations in the screening directory only.

```sh
timeout 1500 "$P" -B select-takes.py --wait 900 --source "$SOURCE" \
  --takes "$WORK/takes" --registered w12 "$WORK/registered/w12" \
  --range w01 w12 --check "$D"
timeout 1500 "$P" -B engine/workflow.py --source "$SOURCE" check-joins \
  --range w01 w12 --assembly "$R"
```

For the complete film omit the range from both selection commands and
use `--windows` in place of the range on both workflow commands.
Declare all agreed replacements explicitly and use fresh paths. The
selector checks the measured frames, original notes, editorial rules and
current files. It allows a documented change in material selection, crop
or component isolation. The visual evidence and the reason for that
change still need a review. No selection command approves the film.

## Finish the picture in colour

The owner selected Restored-60fps as the guide to the blue night, golden
moon and reflected light on the grass. The [colour pass](colour/readme.md)
draws from the same C++ players and clocks as the reviewed animation.
It reads the [editable palette](colour/recipe.json) and measured camera
coordinates. No frame of the earlier edition enters the renderer. Keep
the signed source passes, the new colour print and their reviews separate.

## Listen to C++ v3 on the production Mac

Use **FR-4.2 Full Orchestra** by default. Set `TRACK` to the private
`full-orchestra.json` configuration. It selects the complete new score
and effects without historical sound. For the alternate listening copy,
select **Native 03 Repeat** with `sound.json`. This mix includes the
1929 recording once. The isolated additions omit phrases and cannot
serve as either edition. Keep the silent picture separately. All source
registrations, sound files and screenings stay outside this project.

Set `TRACK` to the private animation handoff JSON. Its three fields are
`wave` (a local path relative to the JSON or absolute), `sha256` (the
agreed WAV digest) and `title` (the mix label). Set `SCREEN` to the
private screening and choose a fresh MP4 path for `VIEW`.

```sh
timeout 3360 "$P" -B sync-print.py --wait 900 --config "$TRACK" \
  --picture "$SCREEN/review.mp4" --out "$VIEW"
```

For a single passage use `--picture "$PASS/print/picture.mp4"`. The
[listening copy tool](sync-print.py) reads the absolute interval from
the matching ledger. It crops the stereo WAV once, encodes one AAC
track and copies the H.264 packets intact. It checks timing, the level
and alignment of both decoded channels, and decodes the complete file
before exposing the output. The last 60 Hz interval has 648 samples
of sound at 48 kHz. Leave the final fraction silent. See
[the picture contract](docs/specs/picture.md) for the handoff rules.
To switch editions, use the other agreed configuration on the same
silent print and choose a new file name. Each file has one soundtrack.

</details>

## Credits

*The Skeleton Dance* (1929) was directed by Walt Disney. The opening
titles credit Ub Iwerks for the drawings and Carl W. Stalling for the
music. This independent reconstruction was directed by Eugene Potapenko
for FrameRevival at [PlayPhrase.me](https://playphrase.me/).

## Scope of the package

Git tracks the source and documentation. GitHub hosts the short silent
previews separately. The repository excludes reference footage,
recordings, prior renders, sessions, generated drawing data, personal paths,
other films and the production workspace history. No license has been
selected for this project. The film, recording and project have separate
provenance. Colour, light and the shapes between photographed exposures
are interpretations. The camera grid is 488 × 360 and cue numbers start
at zero.
