"""Measure the four washes on the decoded w05 print, in native pixels."""
import argparse
import os
from pathlib import Path
import subprocess

for key in ("OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "MKL_NUM_THREADS", "VECLIB_MAXIMUM_THREADS"):
    os.environ[key] = "1"
import numpy as np


# The inked corner, windows, vine and roof boundary stay outside these
# strips. The test includes two block boundaries and the final stop.
SLOTS = (9, 10, 11, 12, 22, 23, 24, 25, 142, 143, 144, 145, 698, 699, 700)
CROP = (310, 108, 438, 236)
# Camera box, slope of equal-tone line, maximum excursion over four
# delivery pixels, minimum overall channel span. Local values for w05.
STRIPS = {
    "west": ((312, 110, 326, 164), .013, 5.0, 27.),
    "east": ((375, 188, 381, 216), .013, 5.0, 12.),
    "nave": ((423, 193, 435, 233), .013, 4.6, 8.),
    "slate": ((391, 126, 422, 169), .057, 4.1, 8.),
}


def decode(movie):
    x, y, r, b = CROP
    width, height = (r-x)*6, (b-y)*6
    select = "+".join(f"eq(n\\,{i})" for i in SLOTS)
    command = ["ffmpeg", "-nostdin", "-xerror", "-v", "error", "-threads", "1",
               "-filter_threads", "1", "-filter_complex_threads", "1",
               "-protocol_whitelist", "file", "-i", movie, "-map", "0:v:0", "-an",
               "-vf", f"select={select},crop={width}:{height}:{6*x}:{6*y},format=bgr24",
               "-fps_mode", "passthrough", "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    size = height*width*3
    with subprocess.Popen(command, stdout=subprocess.PIPE) as reader:
        try:
            for n in SLOTS:
                data = reader.stdout.read(size)
                if len(data) != size:
                    raise ValueError(f"Missing native sample at {n}")
                yield n, np.frombuffer(data, np.uint8).reshape(height, width, 3)
            if reader.stdout.read(1) or reader.wait(timeout=10):
                raise ValueError("Unexpected sample count or failed decoder")
        finally:
            if reader.poll() is None:
                reader.terminate()


def readings(view, region, slope):
    x, y, r, b = region
    xx = np.arange(6*(x-CROP[0]), 6*(r-CROP[0]))
    yy = np.arange(6*(y-CROP[1]), 6*(b-CROP[1]))[:, None]
    strip = view[yy + np.rint((xx-xx.mean())*slope).astype(int), xx].astype(np.float32)
    mean = strip.mean(axis=1)
    excursion = abs(mean[4:] - mean[:-4]).max()
    span = np.ptp(mean, axis=0).max()
    grain = np.sqrt(np.mean(np.diff(strip, axis=1)**2))
    return np.array([excursion, span, grain])


def inspect(movie):
    values = {name: [] for name in STRIPS}
    for _, view in decode(movie):
        for name, (bounds, slope, _, _) in STRIPS.items():
            values[name].append(readings(view, bounds, slope))
    failed = set()
    for name, records in values.items():
        step, span, grain = np.array(records).T
        _, _, limit, minimum = STRIPS[name]
        if step.max() > limit or span.min() < minimum or grain.max() > 2.4:
            failed.add(name)
        print(f"{name}  max step {step.max():.2f} at {2898+SLOTS[step.argmax()]}  "
              f"min span {span.min():.2f}  max grain {grain.max():.2f}")
    return failed


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("previous", type=Path, help="Retained pass 0003")
    parser.add_argument("candidate", type=Path, help="New w05 picture")
    args = parser.parse_args()
    print("Earlier wash")
    earlier = inspect(args.previous)
    if not {"west", "east", "nave"} <= earlier:
        raise SystemExit("The earlier wall steps must still be detected")
    print("New wash")
    failures = inspect(args.candidate)
    if failures:
        raise SystemExit("Inspect " + ", ".join(sorted(failures)))
