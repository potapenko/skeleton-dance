"""Small, registered controls on the decoded w07 negative and delivery.

The source resolves the continuous part of the tail and several openings.
At six times that size also require real separation between the fine strokes.
Measure colour inside the coat, independently of coverage at its silhouette.
"""
import argparse
import hashlib
from pathlib import Path
import subprocess
import tempfile

import numpy as np


CPU = ["ffmpeg", "-nostdin", "-v", "error", "-xerror", "-threads", "1",
       "-filter_threads", "1", "-filter_complex_threads", "1"]
LUMA = np.array([.2126, .7152, .0722], dtype=np.float32)


def decode(path, graph, count, shape, start=0):
    # Seeking just before the slot preserves the first sample even if its
    # timestamp rounds down to an integer microsecond. No frame-rate filter.
    seek = ["-ss", f"{(start - .01) / 60:.8f}"] if start else []
    cmd = [*CPU, *seek, "-protocol_whitelist", "file", "-i", path, "-map", "0:v:0",
           "-an", "-vf", graph, "-frames:v", str(count), "-fps_mode", "passthrough",
           "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    size = int(np.prod(shape))
    with tempfile.TemporaryFile() as raw:
        subprocess.run(cmd, stdout=raw, check=True, timeout=50)
        if raw.tell() != size * count:
            raise ValueError("Incomplete crop")
        raw.seek(0)
        for _ in range(count):
            yield np.frombuffer(raw.read(size), np.uint8).reshape(shape)


def original(packet):
    path = packet / "original.mkv"
    with path.open("rb") as file:
        signature = hashlib.file_digest(file, "sha256").hexdigest()
    if signature != "d5d1fe013e06ab241280891b619318c81a3439ce9706025c16422316537ffeba":
        raise ValueError("Expected the verified original w07 samples with handles")
    # All four held poses. Reject isolated dark dust by using the median.
    frames = decode(path, "trim=start_frame=268:end_frame=272,format=gray", 4, (360, 488))
    return np.median(list(frames), axis=0)


def crops(path, first, stop, x, y, width, height):
    graph = (f"crop={6*width}:{6*height}:{6*x}:{6*y},"
             "scale=iw:ih:in_color_matrix=bt709:in_range=tv:out_range=pc:"
             "flags=accurate_rnd+full_chroma_int,format=rgb24")
    frames = decode(path, graph, stop-first, (6*height, 6*width, 3), first)
    for slot, frame in enumerate(frames, first+3979):
        yield slot, frame, frame @ LUMA


def runs(mask):
    # Half-open ink intervals in a one-dimensional camera section.
    edges = np.diff(np.r_[0, mask.astype(np.int8), 0])
    return np.flatnonzero(edges).reshape(-1, 2)


def core(profile):
    segments = runs(profile)
    if not len(segments):
        return 0
    return int(max(b-a for a, b in segments))


def strip(rgb, x, y, width, height, slope):
    # Across the old diagonal steps, averaging along the isophotes.
    u = np.arange(6*width)
    v = np.arange(6*height)[:, None] + np.rint((u-u.mean())*slope).astype(int)
    samples = rgb[6*y+v, 6*x+u]
    profile = samples.mean(axis=1)
    step = np.abs(profile[4:]-profile[:-4]).max()
    grain = samples.std(axis=1).mean(axis=0).max()
    return step, grain, np.ptp(profile, axis=0).max()


class Measurements:
    def __init__(self):
        self.results = {}

    def limit(self, name, slot, value, limit):
        if name not in self.results or self.results[name][0] < value:
            self.results[name] = (float(value), slot, limit)

    def report(self):
        failed = False
        for name, (value, slot, limit) in self.results.items():
            ok = value <= limit
            print(f"{'pass' if ok else 'FAIL'}  {slot}  {name}  {value:.3f} <= {limit}")
            failed |= not ok
        return int(failed)


def whiskers(path, tests):
    # Each section passes through the bottom of a nose, the upper
    # whisker and then the lower one. The first run touches the top
    # of the crop. Count it independently even as the head starts up.
    for slot, _, y in crops(path, 0, 45, 172, 190, 128, 15):
        for side, x, centres in (("left", 178.5, (194.5, 197.9)),
                                 ("right", 293., (195.3, 198.1))):
            col = round(6*(x-172))
            edges = runs(y[:, col-1:col+2].mean(axis=1) < 35)
            tests.limit(side+" nose and whisker count error", slot, abs(len(edges)-3), 0)
            if len(edges) == 3:
                nose, edges = edges[0], edges[1:]
                tests.limit(side+" nose endpoint error", slot, abs(nose[1]/6-2.3), 1.)
                tests.limit(side+" cropped nose edge", slot, nose[0], 0)
                error = abs(edges.mean(axis=1)/6 + 190 - centres).max()
                tests.limit(side+" whisker centre error", slot, error, 1.)
                tests.limit(side+" whisker width", slot, np.diff(edges).max()/6, 2.1)


def lifted(path, tests):
    # The long hair at the right of the spine fans out into two lower
    # lines. In the first arch the tail has a broad and a narrow position.
    # The second arch repeats the alternating strokes at a different jaw pitch.
    for offset in (0, 160):
        for slot, _, y in crops(path, 100+offset, 145+offset, 402, 81, 24, 43):
            phase = slot - 3979 - offset - 100
            if phase % 5:
                continue
            narrow = (phase // 5) % 2 == 1
            section = y[:28*6, 16*6:16*6+3].mean(axis=1)
            bands = runs(section < 42)
            lengths = np.diff(bands).ravel()
            tests.limit("arch missing separate hairs", slot,
                        max(0, (3 if narrow else 2) - int(np.count_nonzero(lengths >= 2))), 0)
        # The hissing cat holds while the droplets cross the centre.
        for slot, _, y in crops(path, 180+offset, (204 if not offset else 189)+offset,
                                382, 105, 15, 45):
            section = y[:, 36:39].mean(axis=1)
            for name, lo, hi, count in (("upper", 0, 22, 4), ("lower", 29, 41, 2)):
                bands = runs(section[lo*6:hi*6] < 42)
                tests.limit("hiss "+name+" stroke count error", slot, abs(count-len(bands)), 0)


def stance(path, tests):
    # The camera sees a continuous rear toe over the illuminated slab.
    # A narrow vertical slit in this foot appeared on two successive pulls.
    for slot, _, y in crops(path, 500, 541, 369, 191, 30, 21):
        for line in (202, 203, 204):
            section = y[6*(line-191):6*(line-191)+2, 6:25*6].mean(axis=0)
            bands = runs(section < 46)
            tests.limit("rear toe split or missing", slot, abs(len(bands)-1), 0)
            tests.limit("rear toe shortfall", slot, max(0., 17.-core(section < 46)/6), 0.)
    # Check the shoulder and hip against the sky on the damaged exposure.
    for slot, _, y in crops(path, 518, 519, 366, 144, 60, 42):
        for mark, x, v in (("elbow", 374, 150), ("hip", 418, 175)):
            col, row = 6*(x-366), 6*(v-144)
            coverage = (y[row-2:row+2, col-2:col+2] < 36).mean()
            tests.limit(mark+" carries stray ink", slot, coverage, 0.)
        # The old elbow spur itself picked up the false rim. Check for
        # the missing sky as well as for fully dark ink.
        clear = y[31:41, 40:51]
        tests.limit("missing sky beside elbow", slot, (clear < 82).mean(), 0.)


def left_support(path, tests):
    # In the elbow lift the heel and toe overlap the dark upper rule of
    # the slab. On each fourth stroke, a cross behind the ankle used
    # to move with it. Require exposed scenery, not a second toe.
    arch = {4475, 4477, 4602, 4612, 4615, *range(4500, 4512)}
    step = {4517, 4602, *range(4527, 4600, 10)}
    for slot, _, y in crops(path, 496, 637, 84, 183, 50, 24):
        def clear(x, v, minimum, name):
            i, j = int((x-84)*6), int((v-183)*6)
            mean = y[j-1:j+2, i-1:i+2].mean()
            tests.limit(name, slot, max(0., minimum-mean), 0.)
        if slot in arch:
            clear(128.5, 199.4, 67., "left slab edge obscured")
        if slot in step:
            clear(94.2, 190.1, 70., "left ankle projection")
        if slot == 4607:
            clear(88.9, 186.1, 70., "cross attached to heel")


def palm(path, tests):
    # Four distinct extremities, including the narrow lower finger.
    first = None
    for slot, rgb, y in crops(path, 626, 651, 328, 145, 41, 34):
        ink = y < 50
        points = [(331.9, 165.3), (338.9, 148.8), (361., 149.5), (345.7, 175.4)]
        gaps = [(341., 156.2), (348., 151.9), (363., 151.2), (344., 170.)]
        for expected, group in ((True, points), (False, gaps)):
            for x, v in group:
                a, b = round((x-328)*6), round((v-145)*6)
                fraction = ink[b-1:b+2, a-1:a+2].mean()
                tests.limit("paw landmarks in error", slot, abs(expected-fraction), .25)
        # Follow the top cleft. Skip the antialiased and subsampled edge,
        # and compare the first opaque part to the interior below it.
        cols = np.arange(6*16, 6*24)
        top = np.argmax(y[:, cols] < 65, axis=0)
        edge = rgb[top+np.arange(4, 9)[:, None], cols].mean(axis=(0, 1))
        centre = rgb[6*13:6*17, cols].mean(axis=(0, 1))
        tests.limit("light border inside paw", slot, abs(edge-centre).max(), 6.)
        step, grain, span = strip(rgb, 18, 11, 5, 8, 12./103.)
        tests.limit("palm four-pixel step", slot, step, 2.)
        tests.limit("palm channel span", slot, span, 3.)
        tests.limit("palm grain", slot, grain, 1.5)
        if first is None:
            first = centre, top
        tests.limit("palm colour drift", slot, abs(centre-first[0]).max(), 2.)
        tests.limit("palm edge drift in delivery pixels", slot, abs(top-first[1]).max(), 1)


def recoil(path, source, tests):
    positions = [40, 48, 55, 58, 64, 67]
    widths = [core(source[x+38:x+75, x] < 62) for x in positions]
    print("Camera columns", positions, "negative core widths", widths)
    first = None
    for slot, rgb, y in crops(path, 641, 651, 30, 68, 265, 105):
        reduced = y.reshape(105, 6, 265, 6).mean(axis=(1, 3))
        current = [core(reduced[x-30:x+7, x-30] < 55) for x in positions]
        if first is None:
            print("Same columns in the first printed impact pose", current)
        error = np.abs(np.subtract(current, widths))
        tests.limit("tail core error in camera pixels", slot, error.max(), 3.)
        tests.limit("mean core error", slot, error.mean(), 1.8)
        for x, count in ((40, 3), (48, 3), (57, 3), (61, 2)):
            column = y[(x-28)*6:(x+5)*6, (x-30)*6:(x-30)*6+3]
            bands = runs(column.mean(axis=1) < 42)
            tests.limit(f"separated bands missing at x={x}", slot, max(0, count-len(bands)), 0)
        tail = rgb[6*24:6*29, 6*11:6*14].mean(axis=(0, 1))
        body = rgb[6*75:6*81, 6*69:6*76].mean(axis=(0, 1))
        sky = rgb[6*3:6*15, 6*227:6*257].mean(axis=(0, 1))
        tests.limit("tail to flank luma difference", slot, abs((tail-body) @ LUMA), 4.)
        tests.limit("tail to flank colour difference", slot, abs(tail-body).max(), 7.)
        tests.limit("patch below black floor", slot, max(0., 8.-min(tail.min(), body.min())), 0.)
        step, grain, span = strip(rgb, 64, 65, 9, 26, -12./94.1)
        tests.limit("flank four-pixel step", slot, step, 2.)
        tests.limit("flank channel span", slot, span, 3.)
        tests.limit("flank grain", slot, grain, 1.5)
        if first is None:
            first = tail, body, sky
            print("Mean RGB of tail, body, open sky", [p.round(2).tolist() for p in first])
        for name, base, now in zip(("tail", "body", "sky"), first, (tail, body, sky)):
            tests.limit(name+" colour drift", slot, abs(now-base).max(), 2.)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--picture", type=Path, required=True)
    parser.add_argument("--packet", type=Path, required=True)
    options = parser.parse_args()
    tests = Measurements()
    reference = original(options.packet)
    whiskers(options.picture, tests)
    lifted(options.picture, tests)
    stance(options.picture, tests)
    left_support(options.picture, tests)
    palm(options.picture, tests)
    recoil(options.picture, reference, tests)
    return tests.report()


if __name__ == "__main__":
    raise SystemExit(main())
