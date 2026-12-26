"""Check restart behaviour and empty views in the actual camera projection."""
import argparse
from pathlib import Path
import os
from tempfile import TemporaryDirectory

from projection import TEST, night
from edition import player
from assembly import draw
from units import DEFAULT, Plan, outside, require
from windows import select_windows


# Global slots. Each of the three trajectories below changes independently
# of the gesture on top of it. Include a hold, turn, crossing and uncovering.
SAMPLES = (
    (925, 1121), (1144, 1306, 1380, 1395, 1396, 1602), (1605, 1841), (2166, 2380),
    (2899, 3002, 3107, 3333, 3462), (3701, 3892), (3979, 4430, 4620, 4629),
    (4631, 4639, 4640, 4800, 5279), (5281, 5282, 5283, 5526, 5638, 5760), (5762, 6301, 6350),
    (6393, 6463, 6467, 6839, 6879, 6892, 6899, 6901), (6902, 6903, 7211), (7589, 7768, 7821, 7868, 8110),
    (8262, 8350, 8440), (8610, 8721, 9017), (9390, 9946), (9948, 10845),
    (10847, 10865, 10867, 10869, 11071, 11114, 11495), (11497, 11516, 11582, 11658, 11920, 12196),
    (12198, 12313, 12554, 12847), (12849, 12874, 13034, 13233, 13377),
    (13772, 14068), (14070, 14318),
    (14820, 14823, 14892, 14914, 15069, 15134, 15152, 15155),
    (15740, 15763, 15764, 15765, 15766, 16032),
    (16388, 16506), (16953, 17329),
    (17331, 17731, 17734, 17736, 17738, 17741, 17742, 17743, 17744, 17745, 17746, 17749, 17760,
     17810, 17819, 17832, 17841, 17853, 17856, 17859, 17948),
    (18111, 18221, 18445, 18450, 18454, 18457, 18474, 18477, 18492,
     18495, 18541, 18590, 18759, 18808, 18985, 18986, 18988),
    (18990, 18995, 19000, 19001, 19005, 19006, 19007, 19009, 19011, 19015, 19016,
     19017, 19020, 19021, 19022, 19025, 19026, 19030, 19031, 19035, 19036, 19037,
     19040, 19041, 19042, 19045, 19046, 19047, 19052, 19172, 19312, 19424,
     19436, 19437, 19438, 19439,
     19443, 19445, 19531, 19668, 19860),
)
# A real pause or a repeated view must be reproducible from either end.
# The numbers on the right are original drawing indices, inclusive.
HOLDS = {
    13: ((3125, 3144),),
    15: ((3397, 3400), (3481, 3484), (3525, 3529), (3645, 3652)),
    28: ((7097, 7116),),
    30: ((7802, 7806), (7935, 7935)),
}
EMPTY = {
    4: ((900, 906), (934, 938)),
    6: ((1462, 1471),),
    8: tuple((a, a+4) for a in range(1870, 1927, 8)),
    11: ((2607, 2619), (2733, 2749)),
    12: ((2861, 2893),),
    13: ((3013, 3068), (3197, 3260)),
    15: ((3525, 3652),),
    16: ((3653, 3845),),
    17: ((3975, 4044),),
    18: ((4334, 4593),),
    19: ((4594, 4873),),
    20: ((4930, 4933), (5102, 5133)),
    21: ((5356, 5388),),
    22: ((5389, 5621),),
    23: ((5622, 5892),),
    24: ((5929, 5930), (6045, 6047), (6087, 6088)),
    25: ((6277, 6516),),
    26: ((6576, 6696),),
    27: ((6697, 6924),),
    28: ((6925, 7116), (7117, 7236)),
    29: ((7237, 7496),),
}
SIZE = 488 * 360 * 3 // 2


def read(app, work, a, b):
    with TemporaryDirectory(dir=work) as tmp:
        signal, _ = draw(app, Path(tmp), a, b, TEST)
        return signal.read_bytes()


def region(frame, box):
    left, top, right, bottom = box
    return b"".join(frame[488*y + left:488*y + right] for y in range(top, bottom))


