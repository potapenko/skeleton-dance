"""Check w03 plumage on a native print under the shared CPU reservation.

Run this on the preceding and revised silent pictures. The delivery crop
is in 2928 by 2160 pixels. Strip coordinates below use the 488 by 360 camera.
"""
from pathlib import Path
import subprocess
import sys

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
LUMA = np.array([.0722, .7152, .2126], np.float32)  # BGR, Rec. 709


def slope(frame):
    # Each of the first three gusts changes the ends of the light axis.
    # The last one continues through the exit. Follow the drawing clock.
    for first, high, last, rest in ((1694, 1697, 1772, 1774),
                                    (1854, 1857, 1937, 1939),
                                    (1995, 1997, 2067, 2070),
                                    (2095, 2097, 2165, 2168)):
        if first <= frame < rest:
            q = min((frame-first)/(high-first), (rest-frame)/(rest-last), 1.)
            u = q*q*(3-2*q)
            return (19.76+9.24*u)/(121.4+9.6*u)
    return 19.76/121.4


def strips(frame):
    # The first slot is the exact w02 release. Test the new wash from
    # the first moving slot and keep the common key in the C++ join test.
    if frame == 1604:
        return
    # Two low groups cross the breast. A membrane against the feathers
    # is a different material, measured separately by the flight controls.
    if not (1712 <= frame < 1732 or 1872 <= frame < 1892):
        yield "breast", (229, 213, 267, 254)
    if frame in (1605, 1606):
        yield "turn", (227, 172, 235, 184)
    # The triangular exposed forehead lies between the crown rim and the
    # sloping eyelids. Avoid both crossings and the hand over the crown.
    if 1617 <= frame < 2115 and not (1709 <= frame < 1730 or 1869 <= frame < 1890):
        yield "forehead", (243, 167, 249, 171)
    if 2142 <= frame < 2164:
        yield "profile", (263, 165, 271, 172)


def measure(image, tilt, box):
    left, top, right, bottom = box
    x, y = np.meshgrid(np.arange(6*left, 6*right, dtype=np.float32),
                       np.arange(6*top, 6*bottom, dtype=np.float32))
    y -= tilt*(x-3*(left+right))
    strip = cv.remap(image, x-1080, y-756, cv.INTER_LINEAR)
    # Average parallel to the bands before checking across them. A flat
    # patch would pass the step test alone. Retain the signed fall too.
    bgr = strip.mean(axis=1, dtype=np.float32)
    ramp = np.column_stack((bgr, bgr @ LUMA))
    smoothed = cv.GaussianBlur(ramp, (1, 17), 0, borderType=cv.BORDER_REFLECT)
    steps = np.abs(smoothed[4:]-smoothed[:-4]).max(axis=0)
    grain = np.median((strip @ LUMA).std(axis=1))
    fall = np.mean(smoothed[:3, 3]-smoothed[-3:, 3])
    return float(steps[:3].max()), float(steps[3]), float(grain), float(fall)


def decode(path):
    command = ["ffmpeg", "-nostdin", "-v", "error", "-xerror", "-threads", "1",
               "-filter_threads", "1", "-filter_complex_threads", "1",
               "-protocol_whitelist", "file", "-i", str(Path(path).resolve()),
               "-map", "0:v:0", "-an", "-vf", "crop=864:996:1080:756,format=bgr24",
               "-fps_mode", "passthrough", "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    size = 864*996*3
    with subprocess.Popen(command, stdout=subprocess.PIPE) as process:
        for n in range(1604, 2165):
            data = process.stdout.read(size)
            if len(data) != size:
                raise ValueError(f"Missing w03 picture at {n}")
            yield n, np.frombuffer(data, np.uint8).reshape(996, 864, 3)
        if process.stdout.read(1) or process.wait():
            raise ValueError("Expected the complete 561-frame w03 print")


def observations(frames):
    results = {}
    for n, image in frames:
        for name, box in strips(n):
            results.setdefault(name, []).append((n, *measure(image, slope(n), box)))
    return results


def check(results):
    # The central brow spans just six camera pixels, next to the top
    # light. Its natural slope is steeper than the broad breast. Bound
    # isolated jumps as well as the typical step on each repeated field.
    # Entries give peak channel, median peak channel, luma step and fall.
    limits = {
        "breast": (.65, .50, .50, 3.2, 6.5),
        "forehead": (1.45, .85, 1.05, .35, 3.0),
        "turn": (1.35, 1.0, 1.0, 1.3, 5.5),
        "profile": (1.25, .90, 1.0, .5, 2.5),
    }
    failures = []
    for name, (peak, typical, luma, lo, hi) in limits.items():
        values = results[name]
        frame, worst, *_ = max(values, key=lambda row: row[1])
        median = np.median([row[1] for row in values])
        if median > typical:
            failures.append(f"{name} median step {median:.3f}")
        errors = [n for n, step, y, grain, fall in values
                  if step > peak or y > luma or grain > 1. or not lo <= fall <= hi]
        if errors:
            failures.append(f"{name} {len(errors)} outside limits, starting at {errors[0]}")
        _, _, light, grain, fall = zip(*values)
        print(f"{name} | {len(values)} strips | worst channel {worst:.3f} at {frame}"
              f" | median {median:.3f} | luma {max(light):.3f} | grain {max(grain):.3f}"
              f" | fall {min(fall):.3f} to {max(fall):.3f}")
    if failures:
        raise ValueError(", ".join(failures))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("check-light.py PICTURE")
    try:
        check(observations(decode(sys.argv[1])))
    except ValueError as error:
        raise SystemExit(str(error))
