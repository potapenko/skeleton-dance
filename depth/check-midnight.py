"""Check the same w05 contact on a moving camera and on a locked one."""
import argparse
import math
from pathlib import Path
import runpy
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "engine"))
from media import CPU, LOCAL, compute, sha, uncached
from units import outside, read, require

# Retain the former detector, including the earlier example, area,
# bright rail, quiet patch, neighbouring frames and all thresholds.
ground = runpy.run_path(str(ROOT / "films/skeleton-dance/windows/w05/check-ground.py"))
np, cv = ground["np"], ground["cv"]
START = 2898
OPEN = 218


def displacement(n):
    """Independent prediction from the approved 210-slot camera study."""
    u = n / 209.

    def ease(t):
        x = min(1., max(0., t))
        return x*x*(3.-2.*x)

    travel = 4.5 * math.exp(-((u-.5)/.27)**2) * ease(u/.29) * ease((1.-u)/.29)
    return (.025-1.) * travel


def read_strip(movie, path):
    # Acquire eight extra columns from the OLD picture to track the
    # right stem as it enters. The original comparison is still 34 wide.
    command = CPU + LOCAL + [movie, "-an", "-map", "0:v:0", "-frames:v", str(OPEN),
              "-vf", "scale=488:360:flags=area,format=bgr24,crop=42:60:60:193:exact=1",
              "-fps_mode", "passthrough", "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    with uncached(path.open("xb")) as out:
        compute(command, 90, stdout=out, small=True)
    return np.fromfile(path, dtype="u1").reshape(OPEN, 60, 42, 3)


def measure(before, held, moving):
    def checked(movie):
        info = read(movie.parent / "render.json")
        require(info["assignment"]["id"] == "w05" and
                info["assignment"]["slots"] == [START, 3599] and
                info["rehearsal"] is False and info["candidate"] == sha(movie),
                "Use a complete registered midnight print")
        return info

    locked, projected = checked(held), checked(moving)
    require(locked["before"] == projected["before"] and
            projected["colour"] == locked["candidate"],
            "Check the same drawing and colour before and after projection")
    print("Earlier stone and rail failures")
    faults, baseline = ground["inspect"](before)
    require({"largest", "chip", "steepest-rail"} <= faults, "Lost the earlier failures")
    print("Colour print with original camera")
    faults, _ = ground["inspect"](held, baseline)
    require(not faults, f"Revisit the locked camera {sorted(faults)}")
    print("Counterexample with the reed in its old screen position")
    faults, _ = ground["inspect"](moving, baseline)
    require(faults == {"motion"}, "Recheck the cause of the original reading")
    with TemporaryDirectory(prefix="reed-") as tmp:
        source = read_strip(before, Path(tmp) / "earlier.bgr")
        current = read_strip(moving, Path(tmp) / "later.bgr")
    x, y = np.meshgrid(np.arange(34, dtype="f"), np.arange(60, dtype="f"))
    swept = baseline.copy()
    for n in range(1, 209):
        reference = ground["moving_reed"](source[n], source[0]).astype("u1")
        swept[n] = cv.remap(reference, x-displacement(n), y, cv.INTER_NEAREST).astype(bool)

    # Only move the independent exclusion, never the tested pixels.
    # Unmotivated motion or a flash on the open ground must still fail.
    def delta(a, b, mask):
        return ground["drift_in_view"](a[:, :34], b[:, :34], mask)

    def miss(n, cover):
        return delta(current[n], current[n-1], cover[n] | cover[n-1])

    old = max((miss(n, baseline), n) for n in range(1, OPEN))
    new = max((miss(n, swept), n) for n in range(1, OPEN))
    coverage = max(float((swept[n] | swept[n-1]).mean()) for n in range(1, OPEN))
    print("Maximum excluded fraction", coverage)
    print("Largest changes on the original and projected masks",
          old[0], "at", START + old[1], new[0], "at", START + new[1])
    require(old[0] > 1.2 and new[0] <= 1.2, "Excess change under the moving support")
    for col in (1, 23):
        image = current[48].copy()
        part = image[13:21, col:col+8]
        part[:] = np.minimum(255, part.astype("i") + 80)
        strength = delta(image, current[47], swept[47] | swept[48])
        print("Flash at", col, strength)
        require(strength > 1.2, "Changed measurement misses a flash")
    print("Projected reed on the actual print")
    faults, _ = ground["inspect"](moving, swept)
    require(not faults, f"Revisit the moving camera {sorted(faults)}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("earlier", "held", "moving"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    measure(*(outside(path) for path in (args.earlier, args.held, args.moving)))
