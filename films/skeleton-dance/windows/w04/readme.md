# Wood and shadow

This window owns film slots [2165,2898) of The Skeleton Dance, from the opening of the twig fingers over the owl through its last three-quarter look. Drawing 864 is a handle. Hold 1157 to the cut.

## Construction

- `program.hpp` embeds the owl set. The disc, trunk and fixed rail are drawn once per camera size. The bird, the free sprigs and the reaching limb can be switched off independently.
- `gesture.hpp` groups the repeated exposures. The six views around the head advance on ones. The answering call alternates on twos. The rest and the chest compression have longer holds. The second circuit ends before the frontal pose. Timing is set by the projector's exposure table.
- `head.hpp`, `look.hpp` and `bill.hpp` control the two tufts, throat fringe, narrow neck, lid apertures, pupil projection and folded beak. The gaze changes from one visible profile to two eyes and back. It goes around the back of the skull.
- `plumage.hpp` controls the shifting outline and the weight over the wood. The free ends curve independently of their roots. Tip lag is an interpolation choice and vanishes at the exposure anchors. The two folds at the grip use the same ink as the earlier owl. The continuous dark shape does not establish a hidden toe count.
- `limb.hpp`, `fingers.hpp` and `reach.hpp` bend the wood about its knot and send the ends around the palm. Inspect the three closest gaps on the fold and the thin offshoot at the low touch. `breeze.hpp` gives the smaller stems their separate rhythm.

The timing, readable contacts, exposed edges and extrema come from inspection of the supplied film. Cubic handles, feather stiffness, thickness between the bends and the light within a silhouette are drawing decisions. Only the C++ curves are needed to project the scene. No external picture input is read by the player.

## Local checks

Use the approved single CPU lane and the [packet procedure](../../../../engine/readme.md) from the repository root. Build `test.cpp` with C++17, Cairo and the same warning flags as the projector. Run it before the encoded comparison. Use the private packet for w04 and the original comparison print for the entire series.

```sh
timeout 160 "$P" -B engine/workflow.py --source "$SOURCE" check-packet w04 --packet "$PACKET"
timeout 120 "$P" -B engine/workflow.py --source "$SOURCE" story w04
timeout 2400 "$P" -B engine/workflow.py --source "$SOURCE" cycle w04 \
    --packet "$PACKET" --baseline "$FIRST" --series "$SERIES" --block 24
```

Review the encoded print before filling the private editor sheet. Include the first in-between after 2165, the rotating head in both appearances, the hanging ends against the rail, both reaches and both pairs of calls. After the review run `timeout 180 "$P" -B engine/workflow.py --source "$SOURCE" verify w04 --series "$SERIES"`. The assembly owner checks the actual transition from w03 separately.
