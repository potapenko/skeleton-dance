"""Compare the final rail light with an otherwise identical projection."""
import argparse
import math
from pathlib import Path
from struct import iter_unpack
from tempfile import TemporaryDirectory

import numpy as np

from projection import HERE, TEST, night
from assembly import draw
from cast import perform
from edition import player
from media import CPU, LOCAL, compute, packets, sha, uncached
from units import DEFAULT, Plan, outside, read, require, within
from windows import select_windows

W, H = TEST
LUMA = W*H
CATCHES = ((1254, 110), (1418, 123), (1582, 98))
CLOSED = 19524


def rail_area(plan, camera, n):
    """Enclose the two ends of a calibrated camera step on the moving roll."""
    allowed = np.zeros((H, W), bool)
    if n >= CLOSED:
        return allowed
    pose = plan.drawing(n)
    # The measured, slope-limited camera never overshoots its endpoints.
    # Include the fractional optics of the timber plane and its filter.
    p, q = camera[pose], camera[min(pose+1, 7806)]
    for x, y in ((u + lap*1973, v) for u, v in CATCHES for lap in (-1, 0, 1)):
        left = [x-a for a, _ in (p, q)]
        top = [y+b for _, b in (p, q)]
        if min(left) > W+16 or max(left) < -16:
            continue
        l, r = max(0, math.floor(min(left))-16), min(W, math.ceil(max(left))+16)
        allowed[math.floor(min(top))-14:math.ceil(max(top))+19, l:r] = True
    return allowed


def projected(plan, unit, calibration, target, revised):
    """Expose each frame independently of the delivery codec."""
    header = HERE / "retakes" / (unit.name + ".hpp")
    target.mkdir()
    args = (plan, unit, target, calibration, TEST)
    with (player(*args) if revised else perform(header, *args)) as app:
        raw, _ = draw(app, target, unit.start, unit.end, TEST)
    return raw


