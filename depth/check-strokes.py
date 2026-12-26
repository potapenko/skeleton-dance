"""Compare the two closing impressions at the original sixfold enlargement."""
import argparse
from pathlib import Path
import subprocess as sp
import sys
from tempfile import TemporaryDirectory

import cv2 as cv
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "engine"))
from media import CPU, LOCAL, compute, packets, sha, uncached
from units import outside, read, require, within

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
S = 6
START, STOP = 18989, 19861


def registered(directory):
    place = within(directory, "w30")
    movie = within(place, "picture.mp4")
    info = read(within(place, "render.json"))
    require(info["assignment"]["slots"] == [START, STOP] and not info["rehearsal"]
            and info["candidate"] == sha(movie), "Use the complete closing print")
    return movie, info


def window(movie, first, end, box):
    """Seek to a whole second before the crop. Index every frame after it."""
    l, t, r, b = (S*k for k in box)
    seconds, skip = divmod(first-START, 60)
    filt = f"trim=start_frame={skip},extractplanes=y,crop={r-l}:{b-t}:{l}:{t}"
    cmd = CPU + ["-ss", str(seconds), *LOCAL, movie, "-an", "-map", "0:v:0",
                 "-vf", filt, "-frames:v", str(end-first), "-threads:v", "1",
                 "-fps_mode", "passthrough", "-f", "rawvideo", "pipe:1"]
    data = np.frombuffer(sp.check_output(cmd, timeout=65), "u1")
    return dict(zip(range(first, end), data.reshape(end-first, b-t, r-l)))


def crop(frame, box):
    x, y, r, b = box
    return frame[round(S*(y-205)):round(S*(b-205)), round(S*(x-110)):round(S*(r-110))]


def spans(frame, box, across=False):
    """An isolated pixel or a pair of bright ends cannot stand in for a line."""
    field = crop(frame, box)
    if across:
        field = field.T
    _, _, data, _ = cv.connectedComponentsWithStats(np.uint8(field > 145), connectivity=8)
    return sorted(data[1:, cv.CC_STAT_HEIGHT].tolist(), reverse=True), field.shape[0]


def connections(prior, movie):
    earlier, current = [window(f, 18999, 19038, (110, 205, 198, 343)) for f in (prior, movie)]
    # Check the entire visible section of each stroke. At a crossing
    # measure the two sides of the joint independently.
    def check(a, b, box, count, *, across=False, reproduce=False):
        failed = 0
        for n in range(a, b+1):
            old, extent = spans(earlier[n], box, across)
            new, _ = spans(current[n], box, across)
            if n == a:
                print(a, b, box, "lengths", old[:5], new[:5], "span", extent)
            failed += old.count(extent) != count
            require(new.count(extent) == count, f"Follow all {count} strokes at {n} in {box}")
        if reproduce:
            require(failed == b-a+1, f"Missing the earlier fracture at {a}")

    check(19001, 19004, (152, 223, 163, 245), 3, reproduce=True)
    check(19001, 19004, (152, 268, 163, 278), 3, reproduce=True)
    check(19001, 19004, (155, 288, 166, 315), 2, reproduce=True)
    check(19005, 19005, (154, 233, 167, 255), 3, reproduce=True)
    check(19005, 19005, (158, 295, 171, 324), 2, reproduce=True)
    check(19006, 19006, (162, 246, 177, 268), 3, reproduce=True)
    check(19006, 19006, (164, 289, 177, 303), 2, reproduce=True)
    check(19007, 19009, (127, 290, 142, 294), 1, across=True, reproduce=True)
    check(19007, 19009, (126, 302, 137, 306), 1, across=True)
    check(19007, 19009, (166, 258, 178, 280), 3)
    # The near knuckle covers the base of the innermost end down
    # to row 300 + 2/6. Follow each of three unequal arcs past the
    # exposed section common to them all, down to its own tip.
    check(19007, 19009, (166, 301, 177, 312), 3, reproduce=True)
    for n in (19007, 19008, 19009):
        box = (166, 289, 177, 322)
        field = crop(current[n], box)
        _, _, stats, _ = cv.connectedComponentsWithStats(np.uint8(field > 145), connectivity=8)
        strokes = [tuple(row[:4]) for row in stats[1:] if row[cv.CC_STAT_HEIGHT] >= 98]
        strokes.sort()
        lengths = [int(h) for x, y, w, h in strokes]
        print(n, "visible lengths below the knuckle", lengths)
        require(len(strokes) == 3 and all(l <= h <= r for (l, r), h in
                zip(((104, 111), (114, 121), (110, 116)), lengths)),
                "Check the three ends against the sloping wrist and far lip")
    check(19007, 19009, (156, 296, 163, 318), 1, reproduce=True)
    check(19011, 19014, (173, 297, 185, 313), 3, reproduce=True)
    check(19011, 19014, (178.5, 322, 189, 327), 3, reproduce=True)
    check(19016, 19019, (172, 306, 185, 323), 3, reproduce=True)
    check(19022, 19024, (173, 331, 186, 333.5), 3, reproduce=True)
    for n in (19022, 19023, 19024):
        tips = crop(current[n], (173, 331, 186, 333)).mean(axis=0) > 145
        runs = np.flatnonzero(np.diff(np.r_[0, tips, 0])).reshape(-1, 2)
        centres = runs.mean(axis=1)/6 + 173
        require(len(runs) == 3 and np.max(abs(centres - [175.5, 179.5, 183.5])) < .5,
                "Check the three photographed tips and both dark notches")
    check(19026, 19029, (135, 317, 159, 329), 3, reproduce=True)

    # Once the hand clears the root, its highlight agrees with the
    # exposed ground after the fall. The bridge never moves with the leg.
    clear = window(movie, 19107, 19108, (110, 205, 198, 343))[19107]
    for a, b, box in ((19007, 19009, (144, 234, 158, 243)),
                      (19007, 19009, (162, 240, 173, 249)),
                      (19011, 19014, (162, 241, 172, 246))):
        old, now = [], []
        for frame in range(a, b+1):
            for samples, values in ((earlier, old), (current, now)):
                error = cv.absdiff(crop(clear, box), crop(samples[frame], box))
                values.append(float(error.mean()))
        print(a, b, "root", box, min(old), max(now))
        require(max(now) < 1.8 < min(old), "Root reflection is moving with a bone")


