"""Check the shallow feather wash on the decoded w04 movie.

Run under the single CPU guard with the project's Python. One input is
one silent window on its own clock. All coordinates below are camera
units and the four-pixel step is measured on the 2160-line delivery.
"""
import os
import subprocess
import sys
from pathlib import Path

for key in ("OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "VECLIB_MAXIMUM_THREADS"):
    os.environ[key] = "1"
import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
ORIGIN = 2165
LEFT, TOP, WIDTH, HEIGHT = 190, 140, 102, 160
ZOOM = 6
LUMA = np.array([.0722, .7152, .2126], np.float32)


def strip(x, y, direction, width, length):
    """Coordinate along the ramp, then along a line of equal tone."""
    a, b = direction
    dx, dy = a / np.hypot(a, b), b / np.hypot(a, b)
    i = np.arange(-length * 3., length * 3.)[:, None]
    j = np.arange(-width * 3., width * 3.)[None, :]
    u = (x - LEFT) * ZOOM + dx * i + dy * j
    v = (y - TOP) * ZOOM + dy * i - dx * j
    return u.astype(np.float32), v.astype(np.float32)


# Centre of the breast remains inside the contour in all projections.
# Test the smaller brow triangle on the front hold, clear of both lids.
# The eye and point have a much steeper intended wash than the feathers.
rest = set(range(87, 103)) | set(range(568, 583))
front = set(range(252, 311))
ink = (29., 131.)
# Expected luma change, maximum four-pixel luma and channel steps, grain.
patches = {
    "breast": (None, strip(249, 233, ink, 21, 46), (-7.1, -4.5, .80, 1.60, .90)),
    "cheek": (rest, strip(259, 185, ink, 14, 22), (-7., -3., 1.12, 2.25, 1.0)),
    "forehead": (front, strip(246, 168.95, ink, 5, 3.3), (-4.5, -.60, 2.1, 3.5, 1.35)),
    "lid": (front, strip(262.7, 182., (12, 29.6), 1.6, 7), (-18., -10., 4.8, 7., 1.5)),
    "bill": (front, strip(246.4, 195., (0, 1), 1.8, 5.2), (-25., -16., 5.5, 7., 1.5)),
}


def measure(frame, coords):
    sample = cv.remap(frame, *coords, cv.INTER_LINEAR).astype(np.float32)
    y = sample @ LUMA
    profile = y.mean(axis=1)
    rgb = sample.mean(axis=1)
    return (float(profile[-1] - profile[0]),
            float(np.abs(profile[4:] - profile[:-4]).max()),
            float(np.abs(rgb[4:] - rgb[:-4]).max()),
            float(np.percentile(y.std(axis=1), 95)))


def check(movie):
    if not movie.is_file():
        raise ValueError("Supply an encoded w04 window")
    width, height = WIDTH * ZOOM, HEIGHT * ZOOM
    # Convert the full picture before cropping. Cropping YUV first can
    # shift the decoded edge samples and change the rounding of the wash.
    crop = f"format=bgra,crop={width}:{height}:{LEFT*ZOOM}:{TOP*ZOOM}"
    command = ["ffmpeg", "-nostdin", "-xerror", "-v", "error", "-threads", "1",
               "-filter_threads", "1", "-filter_complex_threads", "1",
               "-protocol_whitelist", "file", "-i", str(movie.resolve()), "-an",
               "-map", "0:v:0", "-vf", crop, "-fps_mode", "passthrough",
               "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    rows = {name: [] for name in patches}
    errors = []
    motion = []
    hold = rest | front | set(range(728, 733))
    previous = None
    size = width * height * 4
    with subprocess.Popen(command, stdout=subprocess.PIPE) as proc:
        try:
            for n in range(733):
                data = proc.stdout.read(size)
                if len(data) != size:
                    raise ValueError(f"Short picture at {ORIGIN+n}")
                frame = np.frombuffer(data, np.uint8).reshape(height, width, 4)[:, :, :3]
                for key, (slots, coordinates, limits) in patches.items():
                    if slots is not None and n not in slots:
                        continue
                    metrics = measure(frame, coordinates)
                    rows[key].append((n, metrics))
                    low, high, step, channel, grain = limits
                    delta, dy, dc, sigma = metrics
                    if not (low <= delta <= high and dy <= step and dc <= channel and sigma <= grain):
                        errors.append((ORIGIN+n, key, metrics))
                if n in hold:
                    # The stationary part of the actor excludes the free twig.
                    area = frame[6*4:6*125, 6*32:6*90]
                    if previous is not None:
                        drift = float(cv.absdiff(area, previous).mean())
                        motion.append((drift, ORIGIN+n))
                        if drift > .45:
                            errors.append((ORIGIN+n, "hold", (drift,)))
                    previous = area.copy()
                else:
                    previous = None
            if proc.stdout.read(1) or proc.wait(timeout=8):
                raise ValueError("Unexpected length or decode error")
        finally:
            if proc.poll() is None:
                proc.terminate()
                proc.wait(timeout=5)

    for key, samples in rows.items():
        n, values = max(samples, key=lambda item: item[1][1])
        data = np.array([metrics for _, metrics in samples])
        print(f"{key} · {len(samples)} frames · strongest step at {ORIGIN+n} "
              f"· Y change {data[:,0].min():.2f} to {data[:,0].max():.2f} "
              f"· Y4 {values[1]:.3f} · RGB4 {data[:,2].max():.3f} · grain {data[:,3].max():.3f}")
    drift, at = max(motion)
    print(f"Maximum mean change during holds {drift:.3f} at {at}")
    if errors:
        print(f"{len(errors)} failed measurements, first failures", errors[:3], file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Run check-feather-light.py with one path to picture.mp4")
    raise SystemExit(check(Path(sys.argv[1])))
