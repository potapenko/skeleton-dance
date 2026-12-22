"""Private measurements on the projected and decoded laugh, independent of sign-off."""
from pathlib import Path
import argparse
import json
import subprocess
import cv2 as cv
import numpy as np

from survey import FIRST, STOP, START, END, POSE, SOURCE, FFMPEG, require, sha256

# Read the contours inside the two different negative spaces independently.
# Overlapping rectangles or a missing light bridge cannot be cleared by a
# good total overlap. The left shadow on 5921 was originally picked instead
# of the orbit, and the three marks merged on the reverse step through 5976.
EYE_CROPS = {
    5921: [(155,80,228,146), (251,80,321,141), (214,96,267,142)],
    5976: [(215,140,235,156), (237,139,256,156), (227,147,244,162)],
}


def sample(picture, points):
    xy = np.float32(points) * (picture.shape[0]/360.) - .5
    return cv.remap(picture, xy[:, None, :], None, cv.INTER_LINEAR,
                    borderMode=cv.BORDER_REPLICATE)[:, 0]


def centre(feature, offset):
    return np.array(feature.get("witness", feature["centre"])) + offset


def tooth_centres(poses, key, prefix):
    parts = [m for m in poses[str(key)] if m["name"].startswith(prefix+"-")]
    points = np.stack([m["centre"] for m in parts])
    return points[np.argsort(points[:, 0])]


def count_row(picture, points):
    # A horizontal line misses the short teeth at both sides of the tall
    # opening. Follow the observed centres on an ordered two-dimensional
    # path. Test every intervening gap, not just the number of light marks.
    x = np.linspace(points[0, 0], points[-1, 0], 2049)
    y = np.interp(x, points[:, 0], points[:, 1])
    values = sample(picture, np.column_stack([x, y]))
    visible = values > 135
    starts = np.count_nonzero(np.diff(np.r_[0, visible.astype(np.int8)]) > 0)
    lows = [int(values[(x >= l) & (x <= r)].min()) for l,r in zip(points[:-1,0], points[1:,0])]
    heights = sample(picture, points)
    return dict(teeth=int(starts), faintest=int(heights.min()), palest_gap=max(lows))


def test_row(printed, poses, row, following, n):
    result = {}
    for name, count in (("upper", 13), ("lower", 15)):
        t = (n-row["first"])/(row["end"]-row["first"])
        a = tooth_centres(poses, row["key"], name)+[row["x"], row["y"]]
        b = tooth_centres(poses, following["key"], name)+[following["x"], following["y"]]
        require(len(a) == count == len(b), f"Changed tooth inventory on {row['key']}")
        pts = a if row["key"] == following["key"] else a*(1-t)+b*t
        result[name] = count_row(printed, pts)
    return result


def orbit_levels(frame, k, offset):
    # Nominate the three independent maxima of the dark openings well
    # inside the ink. The tests are on the unshifted frame at camera scale.
    val = []
    for l,t,r,b in EYE_CROPS[k]:
        f = frame.shape[0]/360.
        x, y = np.rint((np.array([l,t])+offset)*f).astype(int)
        u, v = np.rint((np.array([r,b])+offset)*f).astype(int)
        field = frame[y:v,x:u]
        val.append(round(float((field < 77).mean()), 4))
    return val


def marks(frame, poses, row):
    parts = poses[str(row["key"])]
    sites = [m for m in parts if any(s in m["name"] for s in ("finger-", "toe-"))]
    if not sites:
        return []
    pts = []
    for m in sites:
        site = centre(m, [row["x"],row["y"]])
        if "finger-" in m["name"] and "hands" in row:
            site += row["hands"][int(m["name"].startswith("right-"))]
        pts.append(site)
    levels = sample(frame, pts)
    return [[m["name"], int(level)] for m, level in zip(sites, levels)]


