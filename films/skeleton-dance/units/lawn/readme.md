# One background for the solo

The camera crosses the w11 / w12 boundary during a step. In the first
screening the same fence and tree were drawn differently on either side.
Both players now use `panorama::Stage`. Give `paint(ctx,cue)` a Cairo
context scaled to 488 × 360 and the global cue. It draws scenery only.
The director can run `render lawn` to examine the set without either actor.
Use the two window reviews for acceptance of the performance.

## Registration

The w11 survey measures a displacement from the landing. The w12 survey
uses the last held view at drawing 2757 as its origin. Repeated landmarks
in both camera passes identify the same part of the panorama. The small
horizontal scale correction and vertical offsets in `prepare.py` align
that landscape. They leave the pose, gravity and contact rig with the
actor. The measured drawing period is represented by a 1,973-unit roll.

Drawings 2756 and 2757 share the camera origin. Frame 6901 is two thirds
of the way to the next anchor. At 6902 the backdrop has moved right by
18.24 and down by 0.79 camera units. The fence glint at (1582,98) reaches
(250.24,98.79). The same clock, thirteen groups of paths, gradients,
shadows and glints survive both launches. Check the fence while the foot
is planted. Check the distant trees during reversals.

## Private input

Export `WORK` pointing to the production folder. The default file is
`$WORK/lawn-study/survey.bin`. An isolated check can select another
copy with `PLAYPHRASEME_LAWN`. Keep all camera data outside Git. From
the film project root choose a fresh private output directory `R` and
run the following commands with the project's Python interpreter `P`.

```sh
D=films/skeleton-dance/units/lawn
timeout 30 "$P" -B "$D/prepare.py" --landing "$WORK/lawn-study/landing.txt" \
    --stride "$WORK/w12-study/stride.bin" --out "$R/survey.bin"
cmp "$R/survey.bin" "$WORK/lawn-study/survey.bin"
timeout 250 "$P" -B serial.py --wait 145 90 c++ -std=c++17 -O2 "$D/test.cpp" \
    $(pkg-config --cflags --libs cairo) -o "$R/lawn-test"
PLAYPHRASEME_LAWN="$R/survey.bin" timeout 180 "$P" -B serial.py --wait 145 20 "$R/lawn-test"
```

Only the registered positions and scenery curves enter the shared set.
The stride reader checks its embedded scenery against the same paths.
A new survey must be reviewed by both sides before either print is used.
