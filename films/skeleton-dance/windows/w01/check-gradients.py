"""Local checks for posterization in the opening card and flash fields.

Measure the decoded native print. Average across a blank part of the
background so a long line or arc registers strongly and individual
quantisation errors cancel. Leave the printed letters and bolts out.
"""
import sys

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)


def abruptness(strip, window=17):
    # Average along the contour. Suppress one camera sample of encoder
    # noise (a longer filter on the very narrow inset), then measure the largest change
    # across four delivery pixels. A simple linear ramp changes very little.
    profile = strip.mean(axis=1).astype(np.float32)
    local = cv.GaussianBlur(profile, (1, window), 0, borderType=cv.BORDER_REFLECT)
    return float(np.max(np.abs(local[4:] - local[:-4])))


def gradients(image, frame):
    if frame <= 777:
        # Gap between the quote and rule. The left inset is also empty
        # up to the artist line and avoids the end bars of the staff.
        yield "title gap", image[184*6:209*6, 80*6:406*6]
        yield "left inset", image[20*6:235*6, 54*6:70*6]
    else:
        yield "sky", image[24*6:341*6, 62*6:232*6]
        if frame >= 1104:
            # Cross the soft return at the tangent of its right-hand arc.
            yield "rim", image[142*6:181*6, 340*6:483*6].transpose(1, 0, 2)


def check(movie):
    video = cv.VideoCapture(movie, cv.CAP_FFMPEG, [
        cv.CAP_PROP_N_THREADS, 1, cv.CAP_PROP_HW_ACCELERATION, cv.VIDEO_ACCELERATION_NONE])
    maxima = {}
    failures = []
    try:
        if not video.isOpened() or int(video.get(cv.CAP_PROP_FRAME_COUNT)) != 1124:
            raise ValueError("Expected a complete w01 print")
        for n in [18, 30, 460, 748, 751, 763, 776, *range(1044, 1124)]:
            if int(video.get(cv.CAP_PROP_POS_FRAMES)) != n:
                if not video.set(cv.CAP_PROP_POS_FRAMES, n):
                    raise RuntimeError(f"Cannot seek to frame {n}")
            ok, image = video.read()
            if not ok or image.shape != (2160, 2928, 3):
                raise ValueError(f"Missing native frame {n}")
            # Ignore the top-right leader, outside the sky sample.
            # Wider discharges intersect it. Check those with check-ink.py.
            if 1054 <= n < 1059 or 1081 <= n < 1086 or 1101 <= n < 1104 or n in (1089, 1090, 1094, 1095):
                continue
            for name, strip in gradients(image, n):
                score = abruptness(strip, 47 if name == 'left inset' else 17)
                maxima[name] = max(maxima.get(name, (0, 0)), (score, n))
                # No long, near-unit jump across four consecutive rows.
                if score > .60:
                    failures.append(n)
                if name == "sky":
                    luma = cv.cvtColor(strip, cv.COLOR_BGR2GRAY)
                    grain = np.median(luma.std(axis=1))
                    if grain > 1.0:
                        raise ValueError(f"Coarse grain at {n}")
    finally:
        video.release()
    for name, (score, n) in maxima.items():
        print(f"{name} peak {score:.3f} at {n}")
    if failures:
        raise SystemExit(f"Visible contour steps at {sorted(set(failures))}")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("check-gradients.py PICTURE")
    check(sys.argv[1])
