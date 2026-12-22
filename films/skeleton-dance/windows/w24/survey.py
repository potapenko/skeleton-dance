"""Read the private negative for the laugh. No image is used by the projector."""
import csv
import hashlib
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryFile
import zlib

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)

FIRST, STOP = 5893, 6277
START, END = 14747, 15708
SOURCE = "3800e7ff02f28aac8f9f093fd413ac76bca7350e7929cbd167e99d9188f3f00b"
PLANES = "a4ee4fec93fc11db27f9c7c6aff368d967bc49e8a69c1400dad61b3ad28ac201"

# Reading order of the photographed poses. The two approaches differ on
# the way in and on the close holds. I precedes J only on the first jump
# of each scattering sequence. The brief excursion through N--R is unique.
SCORE = (
    "aabccbaabccdaefghijklmnopqrstuvwxyzABBCDDCBBCDDC"
    "BBCDDCBBCDDCBAzyxwvutsrqponmlkjihgfEcdaabccbaadc"
    "cdaabccbaabccdaEfghijklmnopqrstuvwxyzABCDCBBCDDC"
    "BBCDDCBCDDDCBAzyxwvutsrqponmlkjihgfEaabccbaabccd"
    "aaFFGGHHGGFFaaFFGGHHGGFFaaFFGGHHGGFFaaFFGGHHIJJK"
    "LLMJJKLLMJJKLLMJJKLLMJJKLLMJJKLLMJJKLLMJJKLLMJJK"
    "LLMJJKLLMJJKLLMJJKLNOPPQHHQPPQHRRHHHHHHHHHHHIJJK"
    "LLMJJKLLMJJKLLMJJKLLMJJKLLMJJKLLMJJKLLMJJKLLMJJK"
)
KEYS = tuple(dict.fromkeys(SCORE))
POSE = [FIRST + SCORE.index(c) for c in SCORE]
FFMPEG = ["ffmpeg", "-nostdin", "-xerror", "-v", "error", "-threads", "1",
          "-filter_threads", "1", "-filter_complex_threads", "1",
          "-protocol_whitelist", "file"]


def require(test, reason):
    if not test:
        raise ValueError(reason)


def sha256(path):
    with Path(path).open("rb") as source:
        return hashlib.file_digest(source, "sha256").hexdigest()


class Negative:
    """One local decode. Keep the 384 exposures compressed between readings."""
    def __init__(self):
        self.spool = TemporaryFile(prefix="w24-exposures-")
        self.positions = [0]

    def append(self, plane):
        self.spool.write(zlib.compress(plane, level=1))
        self.positions.append(self.spool.tell())

    def __getitem__(self, index):
        a, b = self.positions[index:index+2]
        self.spool.seek(a)
        data = zlib.decompress(self.spool.read(b-a))
        return np.frombuffer(data, np.uint8).reshape(360, 488)

    def close(self):
        self.spool.close()


def negative(packet):
    brief = json.loads((packet / "packet.json").read_text())
    require(brief["window"]["source"] == SOURCE and brief["planes"] == PLANES,
            "Select the supplied film edition")
    require(sha256(packet / "original.mkv") == brief["files"]["original.mkv"]
            and sha256(packet / "timeline.csv") == brief["files"]["timeline.csv"],
            "Changed packet")
    with (packet / "timeline.csv").open() as f:
        rows = list(csv.DictReader(f))
    owned = [r for r in rows if r["ownership"] == "owned"]
    require([int(r["source_drawing"]) for r in rows] == list(range(5881, 6289))
            and [int(r["source_drawing"]) for r in owned] == list(range(FIRST, STOP))
            and [i for r in owned for i in range(int(r["film_start"]), int(r["film_stop"]))]
            == list(range(START, END)) and len(POSE) == STOP-FIRST, "Wrong exposure clock")
    command = FFMPEG + ["-i", packet / "original.mkv", "-map", "0:v:0", "-an",
                        "-vf", "format=gray", "-fps_mode", "passthrough",
                        "-threads:v", "1", "-f", "rawvideo", "-"]
    pictures = Negative()
    digest = hashlib.sha256()
    with subprocess.Popen(command, stdout=subprocess.PIPE) as process:
        for i in range(len(rows)):
            data = process.stdout.read(488*360)
            require(len(data) == 488*360, "Short negative")
            digest.update(data)
            if 12 <= i < len(rows)-12:
                pictures.append(data)
        require(not process.stdout.read(1) and process.wait(timeout=5) == 0,
                "Incorrect length of negative")
    require(digest.hexdigest() == PLANES, "Different camera samples")
    return pictures, owned


