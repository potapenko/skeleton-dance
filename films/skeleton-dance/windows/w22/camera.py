"""Read only the registered exposure packet. Never used by the projector."""

import csv
from hashlib import sha256
import json
from pathlib import Path
import subprocess
import zlib

import cv2 as cv
import numpy as np

cv.ocl.setUseOpenCL(False)
cv.setNumThreads(0)

SOURCE = "3800e7ff02f28aac8f9f093fd413ac76bca7350e7929cbd167e99d9188f3f00b"
PLANES = "8c388019ffa17b67e00fc87ca11ca0fa418260c4a35267e1dddc16e7f878f80f"
FIRST, STOP = 5389, 5622


def need(value, message):
    if not value:
        raise ValueError(message)


class Plates(dict):
    """Keep just the packet in memory, decompress a single exposure on demand."""
    def __getitem__(self, key):
        return np.frombuffer(zlib.decompress(super().__getitem__(key)),np.uint8).reshape(360,488)


def exposures(packet: Path):
    info = json.loads((packet / "packet.json").read_text())
    need(info["window"]["source"] == SOURCE and info["planes"] == PLANES,
         "Use the approved first-strikes packet")
    for name in ("timeline.csv", "original.mkv"):
        with (packet / name).open("rb") as stream:
            digest = sha256()
            for chunk in iter(lambda: stream.read(65536), b""):
                digest.update(chunk)
        need(digest.hexdigest() == info["files"][name], "Changed " + name)
    with (packet / "timeline.csv").open() as clock:
        rows = list(csv.DictReader(clock))
    need([int(row["source_drawing"]) for row in rows if row["ownership"] == "owned"] ==
         list(range(FIRST, STOP)), "Wrong exposure range")
    timing = {int(row["source_drawing"]): int(row["film_start"]) for row in rows}
    need(timing[FIRST] == 13486 and timing[STOP] == 14069, "Different film clock")
    images, sample = Plates(), sha256()
    command = ["ffmpeg", "-nostdin", "-v", "error", "-xerror", "-threads", "1",
               "-filter_threads", "1", "-filter_complex_threads", "1", "-i",
               packet / "original.mkv", "-map", "0:v:0", "-an", "-vf", "format=gray",
               "-fps_mode", "passthrough", "-threads", "1", "-f", "rawvideo", "pipe:1"]
    with subprocess.Popen(command, stdout=subprocess.PIPE) as reader:
        for d in timing:
            data = reader.stdout.read(488 * 360)
            need(len(data) == 488 * 360, "Short camera sample")
            sample.update(data)
            if FIRST <= d <= STOP:
                images[d] = zlib.compress(data,1)
        need(not reader.stdout.read(1) and not reader.wait(timeout=10), "Unexpected packet size")
    need(sample.hexdigest() == PLANES, "Mismatch against the original negative")
    return timing, images


def registration(image, guide, box, margin=7):
    """Measure the same drawing's transfer weave without translating a comparison."""
    x, y, r, t = box
    area = image[y-margin:t+margin, x-margin:r+margin]
    data = cv.matchTemplate(area, guide[y:t, x:r], cv.TM_CCOEFF_NORMED)
    _, score, _, (i, j) = cv.minMaxLoc(data)

    def vertex(values):
        if len(values) != 3:
            return 0.
        a, b, c = map(float, values)
        return max(-.5, min(.5, (c-a)/max(1.e-6, 2*(2*b-c-a))))

    offset = (i-margin+vertex(data[j, i-1:i+2]), j-margin+vertex(data[j-1:j+2, i]))
    return np.array(offset, np.float32), score


def runs(line):
    sides = np.diff(np.r_[0, line.astype(np.int8), 0])
    return np.stack((np.flatnonzero(sides == 1), np.flatnonzero(sides == -1)), 1)
