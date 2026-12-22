# One cemetery across the procession

Follow the pale notch at the top of the stone, the broken rail, the
crooked trunk and the bright edge of the obelisk. They recur in several
places on the 1,973-unit paper roll. A skull can cross the rail while
the set holds, or stay almost still while the roll moves. Treat the two
clocks separately.

## How the camera is measured

[The calibration program](prepare.py) reopens the supplied edition and
uses [the solo survey](../lawn/readme.md) to locate those landmarks.
It samples them from different screen positions so the dancer moves
out of the way. Only the registration table survives. The painted
trees, stones, grass and reflected light come from C++.

The advancing quartet stops several times. The dancers rise from the
low row over one held view. Both partners keep moving in the short
pause at drawings 4930–4933. The camera crosses the paper splice many
times, turns during the balance, and stops at the grave. Unwrap the
horizontal measurement before interpolation. The split has its own
small vertical rise. The laugh fills the screen, and the iris closes
over the last view. In both cases the surviving markers on either
side of the obstruction establish the held position.

The five camera intervals are [3653, 5389), [5893, 6277), [6277, 6517),
[6517, 6697) and [7237, 7807). The two rib passages have a separate set.
A cut ends a camera interval even when the same scenery returns. Every
position is in the original 488 × 360 coordinate space.

## Production use

Export `WORK` pointing to the private controls. The defaults are
`$WORK/lawn-study/survey.bin` and `$WORK/procession-study/camera.bin`.
An isolated launch can set `PLAYPHRASEME_LAWN` and
`PLAYPHRASEME_PROCESSION` to select matching files. The camera reader
checks the book before painting.

```cpp
#define PLAYPHRASEME_EMBED
#include "../../units/procession/program.hpp"
#undef PLAYPHRASEME_EMBED
```

Keep one `procession::Stage` in the player. On the camera grid call
`stage.paint(ctx, cue)` before the performer and before the foreground
edges of the grave. Do not shift the actor by the background movement.
`stage.camera(cue)` gives the left world coordinate and vertical screen
offset for a separate contact check. Draw the moving props in the shot.

## Rebuild and check

Set `P` to the private Python executable and `SOURCE` to the supplied
WebM. Use the shared production project and a fresh private output
directory `R`. Check memory pressure and allow 1 GiB of temporary
decoding space in addition to the production reserve.

```sh
D=films/skeleton-dance/units/procession
timeout 425 "$P" -B serial.py --wait 145 265 "$P" -B "$D/prepare.py" \
  --source "$SOURCE" --survey "$WORK/lawn-study/survey.bin" --out "$R/camera.bin"
cmp "$R/camera.bin" "$WORK/procession-study/camera.bin"
timeout 250 "$P" -B serial.py --wait 145 90 c++ -O2 -std=c++17 "$D/test.cpp" \
  $(pkg-config --libs --cflags cairo) -o "$R/test-camera"
PLAYPHRASEME_PROCESSION="$R/camera.bin" timeout 190 "$P" -B serial.py --wait 145 35 "$R/test-camera"
```

Inspect the background on its own and behind each performer. At 9947
the stones hold through the raised knees. At 10846 and 11496 the same
marker is visible behind the changing formation. At 12197 and 12848
check the ankle grip against the travelling set. At 18989 the rail is
still as the stack of bones descends behind the near lip of the grave.
