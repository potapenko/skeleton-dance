"""Replay the gust and the two interrupted cat gestures on native movie files."""
import argparse
import shlex
from tempfile import TemporaryDirectory
from pathlib import Path
import subprocess as sp
import sys

from projection import HERE, ROOT, night
from assembly import NATIVE, encode_part
from edition import player
from editorial import decode
from media import CPU, LOCAL, PROBE, compute, sha, uncached
from measure import cv, mono, np, measure
from story import control_frames
from windows import select_windows
from units import DEFAULT, Plan, outside, read, require, within

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)


def movie(folder, key):
    unit = within(folder, key)
    info = read(within(unit, "render.json"))
    path = within(unit, "picture.mp4")
    require(info["assignment"]["id"] == key and info["rehearsal"] is False and
            info["candidate"] == sha(path), "Incomplete print for " + key)
    return path, info


def samples(path, start, count):
    cmd = CPU + ["-ss", f"{start/60:.9f}", *LOCAL, path, "-an", "-map", "0:v:0",
                 "-vf", "scale=488:360:flags=area,format=bgr24", "-frames:v", str(count),
                 "-fps_mode", "passthrough", "-threads:v", "1", "-f", "rawvideo", "pipe:1"]
    raw = sp.check_output(cmd, timeout=45)
    return np.frombuffer(raw, "u1").reshape(count, 360, 488, 3)


def error(a, b):
    return float(cv.absdiff(a, b).mean())


def prelight(plan, unit, calibration):
    # The historic ink limits describe the drawing before the blue wash.
    # Keep the same encoder restarts, original photographs and rules.
    spans = night.intervals(unit, 24)
    spans = spans[-2:] if unit.name == "w07" else spans[:1]
    rules = unit.review()["checks"]
    flags = shlex.split(sp.check_output(["pkg-config", "--cflags", "--libs",
                         "cairo", "libavutil", "libswscale"], text=True, timeout=10))
    with TemporaryDirectory(prefix="reactions-") as place:
        folder = Path(place)
        with player(plan, unit, folder, calibration) as app:
            stage = folder / "before"
            compute(["c++", "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
                     "-I", app.parent, "-I", unit.folder, "-I", ROOT / "engine",
                     HERE / "check-prelight.cpp", *flags, "-o", stage], 75, small=True)
            inspected = 0
            for start, stop in spans:
                with TemporaryDirectory(dir=folder) as work:
                    d = Path(work)
                    a, b = plan.drawing(start), plan.drawing(stop - 1) + 1
                    decode(plan.source, d / "source.bgr", 488, 360, b - a, a)
                    photographs = np.fromfile(d / "source.bgr", "u1").reshape(-1, 360, 488, 3)
                    raw = d / "cast.yuv"
                    with uncached(raw.open("xb")) as stream:
                        compute([stage, str(start), str(stop), d / "ref.y"], 90, stdout=stream, small=True)
                    encode_part(raw, d / "cast.mp4", NATIVE)
                    pictures = samples(d / "cast.mp4", 0, stop - start)
                    for n, picture in enumerate(pictures, start):
                        for rule in rules:
                            if n - unit.start not in control_frames(rule):
                                continue
                            value, ok = measure(photographs[plan.drawing(n) - a], picture, rule)
                            require(ok, f"{n} {rule['name']} {value}")
                            inspected += 1
            require(inspected, "No active checks on " + unit.name)
            print(unit.name, "prelight measurements", inspected)




def brow(first, second):
    headers = []
    for index, path in enumerate((first, second)):
        raw = sp.check_output(PROBE + ["-select_streams", "v:0", "-show_entries",
              "stream=extradata_hash", "-show_data_hash", "sha256", "-of", "default=nw=1",
              path], timeout=30)
        headers.append(raw)
        result = sp.run([sys.executable, "-B", ROOT / "films/skeleton-dance/windows/w03/check-light.py",
                         path], text=True, capture_output=True, timeout=120)
        print(result.stdout, end="")
        if index == 0:
            require(result.returncode == 1 and "forehead median step" in result.stderr
                    and "Traceback" not in result.stderr, "Missing the earlier wind failure")
        else:
            require(result.returncode == 0, "Reopen the plumage\n" + result.stderr)
    require(b"SHA256:" in headers[0] and headers[0] == headers[1], "Incompatible AVC headers")


