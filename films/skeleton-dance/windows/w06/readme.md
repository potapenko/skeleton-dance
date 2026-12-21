# The howl

This scene owns film slots [3599,3979), between two cuts. The camera grid
is 488 × 360. It uses the common projector and its exposure table.

## Build locally

Use the [single-job workflow](../../../../engine/readme.md) in the project
root. Supply the approved private window packet in `PACKET`, its master
beside it, the production folder in `WORK`, and the local interpreter in
`P`. The measured control polygons belong to the owner's private
`w06-study` folder. The compiler reads one header from that folder.
The projector executable needs no files for drawing.

The packet, the calibration kit and the old comparison print stay private.
If the header needs to be regenerated, set `SERIAL` to the production
CPU guard. The kit uses the checked FFmpeg, NumPy, OpenCV and SciPy
environment. It rejects an unexpected input or changed curve data.

```sh
set -eu
umask 077
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w06.mp4"
SERIES="$WORK/takes/w06"
STUDY="$WORK/w06-study"
timeout 160 "$P" -B engine/workflow.py --source "$SOURCE" check-packet w06 --packet "$PACKET"
timeout 120 "$P" -B engine/workflow.py --source "$SOURCE" story w06
timeout 160 "$P" -B "$SERIAL" 150 "$P" -B "$STUDY/prepare.py" "$PACKET" "$STUDY/include"
export CPLUS_INCLUDE_PATH="$STUDY/include${CPLUS_INCLUDE_PATH:+:$CPLUS_INCLUDE_PATH}"
```

The compiled data is checked against SHA-256
`688ba1e8446901b99c14bd165ea768dbf979be2868b5229ee4f52c6d38645545`.
A new shot revision needs fresh scratch storage. Keep the existing series.
Run the following command for a new take only.

```sh
timeout 2400 "$P" -B engine/workflow.py --source "$SOURCE" cycle w06 \
  --packet "$PACKET" --series "$SERIES" --baseline "$FIRST" --block 24
```

Apply the [editorial procedure](../../../../docs/editorial.md) to the actual
encoded movie, keep the findings with the series, then verify the latest take.

```sh
timeout 180 "$P" -B engine/workflow.py --source "$SOURCE" verify w06 --series "$SERIES"
```

## Performance

The photographed poses supply the attachment positions, changing contours,
openings, gaze and contacts. The private controls distinguish the dorsal
line, face, jaw halves, ear returns, breast, legs, hocks, paws and both
edges of the tail. The C++ drawing walks the exposed surfaces in order.
It cuts the views between them into the coat before lighting the whole.
No separate finger, claw, tooth or glint is apparent.

The heavy middle settles through the feet. Only the free length of the
tail and the ears trails the faster change in the torso. The 60 Hz
interpolation and response times are inferred. Both still poses and the
four-drawing vibration come from the original timing. At the end the
jaw is closed but the neck remains raised. The returning eyes and the
windblown tips are checked independently of the body.

The set, branch controls, rolling eye construction and light are authored
for this scene. `View{true,true,true}` shows the monochrome drawing.
`View{false,false,true}` isolates the moving set. The sky, moon, gable,
trunk, crossed fence and ground stay intact when the dog is absent.
Switch off the last flag to inspect the steady wood and the bank alone.