def check(plan, number, calibration, work):
    unit = plan.units[f"w{number:02d}"]
    with player(plan, unit, work, calibration, TEST) as app:
        slots = sorted(set(SAMPLES[number - 1]) | {unit.start + 1, unit.end - 1})
        for slot in slots:
            require(unit.start <= slot < unit.end, "Restart outside the selected window")
            # The first in-between may have just one predecessor. At the
            # outgoing boundary there may be no following frame at all.
            # Preserve the requested restart and trim its context instead.
            start, stop = max(slot - 2, unit.start), min(slot + 2, unit.end)
            run = read(app, work, start, stop)
            again = read(app, work, slot, stop)
            require(run[(slot-start)*SIZE:] == again, f"Cold start drift at {slot}")
        # Fixed cast on top of a moving set of impact marks. The two
        # printed parts share only the left grimace on the first join.
        # On the second join only the nearest drops are still present.
        for cut, left, right, box in (
                (4630, 4620, 4640, (119, 146, 148, 183)),
                (5280, 5279, 5286, (88, 98, 144, 148))):
            first, stop = max(left, unit.start), min(right, unit.end)
            if first >= stop:
                continue
            data = read(app, work, first, stop)
            mark = work / f"face-{cut}"
            for i in range(stop-first):
                patch = region(data[i*SIZE:(i+1)*SIZE], box)
                if not mark.exists():
                    mark.write_bytes(patch)
                require(patch == mark.read_bytes(), f"Changed held cat at {first+i}")
            if cut == 4630 and unit.start == cut:
                next_pose = region(read(app, work, right, right+1), box)
                require(next_pose != mark.read_bytes(), "Missed the release of the left jaw")
        if number == 18:
            still = read(app, work, 10898, 10909)
            require(still == still[:SIZE] * 11, "Movement at the bottom of the row")
        for first, last in HOLDS.get(number, ()):
            begin, end = plan.anchors[first], plan.anchors[last+1]
            run = read(app, work, begin, end)
            require(run == run[:SIZE] * (end - begin), f"Moving hold at {first}–{last}")
    if number in EMPTY or number in (7, 9, 10):
        with player(plan, unit, work, calibration, TEST, empty=True) as app:
            if 7 <= number <= 10:
                for slot in (unit.start, unit.end - 1):
                    # No actor belongs to this test. A cat's disappearing
                    # tail must not give the tree a fresh spur. Compare both
                    # sides of the entire plate and the centre bevel.
                    photo = read(app, work, slot, slot + 1)
                    path = work / "three-stones"
                    if not path.exists():
                        path.write_bytes(photo)
                    require(path.read_bytes() == photo, f"Set switched at {slot}")
            if number == 13:
                at_rest = read(app, work, 7707, 7708)
                in_motion = read(app, work, 7754, 7755)
                for box in ((67, 158, 131, 174), (195, 155, 278, 181), (309, 160, 366, 185)):
                    require(region(at_rest, box) == region(in_motion, box),
                            "The tree moved a stone's grass at " + str(box))
            if number in (22, 23, 27, 28):
                flowers = read(app, work, unit.start, unit.start + 1)
                path = work / "flower-return"
                if not path.exists():
                    path.write_bytes(flowers)
                for box in ((14, 179, 69, 232), (472, 110, 488, 134)):
                    require(region(flowers, box) == region(path.read_bytes(), box),
                            "The flower changed on its return")
            for first, last in EMPTY.get(number, ()):
                a, b = plan.anchors[first], plan.anchors[last]
                # Compare registered camera anchors. The final fractional
                # sample may have begun the next movement already.
                poses = sorted({a, plan.anchors[(first + last) // 2], b})
                if number == 29:
                    # Dawn changes the pigment on a stationary camera.
                    # Read both surfaces at each of the same three poses.
                    registrations, lit = [], []
                    for n in (7237, 7281, 7496):
                        path = work / f"morning-{n}.y"
                        f = plan.anchors[n]
                        with night.witness(path):
                            lit.append(read(app, work, f, f+1))
                        witness = path.read_bytes()
                        require(len(witness) == 122*90, "Missing morning witness")
                        registrations.append(witness)
                    require(len(set(registrations)) == 1, "Movement before the run home")
                    require(len(set(lit)) > 1, "The morning light stopped")
                    continue
                frames = [read(app, work, f, f + 1) for f in poses]
                if number == 6:
                    # The two sets of stalks continue their original bend.
                    # The high left spray crosses x154–179 at y20–41.
                    # Check it separately from both exposed lunar arcs.
                    for box in ((138, 8, 191, 51), (377, 87, 475, 256)):
                        require(len({region(f, box) for f in frames}) > 1,
                                "The wind stopped during the breath")
                    frames = [(region(f, (192, 13, 354, 54)),
                               region(f, (154, 54, 355, 309))) for f in frames]
                require(len(set(frames)) == 1, f"Displaced set at {first}–{last}")
    print(unit.name, "checked", len(slots), "restarts",
          len(HOLDS.get(number, ())) + int(number == 18), "holds", len(EMPTY.get(number, ())), "held views", flush=True)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, required=True)
    cli.add_argument("--calibration", type=Path, required=True)
    cli.add_argument("--range", nargs=2, type=int, metavar=("FIRST", "LAST"), default=[1, 30])
    args = cli.parse_args()
    start, stop = args.range
    require(1 <= start <= stop <= 30, "Choose two ordered window numbers")
    plan = select_windows(Plan(DEFAULT, args.source))
    with TemporaryDirectory(prefix="depth-motion-") as folder:
        for n in range(start, stop + 1):
            check(plan, n, outside(args.calibration), outside(Path(folder)))


if __name__ == "__main__":
    os.umask(0o077)
    main()