def placement(image, key, n):
    # Compare recurring linework, keeping the background away from the fit.
    # Estimate the slight weave as a translation only. Never reframe the
    # comparison or feed the actor's offset into the set.
    near = 5916 <= n <= 5966 or 6013 <= n <= 6062
    l, t, r, b = (66, 6, 422, 353) if near else (145, 57, 336, 353)
    corr = cv.matchTemplate(image[t-6:b+6, l-6:r+6], key[t:b, l:r], cv.TM_CCOEFF_NORMED)
    _, _, _, (u, v) = cv.minMaxLoc(corr)
    j = POSE[n-FIRST]
    l, t, r, b = (42, 10, 427, 352) if 5911 <= j <= 5932 else (151, 60, 323, 354)
    matrix = np.float32([[1, 0, u-6+l], [0, 1, v-6+t]])
    coeff, matrix = cv.findTransformECC(
        key[t:b, l:r].astype(np.float32) / 255., image.astype(np.float32) / 255.,
        matrix, cv.MOTION_TRANSLATION, (cv.TERM_CRITERIA_COUNT | cv.TERM_CRITERIA_EPS,
                                       20, 1e-5), None, 3)
    x, y = round(float(matrix[0, 2]-l), 2), round(float(matrix[1, 2]-t), 2)
    require(coeff > .93 and max(abs(x), abs(y)) < 3,
            f"Different pose or registration at drawing {n}")
    return x, y, round(coeff, 4)


def exposures(images, rows):
    samples = []
    for i, key in enumerate(POSE):
        dx, dy, confidence = placement(images[i], images[key-FIRST], FIRST+i)
        samples.append(dict(drawing=FIRST+i, key=key, x=dx, y=dy, similarity=confidence,
                            first=int(rows[i]["film_start"]), end=int(rows[i]["film_stop"])))
    return samples


def study(images, samples, key):
    # Use adjacent returns of the same pose to read ink through film dust.
    # The separate placement record restores each exposure at projection.
    registered = []
    for i, row in enumerate(samples):
        if row["key"] == key:
            move = np.float32([[1, 0, -row["x"]], [0, 1, -row["y"]]])
            registered.append(cv.warpAffine(images[i], move, (488, 360),
                              flags=cv.INTER_CUBIC, borderMode=cv.BORDER_REPLICATE))
    return np.rint(np.median(np.stack(registered), axis=0, overwrite_input=True)).astype(np.uint8)


def loose_hands(images, samples, studies):
    # The prolonged release has a little vertical play at the bottom of
    # the cel. Test both ranks plus the wrist in each original exposure.
    # A single global offset misses almost a pixel on the last left hand.
    # Use just the evidence from the negative, before projecting any take.
    for i, row in enumerate(samples):
        row["hands"] = [[0., 0.], [0., 0.]]
        if row["key"] != 6130:
            continue
        image = images[i]
        for side, (l, t, r, b) in enumerate(((169,287,202,341), (271,287,307,341))):
            seed = np.float32([[1, 0, l+row["x"]], [0, 1, t+row["y"]]])
            fit, transform = cv.findTransformECC(
                studies[6130][t:b, l:r], image, seed, cv.MOTION_TRANSLATION,
                (cv.TERM_CRITERIA_COUNT | cv.TERM_CRITERIA_EPS, 40, 1.e-5), None, 3)
            shift = [float(transform[0,2])-l-row["x"], float(transform[1,2])-t-row["y"]]
            require(fit > .95 and max(map(abs, shift)) < 1.,
                    "Recheck the release of each hand")
            row["hands"][side] = [round(x, 3) for x in shift]


def field(image):
    # Counter the optical spread of a narrow stroke only for finding its
    # two edges. The quantised levels and samples never enter the artwork.
    v = image.astype(np.float32)
    v += .86 * (v - cv.GaussianBlur(v, (7, 7), .98))
    return cv.resize(v, (1952, 1440), interpolation=cv.INTER_CUBIC)
