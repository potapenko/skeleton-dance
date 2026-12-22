# The yard behind the two rib performances

The musicians return to one clearing after the cutaways. Keep the left
flower, sloping cap, fractured tree highlights and branch openings in the
same place when the sticks cross. The back, fingers, ribs and contact
shadows belong to the performers. The rooster has a separate setting.

The camera study used eight patches on stone, bark and flowers. In the
supplied copy their common vertical offset changes by a few camera
pixels. They drift together across the frame. No independent movement of
the scenery is visible on these returns. The player uses one registered
view and holds the ground through each stroke. Review the lower contour
of the centre stone between the moving arms and the gap between the
sticks and fingers before each rebound.

## C++ scene

[The yard](yard.hpp) constructs the distant growth, bent trunks, reflected
edges, four marker groups and the small flowers in camera coordinates.
The [paper shader](program.hpp) adds spatial variation to the material.
A soft light follows the curved wood. A stationary cache holds only the
fully drawn set at the requested resolution. No footage, masks or private
curve files are read by this program.

```cpp
#define PLAYPHRASEME_EMBED
#include "../../units/percussion/program.hpp"
#undef PLAYPHRASEME_EMBED
```

Keep one `percussion::Stage` per player. Call `stage.paint(ctx, cue)`
in the 488 × 360 space on [5389, 5893) and [6697, 7117). Use the global
clock. The program rejects the first exposure of the rooster and the
unrelated scenes between performances.

## Check the two returns

Start in the project root, with the private interpreter in `P` and a
fresh private directory `R`. Use the same resource checks as the player.

```sh
D=films/skeleton-dance/units/percussion
timeout 250 "$P" -B serial.py --wait 145 90 c++ -std=c++17 -O2 "$D/test.cpp" \
  $(pkg-config --libs --cflags cairo) -o "$R/test-yard"
timeout 190 "$P" -B serial.py --wait 145 35 "$R/test-yard"
```

Compare the isolated set with the source at 5621–5623 and 6924–6926.
Then inspect the actual film at 14069 and 17330. The tree and marker
must hold even when one arm crosses the skull. A stationary set test
cannot verify the rhythm or contact of the moving fingers.