def surrounds(prior, movie):
    """Follow the roll, unchanged hand, kicks and iris beyond the small repairs."""
    with TemporaryDirectory(prefix="stroke-check-") as directory:
        files = []
        for index, path in enumerate((prior, movie)):
            sample = Path(directory) / f"light-{index}.y"
            with uncached(sample.open("xb")) as output:
                compute(CPU + LOCAL + [path, "-map", "0:v:0", "-an", "-vf",
                        "extractplanes=y,scale=488:360:flags=area", "-threads:v", "1",
                        "-fps_mode", "passthrough", "-f", "rawvideo", "pipe:1"],
                        150, stdout=output, small=True)
            require(sample.stat().st_size == 488*360*(STOP-START), "Incomplete last roll")
            files.append(sample)
        with files[0].open("rb") as before, files[1].open("rb") as after:
            high, rail = (0., START), (0., START)
            for n in range(START, STOP):
                a, b = (np.frombuffer(f.read(488*360), "u1").reshape(360, 488)
                        for f in (before, after))
                delta = cv.absdiff(a, b)
                rail = max(rail, (float(delta[90:155, 218:420].mean()), n))
                # Once uncovered, only the fixed lower root can differ
                # on the ground. The dark marks near the tips are visible
                # for three frames. No other motion belongs to this pass.
                if 19000 <= n < 19524:
                    delta[232:243, 134:158] = 0
                if 19001 <= n <= 19030:
                    delta[197:342, 111:196] = 0
                if 19436 <= n <= 19438:
                    delta[306:327, 242:270] = 0
                high = max(high, (float(delta.mean()), n))
                require(delta.mean() < .45 and (delta > 18).mean() < .0005,
                        f"Check the action around the revised strokes at {n}")
            print("Peak outside the correction", high, "on the rail", rail)
            require(rail[0] < .45, "The rail light changed at the foot of the tree")


def check(earlier, current):
    prior, a = registered(earlier)
    movie, b = registered(current)
    require(a["program"] != b["program"] and
            all(a[k] == b[k] for k in ("assignment", "before", "colour", "intervals")),
            "Use the two projections with the same light on the roll")
    original, revised = [packets(p, "v:0") for p in (prior, movie)]
    quiet = next(u for u, _ in b["intervals"] if u >= 19524)-START
    require(len(original) == len(revised) == STOP-START and all(
            original[i]["data_hash"] == revised[i]["data_hash"]
            for i in (*range(11), *range(quiet, STOP-START))),
            "Changed the opening hold or the closed iris and card")
    connections(prior, movie)

    # The previous foot carried a fine piece of the bevel across the
    # grass and down into the opening. Check all three positions.
    left, top = 233, 303
    first, last = [window(p, 19434, 19441, (left, top, 270, 329)) for p in (prior, movie)]
    for n, x, y in ((19436, 266.4, 308.6), (19437, 256.3, 315.1), (19438, 245.4, 323.4)):
        u, v = round((x-left)*S), round((y-top)*S)
        chip = np.s_[v-4:v+4, u-4:u+4]
        area = [int(np.count_nonzero(image[n][chip] > 175)) for image in (first, last)]
        print(n, "detached mark", area)
        require(area[0] >= 6 and area[1] == 0, "Detached fragment by the heel")
    for n in (19434, 19435, 19439, 19440):
        require(cv.absdiff(first[n], last[n]).mean() < .45,
                f"Changed neighbouring grip or stone at {n}")
    surrounds(prior, movie)


if __name__ == "__main__":
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("--earlier", type=Path, required=True)
    args.add_argument("--current", type=Path, required=True)
    options = args.parse_args()
    check(outside(options.earlier), outside(options.current))