def hold(first, next_part, corrected):
    left = samples(first, 641, 10)
    right = samples(next_part, 0, 11)
    # The approaching stars cross the foot of the tail. The eyelid
    # creases, the three light faces and the upper tuft are unobstructed.
    fields = ((119, 146, 148, 167), (125, 168, 149, 183), (30, 84, 67, 111))
    for x, y, r, b in fields:
        def crop(image):
            return image[y:b, x:r]
        at = crop(left[-1])
        delta = max(error(at, crop(picture)) for picture in right[:10])
        print("Through 4639", (x, y), round(delta, 4))
        require(at.std() > 6 and ((delta < .5) if corrected else (delta > 1.)),
                "Inspect the held reaction")
    if corrected:
        require(error(right[9, 108:190, 85:176], right[10, 108:190, 85:176]) > 8,
                "The recoil must release at 4640")
    return np.concatenate((left, right))


def splash(last, first, corrected):
    previous = samples(last, 649, 1)[0]
    run = samples(first, 0, 7)
    for i, frame in enumerate(run):
        level = mono(frame)
        marks = [int(np.count_nonzero(level[90:126, x] < 39)) for x in (33, 40)]
        print("Spray", 5280+i, marks)
        if corrected and i < 3:
            require(marks == [7, 4], "Lost the lower trail in front of the trunk")
            # The top stroke is thin against a different sky pigment.
            # Check its actual opaque core and the sky below the tip.
            core = np.flatnonzero(level[83:98, 32] < 39) + 83
            require(np.array_equal(core, np.arange(87, 91)), "Early taper on the upper trail")
            widths = np.count_nonzero(level[83:98, 27:36] < 39, axis=0)
            require(abs(widths - [5, 5, 4, 5, 4, 4, 3, 2, 0]).max() <= 1,
                    "Revisit the widths on the upper trail")
            bands = level[87:122, 27] < 39
            starts = np.flatnonzero(np.diff(np.r_[0, bands.astype(int), 0]) == 1)
            require(len(starts) == 2 and starts[1]-starts[0] >= 12, "Fused splash tips")
        else:
            require(marks == [0, 0], "An ink mark became part of the set")
        require(error(previous[98:148, 88:144], frame[98:148, 88:144]) < .2,
                "Face changed under the spray")


def check(initial, revised, colour, source, calibration):
    old, new = {}, {}
    for key in ("w03", "w07", "w08", "w09"):
        old[key], a = movie(initial, key)
        new[key], b = movie(revised, key)
        require(a["assignment"] == b["assignment"] and a["before"] == b["before"]
                and a["colour"] == b["colour"] and a["intervals"] == b["intervals"]
                and a["candidate"] != b["candidate"] and a["program"] != b["program"],
                "Use separate registered passes of " + key)
        if key == "w03":
            require(all(a[name] == b[name] for name in ("graded_witness", "depth_witness")),
                    "The revised encoding changed the drawing")
    plan = select_windows(Plan(DEFAULT, source))
    for key in ("w07", "w08", "w09"):
        prelight(plan, plan.get(key), calibration)
    brow(old["w03"], new["w03"])
    before = hold(old["w07"], old["w08"], False)
    after = hold(new["w07"], new["w08"], True)
    # The right paw and the travelling stars still move. The left
    # shoulder is well out of this region throughout the exposure.
    require(max(error(a[:, 225:], b[:, 225:]) for a, b in zip(before, after)) < .3,
            "The joint drawing changed another gesture")
    require(error(after[10, 110:174, 255:355], after[14, 110:174, 255:355]) > 2,
            "Lost the travelling star")
    # As the sky turns blue, its lower tones can enter the ungraded
    # ink range. Compare the complete graded field with the previous
    # graded plate as well as the actor's own ungraded star check.
    ordinary, record = movie(colour, "w07")
    require(record["candidate"] == movie(revised, "w07")[1]["colour"], "Wrong colour plate")
    star = samples(ordinary, 646, 1)[0, 59:106, 72:117]
    candidate = after[5, 59:106, 72:117]
    print("Upper star in colour", round(error(star, candidate), 4))
    require(error(star, candidate) < 1 and candidate.std() > 15, "Reopen the graded upper star")
    splash(old["w08"], old["w09"], False)
    splash(new["w08"], new["w09"], True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("initial", "revised", "colour", "source", "calibration"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    check(*(outside(path) for path in (args.initial, args.revised, args.colour, args.source, args.calibration)))
