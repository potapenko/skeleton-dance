"""Follow the ring at six times camera scale in the two encoded w18 prints."""
import argparse
import csv
from fractions import Fraction
from pathlib import Path
import subprocess as sp
import sys

import cv2 as cv
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "engine"), str(ROOT / "films/skeleton-dance/windows/w18")]
from media import CPU, LOCAL, packets, sha, streams
from units import outside, read, require, within
from survey import align, contrast, pose, read_source

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
FIRST, END = 10846, 11496
EARLIER = "900e777a45d8ddfb04ca42e4c5a5c70d77ccc047aba1f33dc9daa54c67eee85b"
COLOUR = "9edd9b0f281fd500d99509c07b5580f64507f501dd3fc7af201f4f71f9a28653"
CLOCK = "80ce08249d172510fdee767b50d25e1b4b14311617fdccebe218f09080da968b"
SCALE = 6


def native(path, count):
    tracks = streams(path)
    require(len(tracks) == 1, "Use the silent w18 picture")
    v = tracks[0]
    require(v["codec_name"] == "h264" and v["pix_fmt"] == "yuv420p" and
            (v["width"], v["height"]) == (2928, 2160) and
            v["r_frame_rate"] == v["avg_frame_rate"] == "60/1" and
            int(v["nb_frames"]) == count and v["color_space"] == "bt709",
            f"Wrong clock, colour or scale on {path.name}")


def registered(directory):
    folder = within(outside(directory), "w18")
    movie = within(folder, "picture.mp4")
    info = read(within(folder, "render.json"))
    require(not info["rehearsal"] and info["candidate"] == sha(movie) and
            info["assignment"]["id"] == "w18" and info["assignment"]["slots"] == [FIRST, END]
            and info["colour"] == COLOUR, "Use the complete print from the fifth colour")
    native(movie, END-FIRST)
    return movie, info


def pilot_files(folder):
    """Named half-open runs from edition.player, explicitly separate from acceptance."""
    pieces = {}
    for name in sorted(outside(folder).glob("[0-9]*-[0-9]*.mp4")):
        a, b = map(int, name.stem.split("-"))
        require(FIRST <= a < b <= END and b-a <= 24, "Wrong short run")
        native(name, b-a)
        for frame in range(a, b):
            require(frame not in pieces, "Overlapping short runs")
            pieces[frame] = (name, a)
    require(all(f in pieces for f in range(10946, 10957)), "Missing the crossing in the pilot")
    return pieces


def timeline(packet):
    data = within(packet, "timeline.csv")
    require(sha(data) == CLOCK, "Use the original w18 exposures")
    with data.open() as stream:
        rows = list(csv.DictReader(stream))
    # The first four turns run forwards. The next four run backwards.
    # Compare a transition with its true reverse at the same fraction,
    # without counting a two-frame exposure as a three-frame one.
    for row in rows:
        n = int(row["source_drawing"])
        if not (4366 <= n <= 4426 or 4494 <= n <= 4558):
            continue
        start, stop = int(row["film_start"]), int(row["film_stop"])
        yield start, n, 0, pose(n)
        if n == 4426:
            yield start+1, n, Fraction(1, stop-start), n
        if n in (4426, 4558):
            continue
        for k in range(1, stop-start):
            q = Fraction(k, stop-start)
            phase = pose(n)+q if n < 4494 else pose(n)-q
            yield start+k, n, q, phase if phase >= 4366 else phase+16


def projection(negative, left, phase, cache):
    """Use the negative to register each return. Never fit to the candidate."""
    def registration(n):
        if n not in cache:
            key = pose(n)
            matrix = np.eye(2, 3, dtype=np.float32)
            if key != n:
                score, matrix = align(contrast(negative[key]), contrast(negative[n]))
                require(score > .76, f"Check the negative registration at {n}")
            cache[n] = matrix
        return cache[n]
    a = registration(left)
    return a if not phase else a + float(phase)*(registration(left+1)-a)


