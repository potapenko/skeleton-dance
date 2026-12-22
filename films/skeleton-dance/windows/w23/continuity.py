"""Local w23 checks on the isolated drawing and the screened picture."""
import argparse
import csv
import json
import os
from pathlib import Path
import subprocess as sp

import cv2 as cv
import numpy as np


def poses(packet):
    with (packet / "timeline.csv").open() as f:
        for row in csv.DictReader(f):
            if row["ownership"] == "owned":
                low, high = int(row["film_start"]), int(row["film_stop"])
                for slot in range(low, high):
                    yield slot, int(row["source_drawing"]), slot - low, high - low


def stream(command, height, entries, feed):
    width = height * 61 // 45
    with sp.Popen(command, stdin=sp.PIPE if feed else sp.DEVNULL, stdout=sp.PIPE) as proc:
        if feed:
            proc.stdin.write("".join("%d %d %d %d\n" % row for row in entries).encode())
            proc.stdin.close()
        for entry in entries:
            data = proc.stdout.read(width * height * 4)
            if len(data) != width * height * 4:
                raise ValueError("Short frame at %d" % entry[0])
            yield entry[0], np.frombuffer(data, np.uint8).reshape(height, width, 4)[:, :, :3]
        if proc.stdout.read(1) or proc.wait() != 0:
            raise ValueError("Unexpected number of frames or process failure")


def parts(frame):
    # The unlit projection uses neutral grey behind the actors. Ink,
    # apertures, and solid bone belong to the silhouette. Allow airborne
    # ink ticks, each less than 14 camera pixels in area.
    g = cv.cvtColor(frame, cv.COLOR_BGR2GRAY)
    m = np.uint8(np.abs(g.astype(np.int16) - 128) >= 40)
    _, _, regions, _ = cv.connectedComponentsWithStats(m)
    return sorted((tuple(int(v) for v in region) for region in regions[1:] if region[-1] > 13),
                  key=lambda box: -box[-1])


def render(program, mode, cues, height=360):
    return stream([str(program), str(height), mode], height, cues, True)


def geometry(program, cues):
    detached = []
    for mode, limit in [("player", 1), ("partner", 1), ("flat", 2)]:
        for n, img in render(program, mode, cues):
            regions = parts(img)
            if len(regions) > limit:
                detached.append((mode, n, regions[limit:]))
        print(mode, "through", cues[-1][0])
    print("Separated parts", len(detached), detached[:6])
    return detached


def openings(image):
    # Averages along the direction of each phalanx keep print grain
    # out of the count. Both sides of the player's feet, both lower
    # feet and the two hands must keep their three staggered tips.
    g = cv.cvtColor(image, cv.COLOR_BGR2GRAY)
    regions = [(92, 287, 103, 307, 158), (213, 290, 218, 309, 158),
               (280, 298, 292, 317, 135), (298, 312, 308, 331, 135),
               (438, 299, 447, 315, 128), (461, 315, 475, 331, 128)]
    for x, y, r, b, cutoff in regions:
        strip = g[y:b, x:r].mean(axis=1)
        starts = np.diff(np.r_[0, strip > cutoff, 0])
        yield int(np.count_nonzero(starts > 0))


def digits(program, cues):
    broken = []
    for n, im in render(program, "flat", cues, 720):
        row = tuple(openings(cv.resize(im, (488, 360), interpolation=cv.INTER_AREA)))
        if row != (3, 3, 3, 3, 3, 3):
            broken.append((n, row))
    print("Wrong digit counts", len(broken), broken[:5])
    return broken


def strikes(program, cues, study):
    chart = np.loadtxt(study / "swing.txt", dtype=int)
    keys = {row[0]: row[1:-2].reshape(7, 2) for row in chart}
    missing = []
    first = [row for row in cues if row[2] == 0]
    # The private observation chart is checked independently of the
    # C++ library so a missing contour cannot waive its own control.
    entries = json.loads((study / "counts.json").read_text())
    for n, im in render(program, "sticks", first):
        drawing = cues[n-14069][1]
        key = entries[str(drawing)]["reach"]
        if key == 5816:
            key = 5792
        for index in (2, 3, 5, 6):
            x, y = keys[key][index]
            patch = im[y-7:y+7, x-7:x+7, 0]
            if np.count_nonzero(patch > 165) < 22:
                missing.append((n, index, x, y))
    print("Missing grips or striking ends", len(missing), missing[:5])
    return missing


def contacts(program, cues):
    # These five exposures show the same stroke, the last stopped
    # before the cut. Check the silhouette in two separate projections.
    taps = [5796, 5820, 5844, 5868, 5892]
    selected = [row for row in cues if row[1] in taps and row[2] == 0]
    failure = []
    def window(img):
        g = img[364:454, 840:950, 0].astype(np.int16)
        return np.abs(g-128) > 28
    crowns = {n: window(f) for n, f in render(program, "partner", selected, 720)}
    for n, f in render(program, "sticks", selected, 720):
        near = cv.dilate(crowns[n].astype(np.uint8), np.ones((3, 3), np.uint8))
        if not np.any(near & window(f)):
            failure.append(n)
    if len(crowns) != 5:
        raise ValueError("Missing strike anchors")
    print("Open gaps at crown contacts", failure)
    return failure


