"""Compare local optical changes and protected edges on the two encoded prints."""
import argparse
from pathlib import Path
import os
import subprocess as sp

for key in ("VECLIB_MAXIMUM_THREADS", "OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ[key] = "1"
import cv2 as cv
import numpy as np

import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "engine"))
from media import CPU, LOCAL, sha
from units import outside, read, require, within

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
W, H = 2928, 2160


def picture(directory, frame):
    receipt = read(within(directory, "render.json"))
    first, end = receipt["assignment"]["slots"]
    require(first <= frame < end, "Observation in another window")
    path = within(directory, "picture.mp4")
    raw = sp.check_output(CPU + ["-ss", f"{(frame-first)/60:.9f}", *LOCAL, path,
                     "-map", "0:v:0", "-an", "-frames:v", "1", "-vf", "extractplanes=y",
                     "-pix_fmt", "gray", "-threads:v", "1", "-f", "rawvideo", "pipe:1"], timeout=45)
    require(len(raw) == W * H, "Incomplete native sample")
    return np.frombuffer(raw, dtype="u1").reshape(H, W)


def registered(directory, key):
    folder = within(directory, key)
    receipt = read(within(folder, "render.json"))
    require(receipt["assignment"]["id"] == key and receipt["rehearsal"] is False and
            sha(within(folder, "picture.mp4")) == receipt["candidate"], "Changed " + key)
    return receipt


def patch(frame, rect):
    l, t, r, b = [6 * n for n in rect]
    return frame[t:b, l:r]


def shift(pair, rect):
    before, after = pair
    x, y, r, b = rect
    region = patch(after, (x - 6, y - 2, r + 6, b + 2))
    template = patch(before, rect)
    require(template.std() > 8., "Landmark has gone flat")
    _, _, (dx, dy), _ = cv.minMaxLoc(cv.matchTemplate(region, template, cv.TM_SQDIFF))
    return dx / 6. - 6., dy / 6. - 2.


def displacement(pair, name, rect, expected):
    x, y = shift(pair, rect)
    print(name, "measured", round(x, 3), round(y, 3), "expected", expected)
    require(abs(x - expected) <= .5 and abs(y) <= .5, "Check the projection of " + name)


def unchanged(pair, name, rect):
    a, b = [patch(frame, rect) for frame in pair]
    difference = cv.absdiff(a, b)
    require(a.std() >= 4., "Missing structure on " + name)
    print(name, "mean difference", round(float(difference.mean()), 3))
    require(difference.mean() <= 1.5, "Lost contact or changed exposure on " + name)


def contrast(pair, name, rect):
    def energy(frame):
        area = patch(frame, rect).astype("f")
        gx = cv.Sobel(area, cv.CV_32F, 1, 0)
        gy = cv.Sobel(area, cv.CV_32F, 0, 1)
        return float(np.sqrt(np.mean(gx*gx + gy*gy))), float(np.ptp(area))
    (a, span), (b, lit) = map(energy, pair)
    print(name, "edge energy", round(a, 3), round(b, 3), "span", span, lit)
    require(.16 * a < b < .96 * a and lit > .52 * span, "Check the air around " + name)


def check(colour, prints):
    verified = set()

    def pair(number, n):
        key = f"w{number:02d}"
        if key not in verified:
            old, new = registered(colour, key), registered(prints, key)
            require(old["before"] == new["before"] and old["candidate"] == new["colour"],
                    "The comparison must use the actual preceding edition")
            verified.add(key)
        return tuple(picture(within(directory, key), n) for directory in (colour, prints))

    # Displacements are measured in camera units. The arc of the moon is
    # behind the clock, while the reflected edge of the oak is much nearer.
    for frame, travel in [(2898, 0.), (3002, 4.5), (3107, 0.)]:
        sample = pair(5, frame)
        displacement(sample, "oak", (9, 149, 57, 211), -.94 * travel)
        displacement(sample, "dial", (310, 75, 335, 108), -.41 * travel)
        displacement(sample, "moon", (243, 46, 269, 73), 0.)

    cats = pair(7, 4430)
    unchanged(cats, "left landing face", (96, 203, 145, 252))
    displacement(cats, "centre slab", (201, 190, 259, 223), 0.)
    contrast(cats, "distant stems", (51, 81, 81, 142))
    solo = pair(11, 6393)
    unchanged(solo, "inverted skull", (194, 217, 279, 258))
    contrast(solo, "far grove", (310, 6, 407, 118))
    hidden = pair(13, 7768)
    displacement(hidden, "holding cap", (211, 92, 257, 139), 0.)
    strokes = pair(22, 13772)
    unchanged(strokes, "near flower", (23, 191, 66, 229))
    contrast(strokes, "horizon behind the striker", (371, 28, 450, 98))
    singing = pair(28, 17948)
    unchanged(singing, "rail under the toes", (288, 298, 424, 351))
    contrast(singing, "morning hedge", (1, 181, 60, 254))
    unchanged(pair(30, 19668), "end lettering", (94, 22, 396, 337))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--colour", required=True, type=Path)
    cli.add_argument("--prints", required=True, type=Path)
    args = cli.parse_args()
    check(outside(args.colour), outside(args.prints))