def read_luma(path, offset, count, box):
    """Decode small groups only. Count from the preceding exact 50 ms boundary."""
    l, t, r, b = (SCALE*v for v in box)
    tick, skip = divmod(offset, 3)
    filt = f"trim=start_frame={skip},extractplanes=y,crop={r-l}:{b-t}:{l}:{t}"
    cmd = CPU + ["-ss", f"{tick/20:.2f}", *LOCAL, path, "-map", "0:v:0", "-an",
                 "-vf", filt, "-threads:v", "1", "-frames:v", str(count),
                 "-fps_mode", "passthrough", "-f", "rawvideo", "pipe:1"]
    data = sp.check_output(cmd, timeout=65)
    return np.frombuffer(data, np.uint8).reshape(count, b-t, r-l)


def patch(image, box, origin, camera):
    """Resample only a local gate on the registered sixfold grid."""
    l, t, r, b = box
    w, h = round((r-l)*SCALE), round((b-t)*SCALE)
    m = camera.astype(np.float64).copy()
    m[:, 2] = (m @ [l+.5/SCALE, t+.5/SCALE, 1] - origin)*SCALE - .5
    return cv.warpAffine(image, m, (w, h), flags=cv.WARP_INVERSE_MAP | cv.INTER_LINEAR)


def groups(targets, pieces):
    """Keep at most eight consecutive native crops from either print."""
    chunk = []
    for row in targets:
        if chunk and (row[0]-chunk[0][0] >= 8 or pieces[chunk[0][0]] != pieces[row[0]]):
            yield chunk
            chunk = []
        chunk.append(row)
    if chunk:
        yield chunk


def spans(count, *, across=False):
    def evaluate(image):
        if across:
            image = image.T
        _, _, stats, _ = cv.connectedComponentsWithStats(np.uint8(image > 145), connectivity=8)
        heights = sorted(stats[1:, cv.CC_STAT_HEIGHT].tolist(), reverse=True)
        return heights.count(len(image)) == count, (heights[:5], len(image))
    return evaluate


def light(low, high):
    def evaluate(image):
        area = int(np.count_nonzero(image > 145))
        return low <= area <= high, area
    return evaluate


def contact(a, b, minimum, maximum, *, ink=False):
    """Follow two particular ends. A seam between them can be dark but cannot be lawn."""
    def evaluate(image):
        y, x = np.nonzero(image > 145)
        if not len(x):
            return False, "missing both ends"
        _, labels = cv.connectedComponents(np.uint8(image > 145), connectivity=8)

        def label(seed):
            delta = (x+.5-seed[0]*SCALE)**2+(y+.5-seed[1]*SCALE)**2
            k = delta.argmin()
            return labels[y[k], x[k]] if delta[k] <= (SCALE*2.5)**2 else 0

        p, q = label(a), label(b)
        if not (p and q):
            return False, "missing end"
        if p == q:
            return minimum == 0, "joined"
        dist = cv.distanceTransform(np.uint8(labels != p), cv.DIST_L2, 5)
        dist[labels != q] = np.inf
        v, u = np.unravel_index(dist.argmin(), image.shape)
        gap = float(dist[v, u])/SCALE
        if not minimum <= gap <= maximum or not ink:
            return minimum <= gap <= maximum, round(gap, 2)
        yy, xx = np.nonzero(labels == p)
        j = ((xx-u)**2+(yy-v)**2).argmin()
        # Leave antialiasing at the ends. Read the intervening ink
        # independently of the distance between the two light strokes.
        ys = np.linspace(yy[j], v, 9)[3:6].round().astype(int)
        xs = np.linspace(xx[j], u, 9)[3:6].round().astype(int)
        seam = int(image[ys, xs].max())
        return seam < 52, (round(gap, 2), seam)
    return evaluate


