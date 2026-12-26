"""Follow the turning light across the original w19 handoffs and along the bone."""
import argparse
from pathlib import Path
import subprocess as sp
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "engine")]
from editorial import check_movie
from joins import check_set
from measure import cv, np
from media import CPU, LOCAL, sha
import shading
from units import Plan, outside, read, require, within
from windows import select_windows

FIRST, STOP = 11496, 12197
# Chest landmarks locate the rib and forehead samples for each dancer.
# On exit, one dancer is inverted. Follow his lower crown separately.
CENTRES = {
    11495: ((109, 114), (184, 112), (303, 111), (368, 123)),
    11496: ((101, 111), (180, 109), (305, 106), (374, 120)),
    12196: ((274, 83), (200, 194)),
    12197: ((272, 75), (201, 189)),
}
RIMS = (11496, 11511, 11539, 11582, 11663, 11703, 11783, 11892, 11932,
        12012, 12097, 12102, 12148, 12170, 12196)


def record(plan, folder, name):
    home = within(folder, name)
    movie = within(home, "picture.mp4")
    info = read(within(home, "render.json"))
    unit = plan.get(name)
    require(not info["rehearsal"] and info["assignment"] == unit.contract() and
            info["candidate"] == sha(movie), "Use the registered print for " + name)
    check_movie(movie, plan, unit, True)
    return (movie, unit.start), info


