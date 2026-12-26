"""Follow the shared upper limbs through the release of the held drawing."""
import argparse
import csv
from pathlib import Path
import subprocess as sp
import sys

import cv2 as cv
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "engine"))
from media import CPU, LOCAL, packets, sha, streams
from units import outside, read, require, within
from edition import private_module

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
S = 6
BOUNDS = {"w29": (18111, 18989), "w30": (18989, 19861)}
PRIOR = {
    "w29": ("3cb2c57d18084e432d7f65bc5a8f3b72d391a92e8ddb5800d1197cb5eb62a1b7",
            "4e009f529581cae80dfbf7b4f0bb3b153c1145efba133746af2c2fb7da27b3cb"),
    "w30": ("ea7827684fa2e518961db834660c3444c66862d871ef02ad6f3e654ff819dfc3",
            "9283357bd8ed8ddfa4e7bfd0d858b441d3cfd23c735f291c20375f713acfce18"),
}


def registered(folder, name):
    folder = within(outside(folder), name)
    movie = within(folder, "picture.mp4")
    note = read(within(folder, "render.json"))
    first, stop = BOUNDS[name]
    require(note["assignment"]["id"] == name and note["assignment"]["slots"] == [first, stop]
            and note["candidate"] == sha(movie) and not note["rehearsal"]
            and note["block"] == 24 and note["intervals"] ==
            [[i, min(i+24, stop)] for i in range(first, stop, 24)], "Wrong projected interval")
    tracks = streams(movie)
    require(len(tracks) == 1, "The two impressions are silent")
    v = tracks[0]
    require((v["width"], v["height"]) == (2928, 2160) and v["pix_fmt"] == "yuv420p"
            and v["codec_name"] == "h264" and v["color_range"] == "tv"
            and v["r_frame_rate"] == v["avg_frame_rate"] == "60/1"
            and int(v["nb_frames"]) == stop-first
            and all(v[k] == "bt709" for k in ("color_space", "color_primaries", "color_transfer")),
            "Wrong native picture, clock or light")
    return movie, note


def compare_packets(name, earlier, current):
    first, stop = BOUNDS[name]
    a, b = [sorted(packets(movie, "v:0"), key=lambda p: int(p["pts"]))
            for movie in (earlier, current)]
    require(len(a) == len(b) == stop-first, "Incomplete native packet list")
    require([(p["pts"], p["dts"], p["duration"]) for p in a]
            == [(q["pts"], q["dts"], q["duration"]) for q in b],
            "The release must keep the presentation clock")
    changed = {i for i, (p, q) in enumerate(zip(a, b), first)
               if p["data_hash"] != q["data_hash"]}
    # The run has no future-frame prediction. The drop can only affect
    # the first coding group. All later groups include the original lid,
    # walking legs, hand, iris, card and closing black without a recode.
    if name == "w29":
        require(changed == set(range(18986, 18989)), "Changed the earlier flight")
    else:
        require({18989, 18990} <= changed <= set(range(18989, 19013)),
                "Missing the release or changed a later coding group")
    print(name, len(a)-len(changed), "identical packets", min(changed), max(changed))


def photograph(root):
    packet = outside(root)
    movie, data = within(packet, "original.mkv"), within(packet, "timeline.csv")
    require(sha(movie) == "b79cefdbadafe1d4718cb37e089919be8afb8afb83fee4478d7bb677d71163b2"
            and sha(data) == "d2a3aed2c8050f7ab18246f714ffb0a2526f72a18ff0e05eaf0d2b31690e35b2",
            "Use the verified w30 photographs and handles")
    with data.open() as src:
        rows = {int(q["source_drawing"]): q for q in csv.DictReader(src)}
    require([int(rows[k]["film_start"]) for k in range(7586, 7590)]
            == [18984, 18986, 18989, 18992], "Changed the photographs at the join")
    start = int(rows[7587]["clip_drawing"])
    cmd = CPU + LOCAL + [movie, "-an", "-map", "0:v:0",
        "-vf", f"trim=start_frame={start}:end_frame={start+2},format=gray",
        "-threads:v", "1", "-fps_mode", "passthrough", "-f", "rawvideo", "pipe:1"]
    raw = np.frombuffer(sp.check_output(cmd, timeout=45), "u1").reshape(2, 360, 488)
    for j, image in enumerate(raw, 7587):
        row, col = image[48].astype(int), image[:, 358].astype(int)
        left = [row[233], max(row[236:238]), row[240]]
        right = [max(col[15:17]), col[19], max(col[23:25])]
        print(j, "left and right peaks", list(map(int, left)), list(map(int, right)))
        require(min(left) >= 160 and min(left) - max(min(row[234:236]), row[238]) > 40
                and min(right[:2]) >= col[17]+24 and min(right[1:]) >= col[21]+45,
                "Read both sets of ends and distinguish the two ink valleys")
        require(image[19, 243] > 165 and image[1, 243] > 180, "Check the oblique pair")


def frames(movie, name):
    first, _ = BOUNDS[name]
    start, stop = (18984, 18989) if name == "w29" else (18989, 19013)
    sec, trim = divmod(start-first, 60)
    cmd = CPU + ["-ss", str(sec), *LOCAL, movie, "-map", "0:v:0", "-an",
        "-vf", f"trim=start_frame={trim},extractplanes=y", "-frames:v", str(stop-start),
        "-threads:v", "1", "-fps_mode", "passthrough", "-f", "rawvideo", "pipe:1"]
    with sp.Popen(cmd, stdout=sp.PIPE) as child:
        try:
            for n in range(start, stop):
                data = child.stdout.read(2928*2160)
                require(len(data) == 2928*2160, f"Missing picture at {n}")
                yield n, np.frombuffer(data, "u1").reshape(2160, 2928)
            require(not child.stdout.read(1) and child.wait(timeout=12) == 0, "Short native read")
        finally:
            if child.poll() is None:
                child.stdout.close()
                child.terminate()
                child.wait(timeout=10)