# All boxes are half open in the 488 by 360 camera. The seeds in each
# contact gate are relative to the top left of that box. A span must
# reach both ends in a single connected light component after coding.
SITES = {
    4369: [
        ("short-middle-ray", (164, 324, 168, 341), spans(3, across=True)),
    ],
    4370: [
        ("right-heel", (359, 269, 369, 278), light(950, 2200)),
    ],
    4370+Fraction(1, 2): [
        ("turning-rays", (365, 265, 392, 268), spans(3)),
    ],
    4374: [
        ("lifted-toes", (78, 267, 91, 280), spans(3)),
    ],
    4375: [
        ("right-curl", (332, 206, 336, 210), light(80, 325)),
        ("curl-to-cuff", (319, 196, 347, 224), contact((13, 19), (21, 8), 0, 1.5)),
        ("right-fingers", (313, 215, 339, 218), spans(3)),
    ],
    4375+Fraction(1, 3): [
        ("left-knees", (85, 236, 121, 246), spans(2)),
    ],
    4375+Fraction(2, 3): [
        ("near-thigh", (237, 233, 257, 252), spans(1, across=True)),
        ("upper-elbow", (135, 133, 192, 177), contact((18, 23), (30, 35), .55, 1.9)),
        ("lower-wrist", (109, 173, 147, 212), contact((8, 12), (16, 20), .55, 2.5, ink=True)),
        ("right-inside", (294, 185, 338, 225), contact((11, 15), (19, 22), 0, 1.5)),
        ("right-outside", (294, 185, 338, 225), contact((30, 18), (36, 14), 0, 1.5)),
    ],
    4376: [
        ("far-ankle", (214, 236.5, 219, 241), light(300, 765)),
        ("below-pelvis", (200, 241, 204, 245), light(0, 6)),
        ("upper-fingers", (166, 166, 185, 169), spans(3)),
        ("wrist-line", (109, 169, 147, 209), contact((8, 11), (16, 17), .55, 2.5, ink=True)),
    ],
    4376+Fraction(1, 2): [
        ("near-thigh-exit", (224, 231, 240, 251), spans(1, across=True)),
    ],
    4377: [
        ("crossed-toe", (177, 301, 196, 321), spans(2)),
    ],
    4378: [
        ("toe-fork", (197, 299, 203, 312), spans(2, across=True)),
        ("lawn-by-toes", (171, 293.5, 175, 298), light(0, 6)),
    ],
    4381: [
        ("third-shin-edge", (112, 245, 146, 263), spans(3)),
    ],
    4381+Fraction(1, 3): [
        ("standing-foot", (101, 320, 140, 344), light(0, 0)),
    ],
    4381+Fraction(1, 2): [
        ("standing-foot", (101, 320, 140, 344), light(0, 0)),
    ],
}

# At 10952 the approaching hand disappears behind the shoulder.
# The reverse half-step already uses the next photograph and shows
# a different part of the hand. Both carry the same leg control.
FOREARM = [("turning-forearm", (97, 152, 111, 165), spans(1))]


EXPOSURE = {
    10952: [
        ("withdrawal", (134, 129, 188, 169), contact((30, 20), (44, 27), .55, 2.)),
    ],
    10957: FOREARM,
    10997: FOREARM,
    # The nearer hand has risen by the first release. The short
    # fingertip must lift with it, clear of the descending partner.
    11077: [("departing-finger", (275, 188, 282, 198), light(0, 0))],
}


def gates(frame, key):
    return SITES.get(key, []) + EXPOSURE.get(frame, [])


REPRODUCE = {
    "turning-forearm": [10957, 10997],
    "departing-finger": [11077],
    "withdrawal": [10952],
    "short-middle-ray": [10933],
    "right-heel": [10936],
    "turning-rays": [10937, 11275],
    "curl-to-cuff": [10948],
    "upper-elbow": [10950],
    "lower-wrist": [10950],
    "right-inside": [10950],
    "right-outside": [10950],
    "wrist-line": [10951],
    "below-pelvis": [10951],
    "lawn-by-toes": [10956],
    "crossed-toe": [10953],
    "lifted-toes": [10946],
    "right-curl": [10948],
    "left-knees": [10949, 10989, 11263],
    "near-thigh": [10950, 10990, 11262],
    "far-ankle": [10951],
    "near-thigh-exit": [10952],
    "toe-fork": [10956],
    "third-shin-edge": [10963],
}