def compare_raw(plan, unit, calibration, camera, root):
    a, b = [projected(plan, unit, calibration, root / d, i)
            for i, d in enumerate(("survey", "lit"))]
    changed = 0
    with a.open("rb") as old, b.open("rb") as new:
        for n in range(unit.start, unit.end):
            masks = rail_area(plan, camera, n)
            # The two chroma planes are independently sampled at half size.
            chroma = masks.reshape(H//2, 2, W//2, 2).any((1, 3))
            affected = False
            for mask in (masks, chroma, chroma):
                l, r = [np.frombuffer(f.read(mask.size), "u1").reshape(mask.shape)
                        for f in (old, new)]
                delta = l != r
                require(not (delta & ~mask).any(), f"Changed paint outside the rail at {n}")
                affected |= bool(delta.any())
            changed += int(affected)
        require(not old.read(1) and not new.read(1), "Incorrect projection length")
    print(unit.name, unit.length, "YUV comparisons,", changed, "with visible light changes")
    require(changed > 0, "Missing new projection")


def picture(unit, folder, name, output):
    place = within(folder, unit.name)
    receipt = read(within(place, "render.json"))
    movie = within(place, "picture.mp4")
    require(receipt["assignment"] == unit.contract() and not receipt["rehearsal"]
            and receipt["candidate"] == sha(movie), "Unregistered " + unit.name)
    sample = output / (name + ".y")
    with uncached(sample.open("xb")) as sink:
        compute(CPU + LOCAL + [movie, "-map", "0:v:0", "-an", "-vf",
                "extractplanes=y,scale=488:360:flags=area", "-threads:v", "1",
                "-fps_mode", "passthrough", "-f", "rawvideo", "pipe:1"],
                175, stdout=sink, small=True)
    require(sample.stat().st_size == unit.length*LUMA, "Incomplete " + unit.name)
    return receipt, movie, sample


def compare_prints(plan, unit, camera, earlier, current, root):
    before, a, first = picture(unit, earlier, "first", root)
    after, b, second = picture(unit, current, "second", root)
    require(all(before[k] == after[k] for k in ("before", "colour", "intervals")) and
            before["program"] != after["program"], "Different roll, colour or intervals")
    if unit.name == "w30":
        l, r = [packets(path, "v:0") for path in (a, b)]
        clean = next(s for s, _ in after["intervals"] if s >= CLOSED)-unit.start
        require(len(l) == len(r) == unit.length and all(
                x["data_hash"] == y["data_hash"] for x, y in zip(l[clean:], r[clean:])),
                "Changed a packet after the iris")
    peak = (0., 0)
    last = None
    local_peak = 0.
    with first.open("rb") as old, second.open("rb") as new:
        for n in range(unit.start, unit.end):
            x, y = [np.frombuffer(f.read(LUMA), "u1").reshape(H, W).astype(float)
                    for f in (old, new)]
            mask = rail_area(plan, camera, n)
            delta = np.abs(y-x)
            clear = delta[~mask]
            peak = max(peak, (float(clear.mean()), n))
            require(clear.mean() < .45 and (clear > 18).mean() < .0005,
                    f"Check ground, cast and aperture at {n}")
            if n in (18590, 18808, 18988, 18989, 19172, 19312, 19445):
                require(delta[mask].max() >= 9, f"Missing rail reflection change at {n}")
            if 19172 <= n <= 19445:
                for u, v in ((234, 135), (398, 110)):
                    box = np.s_[v-7:v+12, u-10:u+11]
                    light = y[box]
                    if n in (19172, 19312, 19445):
                        print(n, u, "central light and halo", *[round(float(field[box].mean()), 2)
                              for field in (x, y)], "change", int(delta[box].max()))
                        require(delta[box].max() > 9 and abs(light.mean()-x[box].mean()) < 10,
                                "Check the reflection on its joint")
                    if last is None:
                        continue
                    # The photographed field light returns after the pull.
                    # Test a joint against its own earlier illumination
                    # and against an untouched length of the same slat.
                    baseline, previous = last
                    old_step = x[box]-baseline[box]
                    step = light-previous[box]
                    local = float(np.abs(step-old_step).mean())
                    local_peak = max(local_peak, local)
                    require(local < 1.8, f"Flashing at the rail joint {u} on {n}")
                    if max(np.abs(step).mean(), np.abs(old_step).mean()) >= 1.8:
                        control = np.s_[114:133, 269:290]
                        rise = y[control]-previous[control]
                        print(n, u, "joint before and after, unaffected rail, local change",
                              *(round(float(z), 3) for z in
                                (old_step.mean(), step.mean(), rise.mean(), local)))
                        require(7768 <= plan.drawing(n) < 7771 and
                                min(step.mean(), old_step.mean(), rise.mean()) >= 1.8
                                and not mask[control].any()
                                and np.abs(rise-(x[control]-baseline[control])).mean() < .45,
                                f"Isolated light change at {u} on {n}")
                last = x, y
    print(unit.name, "highest mean luma change away from the catches", peak)
    if last is not None:
        print(unit.name, "peak local light change", local_peak)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("source", "calibration", "earlier", "current"):
        parser.add_argument("--" + key, required=True, type=Path)
    args = parser.parse_args()
    plan = select_windows(Plan(DEFAULT, args.source))
    calibration = outside(args.calibration)
    _, settings = night.materials(plan, plan.get("w30"), calibration)
    data = Path(settings["PLAYPHRASEME_PROCESSION"]).read_bytes()
    require(data[:8] == b"PANROLL1", "Expected the measured roll")
    camera = {n: (x/16., y/16.) for n, x, y in iter_unpack("<iih", data[8:])}
    for name in ("w29", "w30"):
        unit = plan.get(name)
        with TemporaryDirectory(prefix="rail-") as temp:
            compare_raw(plan, unit, calibration, camera, outside(Path(temp)))
            compare_prints(plan, unit, camera, outside(args.earlier), outside(args.current),
                           outside(Path(temp)))
