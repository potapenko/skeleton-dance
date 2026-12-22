"""Check restart behaviour and empty views in the actual camera projection."""
import argparse
from pathlib import Path
import os
from tempfile import TemporaryDirectory

from projection import TEST, player
from assembly import draw
from units import DEFAULT, Plan, outside, require
from windows import select_windows


# Global slots. Each of the three trajectories below changes independently
# of the gesture on top of it. Include a hold, turn, crossing and uncovering.
SAMPLES = (
    (925, 1121), (1144, 1306, 1380, 1602), (1605, 1841), (2166, 2380),
    (2899, 3002, 3107, 3333, 3462), (3701, 3892), (3979, 4430, 4629),
    (4631, 4800, 5279), (5281, 5526, 5638, 5760), (5762, 6301, 6350),
    (6393, 6899, 6901), (6903, 7211), (7589, 7768, 7821, 7868, 8110),
    (8262, 8350, 8440), (8610, 8721, 9017), (9390, 9946), (9948, 10845),
    (10847, 11495), (11497, 12196), (12198, 12847), (12849, 13377),
    (13772, 14068), (14070, 14318), (14892, 15134), (15740, 16032),
    (16388, 16506), (16953, 17329), (17331, 17810, 17948),
    (18541, 18808, 18988), (18990, 19424, 19531, 19668, 19860),
)
# A real pause or a repeated view must be reproducible from either end.
# The numbers on the right are original drawing indices, inclusive.
HOLDS = {
    13: ((3125, 3144),),
    15: ((3397, 3400), (3481, 3484), (3525, 3529), (3645, 3652)),
    30: ((7802, 7806), (7935, 7935)),
}
EMPTY = {
    11: ((2607, 2619), (2733, 2749)),
    12: ((2861, 2893),),
    13: ((3013, 3068), (3197, 3260)),
    15: ((3525, 3652),),
    16: ((3653, 3845),),
    17: ((3975, 4044),),
    18: ((4334, 4593),),
    19: ((4594, 4873),),
    20: ((5102, 5133),),
    22: ((5389, 5621),),
    23: ((5622, 5892),),
    24: ((6045, 6047),),
    25: ((6277, 6516),),
    26: ((6576, 6696),),
    27: ((6697, 6924),),
    28: ((6925, 7116), (7117, 7236)),
}
SIZE = 488 * 360 * 3 // 2


def read(app, work, a, b):
    with TemporaryDirectory(dir=work) as tmp:
        signal, _ = draw(app, Path(tmp), a, b, TEST)
        return signal.read_bytes()


def check(plan, number, calibration, work):
    unit = plan.units[f"w{number:02d}"]
    with player(plan, unit, work, calibration, TEST) as app:
        for slot in SAMPLES[number - 1]:
            start = min(max(slot - 2, unit.start), unit.end - 4)
            run = read(app, work, start, start + 4)
            again = read(app, work, start + 2, start + 4)
            require(run[2*SIZE:] == again, f"Cold start drift at {start+2}")
        for first, last in HOLDS.get(number, ()):
            begin, end = plan.anchors[first], plan.anchors[last+1]
            run = read(app, work, begin, end)
            require(run == run[:SIZE] * (end - begin), f"Moving hold at {first}–{last}")
    if number in EMPTY:
        with player(plan, unit, work, calibration, TEST, empty=True) as app:
            for first, last in EMPTY[number]:
                a, b = plan.anchors[first], plan.anchors[last]
                # Compare registered camera anchors. The final fractional
                # sample may have begun the next movement already.
                poses = sorted({a, plan.anchors[(first + last) // 2], b})
                frames = [read(app, work, f, f + 1) for f in poses]
                require(len(set(frames)) == 1, f"Displaced set at {first}–{last}")
    print(unit.name, "checked", len(SAMPLES[number - 1]), "restarts",
          len(HOLDS.get(number, ())), "holds", len(EMPTY.get(number, ())), "held views", flush=True)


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