def check(earlier, current, pilot, packet):
    previous, old = registered(earlier)
    require(old["candidate"] == EARLIER, "Use the earlier w18 crown repair as the control")
    packet = outside(packet)
    require(read(within(packet, "packet.json"))["window"]["assignment"] == old["assignment"],
            "Wrong w18 packet")
    if current:
        movie, new = registered(current)
        require(new["program"] != old["program"] and new["candidate"] != EARLIER and
                all(old[k] == new[k] for k in ("assignment", "before", "colour", "intervals")),
                "Compare the repair with its actual predecessor")
        pieces = {f: (movie, FIRST) for f in range(FIRST, END)}
    else:
        pieces = pilot_files(pilot)
        print("Short runs only. Repeat on the production picture.")
    failures = []
    visits, prior_failures = {}, {}
    targets = [(f, left, phase, key)
               for f, left, phase, key in timeline(packet) if f in pieces and gates(f, key)]
    with read_source(packet) as negative:
        cache = {}
        for group in groups(targets, pieces):
            a, b = group[0][0], group[-1][0]+1
            path, zero = pieces[a]
            l, t, r, d = zip(*(box for f, _, _, key in group for _, box, _ in gates(f, key)))
            box = (int(min(l))-7, int(min(t))-7, int(max(r))+7, int(max(d))+7)
            before = read_luma(previous, a-FIRST, b-a, box)
            after = read_luma(path, a-zero, b-a, box)
            for f, n, phase, key in group:
                transform = projection(negative, n, phase, cache)
                for name, rect, test in gates(f, key):
                    prior, now = (test(patch(data[f-a], rect, box[:2], transform))
                                  for data in (before, after))
                    visits.setdefault(name, []).append(f)
                    if not prior[0]:
                        prior_failures.setdefault(name, []).append(f)
                    if not now[0]:
                        failures.append((name, f, now[1]))
                    if len(visits[name]) == 1:
                        print(name, f, "previous", prior[1], "new", now[1])
            del before, after
    if current:
        require(len(targets) == 96 and sum(map(len, visits.values())) == 169,
                "Incomplete ring coverage")
    for name, frames in visits.items():
        print(name, "checked", *frames, "earlier losses", *prior_failures.get(name, ()))
    # The same criteria have to reject the known defects on the old
    # impression. An unrelated change of print or a missing probe fails.
    for name, frames in REPRODUCE.items():
        expected = [n for n in frames if n in pieces]
        require(set(expected).issubset(prior_failures.get(name, ())),
                f"Did not reproduce {name} at {expected}")
    require(not failures, f"Inspect the following w18 readings {failures}")
    print(sum(map(len, visits.values())), "readings on", len(targets), "frames")


# The end of the rear arm appears as the nearer wrist moves on.
# The sheet in use, its partner and the travelled fraction determine
# which light edges meet on either side of the dark seam.
ARM_SITES = {
    (4369, 4368, Fraction(1, 2)): ((139, 138), (152, 126)),
    (4369, 4368, Fraction(1, 3)): ((139, 136), (152, 124)),
    (4369, 4368, Fraction(2, 3)): ((139, 139), (151, 127)),
    (4369, 4370, Fraction(1, 3)): ((143, 132), (152, 123)),
    (4369, 4370, Fraction(1, 2)): ((145, 133), (153, 122)),
    (4370, 4369, Fraction(1, 3)): ((150, 132), (139, 142)),
    (4370, 4371, Fraction(1, 2)): ((151, 137), (165, 125)),
    (4370, 4371, Fraction(1, 3)): ((151, 135), (163, 125)),
    (4371, 4370, Fraction(1, 2)): ((144, 140), (137, 153)),
    (4371, 4370, Fraction(1, 3)): ((144, 144), (138, 154)),
    (4371, 4372, Fraction(1, 3)): ((144, 157), (154, 144)),
    (4371, 4372, Fraction(1, 2)): ((143, 159), (155, 145)),
}


def arm_key(left, t):
    a, b = pose(left), pose(left+1)
    if not t or min(a, b) < 4368 or max(a, b) > 4372:
        return None
    entering = (t > .5 or (a, b) == (4368, 4369)) and (a, b) != (4369, 4368)
    key = (b, a, 1-t) if entering else (a, b, t)
    return key if 4369 <= key[0] <= 4371 else None


