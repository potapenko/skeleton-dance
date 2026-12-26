"""Look for abrupt changes of pigment during a continuous action.

Work in camera coordinates on the actual silent assembly. A nomination
can be a moving shadow, a hand crossing a rib or a real lighting defect.
Inspect it in the source and in the two prints at native size.
"""
import argparse
from dataclasses import replace
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "engine"), str(HERE.parent)]
from joins import check_movie, screening
from measure import cv, np
from media import CPU, LOCAL, compute, sha, uncached
from serial import reserve, wait_seconds
from units import Plan, outside, require, within
from windows import select_windows

SCALE = 3
NAMES = ("ivory", "cool", "shadow")


def bridges(plan, selected):
    """Assignment handoffs and internal action changes share one film clock."""
    slots = set(plan.handoffs)
    cuts = set()
    for i, n in enumerate(plan.shot_slots):
        if plan.boundary(i) == "join":
            slots.add(n)
        else:
            cuts.add(n)
    require(not (slots & cuts), "Inconsistent handoff and shot boundaries")
    chosen = set(selected) if selected else slots
    require(chosen and chosen <= slots, "Select only continuous transitions")
    for n in sorted(chosen):
        require(3 <= n <= plan.data["frames"] - 3 and
                not cuts.intersection(range(n - 2, n + 3)), "Insufficient continuous context")
        yield n


def clips(movie, n, grid):
    """Three pictures on either side. Do not let the trim duplicate the first pose."""
    w, h = (SCALE * k for k in grid)
    sec, skip = divmod(n - 3, 60)
    filters = (f"trim=start_frame={skip}:end_frame={skip+6},"
               f"scale={w}:{h}:flags=area:in_color_matrix=bt709:in_range=tv:out_range=pc,"
               "format=bgr24")
    with TemporaryDirectory(prefix="join-light-") as tmp:
        raw = Path(tmp) / "clip.bgr"
        with uncached(raw.open("xb")) as output:
            compute(CPU + ["-ss", str(sec), *LOCAL, movie, "-an", "-map", "0:v:0",
                           "-vf", filters, "-fps_mode", "passthrough", "-frames:v", "6",
                           "-threads:v", "1", "-f", "rawvideo", "pipe:1"],
                    90, stdout=output, small=True)
        require(raw.stat().st_size == w*h*3*6, "Missing neighbouring picture")
        with uncached(raw.open("rb")) as stream:
            for _ in range(6):
                yield np.frombuffer(stream.read(w*h*3), np.uint8).reshape(h, w, 3)


def interiors(image):
    """The palette gates are specific to this print. Keep ink out of bright fields."""
    require(image.ndim == 3 and image.shape[-1] == 3 and image.dtype == np.uint8,
            "Use decoded BGR pixels")
    b, g, r = cv.split(image)
    rb = r.astype(np.int16) - b
    fields = ((r > 170) & (g > 151) & (b > 88) & (rb > 10),
              (rb < -14) & (g > 37) & (g < 166),
              (r < 39) & (g < 36) & (b < 73))
    return [cv.erode(a.astype("u1"), np.ones((3, 3), "u1"),
                     borderType=cv.BORDER_CONSTANT, borderValue=0) > 0 for a in fields]


def regions(grid, patch):
    w, h = grid
    if patch:
        x, y, u, v = patch
        require(0 <= x < u <= w and 0 <= y < v <= h, "Box outside camera")
        return [tuple(patch)]
    return [(i*w//4, j*h//4, (i+1)*w//4, (j+1)*h//4) for j in range(4) for i in range(4)]


def changes(a, b, covered):
    """Compare only common support, with no shifting towards the other pose."""
    count = int(covered.sum())
    if count < 32 * SCALE * SCALE:
        return None
    delta = b[covered].astype("f4") - a[covered]
    blue, green, red = delta.T
    y = .2126 * red + .7152 * green + .0722 * blue
    return float(np.median(y)), float(np.median(red - blue)), count


def series(frames, boxes):
    values = {(name, box): [] for name in NAMES for box in boxes}
    last = None
    for image in frames:
        fields = interiors(image)
        if last is not None:
            require(last.shape == image.shape, "Camera dimensions changed")
            for name, left, right in zip(NAMES, prior, fields):
                common = left & right
                for box in boxes:
                    x, y, u, v = (c*SCALE for c in box)
                    region = np.s_[y:v, x:u]
                    values[name, box].append(changes(last[region], image[region], common[region]))
        last, prior = image, fields
    require(values and all(len(a) == 5 for a in values.values()), "Need six consecutive frames")
    return values


def assess(values):
    """Retain the central jump even if the next position also changes."""
    join = values[2]
    if join is None:
        return None
    dy, drb, count = join
    score = max(abs(dy) / 8., abs(drb) / 10.)
    return score, count, dy, drb


def report(n, values):
    questions = 0
    sampled = False
    for field in NAMES:
        items = [(assess(v), box, v) for (key, box), v in values.items()
                 if field == key and v[2] is not None]
        if not items:
            print(n, field, "no common sample")
            continue
        sampled = True
        for j, ((score, count, dy, tint), box, v) in enumerate(sorted(items, reverse=True)):
            if j and score < 1:
                break
            tag = "review" if score >= 1 else "peak"
            questions += int(score >= 1)
            context = " ".join(f"{p[0]:+.1f}/{p[1]:+.1f}" if p else "-" for p in v)
            print(n, field, tag, box, count, f"Y {dy:+.2f} R-B {tint:+.2f}", context)
    if not sampled:
        print(n, "review the uncovered area on the actual pictures")
        return 1
    return questions


def run(plan, folder, at, box):
    info = screening(folder)
    movie = within(folder, "review.mp4")
    end = plan.data["frames"]
    require(info["slots"] == [0, end] and info["bounds"] is None and
            sha(movie) == info["movie"], "Use the recorded full silent assembly")
    check_movie(movie, plan, replace(plan.get("w02"), start=0, end=end), True)
    grid = plan.data["source_grid"]
    boxes = regions(grid, box)
    positions = list(bridges(plan, at))
    total = 0
    for n in positions:
        total += report(n, series(clips(movie, n, grid), boxes))
    require(sha(movie) == info["movie"], "Movie changed during review")
    print(len(positions), "continuous joins,", total, "regions to inspect")
    return 3 if total else 0


def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("--source", type=Path, required=True)
    args.add_argument("--assembly", type=Path, required=True)
    args.add_argument("--at", action="append", type=int, help="One continuous change, repeatable")
    args.add_argument("--box", nargs=4, type=int, metavar=("LEFT", "TOP", "RIGHT", "BOTTOM"))
    args.add_argument("--wait", type=wait_seconds, default=0)
    opt = args.parse_args()
    with reserve(opt.wait):
        return run(select_windows(Plan(source=opt.source)), outside(opt.assembly), opt.at, opt.box)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (ValueError, KeyError, OSError, RuntimeError, MemoryError, subprocess.SubprocessError) as error:
        sys.exit(str(error))
