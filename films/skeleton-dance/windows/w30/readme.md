# The last bone and the end card

The shot owns [18989,19861) at 60/1. Source drawing 7587 is an incoming
handle. Drawing 7588 repeats its pose and the next exposure lowers the
stack. At the join, only two heads and part of another remain visible.
The leading skull is already hidden. The upper socket has a flatter
lower edge. The jaws open to the right.

## What moves

- [The grave](grave.hpp) separates the cracked marker, recess, bright
  rim, three edges of the elastic lid and front lip. Paint the lid behind
  the diving formation until the two high tips disappear underneath it.
  The bend on 7613 returns on 7661. The remaining five kicks strike a
  cover that is already bent.
- [The descent](tumble.hpp) advances the outlines on five moving landmarks.
  The upper free tips fall behind the cap while the [profiles](profiles.hpp)
  are occluded by the near lip. Only the exposed anatomy is reconstructed.
- [The step](stride.hpp) follows two loose shins. Each ankle carries the
  rotation of its own heel and toe. The second run changes two poses
  before it repeats. The legs turn on their tips, then run in place in
  the opposite direction. The [hand](hand.hpp) exposes the wrist, then
  five fingers before settling into a long reach. The last turning
  clasp and the trailing feet travel together.
- [The shutter](iris.hpp) descends towards the lid. Darkness lasts from
  19524 through 19536. [The card](title.hpp) begins on 19537. The lettering
  stays at full strength through 19834. Keep the final faint impression
  until 19857, then hold black for the four remaining frames.

## Inputs and reconstruction

Start at [the assignment procedure](../../../../engine/readme.md).
Use the private production environment and the original packet. The
registered [procession stage](../../units/procession/readme.md) requires
the lawn survey and its own camera calibration. Preserve the same scene,
source edition, baseline, production root and take history on every run.

[The survey](survey.py) checks the supplied edition and the decoded
camera planes. It measures light runs and intervening spaces in both
directions for each selected feature, including occlusion and return.
These are counts of marks. A fused mark does not establish a tooth or
toe count. [The curve preparation](trace.py) locates the ivory edges,
removes set highlights and fits closed paths, including the counters
and musical S forms. The held card uses a consensus of exposures.
The projector checks its private knot book and evaluates the shapes,
tangents, timing, occlusion and light in C++17 with Cairo. It never
opens a reference movie or a photographed plate.

The camera grid is 488 by 360. The paper, staff, crack, slab, articulated
poses, light and interpolation are authored interpretations of those
measurements. The apparent ownership of the reaching arm is uncertain.
The source cannot resolve every tooth groove, far digit or particle.
The original sound supplies timing context only. This is a silent window.

## Rebuild

Run from the film root with `P`, `PACKET` and `WORK` set. Use the
[CPU guard](../../../../readme.md#rebuilding-the-opening-in-production)
for isolated commands. The [window queue](../../../../take.py) holds the same lock during each workflow command.
Choose a fresh private `R` for each new study. Reuse the production
curve book only when the fresh one compares equal. An interrupted cycle
can resume from its original scratch blocks only with identical inputs,
program revision and block size.

```sh
set -eu
umask 077
export WORK
D=films/skeleton-dance/windows/w30
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w30.mp4"
SERIES="$WORK/takes/w30"
R="$(mktemp -d "${TMPDIR%/}/last-bone-XXXXXXXX")"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
timeout 370 "$P" -B take.py --wait 145 --source "$SOURCE" check-packet w30 --packet "$PACKET"
timeout 370 "$P" -B take.py --wait 145 --source "$SOURCE" story w30
timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$D/survey.py" "$PACKET" "$R/marks.jsonl"
timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$D/trace.py" "$PACKET" "$R/finale.curves"
mkdir -p "$WORK/w30-study"
BOOK="$WORK/w30-study/finale.curves"
if [ ! -e "$BOOK" ]; then cp -n "$R/finale.curves" "$BOOK"; fi
cmp "$R/finale.curves" "$BOOK"
export PLAYPHRASEME_W30="$BOOK"
timeout 2600 "$P" -B take.py --wait 145 --source "$SOURCE" cycle w30 \
  --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$R/blocks"
```

## Inspection

Compile [the inspection player](inspect.cpp) under the same guard.
Feed it one line per cue with the global frame, drawing, step and duration
in slots. For example, the first three frames belong to drawing 7588.
The scale argument is 1, 2 or 6. Output is packed BGRA. Use `f` for
unlit geometry and add `b` for the common set, `g` for the stone,
`s` for the stack, `d` for dust, `t` for the loose feet, `a` for the arm
including the grasped pair, `i` for the iris, `l` for lettering and
`m` for the staff. Omit the set for a neutral isolation field.

```sh
timeout 315 "$P" -B serial.py --wait 145 150 c++ -std=c++17 -O2 -Wall -Wextra -Werror \
  "$D/inspect.cpp" $(pkg-config --cflags --libs cairo) -o "$R/inspect"
printf '18989 7588 0 3\n18990 7588 1 3\n18991 7588 2 3\n' | \
  timeout 315 "$P" -B serial.py --wait 145 150 "$R/inspect" 2 fgs > "$R/entry.bgra"
timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$D/check-print.py" "$TAKE"
```

Set `TAKE` to the latest numbered pass's `print/picture.mp4`.
Repeat the last test on the fixed earlier print. Inspect every failure,
the original, the neighbouring frames, full movement and both encoded
sides of the join. Review the [editorial procedure](../../../../docs/editorial.md)
before entering contributor observations in that pass's private editor
sheet. Leave genuine issues open for the next cycle.

```sh
timeout 370 "$P" -B take.py --wait 145 --source "$SOURCE" verify w30 --series "$SERIES"
```

The assembler checks the encoded splice with w29 and the last four
samples again on the assembled reel. No contributor check approves
publication.