def check_arms(before_arm, current, packet):
    prior, original = registered(before_arm)
    movie, revised = registered(current)
    require(original["candidate"] == "2d0d72785d1035defff0a53d690cd71ebc9e31039bde0d6510a8ee8ea5436b68"
            and original["program"] == "9db7880d5107a095b1f55eebab1047a7a54a4f1ab0146b9d7451702f100676d7",
            "The first high step supplies the arm counterexample")
    require(all(original[k] == revised[k] for k in ("assignment", "before", "colour", "intervals"))
            and original["block"] == revised["block"] == 24, "Different turn or coding groups")

    targets = [(f, n, t, arm_key(n, t)) for f, n, t, _ in timeline(packet) if arm_key(n, t)]
    require(len(targets) == 42 and {k for _, _, _, k in targets} == set(ARM_SITES),
            "Missing a crossing or a reverse phase")
    slots = {p[0] for p in targets}
    old, new = [sorted(packets(path, "v:0"), key=lambda row: int(row["pts"]))
                for path in (prior, movie)]
    require(len(old) == len(new) == END-FIRST, "Incomplete arm prints")
    protected = 0
    for a, b in original["intervals"]:
        if slots.isdisjoint(range(a, b)):
            for f in range(a, b):
                require(old[f-FIRST]["data_hash"] == new[f-FIRST]["data_hash"],
                        f"Changed an unrelated packet at {f}")
                protected += 1
    print(protected, "protected arm packets")

    # Register from the negative, then measure the minimum distance
    # between the actual lit surfaces and test the ink in that gap.
    pieces = {f: (movie, FIRST) for f in slots}
    frame = (107, 90, 195, 180)
    cache, misses, results = {}, [], []
    with read_source(packet) as negative:
        for group in groups(targets, pieces):
            start = group[0][0]
            count = group[-1][0]+1-start
            pair = [read_luma(path, start-FIRST, count, frame) for path in (prior, movie)]
            for f, n, t, key in group:
                transform = projection(negative, n, t, cache)
                ends = [(x-117, y-100) for x, y in ARM_SITES[key]]
                test = contact(*ends, .55, 1.9, ink=True)
                before, after = [test(patch(im[f-start], (117, 100, 185, 170),
                                            frame[:2], transform)) for im in pair]
                if before[0] or not after[0]:
                    misses.append((f, before, after))
                else:
                    results.append(after[1])
                if f in (10932, 10937, 10939, 11275):
                    print("Crossed arms", f, before[1], after[1])
    require(not misses, f"Inspect the rear arm behind the passing wrist {misses}")
    print(len(results), "reproduced breaks and restored seams, highest ink level",
          max(level for gap, level in results))


# Follow the same two surfaces in the opposite pair. The lower end
# is clear of the front arm between 4370 and 4371. The forearm passes
# behind the wrist on the way to 4372, with only the high end exposed.
RIGHT_ARM = {
    (4370, 4371, Fraction(1, 2)): ((323, 135), (353, 123), (318, 142)),
    (4370, 4371, Fraction(1, 3)): ((324, 133), (353, 122), (320, 141)),
    (4371, 4370, Fraction(1, 2)): ((322, 136), (354, 122), (317, 143)),
    (4371, 4370, Fraction(1, 3)): ((321, 138), (354, 123), (317, 144)),
    (4371, 4372, Fraction(1, 3)): ((314, 145), (342, 137)),
    (4371, 4372, Fraction(1, 2)): ((315, 149), (344, 137)),
    (4372, 4371, Fraction(1, 3)): ((310, 149), (330, 146)),
}


def right_key(left, t):
    a, b = pose(left), pose(left+1)
    if not t:
        return (a, a, 0) if 4370 <= a <= 4372 else None
    if 4370 <= min(a, b) and max(a, b) <= 4372:
        return (a, b, t) if t <= .5 else (b, a, 1-t)


def right_seams(image, key):
    near, *ends = [(x-298, y-111) for x, y in RIGHT_ARM[key]]
    return [contact(near, tip, .55, 1.9, ink=True)(image) for tip in ends]


