"""Check the dark interior of the owl on the native decoded w02 print."""
import sys

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)

# Local start, exclusive stop, slope magnitude and clear vertical interval
# on x=244. The hollow above the bill narrows as the camera pulls back.
# Keep each strip below the illuminated rim and above the upper lids.
BROW = (
    (177, 181, .233, 53, 78), (181, 182, .224, 63, 88),
    (182, 186, .218, 73, 98), (186, 187, .215, 78, 103),
    (187, 191, .214, 84, 109), (191, 192, .216, 95, 120),
    (192, 196, .219, 102, 132), (196, 197, .219, 104, 133),
    (197, 201, .219, 106, 133), (201, 202, .218, 110, 136),
    (202, 206, .216, 114, 140), (206, 207, .212, 117, 141),
    (207, 211, .207, 119, 142), (211, 212, .200, 123, 144),
    (212, 216, .194, 128, 145),
)


def strips(n):
    for first, stop, slope, top, bottom in BROW:
        if first <= n < stop:
            yield "forehead", slope, (235, top, 251, bottom)
            if first >= 192:
                yield "breast", slope, (148, 283, 338, 322)
                if first < 212:
                    yield "left shoulder", slope, (106, 208, 144, 307)
            return
    if 216 <= n < 236:
        yield "receding breast", .193, (196, 248, 290, 288)
    if 352 <= n < 373:
        yield "full breath", .277, (208, 196, 279, 234)


def profile(image, slope, box):
    x0, y0, x1, y1 = box
    # Each row follows the light. A horizontal strip would smooth out a
    # diagonal step before the measurement. Keep the camera registration.
    x, y = np.meshgrid(np.arange(6*x0, 6*x1, dtype=np.float32),
                       np.arange(6*y0, 6*y1, dtype=np.float32))
    y -= slope * (x - 244*6)
    band = cv.remap(image, x, y, cv.INTER_LINEAR)
    row = band.mean(axis=1).astype(np.float32)
    smooth = cv.GaussianBlur(row, (1, 17), 0, borderType=cv.BORDER_REFLECT)
    jump = np.abs(smooth[4:] - smooth[:-4]).max()
    grain = np.median(cv.cvtColor(band, cv.COLOR_BGR2GRAY).std(axis=1))
    fall = np.mean(row[:12] - row[-12:])
    return float(jump), float(grain), float(fall)


def check(movie):
    video = cv.VideoCapture(movie, cv.CAP_FFMPEG, [
        cv.CAP_PROP_N_THREADS, 1, cv.CAP_PROP_HW_ACCELERATION, cv.VIDEO_ACCELERATION_NONE])
    peaks = {}
    failures = []
    try:
        if not video.isOpened() or video.get(cv.CAP_PROP_FRAME_COUNT) != 480 or video.get(cv.CAP_PROP_FPS) != 60:
            raise ValueError("Expected the complete w02 print on its 60 Hz clock")
        for first, stop in ((177, 236), (352, 373)):
            if not video.set(cv.CAP_PROP_POS_FRAMES, first):
                raise ValueError(f"Cannot seek to local frame {first}")
            for n in range(first, stop):
                ok, image = video.read()
                if not ok or image.shape != (2160, 2928, 3):
                    raise ValueError(f"Missing native frame {1124+n}")
                for name, slope, box in strips(n):
                    jump, grain, fall = profile(image, slope, box)
                    peaks.setdefault(name, []).append((jump, n+1124, grain, fall))
                    # Bound the largest four-pixel step and the grain along
                    # each contour. A flat or reversed wash also fails.
                    if jump > .65 or grain > 1.0 or fall < .35:
                        failures.append((name, n+1124, round(jump, 3), round(grain, 3), round(fall, 3)))
                del image
    finally:
        video.release()
    for name, values in peaks.items():
        jump, frame, _, _ = max(values)
        print(f"{name} | {len(values)} samples | peak {jump:.3f} at {frame}"
              f" | grain {max(r[2] for r in values):.3f} | minimum fall {min(r[3] for r in values):.3f}")
    if failures:
        raise SystemExit(f"{len(failures)} failed profiles (part, frame, step, grain, fall) {failures[:5]}")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("check-plumage.py PICTURE")
    check(sys.argv[1])
