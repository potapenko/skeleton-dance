"""Reject the photographed and interstitial faults found before the press."""
import argparse
from itertools import groupby
import json
from pathlib import Path
import subprocess

import cv2 as cv
import numpy as np

from survey import require


def longest(row):
    return max([0]+[len(list(g)) for active, g in groupby(row) if active])


# Global film frames. Areas and distances are measured in a 976 x 720 unlit
# projection. Achromatic background is the exposed set, not a rib or a tooth.
def reading(n, frame):
    def part(l, t, r, b):
        return frame[2*t:2*b,2*l:2*r]

    def interrupted(box):
        return longest((part(*box) > 173).sum(1) == 0)/2

    if n == 14783:
        return "forearm break", interrupted((281,230,320,282)), 0, 1
    if n == 14786:
        return "ankle break", interrupted((305,331,365,358)), 0, 1
    if n == 14817:
        return "left socket", float((part(156,80,229,146) < 77).mean()), .52, .72
    if n in (14829,14906):
        region = part(177,310,292,348) if n == 14829 else part(177,305,292,348)
        return "open set under the chin", int(np.sum(region == 113)), 0, 12
    if n == 14841:
        return "lower root divisions", float((part(162,301,311,322) < 77).mean()), .10, .31
    if n == 14844:
        line = max(longest(row < 77) for row in part(124,356,355,360))/2
        return "horizontal trim line", line, 0, 15
    if n == 14845:
        edge = np.argmax(part(398,5,470,105)[:,::-1] != 113, axis=1)
        return "temple discontinuity", float(np.max(np.abs(edge[4:]-edge[:-4])))/2, 0, 2.5
    if n == 15344:
        column = max(longest(v > 171) for v in part(151,331,312,358).T)/2
        return "emerging toe length", column, 0, 16
    raise ValueError(n)


def check(player, inventory, negative):
    poses = json.loads(inventory.read_text())["samples"]
    times = (14783,14786,14817,14829,14841,14844,14845,14906,15344)
    text = []
    for n in times:
        pose = next(r for r in poses if r["first"] <= n < r["end"])
        text.append(f'{pose["drawing"]} {n-pose["first"]}\n')
    result = subprocess.check_output([player, "720", "unlit"], input="".join(text).encode(),
                                     timeout=45)
    images = np.frombuffer(result,np.uint8).reshape(len(times),720,976,4)
    problems = []
    for n, pic in zip(times, images):
        name, value, low, high = reading(n, pic[:,:,0])
        if not low <= value <= high:
            problems.append((name,n,value))
        if negative:
            old = cv.imread(str(negative/f"{n}.png"),cv.IMREAD_GRAYSCALE)
            require(old is not None and old.shape == (720,976), f"Missing earlier case {n}")
            _, failed, _, _ = reading(n,old)
            require(not low <= failed <= high, f"Earlier problem escaped at {n}")
            print(n, name, round(failed,4), "to", round(value,4))
        else:
            print(n, name, round(value,4))
    require(not problems,f"Reopen the movement at {problems}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--player", type=Path, required=True)
    parser.add_argument("--inventory", type=Path, required=True)
    parser.add_argument("--negative", type=Path)
    args = parser.parse_args()
    check(args.player,args.inventory,args.negative)