def spanning(frame, l, t, r, b, *, across=False):
    region = frame[t*S:b*S, l*S:r*S]
    if across:
        region = region.T
    _, _, boxes, _ = cv.connectedComponentsWithStats(np.uint8(region > 145), connectivity=8)
    return int((boxes[1:, cv.CC_STAT_HEIGHT] == len(region)).sum())


def section(image, index, start, stop, centres, *, column=False):
    """Check the pale crests and actual intervening ink at native scale."""
    if column:
        image = image.T
    line = image[index*S+2:index*S+4, start*S:stop*S].mean(axis=0)
    bands = np.flatnonzero(np.diff(np.r_[False, line > 145, False])).reshape(-1, 2)
    bands = [(a, b) for a, b in bands if b-a >= 2]
    if len(bands) != len(centres):
        return False
    for (a, b), x in zip(bands, centres):
        if abs((a+b)/(2*S)+start-x) > .82 or max(line[a:b]) < 190:
            return False
    return all(c-b >= 3 and min(line[b:c]) < 65 for (_, b), (c, _) in zip(bands, bands[1:]))


def upper(n, image):
    # A section alone cannot detect a broken line. Follow all three
    # groups lengthwise as well. On the moving exposure the top edge
    # has already cropped the end of the far leg.
    if n == 18990:
        return {
            "fold": spanning(image, 219, 38, 243, 50) == 3,
            "ankle": section(image, 48, 221, 245, [231, 235, 239.25]),
            "far tips": section(image, 343, 0, 13, [1.2, 4.25, 7.5], column=True),
            "lift": section(image, 341, 0, 13, [.67, 3.67, 7], column=True)
                    and image[:35*S, 352*S:372*S].max() < 145,
            "lower": spanning(image, 188, 86, 208, 98) == 3,
            "diagonal": spanning(image, 226, 13, 246, 31, across=True) == 1,
        }
    return {
        "fold": spanning(image, 225, 36, 245, 51) == 3,
        "ankle": section(image, 48, 225, 247, [233.5, 237, 241]),
        "lower": spanning(image, 191, 78, 209, 92) == 3,
        "bend": spanning(image, 199, 34, 207, 47) == 1,
        "diagonal": spanning(image, 231, 8, 255, 29, across=True) == 1,
        "edge": image[:3, 242*S:243*S].min() > 175,
        "reach": spanning(image, 246, 0, 317, 31, across=True) == 1,
        "far tips": spanning(image, 338, 3, 359, 27, across=True) == 3,
        "base": section(image, 341, 0, 27, [7.8, 11.8, 16], column=True),
        "outer": section(image, 358, 0, 28, [16, 19.33, 22.75], column=True),
        "short end": section(image, 361, 0, 28, [20.8, 23.8], column=True),
    }


def read_views(path, name):
    light, failures = {}, {}
    for n, image in frames(path, name):
        light[n] = cv.resize(image, (488, 360), interpolation=cv.INTER_AREA)
        if 18986 <= n <= 18990:
            failures[n] = [k for k, ok in upper(n, image).items() if not ok]
    return light, failures


def check(run, dive, current):
    held = {}
    for name, earlier in (("w29", run), ("w30", dive)):
        before, first = registered(earlier, name)
        after, last = registered(current, name)
        require((first["candidate"], first["program"]) == PRIOR[name]
                and first["program"] != last["program"]
                and all(first[k] == last[k] for k in ("assignment", "before", "colour")),
                "Use the matched pre-contact and shared-step impressions")
        compare_packets(name, before, after)
        old, lost = read_views(before, name)
        new, missed = read_views(after, name)
        for n in lost:
            print(n, "old breaks", lost[n], "remaining", missed[n])
            require({"fold", "far tips"} <= set(lost[n]) and not missed[n],
                    f"Recheck the hanging foot and the reach on {n}")
        for n in old:
            delta = cv.absdiff(old[n], new[n])
            if n in lost:
                delta[:115, 145:379] = 0
            require(delta.mean() < 1 and (delta > 18).mean() < .005,
                    f"Movement outside the upper group at {n}")
            if 18986 <= n <= 18990:
                held[n] = new[n][:115, 145:379]
    for n in range(18986, 18989):
        delta = cv.absdiff(held[n], held[18989])
        require(delta.mean() < 1.5 and (delta > 18).mean() < .02,
                f"New movement before the turn on {n}")
    require(cv.absdiff(held[18990], held[18989]).mean() > 10,
            "The first sweeping step must move")
    print("Four held images and one release. The next drawing is retained.")


def returns(current, screen, lit, cover):
    """Repeat the downstream readings without replacing the isolated lid comparison."""
    fall = private_module(Path(__file__).with_name("check-fall.py"))
    movie, last = registered(current, "w30")
    old, prior = registered(screen, "w30")
    require(all(prior[k] == last[k] for k in ("assignment", "before", "colour")),
            "The first screening must have the same timing and colour")
    before, after = [fall.strokes.window(m, 18989, 19037, fall.FRAME) for m in (old, movie)]
    fall.fingers(before, after)
    fall.motion(before, after)
    fall.fixed_set(before, after, movie)
    fall.strokes.connections(registered(lit, "w30")[0], movie)
    fall.strokes.lid_marks(registered(cover, "w30")[0], movie)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ("packet", "run", "dive", "current", "screen", "lit", "cover"):
        cli.add_argument("--"+key, required=True, type=Path)
    args = cli.parse_args()
    photograph(args.packet)
    check(args.run, args.dive, args.current)
    returns(args.current, args.screen, args.lit, args.cover)