def check_right(before_right, current, packet):
    prior, previous = registered(before_right)
    movie, updated = registered(current)
    require(previous["candidate"] == "81eae09283c29624b12a344e70b3ffb38306596fb11fc55affe40e24e7eeb04a"
            and previous["program"] == "b1f5db06aba683658a4f8eafa395ad0b5be0149fa41f7d360dd790ca8c5a7c52",
            "Use the complete left-arm print as the control on the right")
    require(previous["program"] != updated["program"]
            and all(previous[k] == updated[k] for k in ("assignment", "before", "colour", "intervals"))
            and previous["block"] == updated["block"] == 24, "Wrong right-arm comparison")

    targets = [(f, n, t, right_key(n, t)) for f, n, t, _ in timeline(packet) if right_key(n, t)]
    require(len(targets) == 48 and {key for _, _, t, key in targets if t} == set(RIGHT_ARM),
            "Include all shoulders, returns and reverse crossings")
    repairs = {f for f, n, t, key in targets if t and key[0] != 4372}
    require(len(repairs) == 18, "Missing one of the moving forearms")
    old, new = [sorted(packets(p, "v:0"), key=lambda row: int(row["pts"])) for p in (prior, movie)]
    require(len(old) == len(new) == END-FIRST, "Incomplete arm comparison")
    same = 0
    for first, end in previous["intervals"]:
        for f in range(first, end):
            if f in repairs:
                break
            require(old[f-FIRST] == new[f-FIRST], f"Changed an earlier packet at {f}")
            same += 1
    print(same, "protected packets up to each first changed position")

    area = (280, 91, 387, 191)
    gate = (298, 111, 365, 167)
    pieces = {f: (movie, FIRST) for f, _, _, _ in targets}
    cache, readings, missed, guards = {}, [], [], 0
    with read_source(packet) as negative:
        for group in groups(targets, pieces):
            start = group[0][0]
            count = group[-1][0]+1-start
            pair = [read_luma(p, start-FIRST, count, area) for p in (prior, movie)]
            for f, n, t, key in group:
                transform = projection(negative, n, t, cache)
                a, b = [patch(im[f-start], gate, area[:2], transform) for im in pair]
                if f not in repairs:
                    # The photographed ends and the already continuous
                    # reach of 4372 retain their original clearance.
                    delta = cv.absdiff(a, b)
                    require(delta.mean() < 1 and (delta > 18).mean() < .005,
                            f"Recheck the held wrist or adjacent turn at {f}")
                    guards += 1
                if not t:
                    continue
                old_ends, now = [right_seams(im, key) for im in (a, b)]
                lost = not all(ok for ok, _ in old_ends)
                if lost != (f in repairs) or not all(ok for ok, _ in now):
                    missed.append((f, old_ends, now))
                else:
                    readings.extend(v for _, v in now)
                if f in (10937, 10939, 11020, 11060, 11273, 11275):
                    print("Right crossing", f, old_ends, now)
    require(not missed and guards == 30 and len(readings) == 34,
            f"Inspect the two sides of the right crossing {missed}")
    print("Right arm", len(repairs), "old breaks,", guards, "unchanged positions,",
          len(readings), "contacts, highest ink level", max(ink for _, ink in readings))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--earlier", type=Path, required=True, help="Earlier prints folder")
    parser.add_argument("--packet", type=Path, required=True, help="Original w18 packet")
    target = parser.add_mutually_exclusive_group(required=True)
    target.add_argument("--current", type=Path, help="Revised prints folder")
    target.add_argument("--pilot", type=Path, help="Short runs named start-stop.mp4")
    parser.add_argument("--before-arm", type=Path,
                        help="Also check the arm crossing against the first high step")
    parser.add_argument("--before-right", type=Path,
                        help="Also check the other wrist against the left-arm correction")
    args = parser.parse_args()
    if args.before_right and not args.before_arm:
        parser.error("--before-right requires --before-arm")
    if args.before_arm and not args.current:
        parser.error("--before-arm requires --current")
    check(args.earlier, args.current, args.pilot, args.packet)
    if args.before_arm:
        check_arms(args.before_arm, args.current, outside(args.packet))
    if args.before_right:
        check_right(args.before_right, args.current, outside(args.packet))
