# The throw and flying feathers

Window w14 owns film slots [8161, 8501) and source drawings [3261, 3397).
Each side is a cut. Shot 15 ends at 8340 with an empty throwing hand.
Shot 16 begins at 8341 with a full owl. The head returns through the
opening in the cloud. The last exposure is the downward look. Never
borrow the first frame of the clearing for a follow-through.

## Rebuild

Use the project [workflow](../../../../engine/readme.md) from the film
root. Use the owner's original w14 packet, the exact supplied master, and
the preserved earlier colour print. Keep the job on one CPU lane. Set
`P` to the private Python 3.12 interpreter with NumPy and headless OpenCV,
`PACKET` to the supplied assignment and `WORK` to the private production
root. Do not publish those inputs or any derived geometry.

```sh
set -eu
umask 077
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w14.mp4"
SERIES="$WORK/takes/w14"
STUDY="$WORK/w14-study"
W=films/skeleton-dance/windows/w14
mkdir -p "$STUDY" "$WORK/takes"
sysctl -n kern.memorystatus_vm_pressure_level
memory_pressure -Q
df -h "$STUDY"
timeout 160 "$P" -B engine/workflow.py --source "$SOURCE" check-packet w14 --packet "$PACKET"
timeout 120 "$P" -B engine/workflow.py --source "$SOURCE" story w14
export PLAYPHRASEME_W14="$STUDY/throw-and-return.curves"
if [ ! -e "$PLAYPHRASEME_W14" ]; then
  timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$W/survey.py" \
      "$PACKET" "$PLAYPHRASEME_W14" --inventory "$STUDY/return-inventory"
fi
shasum -a 256 "$PLAYPHRASEME_W14"
R="$(mktemp -d "${TMPDIR%/}/throw-XXXXXXXX")"
timeout 315 "$P" -B serial.py --wait 145 150 clang++ -std=c++17 -O2 \
    -Wall -Wextra -Werror "$W/study.cpp" $(pkg-config --cflags --libs cairo) -o "$R/study"
timeout 315 "$P" -B serial.py --wait 145 150 "$R/study" "$PACKET/timeline.csv" test
timeout 315 "$P" -B serial.py --wait 145 150 "$R/study" "$PACKET/timeline.csv" flat "$R" 720 192
timeout 2400 "$P" -B engine/workflow.py --source "$SOURCE" cycle w14 \
    --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24
```

Keep the same series, baseline and verified inputs when revising a take.
Set `PASS` to the newly reported pass directory. Run the local motion test
on the earlier and new print. The earlier print must fail at the release.
Review every part, sequence and whole sheet in the private review folder.
Fill in the new editor record only after looking at the moving output.

```sh
timeout 315 "$P" -B serial.py --wait 145 150 "$P" -B "$W/motion-check.py" "$PASS/print/picture.mp4"
timeout 180 "$P" -B engine/workflow.py --source "$SOURCE" verify w14 --series "$SERIES"
```

## What is measured

The survey authenticates the grayscale planes of the packet. It fits
closed contours at quarter-pixel resolution, retains the individual holes
and writes signed eighth-pixel knots and joint positions for Cairo. The
private file contains no luma samples. The player checks the shape file
on each cold launch. It opens no movie, previous print, bitmap or SVG.
Run the survey with a new filename and an unused inventory directory to
check reproducibility. Keep the printed identity alongside the first one.

The inventory lists each exposure, each contour with its bounds and ordered
knots, and signed turns on the two sides of the owl. A turn needs inspection.
It can be a return, elbow or overlap. A connected silhouette across the
blackout cannot establish how many feathers it hides. Small divisions on
the jaw, compressed fingertips in motion, grass against a toe and the
grip within black wood are the principal limits of the 488 by 360 source.

## What is drawn and inferred

The two stationary stages are painted separately. The graveyard includes
a back rail, sloping stones, grass, the cracked marker and its top plane.
The moon, right trunk and forked branch remain when the owl is removed.
The colour fields, soft lighting, projected joint arcs, depth of the holds
and radial velocity between feather exposures are artistic interpretations.
The end poses and interruptions remain on the measured camera clock.
The motion carries both hands independently. The skull takes the loading
hand through the wind-up and then separates. The owl's short glance turns
its head before the bent neck, with both feet still on the branch.

Use `stage`, `flat`, `thrower`, `skull`, `owl`, `feathers` or `lit` in the
study command. The last argument is a local slot. Omitting it prints all
340 images into the chosen private directory. The skull inspection
cutaway retains the gripping fingers that lie across it. It does not
reconstruct the surface behind the fingers. The white drawings, dark
stroke, sky and foreground branch have distinct controls. Check the grip,
first clear spine, cropped swing, release, impact, covered field, first
small hole, last free feathers and the two different downward eye shapes
in the decoded movie.

### Private input identity

The tested survey on Python 3.12.10, NumPy 2.5.5 and OpenCV 5.1.0 has
SHA-256 `8424855cf01b02f19fa8fd152a7ca1630b013eb95f9197bbfcf40abfaf03f1b9`.
The C++ loader also checks its length range and the FNV-1a fingerprint.
A different survey requires a fresh review. The footage and the curves
are neither part of the source repository nor licensed for redistribution.

### Shared queue and returning light

On a busy machine, use the project's queued equivalent of the workflow
commands. Keep the same private scratch path only on an unchanged retry.

```sh
SCRATCH="$R/recovery"
timeout 2600 "$P" -B take.py --wait 145 --source "$SOURCE" cycle w14 \
    --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24 --scratch "$SCRATCH"
timeout 370 "$P" -B take.py --wait 145 --source "$SOURCE" verify w14 --series "$SERIES"
```

The moon reprises the warm rim and rose halo seen in the preceding
call. The palette is shared by observation. No file from a neighbouring
window is needed. Compare six-pixel squares at (121,134), (157,88),
(240,56) and (241,100) on the source camera. The lower tip of the tail
covers a different part of the moon in each shot. The feather detector
measures dark ink, excluding the change of radiance outside the disc.

The head and fist hold from drawing 3277, but their eleven emphasis
strokes alternate in pairs until 3293. At 3331 only a clipped crown
remains in the upper corner. Test the three dark boundaries of the two
shin bones on row 317 at 3331 and 3332. On 3349–3356 the cloud covers
the entire view. The pinhole reappears on 3357. Recheck the three
separate loose shapes against the moon on 3367. The later, smaller
marks around the lowered head alternate independently of the body.
