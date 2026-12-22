# Scene depth

This C++17 module interprets a drawing as objects on supports, then
paints a single projection. No photo, previous exposure, GPU, cache file
or trained model is needed. The first user is [midnight](../../windows/w05/readme.md).
The governing rules are [depth@1](../../../../docs/specs/depth.md).

## Read the photograph

Identify a solid, the surfaces holding it up, its exposed faces, the
edge that hides it, the direction of light and the gaps beside it.
Compare neighbouring exposures. Mark which parts really move. A
photographed horizon or edge is measured in the camera plane. A depth
value is a relative ordering inferred from size, contrast and overlap.
One flat drawing cannot give a unique physical distance.

## Author a scene

1. Register the named surfaces in [Scene](scene.hpp). A distance of zero
   is near the camera. One is farthest away. Use the scene's own palette
   and `Air` for the colour of the low mist, extinction, diffusion radius
   and scattered fraction. A registered `Camera` has zero displacement.
2. A planted object needs a named soil support. A carried or suspended
   object follows its named parent. Declare a support before referencing
   it. Insertion order resolves equal distances. Drawing is always from
   far to near. Supply bounds large enough for any light spill.
3. For a standing [marker](marker.hpp), give the two top edges, the
   visible junction of the faces, the planted ends and a measured lip.
   Call `Mason::plant` with a support name, the stone and its palette.
   [Turf](turf.hpp) computes one surface for burial, local shadow and
   crossing grass. Use that same surface for a custom grave with
   a fractured outline. No geometry is inferred behind an occluder.
4. Build a [fence](fence.hpp) with one joint and two stakes per support.
   A course has a relative height, thickness and bend. The perspective of
   each span follows the spacing at its two seats. The back brace goes
   behind the rails and the front brace covers their join.
5. Use [light.hpp](light.hpp) to combine the falloff and material before
   quantization. [Distance](distance.hpp) spreads premultiplied paint on
   an isolated surface. A wider low-weight component scatters a fraction
   of the same light. It never samples the previous drawing. Actor ink
   and sharp lettering remain separate. In a monochrome drawing the
   projected outline and its contact remain visible without the optics.

Inspect records with `Scene::visit`. Pick an individual named object with
`Scene::draw(context, flat, name)`. Its displacement and recorded support
stay the same when isolated. A camera study may supply travel in camera
units. The shift is travel times the difference between the object's
depth and the focus plane. Keep the production camera fixed on a hold.
Supply a separate camera reading and separate approval for a moving shot.

## Check the module

From the repository root set `P` and `SERIAL` to the supplied interpreter
and bounded media launcher. Keep the executable outside the project.

```sh
set -eu
umask 077
R="$(mktemp -d "${TMPDIR%/}/scene-depth-XXXXXXXX")"
timeout 250 "$P" -B "$SERIAL" 90 c++ -std=c++17 -Wall -Wextra -Werror -O2 \
  films/skeleton-dance/units/depth/check.cpp $(pkg-config --libs --cflags cairo) -o "$R/check"
timeout 190 "$P" -B "$SERIAL" 30 "$R/check"
```

The synthetic checks cover attachment, impossible supports, depth order,
occlusion, camera anchoring, diffusion and history independence. A real
scene still needs the source, a previous print, the encoded result and
a motion review. The module has no power to accept a picture.

To adopt it elsewhere, declare `depth` in that window's `uses` list and
issue a new matching private packet before rendering. Keep previous
reviews intact. Recheck the specific scene's contacts and transitions.
A change here reopens only consumers that opt in.