def fine_grips(program, cues):
    # The tiny detached tip on drawing 5623 fitted below the airborne
    # ink cutoff at camera scale. A dark motion dash has no bone core.
    errors = []
    for n, im in render(program, "sticks", cues, 720):
        tone = im[:, :, 0]
        high = np.uint8(np.abs(tone.astype(np.int16) - 128) > 28)
        _, membership, boxes, _ = cv.connectedComponentsWithStats(high)
        for label, (x, y, w, h, area) in enumerate(boxes):
            if label == 0 or area < 3 or area > 300:
                continue
            inside = membership[y:y+h, x:x+w] == label
            if np.count_nonzero(tone[y:y+h, x:x+w][inside] > 170) > 1:
                errors.append((n, int(x), int(y)))
    print("Detached pale fragments", len(errors), errors[:6])
    return errors


def independent_arms(program, cues):
    # A diagonal club can appear intact against the other hand. Test
    # the attachment with the other arm and both bodies hidden.
    gaps = []
    for mode in ("near", "far"):
        for n, im in render(program, mode, cues, 720):
            tone = im[:, :, 0]
            high = np.uint8(np.abs(tone.astype(np.int16) - 128) > 28)
            _, labels, boxes, _ = cv.connectedComponentsWithStats(high)
            visible = np.bincount(labels[tone > 170], minlength=len(boxes))
            if np.count_nonzero(visible[1:] > 1) != 1:
                gaps.append((n, mode))
    print("Independent arm gaps", len(gaps), gaps[:5])
    return gaps


def diagonal(program, cues):
    # At the crossing the rear shaft slants down left, passing behind
    # the near one. Both ends of its visible section share one surface.
    bad = []
    for n, im in render(program, "far", [cues[28]], 720):
        _, islands = cv.connectedComponents(np.uint8(im[:, :, 0] > 165))
        tip = islands[2*125, 2*346]
        shaft = islands[2*108, 2*361]
        if not tip or tip != shaft:
            bad.append(n)
    print("Interrupted diagonal", bad)
    return bad


def turn(program, cues):
    # The near hand can hide the return of a finger and the shaft
    # can look like that finger when both arms are visible. Count on
    # the far arm only, using the registered centreline at x = 391.5.
    issues = []
    for n, im in render(program, "far", [cues[i] for i in (100, 101, 103, 105, 110, 111, 113, 115)], 720):
        high = im[:, :, 0] > 165
        ends = np.diff(np.r_[0, high[428:458, 783], 0])
        contacts = int(np.count_nonzero(ends > 0))
        if n in (14169, 14170, 14179, 14180):
            if contacts != 3:
                issues.append((n, "round end", contacts))
        elif n in (14172, 14182):
            if np.count_nonzero(high[423:436, 781:786]) < 11:
                issues.append((n, "outside finger"))
        elif contacts != 2:
            issues.append((n, "crossing", contacts))
    for n, im in render(program, "near", [cues[43]], 720):
        # The shaft is farther right. Cross all three folded fingers
        # just below the short thumb at the edge of the stone.
        high = im[188, 646:690, 0] > 165
        count = int(np.count_nonzero(np.diff(np.r_[0, high, 0]) > 0))
        if count != 3:
            issues.append((n, "raised grip", count))
    print("Missing or merged finger returns", issues)
    return issues


def support(program, cues):
    selected = [cues[i] for i in (0, 1, 2, 3, 4, 122, 230, 245, 250, 269, 319, 343,
                                  351, 374, 438, 486, 674, 675, 676, 677)]
    yard = [f for _, f in render(program, "set", selected)]
    if not all(np.array_equal(frame, yard[0]) for frame in yard[1:]):
        raise ValueError("The isolated set moved")
    last = [cues[-2], cues[-1], cues[-2], cues[230], cues[-1]]
    a, b, restart, _, again = [f for _, f in render(program, "lit", last, 720)]
    if not all(np.array_equal(a, im) for im in (b, restart, again)):
        raise ValueError("The last drawing did not hold through the cut")
    print("Stationary set and final hold preserved")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--packet", type=Path, required=True)
    parser.add_argument("--study", type=Path, required=True)
    args = parser.parse_args()
    cv.setNumThreads(1)
    cv.ocl.setUseOpenCL(False)
    cues = list(poses(args.packet))
    assert [c[0] for c in cues] == list(range(14069, 14747))
    problems = geometry(args.study.resolve(), cues)
    problems.extend(digits(args.study.resolve(), cues))
    problems.extend(strikes(args.study.resolve(), cues, Path(os.environ["WORK"]) / "w23-study"))
    problems.extend(fine_grips(args.study.resolve(), cues))
    problems.extend(independent_arms(args.study.resolve(), cues))
    problems.extend(diagonal(args.study.resolve(), cues))
    problems.extend(contacts(args.study.resolve(), cues))
    problems.extend(turn(args.study.resolve(), cues))
    support(args.study.resolve(), cues)
    if problems:
        raise SystemExit("Check the marked joints")


if __name__ == "__main__":
    main()
