"""Read the w28 reference only on the measuring desk. No media in the projector."""
import csv
import hashlib
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)

FIRST, CUT, END = 6925, 7117, 7237
START, STOP = 17330, 18111
EDITION = "3800e7ff02f28aac8f9f093fd413ac76bca7350e7929cbd167e99d9188f3f00b"
NEGATIVE = "853385f8c231348e4c3b8babbd74d7fcb1c64b4565e1e9fe9081e623b62f2236"
FFMPEG = ["ffmpeg", "-nostdin", "-loglevel", "error", "-xerror", "-n",
          "-threads", "1", "-filter_threads", "1", "-filter_complex_threads", "1"]


def digest(file):
    with file.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


class ExposureSheet:
    """The measured slot interval of every drawing, including handles."""

    def __init__(self, folder):
        folder = Path(folder)
        packet = json.loads((folder / "packet.json").read_text())
        if packet["window"]["source"] != EDITION or packet["planes"] != NEGATIVE:
            raise ValueError("Wrong w28 reference")
        for name in ("original.mkv", "timeline.csv"):
            if digest(folder / name) != packet["files"][name]:
                raise ValueError(f"Changed {name}")
        with (folder / "timeline.csv").open() as stream:
            rows = list(csv.DictReader(stream))
        if len(rows) != END - FIRST + 24:
            raise ValueError("Missing context")
        self.at = {}
        self.drawing = {}
        self.movie = folder / "original.mkv"
        for i, row in enumerate(rows):
            n = FIRST - 12 + i
            a, b = int(row["film_start"]), int(row["film_stop"])
            if (int(row["source_drawing"]) != n or int(row["clip_drawing"]) != i
                    or (int(row["source_ms"]) * 60 + 500) // 1000 != a
                    or b - a not in (2, 3) or (i and int(rows[i-1]["film_stop"]) != a)
                    or (FIRST <= n < END) != (row["ownership"] == "owned")):
                raise ValueError(f"Inconsistent exposure {n}")
            self.at[n] = a
            for slot in range(a, b):
                self.drawing[slot] = n
        if (self.at[FIRST], self.at[CUT], self.at[END]) != (START, 17810, STOP):
            raise ValueError("Wrong w28 boundaries")

    def __enter__(self):
        self.temp = TemporaryDirectory(prefix="w28-camera-")
        try:
            raw = Path(self.temp.name) / "reference.y"
            subprocess.run([*FFMPEG, "-i", self.movie, "-an", "-vf", "format=gray",
                            "-fps_mode", "passthrough", "-threads:v", "1", "-f", "rawvideo",
                            raw], check=True, timeout=40)
            if digest(raw) != NEGATIVE:
                raise ValueError("Wrong decoded exposure planes")
            self.planes = raw.open("rb")
        except BaseException:
            self.temp.cleanup()
            raise
        return self

    def __getitem__(self, n):
        if n not in self.at:
            raise IndexError(f"Outside w28 plus handles at drawing {n}")
        size = 360*488
        self.planes.seek((n-FIRST+12)*size)
        return np.frombuffer(self.planes.read(size), dtype="u1").reshape(360,488)

    def __exit__(self, *args):
        self.planes.close()
        self.temp.cleanup()
