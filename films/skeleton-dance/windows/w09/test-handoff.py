"""Check the extra w09 sample against a cold projection and the encoded take."""
import argparse
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "engine"))
from assembly import NATIVE, SAMPLE, compile_player
from editorial import check_movie, identity
from media import CPU, LOCAL
from units import Plan, read, require
from windows import select_windows


# Coordinates on the 122 by 90 pre-encode luma grid. Separate the moving
# edges so one good coat cannot hide a frozen fork or a duplicated frame.
MOVING = {"left coat": (8, 3, 33, 22), "twig": (35, 5, 79, 15),
          "right coat": (85, 3, 111, 22)}
REST = {"left paws": (20, 46, 41, 53), "hands": (51, 49, 67, 59),
        "right paws": (77, 46, 99, 53)}
LAST = {"Left four limbs", "Left four ankles", "Right four limbs",
        "Right four ankles", "Ivory At rest", "Ivory across recovery left",
        "Ivory across recovery right"}


def frames(data):
    require(len(data) == 3 * SAMPLE, "Expected exactly three samples of drawing 2301")
    return [data[i:i + SAMPLE] for i in range(0, len(data), SAMPLE)]


def error(a, b, box):
    x, y, right, bottom = box
    return sum(abs(a[n] - b[n]) for j in range(y, bottom)
               for n in range(j * 122 + x, j * 122 + right)) / ((right - x) * (bottom - y))


def compare(projected, decoded):
    for name, box in MOVING.items():
        for i, image in enumerate(decoded):
            distances = [error(image, ref, box) for ref in projected]
            require(distances[i] < min(d for j, d in enumerate(distances) if i != j),
                    f"{name} at {5758+i} does not match its own phase: {distances}")
    for name, box in REST.items():
        for i, image in enumerate(decoded):
            require(error(projected[0], projected[i], box) == 0, f"Sliding {name}")
            require(error(image, projected[i], box) <= 2.7, f"Changed {name} at {5758+i}")


def check(source, folder):
    plan = select_windows(Plan(source=source))
    unit = plan.get("w09")
    require((unit.start, unit.end, unit.comparison_frames) == (5280, 5761, 480)
            and plan.anchors[2301:2303] == [5758, 5761]
            and plan.get("w10").start == unit.end, "Unexpected exposure boundary")
    proof = read(folder / "review/proof.json")
    movie = folder / "print/picture.mp4"
    check_movie(movie, plan, unit, True)
    pin = identity(plan, unit, Path(proof["inputs"]["baseline"]), movie)
    require(pin.items() <= proof.items() and proof["held_comparison_slot"] == 5760,
            "Mismatched projection, baseline or review")
    checks = [m for m in proof["measurements"] if m["check"].endswith(" @ 480")]
    require({m["check"].split(" @ ")[0] for m in checks} == LAST
            and all(m["pass"] for m in checks), "Missing final controls")

    with TemporaryDirectory(prefix="w09-tail-") as temp:
        root = Path(temp)
        app = compile_player(plan, unit, root, NATIVE)
        for first in (5758, 5760):
            ref = root / f"{first}.y"
            subprocess.run([app, str(first), "5761", ref], check=True,
                           stdout=subprocess.DEVNULL, timeout=30)
        projected = frames((root / "5758.y").read_bytes())
        require(projected[-1] == (root / "5760.y").read_bytes(), "Cold start changed the last pose")

    # Seek inside the preceding frame. Accurate seeking keeps the first
    # presentation at 478/60. Read all the way to EOF to test ownership.
    decoded = frames(subprocess.check_output(CPU + ["-ss", "7.960"] + LOCAL + [
        movie, "-an", "-vf", "extractplanes=y,scale=122:90:flags=area",
        "-fps_mode", "passthrough", "-threads:v", "1", "-pix_fmt", "gray",
        "-f", "rawvideo", "pipe:1"], timeout=45))
    compare(projected, decoded)
    try:
        compare(projected, [decoded[0], decoded[1], decoded[1]])
    except ValueError as exc:
        require("5760" in str(exc), "Wrong rejection for a duplicated final frame")
    else:
        raise AssertionError("A duplicate of 5759 survived")
    print("5758–5760 match three phases, cold start and seven controls. Duplicate 5759 rejected.")


if __name__ == "__main__":
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("--source", required=True, type=Path)
    args.add_argument("--take", required=True, type=Path)
    options = args.parse_args()
    check(options.source, options.take)