def frames(take, start, stop, scale):
    """Read complete presentations, with no timestamp padding at the trim."""
    movie, first = take
    sec, skip = divmod(start - first, 60)
    require(sec >= 0 and stop > start, "Invalid interval")
    w, h = 488 * scale, 360 * scale
    shape = (h, w, 3) if scale else (2160, 2928)
    filters = f"trim=start_frame={skip},"
    if scale == 1:
        filters += "scale=488:360:flags=area,format=bgr24"
    elif scale:
        flags = "accurate_rnd+full_chroma_int" if scale == 6 else "area"
        filters += (f"scale={w}:{h}:flags={flags}:in_color_matrix=bt709:"
                    "in_range=tv:out_range=pc,format=bgr24")
    else:
        filters += "extractplanes=y"
    command = CPU + ["-ss", str(sec), *LOCAL, movie, "-map", "0:v:0", "-an", "-vf", filters,
                     "-frames:v", str(stop - start), "-fps_mode", "passthrough",
                     "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    with sp.Popen(command, stdout=sp.PIPE) as child:
        try:
            for n in range(start, stop):
                data = child.stdout.read(np.prod(shape))
                require(len(data) == np.prod(shape), f"Short picture at {n}")
                yield np.frombuffer(data, "u1").reshape(shape)
            require(not child.stdout.read(1) and child.wait(timeout=12) == 0, "Bad picture stream")
        finally:
            if child.poll() is None:
                child.stdout.close()
                child.terminate()
                child.wait(timeout=10)


def tone(image, x, y, height):
    s = image.shape[0] // 360
    patch = image[s*y:s*(y+height), s*(x-13):s*(x+13)]
    b, g, r = cv.split(patch)
    mask = (r > 170) & (g > 151) & (b > 88) & (r.astype("i2") - b > 10)
    inside = cv.erode(mask.astype("u1"), np.ones((s+1, s+1), "u1")) > 0
    require(inside.sum() >= 12, f"Lost the light around {x}, {y}")
    b, g, r = patch[inside].astype("f").T
    return np.median(.2126*r+.7152*g+.0722*b), np.median(r-b)


def moving_patches(image, n):
    def read_pair(i, x, y):
        if n < STOP - 1:
            return tone(image, x, y, 29), tone(image, x, y-34, 13)
        if i == 0:
            return tone(image, x+16, y, 29), tone(image, x, y-36, 13)
        return tone(image, x, y, 29), tone(image, x+6, y+76, 10)
    return np.array([read_pair(i, x, y) for i, (x, y) in enumerate(CENTRES[n])])


def handoff(left, right, n, earlier=False):
    def pair(scale, before, after):
        yield from frames(left, n-before, n, scale)
        yield from frames(right, n, n+after, scale)

    grid = list(pair(1, 2, 6))
    errors = check_set(grid, n)
    require(not errors, str(errors))
    small = list(pair(3, 3, 3))
    values = shading.series(small, shading.regions((488, 360), None))
    issues = shading.report(n, values)
    # The earlier entry is the negative control. The two figures at
    # the end already have their own light on both sides of the join.
    require(issues == (6 if earlier else 0), f"Inspect the common material at {n}")
    for s, images in ((3, small[2:4]), (6, pair(6, 1, 1))):
        a, b = [moving_patches(q, k) for k, q in enumerate(images, n-1)]
        change = b - a
        print(n, s, "times camera height. Chest and crown Y, R-B",
              change.astype(float).round(2).tolist())
        if earlier:
            require((change[:, 0, 0] >= 8.).all() and change[-1, 1, 0] <= -8. and
                    change[-1, 1, 1] >= 10., "Lost the earlier rib and temple counterexample")
        else:
            require(np.max(np.abs(change[:, 0, 0])) < 4. and
                    np.max(np.abs(change[:, 1, 0])) < 8. and
                    np.max(np.abs(change[:, :, 1])) < 10., f"Lighting break at {n}")


def profile(y):
    """Read the first 16 native samples inside the ink on both axes."""
    lines = []
    for plane in (y, y.T):
        rows = plane[::3]
        hits = np.diff(np.pad((rows > 145).astype("i1"), ((0, 0), (1, 1))), axis=1)
        j, left = np.nonzero(hits == 1)
        _, right = np.nonzero(hits == -1)
        # The two measurements must fit in the lit run. Keep a dark
        # bank outside the measured end to exclude smooth sky and lawn.
        use = (right - left >= 32) & (left >= 7) & (right < rows.shape[1] - 7)
        j, left, right = j[use], left[use], right[use]
        for edge, direction in ((left, 1), (right - 1, -1)):
            bank = rows[j[:, None], edge[:, None] - direction * np.arange(1, 7)]
            ink = bank.min(axis=1) < 62
            lines.append(rows[j[ink, None], edge[ink, None] + direction * np.arange(16)])
    strip = np.vstack(lines).astype("f")
    require(len(strip) >= 1000, "Too few transverse bone profiles")
    # Two fixed strokes put ledges at 2.58 and 7.5 delivery pixels.
    # Ignore the raster boundary itself. Test each ledge separately.
    slopes = np.percentile(np.diff(strip, axis=1), 75, axis=0)
    depth = float(strip[:, 12].mean() - strip[:, 2].mean())
    return slopes[2], max(slopes[6:10]), depth, len(strip)


def rims(prior, current):
    old = [profile(y) for n in RIMS for y in frames(prior, n, n+1, 0)]
    require(all(a >= 8 and b >= 3 for a, b, _, _ in old), "Lost one of the earlier edge steps")
    print("Earlier edge steps, minima", np.min(old, axis=0)[:2])
    rows = []
    held = []
    for n, y in enumerate(frames(current, FIRST, STOP, 0), FIRST):
        a, b, depth, count = profile(y)
        rows.append((a, b, depth, count))
        require(a <= 4 and b <= 2, f"Check the inside rim at {n}")
        if n <= 12168:
            require(3. < depth < 11., f"Missing or steep light falloff at {n}")
        if 11539 <= n <= 11547:
            if n > 11539:
                held.append(float(cv.absdiff(y, fixed)[fixed > 145].mean()))
            else:
                fixed = y
    print(len(rows), "frames,", sum(r[3] for r in rows), "profiles. Peak edge steps",
          np.max(rows, axis=0)[:2], "hold drift", round(max(held), 4))
    require(len(held) == 8 and max(held) <= 1., "Moving ivory on the hold")


def ramps(current):
    """The handoff must not simply move the flash into the next beat."""
    peak = (0.,)
    for a, b in ((FIRST, 11530), (11539, 11548), (12167, STOP)):
        previous = None
        for n, image in enumerate(frames(current, a, b, shading.SCALE), a):
            ivory = shading.interiors(image)[0]
            if previous is not None:
                support = last & ivory
                for box in shading.regions((488, 360), None):
                    x, y, r, t = (k * shading.SCALE for k in box)
                    part = np.s_[y:t, x:r]
                    delta = shading.changes(previous[part], image[part], support[part])
                    if delta is not None:
                        dy, tint, _ = delta
                        peak = max(peak, (max(abs(dy)/8., abs(tint)/10.), n, box, dy, tint))
            previous, last = image, ivory
    require(len(peak) == 5 and peak[0] < 1., f"Inspect the roll of the light {peak}")
    print("Strongest common interior change on the ramps", peak[1:])


def check(plan, earlier, current):
    left, _ = record(plan, earlier, "w18")
    right, _ = record(plan, earlier, "w20")
    prior, first = record(plan, earlier, "w19")
    movie, second = record(plan, current, "w19")
    require(first["assignment"]["slots"] == [FIRST, STOP] and
            all(first[k] == second[k] for k in ("assignment", "before", "colour", "intervals")),
            "Compare the same registered drawings and colour")
    handoff(left, prior, FIRST, earlier=True)
    handoff(left, movie, FIRST)
    handoff(movie, right, STOP)
    ramps(movie)
    rims(prior, movie)
    require(first["program"] != second["program"] and sha(movie[0]) == second["candidate"],
            "Recheck the local edition and its movie")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ("source", "earlier", "current"):
        cli.add_argument("--" + key, type=Path, required=True)
    args = cli.parse_args()
    try:
        check(select_windows(Plan(source=args.source)), outside(args.earlier), outside(args.current))
    except (OSError, ValueError, RuntimeError, sp.SubprocessError) as error:
        sys.exit(str(error))
