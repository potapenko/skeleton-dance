"""Follow the inside of the cage through the held splice and into the grave."""
import argparse
from pathlib import Path
import subprocess as sp
import sys

import cv2 as cv
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "engine"))
from media import CPU, LOCAL, packets, sha
from units import DEFAULT, Plan, outside, read, require, within
from windows import select_windows

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)

# The same cell in the moving torso can be obscured by a crossing arm
# on the next drawing. Measure only clear parts of the inner shadow.
RECESS = {
    7587: [(87, 187), (95, 178)],
    7588: [(87, 186), (95, 178)],
    7589: [(96, 218), (100, 239), (95, 181)],
    7590: [(96, 218), (100, 239), (95, 181)],
    7591: [(109, 254), (100, 266)],
    7592: [(109, 254), (100, 266)],
    7593: [(122, 253), (126, 275), (117, 265), (117, 289)],
    7594: [(122, 253), (126, 275), (117, 265), (117, 289)],
    7595: [(130, 264), (134, 296)],
    7596: [(130, 264), (134, 296)],
}


def checked(folder, unit):
    root = within(folder, unit.name)
    path = within(root, "picture.mp4")
    record = read(within(root, "render.json"))
    require(record["assignment"] == unit.contract() and not record["rehearsal"]
            and record["candidate"] == sha(path), "Need the registered " + unit.name)
    return path, record


def views(path, slots, source=False):
    choose = "+".join(f"eq(n{chr(92)},{n})" for n in slots)
    convert = "format=gray" if source else "scale=488:360:flags=area,format=bgr24"
    cmd = CPU + LOCAL + [path, "-map", "0:v:0", "-an", "-vf",
        f"select={choose},{convert},crop=128:244:54:90", "-frames:v", str(len(slots)),
        "-fps_mode", "passthrough", "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    data = np.frombuffer(sp.check_output(cmd, timeout=150), "u1")
    if source:
        return data.reshape(len(slots), 244, 128)
    return [cv.cvtColor(frame, cv.COLOR_BGR2GRAY)
            for frame in data.reshape(len(slots), 244, 128, 3)]


def compare(source, earlier, current, before_rail=None):
    plan = select_windows(Plan(DEFAULT, source))
    original = dict(zip(RECESS, views(plan.source, RECESS, True)))
    pairs = {}
    for name in ("w29", "w30"):
        unit = plan.get(name)
        old, before = checked(earlier, unit)
        now, after = checked(current, unit)
        require(before["program"] != after["program"] and
                all(before[key] == after[key] for key in ("before", "colour", "intervals")),
                "The chest comparison needs the two matched depth prints")
        if name == "w30":
            # The last back edge is already out of sight at 7601.
            # Isolate the moving body from the subsequent rail light.
            # Its comparison uses complete packets in the same lighting.
            stop = next(r for l, r in after["intervals"] if l <= plan.anchors[7601] < r)
            proof, note = checked(before_rail, unit) if before_rail else (now, after)
            if before_rail:
                require(note["program"] not in (before["program"], after["program"]) and
                        all(note[k] == after[k] for k in ("before", "colour", "intervals")),
                        "Use the complete intermediate at the same grade")
            a, b = [packets(movie, "v:0") for movie in (old, proof)]
            require(len(a) == len(b) == unit.length and all(
                x["data_hash"] == y["data_hash"] for x, y in
                zip(a[stop-unit.start:], b[stop-unit.start:])),
                "Changes after the dive in the return of the hand, iris or card")
        slots = sorted({plan.anchors[d] for d in RECESS} | set(range(18986, 18990)))
        slots = [i for i in slots if unit.start <= i < unit.end]
        local = [n-unit.start for n in slots]
        pairs.update(zip(slots, zip(views(old, local), views(now, local))))

    def sample(image, x, y):
        return int(np.median(image[y-91:y-88, x-55:x-52]))

    points = []
    for drawing, marks in RECESS.items():
        images = (original[drawing], *pairs[plan.anchors[drawing]])
        values = [tuple(sample(im, x, y) for im in images) for x, y in marks]
        print(drawing, "source, first depth, current", values)
        points.extend(values)
        if drawing in (7595, 7596):
            grass = [sample(im, 150, 264) for im in images]
            print(drawing, "open grass beside the arm", grass)
            require(min(grass) >= 95 and abs(grass[1]-grass[2]) < 5, "Darkened the visible ground")
            # The thin far return crosses the old bright cover on
            # rows 303 and 304. Look for ink on both sides so the
            # much thicker top of the stone cannot count as the rib.
            bars = [np.median(im[211:217, 72:84], axis=1) for im in images]
            print(drawing, "rib section 301–306", [p.astype(int).tolist() for p in bars])
            for profile in (bars[0], bars[2]):
                require(max(profile[0], profile[-1]) < 50 and min(profile[2:4]) > 135
                        and max(profile[1], profile[4]) < 110,
                        "Lost the far return or an adjacent ink channel")
            require(min(bars[1][:4]) > 155, "Could not reproduce the exposed cover")
    require(len(points) == 26 and all(a < 55 <= b and c < 55 for a, b, c in points),
            "The dark surface must follow the ribs on both sides of the splice")
    head = pairs[18989][1]
    for n in range(18986, 18989):
        movement = cv.absdiff(head, pairs[n][1])[14:126, 10:90]
        require(float(movement.mean()) < 1.5 and float((movement > 18).mean()) < .02,
                f"Moved the cage on the held drawing at {n}")
    print("The three held slots and the first incoming chest agree.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for option in ("source", "earlier", "current"):
        parser.add_argument("--" + option, required=True, type=Path)
    parser.add_argument("--before-rail", type=Path)
    opts = parser.parse_args()
    compare(opts.source, outside(opts.earlier), outside(opts.current),
            outside(opts.before_rail) if opts.before_rail else None)
