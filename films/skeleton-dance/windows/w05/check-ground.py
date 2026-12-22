"""Replay the fifth print and a candidate on the w05 contact sites."""
import argparse
import os
from pathlib import Path
import subprocess

for key in ("OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "VECLIB_MAXIMUM_THREADS", "MKL_NUM_THREADS"):
    os.environ[key] = "1"

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)

# Sample the same position on repeated passages of the reeds. The
# screen-right wing crosses the east side in the director's example.
# The upper stem covers the largest stone briefly on its way past.
CLEAR = (9, 10, 11, 49, 50, 51, 89, 90, 91, 129, 130, 131, 169, 170, 171,
         209, 210, 211, 489, 490, 491, 689, 690, 691)
CONTACTS = {
    # Lateral limits and level of the planted face in camera space.
    "west": (81, 91, 254),
    "centre": (125, 135, 255),
    "largest": (170, 183, 255),
    "chip": (215, 230, 282),
    "by-nave": (437, 446, 279),
    "east": (464, 473, 276),
}


def buried_ink(y, site):
    # Look across the edge, not along it. A line of ink is darker than
    # both the stone above and the turf below. A change between materials
    # can be much larger but has only one dark side. Search independently
    # in each column to allow the actual slope and local soil profile.
    left, right, height = site
    strip = y[height-5:height+6, left:right].astype(np.int16)
    depth = np.minimum(strip[:-4], strip[4:]) - strip[2:-2]
    return float(np.median(np.maximum(0, depth.max(axis=0))))


def moving_reed(patch, clear):
    # In the early swing a long stem leans into the right side of this
    # patch. Determine its actual footprint from the fixed fifth print.
    # The candidate cannot hide a bad area by darkening it.
    diff = cv.absdiff(patch, clear).max(axis=2)
    reed = np.zeros(diff.shape, dtype=np.uint8)
    reed[:, 21:] = (diff[:, 21:] > 7).astype(np.uint8)
    return cv.dilate(reed, np.ones((3, 3), np.uint8)).astype(bool)


def drift_in_view(patch, previous, covered):
    if covered.mean() > .32:
        raise ValueError("Recheck the stone and reed overlap")
    return float(cv.absdiff(patch, previous)[~covered].mean())


def inspect(path, reference=None):
    command = ["ffmpeg", "-v", "error", "-nostdin", "-xerror", "-threads", "1",
               "-filter_threads", "1", "-filter_complex_threads", "1",
               "-protocol_whitelist", "file", "-i", path, "-an", "-map", "0:v:0",
               "-vf", "scale=488:360:flags=area,format=bgr24", "-fps_mode", "passthrough",
               "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    checks = {key: [] for key in CONTACTS}
    rail, contrast, drift = [], [], []
    previous = None
    last_reed = None
    coverage = {}
    with subprocess.Popen(command, stdout=subprocess.PIPE) as process:
        try:
            for n in range(701):
                row = process.stdout.read(488*360*3)
                if len(row) != 488*360*3:
                    raise ValueError(f"Short picture at {2898+n}")
                view = np.frombuffer(row, np.uint8).reshape(360, 488, 3)
                y = cv.cvtColor(view, cv.COLOR_BGR2GRAY)
                for key, site in CONTACTS.items():
                    if n in CLEAR or (key in {"west", "chip"} and 433 <= n <= 435):
                        checks[key].append((buried_ink(y, site), 2898+n))
                if n in CLEAR or n == 435:
                    # Keep a split rail visible through the mist. Both the
                    # photographic reference and the old camera show three
                    # courses in this area, with dark spaces in between.
                    board = y[194:218, 64:90].astype(np.float32)
                    rail.append((float(abs(np.diff(board, axis=0)).max()), 2898+n))
                    contrast.append((float(np.percentile(board, 95)-np.percentile(board, 5)), 2898+n))
                if n < 218 or n >= 698:
                    patch = view[193:253, 60:94]
                    if n in (0, 698):
                        clear = patch.copy()
                        previous = None
                    reed = moving_reed(patch, clear) if reference is None else reference[n]
                    coverage[n] = reed
                    if previous is not None:
                        drift.append((drift_in_view(patch, previous, last_reed | reed), 2898+n))
                    previous, last_reed = patch.copy(), reed
            if process.stdout.read(1) or process.wait(timeout=10):
                raise ValueError("Incomplete or extra pictures")
        finally:
            if process.poll() is None:
                process.terminate()
    metrics = {k: max(records) for k, records in checks.items()}
    metrics.update({"steepest-rail": max(rail), "rail-contrast": min(contrast), "motion": max(drift)})
    for k, (value, frame) in metrics.items():
        print(f"{k}   {value:.3f} at {frame}")
    limits = {"west": 23, "centre": 21, "largest": 23, "chip": 23,
              "by-nave": 24, "east": 25, "steepest-rail": 93, "motion": 1.2}
    failed = {k for k, limit in limits.items() if metrics[k][0] > limit}
    if metrics["rail-contrast"][0] < 48:
        failed.add("rail-contrast")
    return failed, coverage


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("earlier", type=Path, help="Preserved pass 0005")
    parser.add_argument("candidate", type=Path)
    args = parser.parse_args()
    print("Earlier contact")
    before, coverage = inspect(args.earlier)
    if not {"largest", "chip", "steepest-rail"} <= before:
        raise SystemExit("The old inked bases and hard rail must still be detected")
    print("New contact")
    missed, _ = inspect(args.candidate, coverage)
    if missed:
        raise SystemExit("Revisit " + ", ".join(sorted(missed)))
