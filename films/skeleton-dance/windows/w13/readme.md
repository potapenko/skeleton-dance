# The owl answers and the dancer hides

This player owns film frames [7540, 8161) on the common 60 Hz clock.
Drawings 3013 through 3260 are the 248 original exposures. At either
end inspect the adjoining shot separately. Neither handle is projected.

## Rebuild

Use the [film workflow](../../../../engine/readme.md) from the root
of the matching checkout. Set `P` to Python with the project's NumPy
and headless OpenCV. Set `PACKET` to the private `w13-call-and-hide`
folder and `WORK` to the private production folder containing the
study, earlier colour print and take series. The study needs
`rebuild.py`, `plates.py`, `poses.py`, `profile.py`, `bird.py`,
`bind.py`, `bones.py` and `retouch.py`. The camera inventory and
editorial material stay with the private study. Keep one CPU job at a time.
The queued commands in `take.py` already acquire the shared lock.

```sh
set -eu
umask 077
export WORK
SOURCE="$PACKET/../source.webm"
STUDY="$WORK/w13-study"
FIRST="$WORK/baselines/w13.mp4"
SERIES="$WORK/takes/w13"
R=$(mktemp -d "${TMPDIR%/}/call-and-hide-XXXXXXXX")
export PLAYPHRASEME_W13="$R/call-and-hide.curves"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$WORK"
timeout 320 "$P" -B take.py --wait 145 --source "$SOURCE" check-packet w13 --packet "$PACKET"
timeout 300 "$P" -B take.py --wait 145 --source "$SOURCE" story w13
timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$STUDY/rebuild.py" \
  --packet "$PACKET" --out "$PLAYPHRASEME_W13"
timeout 2600 "$P" -B take.py --wait 145 --source "$SOURCE" cycle w13 \
  --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$R/parts"
```

To use the measured copy, set `PLAYPHRASEME_W13` to
`$WORK/w13-study/call-and-hide.curves`. The private rebuilder checks
the packet's lossless clip, presentation table and decoded plane digest.
[Survey](survey.hpp) checks the resulting file before reading any paths.
The projection opens only the curves. It never reads reference frames,
a mask, the original film or a comparison print.

## Read the performance

* [Set](set.hpp) and [light](light.hpp) draw two camera views. The moon
  and wood remain fixed through both answers. In the clearing the trunks,
  grass, stones, narrow cap and rail are separate from the dancer. The
  twigs and direction of the grass strokes come from the held scene.
  Reflected colour, the pen widths and the falloff are reconstruction choices.
* [Call](call.hpp) uses independent far and near lid curves, pupil axes,
  an enclosed bill, two tufts and separate arcs on both flanks. The fan
  appears below the branch. On the second entrance there are four closed
  poses before the wide hold. Check the smaller eye through the inclination
  and the leftward movement on drawings 3247–48. The tiny tip below the
  lip of the moon is part of the tail. Individual toes in the silhouette
  on the wood cannot be resolved reliably.
* [Dancer](dancer.hpp) binds the light contours and interior ink to the
  same changing skeleton. The joints, exposed contours and times come
  from the supplied drawings. Foreshortening, the hand roll and movement
  between the anchors are inferred. Follow the brief crouch, the arch,
  the upturned feet and their retreat into the top edge. Keep [7820, 7870)
  completely clear. The crown precedes the four ends on the cap. The hand
  holds while the skull moves across the front edge of the stone.
  Some tooth divisions and the fingers of the far fist in the run are
  less than a source pixel wide.
* [Player](program.hpp) accepts a global cue. Choose `assignment::View::Pencil`
  for the isolated unlit figure or `assignment::View::Scenery` for the
  empty set. The default is the silent colour picture. Entering a pose
  from a fresh process must preserve the exact camera and drawing.

## Review

Use the latest decoded print as `TAKE`. Check [the controls](review.json)
and the local motion test together. The earlier pencil and colour studies
remain available privately. Use a new output folder on each repair.

```sh
CHECK=films/skeleton-dance/windows/w13/check-motion.py
timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$CHECK" --picture "$TAKE"
```

For a focused negative test replace `--picture "$TAKE"` with
`--descent "$STUDY/raised-shins"`. The old legs float on 7807, 7812
and 7817. Repeat on `$STUDY/attached-shins` and the latest full print.
Inspect the tips, base, moving knee and surface beside each contact.
Check the whole encoded frame, overlays, disposition of every finding,
playback at speed, native light profiles, first and last slots and the
two internal cuts following the [editorial procedure](../../../../docs/editorial.md).
Record fresh observations on the current editor sheet. Then run

```sh
timeout 370 "$P" -B take.py --wait 145 --source "$SOURCE" verify w13 --series "$SERIES"
```

The assembly owner checks both encoded neighbours at 7540 and 8161 and
the complete playback separately. Keep raw and rendered media private.

