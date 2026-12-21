"""Count the small separations that the pilot's height and eye tests miss."""
import argparse
from pathlib import Path
import subprocess
import sys

import cv2 as cv
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "engine"))
from media import CPU, LOCAL
from units import require


def regions(image, level):
    # Keep the small, slanting wedge at the end of the clenched row.
    count, _, stats, _ = cv.connectedComponentsWithStats((image > level).astype(np.uint8))
    return [int(stats[i, cv.CC_STAT_AREA]) for i in range(1, count)
            if stats[i, cv.CC_STAT_AREA] >= 5]


def check(movie):
    cv.setNumThreads(1)
    cv.ocl.setUseOpenCL(False)
    slots = [5, 15, 25, 35, *range(197, 204), *range(408, 417)]
    select = "+".join(f"eq(n\\,{n})" for n in slots)
    cmd = CPU + LOCAL + [movie, "-an", "-vf",
        f"select={select},scale=976:720:flags=area,format=gray",
        "-fps_mode", "passthrough", "-threads:v", "1", "-frames:v", str(len(slots)),
        "-f", "rawvideo", "pipe:1"]
    missed = []
    # Twice camera scale separates the ink between the bright shapes.
    with subprocess.Popen(cmd, stdout=subprocess.PIPE) as stream:
        for n in slots:
            image = np.frombuffer(stream.stdout.read(976*720), np.uint8).reshape(720, 976)
            if n >= 408:
                for name, x in (("left", 127), ("right", 346)):
                    # A narrow reflection lies inside the ink on each throat.
                    # Check the space beyond it as the sleeve goes up.
                    edge = image[278:286, 2*x-4:2*x+4]
                    sky_x = 135 if name == "left" else 338
                    opening = image[264:280, 2*sky_x:2*sky_x+2]
                    floor = 125 if n <= 413 else 80
                    if not (edge.max(axis=1) > floor).all() or edge.min() >= 55:
                        missed.append(f"{n+5280} {name} lip")
                    if opening.min() <= 55:
                        missed.append(f"{n+5280} {name} throat")
                continue
            if n < 197:
                x = 378 if n in (5, 25) else 355
                row = regions(image[274:292, x*2:(x+24)*2], 155)
                if len(row) != 4:
                    missed.append(f"{n+5280} teeth {len(row)}")
                continue
            # Ivory against the darker sky. The illuminated cap begins
            # below this crop. Count columns to join a tip to its own joint.
            for name, x in (("left", 201), ("right", 241)):
                bottom = {202: 193, 203: 189}.get(n, 196)
                patch = image[318:2*bottom, x*2:(x+31)*2]
                lit = (patch > 150).any(axis=0)
                count = int(lit[0]) + np.count_nonzero(lit[1:] & ~lit[:-1])
                if count != (0 if n == 197 else 4):
                    missed.append(f"{n+5280} {name} tips {count}")
        require(stream.wait(timeout=10) == 0, "Short movement sample")
    require(not missed, "Unexpected detail count at " + ", ".join(missed))
    print("Four clenched rows and both hands checked from concealment through the spread, both jaw edges checked.")


if __name__ == "__main__":
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("movie", type=Path)
    check(args.parse_args().movie)