def measure(movie, info, *, size=720):
    width = size*61//45
    cmd = FFMPEG+["-i", movie, "-an", "-map", "0:v:0", "-vf",
                  f"scale={width}:{size}:flags=area,format=gray", "-threads:v", "1",
                  "-fps_mode", "passthrough", "-f", "rawvideo", "-"]
    ledger = info["samples"]
    poses = info["poses"]
    results = {"approach":{}, "teeth":{}, "orbits":{}, "digits":{}, "contrast":[], "motion":[]}
    last = None
    with subprocess.Popen(cmd, stdout=subprocess.PIPE) as decoder:
        for i, row in enumerate(ledger):
            other = ledger[min(i+1, len(ledger)-1)]
            for n in range(row["first"],row["end"]):
                raw = decoder.stdout.read(width*size)
                require(len(raw) == width*size, f"Short print at {n}")
                picture = np.frombuffer(raw, np.uint8).reshape(size, width)
                if n == row["first"]:
                    if row["key"] in EYE_CROPS:
                        results["orbits"][n] = orbit_levels(picture, row["key"], [row["x"],row["y"]])
                    if row["key"] in (6129,6130,6132,6133,6135):
                        results["digits"][n] = marks(picture, poses, row)
                if row["key"] in (5929,5931,5932) and (n == row["first"] or other["key"] in (5929,5931,5932)):
                    results["teeth"][n] = test_row(picture, poses, row, row if n == row["first"] else other, n)
                if n == row["first"] and row["key"] in (5925,5926,5927):
                    rows = {}
                    for name in ("upper","lower"):
                        pts = tooth_centres(poses, row["key"], name) + [row["x"],row["y"]]
                        rows[name] = count_row(picture, pts)
                    results["approach"][n] = rows
                small = cv.resize(picture,(160,90), interpolation=cv.INTER_AREA)
                results["contrast"].append(round(float(np.ptp(np.percentile(small,[5,95]))),2))
                if last is not None:
                    results["motion"].append(round(float(cv.absdiff(small,last).mean()),3))
                last = small
        require(not decoder.stdout.read(1) and decoder.wait(timeout=5) == 0, "Extra picture")
    return results


def violations(results):
    defects = []
    for n, values in results["teeth"].items():
        for name, row in values.items():
            wanted = {"upper":13, "lower":15}[name]
            if row["teeth"] != wanted or row["faintest"] <= 135 or row["palest_gap"] >= 135:
                defects.append([n, name, row])
    for n, values in results.get("approach", {}).items():
        for name, row in values.items():
            wanted = {"upper":9, "lower":8}[name]
            if row["teeth"] != wanted or row["faintest"] <= 135 or row["palest_gap"] >= 135:
                defects.append([n, name, row])
    for n, values in results["orbits"].items():
        if min(values) < .25:
            defects.append([n, "aperture", values])
    for n, digits in results["digits"].items():
        for name, value in digits:
            if value <= 115:
                defects.append([n, name, value])
    return defects


def review(info, baseline, movie, output):
    require(info["edition"] == SOURCE and len(info["samples"]) == STOP-FIRST
            and [r["key"] for r in info["samples"]] == POSE, "Wrong pose inventory")
    require(not output.exists() and not output.resolve().is_relative_to(Path(__file__).resolve().parents[4]),
            "Choose a new private readback report")
    data = {}
    for name, file in (("previous",baseline),("candidate",movie)):
        record = measure(file,info)
        require(len(record["contrast"]) == END-START and len(record["motion"]) == END-START-1,
                "Lost a displayed slot")
        require(len(record["teeth"]) == 117 and len(record["approach"]) == 12
                and len(record["digits"]) == 123 and len(record["orbits"]) == 7,
                "Incomplete return coverage")
        errors = violations(record)
        data[name] = {"sha256":sha256(file), "readings":record, "differences":errors}
        print(name, len(record["approach"]), "approach views,", len(record["teeth"]), "near views,", len(record["digits"]), "releases,",
              len(record["orbits"]), "orbit returns,", len(errors), "differences")
        for error in errors[:6]:
            print(error)
    with output.open("x") as f:
        json.dump(data, f, indent=1, allow_nan=False)
    require(data["previous"]["differences"], "No earlier defect detected")
    require(not data["candidate"]["differences"], "Review each flagged feature")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for k in ("inventory","baseline","movie","out"):
        cli.add_argument("--"+k, type=Path, required=True)
    args = cli.parse_args()
    review(json.loads(args.inventory.read_text()), args.baseline, args.movie, args.out)
