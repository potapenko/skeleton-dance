# Eyes in the dark

The source camera is 488 × 360. Drawings 449 through 640 occupy film frames
1124 through 1603. The 192 starts in `clock.hpp` are measured. The next
time is a boundary. Each render evaluates the pose in absolute time.

- `gaze.hpp` follows the eye corners through the pullback. The wedge of
  light belongs inside the opening. The two field changes at drawings
  481 and 483 keep their timing with reduced intensity.
- `face.hpp` models the brow, each aperture, the separate pupils and the
  beak. Look at 561, 590, 606, 608 and 640. The point turns as the face
  turns. The returning lower edge belongs to the cavity of the open beak.
- `wings.hpp` constrains the moving contour. The reference shows three
  and two distinct inward returns at rest, eight and five at peak expansion,
  and ten and eight on the brief ruffles, counted from screen left to right.
  The paired drawings 608–609 recur every four drawings through 636–637.
  Check smooth intervening profiles too. These are visible contour features.
  The source cannot tell us how many feathers are hidden.
- `shaft.hpp` models inertial lag and attachment on the chest. Stiffness and
  damping are drawing choices. Every photographed anchor and genuine hold
  takes precedence. Compare `--no-inertia` between two changing poses.
- `perch.hpp` separates the moon and wood. Inspect the tree with `--set`
  and compare the lit and `--flat` views. Check the perch under the bird
  as the camera withdraws.
- [Feather light](feather-light.hpp) uses the original four colour stops
  and the existing silhouette. The long dark ramp needs spatial rounding
  before the rim, eyes and bill are painted. The pattern stays fixed on
  the print grid and fades with the width of the breast before the call.

The curves, colours and inferred mechanics are authored. The actor study
runs independently of the reference video. For proof against the private
film follow the [window procedure](../../../../engine/readme.md).
Use `review.json` for the exact masks and protected measurements. A contour
count, pupil axis or overlap alone cannot sign off the expression or the set.

## Check the dark wash

Pass 0004 had already corrected overlapping iris strokes. A separate
diagonal step crossed the brow and breast as the owl receded. On the
native print inspect film frames 1316–1325 and the full breath around
1479. Keep the camera fixed. Compare unlit and lit poses, the encoded
print and a reduced view. Repeat the [opening's light and motion checks](../../windows/w01/restoration-lessons.md)
with the owl's own patches and timing.

Run [the native profile check](check-plumage.py) separately from the
package verifier on the earlier and current silent w02 prints. With
`P` and `SERIES` from the assignment and `TAKE` set to the new pass name,
the first command should reject the old bands and the second should pass.
Use the shared CPU reservation on the production machine.

```sh
timeout 90 "$P" -B films/skeleton-dance/units/owl/check-plumage.py "$SERIES/pass-0004/print/picture.mp4"
timeout 90 "$P" -B films/skeleton-dance/units/owl/check-plumage.py "$SERIES/$TAKE/print/picture.mp4"
```
