"""Compare two decoded prints at the continuing stroke on 14069."""
import argparse
import hashlib
import json
from pathlib import Path

import cv2 as cv
import numpy as np

from continuity import stream


# Use the same colour and set tolerances as the rib screening in
# tests/joins.py. These boxes refer to the earlier performance.
SURFACES = {
    "lower-forehead": (414, 202, 456, 229),
    "lower-jaw": (419, 249, 464, 276),
    "rear-legs": (227, 256, 300, 299),
    "rear-feet": (221, 300, 327, 333),
    "planted-hands": (397, 300, 485, 332),
    "upper-forehead": (182, 84, 234, 111),
}


def decode(path, name, first, end, start, count):
    record = json.loads(path.with_name("render.json").read_text())
    unit = record["assignment"]
    with path.open("rb") as f:
        digest = hashlib.file_digest(f, "sha256").hexdigest()
    if (digest != record["candidate"] or record["rehearsal"]
            or unit["id"] != name or unit["slots"] != [first, end]):
        raise ValueError(f"Expected a complete {name} print")
    print(name, path.parent.parent.name, digest)
    command = ["ffmpeg", "-v", "error", "-nostdin", "-xerror", "-threads", "1",
               "-filter_threads", "1", "-filter_complex_threads", "1",
               "-protocol_whitelist", "file", "-i", str(path), "-map", "0:v:0", "-an",
               "-vf", f"trim=start_frame={start},scale=488:360:flags=area,format=bgra",
               "-fps_mode", "passthrough", "-frames:v", str(count), "-threads:v", "1",
               "-f", "rawvideo", "pipe:1"]
    samples = [(first + start + i,) for i in range(count)]
    return [frame for _, frame in stream(command, 360, samples, False)]


def interior(patch):
    b, g, r = cv.split(patch)
    bone = (r >= 176) & (g >= 147) & (b >= 117) & (r > b)
    core = cv.erode(np.uint8(bone), np.ones((3, 3), np.uint8)).astype(bool)
    if np.count_nonzero(core) < 16:
        raise ValueError("Too little light inside the sampled bone")
    return np.median(patch[core], axis=0)[::-1]


def rib_sections(picture):
    # The cage is clear at the join. Measure fractional widths at the
    # local half-light level, keeping the dark gaps out of the sum.
    grey = cv.cvtColor(picture, cv.COLOR_BGR2GRAY)
    width = grey.shape[1] // 488
    totals = []
    count = 0
    for y in (256, 259, 262, 265, 268, 271, 274):
        row = grey[width*(y-1):width*(y+2), width*323:width*404].mean(axis=0)
        low, high = np.percentile(row, [3, 96])
        level = (low + high) / 2
        x = (np.arange(len(row)) + .5) / width + 323
        profile = np.interp(np.arange(323, 404, .05), x, row)
        edges = np.flatnonzero(np.diff(np.r_[0, profile > level, 0])).reshape(-1, 2)
        if y == 265:
            count = len(edges)
        totals.append(.05 * np.sum(edges[:, 1] - edges[:, 0]))
    return float(np.mean(totals)), count


def support_lines(picture):
    # The far toes finish before the near foot begins. Follow the
    # lower light edge of each independently, including the two heels.
    grey = cv.cvtColor(picture, cv.COLOR_BGR2GRAY)
    levels = {}
    for region, left, right, top, bottom in (
        ("far heel", 234, 243, 299, 315),
        ("near heel", 251, 258, 313, 332),
        ("far toes", 280, 286, 299, 316),
        ("near toes", 302, 313, 314, 335),
        ("near fingers", 462, 475, 315, 334),
    ):
        profile = grey[top:bottom, left:right].mean(axis=1)
        y = np.arange(top, bottom, .05)
        bright = y[np.interp(y, np.arange(top, bottom) + .5, profile) > 143]
        if not len(bright):
            raise ValueError("No visible " + region)
        levels[region] = bright[-1]
    return levels


def near_toe_runs(picture):
    grey = cv.cvtColor(picture, cv.COLOR_BGR2GRAY)
    strip = grey[312:331, 298:308].mean(axis=1)
    level = (strip.min() + strip.max()) / 2
    return int(np.count_nonzero(np.diff(np.r_[0, strip > level, 0]) > 0))


def held_supports(frames):
    problems = []
    levels = [support_lines(im) for im in frames]
    for name in levels[0]:
        values = [row[name] for row in levels]
        print(name, "lower edge", np.round(values, 2))
        if np.ptp(values) > 1.0:
            problems.append(name)
    # No stick occludes the middle of the cage on these initial slots.
    # There are eight bright runs at its centre, including the two
    # branches of the split rib. Compare the total of the seven strips.
    widths = [rib_sections(f) for f in frames[:4]]
    print("Rib widths and middle runs", [(round(w, 2), n) for w, n in widths])
    if any(n != 8 for w, n in widths) or np.ptp([w for w, n in widths]) > 2.5:
        problems.append("rib widths")
    # A one-pixel return can disappear when the print is reduced even
    # though all three tips are separate at projection size.
    counts = [near_toe_runs(f) for f in frames[2:]]
    print("Near toe runs on entry", counts)
    if counts != [3] * 6:
        problems.append("near toe separation")
    return problems


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--outgoing", type=Path, required=True)
    parser.add_argument("--incoming", type=Path, required=True)
    args = parser.parse_args()
    cv.setNumThreads(1)
    cv.ocl.setUseOpenCL(False)
    frames = decode(args.outgoing, "w22", 13486, 14069, 581, 2)
    frames += decode(args.incoming, "w23", 14069, 14747, 0, 6)
    problems = []
    for label, (x, y, right, bottom) in SURFACES.items():
        tones = [interior(im[y:bottom, x:right]) for im in frames[:6]]
        span = np.ptp(tones, axis=0)
        print(label, "out", tones[1], "in", tones[2], "RGB range", span)
        if span.max() > 8:
            problems.append(label)
    for label, (x, y, right, bottom) in (("flower", (14, 179, 69, 232)), ("cap", (9, 94, 65, 154))):
        samples = [im[y:bottom, x:right] for im in frames]
        peak = max(cv.absdiff(samples[0], im).mean() for im in samples[1:])
        print(label, "peak absolute difference", round(peak, 3))
        if peak > 1.5 or cv.cvtColor(samples[0], cv.COLOR_BGR2GRAY).std() < 3:
            problems.append(label)
    problems.extend(held_supports(frames))
    if problems:
        raise SystemExit("Discontinuity on 14069 in " + ", ".join(problems))


if __name__ == "__main__":
    main()
