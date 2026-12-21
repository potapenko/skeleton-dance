"""Regress the one-slot loss of support during the three crossed steps."""
import argparse
from pathlib import Path
import subprocess
import tempfile

import cv2 as cv
import numpy as np

cv.ocl.setUseOpenCL(False)
cv.setNumThreads(1)
CENTRES = (7321, 7401, 7481)
SLOTS = [k + j for k in CENTRES for j in (-1, 0, 1)]


def contacts(frames):
    readings = {}
    for slot, image in zip(SLOTS, frames, strict=True):
        # The pelvis, other shin and lifted toes are above this band.
        local = cv.cvtColor(image[286:321, 171:289], cv.COLOR_BGR2GRAY)
        y, _ = np.nonzero(local > 145)
        if not len(y):
            raise ValueError(f"No visible foot at {slot}")
        readings[slot] = (int(y.max()) + 286, int((y >= 21).sum()))
    issues = []
    for slot in CENTRES:
        before, during, after = [readings[k] for k in (slot - 1, slot, slot + 1)]
        print(f"{slot}: sole rows {before[0]} {during[0]} {after[0]}, "
              f"contact pixels {before[1]} {during[1]} {after[1]}")
        desired = (before[0] + after[0]) / 2
        if min(before[1], during[1], after[1]) < 30 or abs(desired - during[0]) > 2:
            issues.append(slot)
    if issues:
        raise ValueError(f"Lost support at {issues}")


def from_pencil(folder):
    for slot in SLOTS:
        img = cv.imread(str(folder / f"{slot}.png"))
        if img is None or img.shape[1] * 45 != img.shape[0] * 61:
            raise ValueError(f"Bad pencil frame {slot}")
        yield cv.resize(img, (488, 360), interpolation=cv.INTER_AREA)


def from_picture(path):
    # Keep the decoder separate from the inspection. Frame zero belongs to
    # film frame 6902, regardless of where any encoder block restarted.
    select = "+".join(f"eq(n\\,{slot-6902})" for slot in SLOTS)
    with tempfile.TemporaryDirectory(prefix="stride-contact-") as temp:
        raw = Path(temp) / "samples.bgr"
        subprocess.run([
            "ffmpeg", "-nostdin", "-xerror", "-n", "-v", "error",
            "-threads", "1", "-filter_threads", "1", "-filter_complex_threads", "1",
            "-protocol_whitelist", "file", "-i", path, "-an", "-map", "0:v:0",
            "-vf", f"select={select},scale=488:360:flags=area,format=bgr24",
            "-fps_mode", "passthrough", "-threads", "1", "-f", "rawvideo", raw
        ], check=True, timeout=120)
        return np.fromfile(raw, "uint8").reshape((len(SLOTS), 360, 488, 3))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    group = cli.add_mutually_exclusive_group(required=True)
    group.add_argument("--picture", type=Path)
    group.add_argument("--pencil", type=Path)
    args = cli.parse_args()
    try:
        contacts(from_pencil(args.pencil) if args.pencil else from_picture(args.picture))
    except ValueError as error:
        raise SystemExit(str(error)) from error
