"""Check the small grin and its contact with the rib cage at print size.

Sample the flat projection between photographed drawings. Unlike a
fixed luma reading on the colour movie this distinguishes the ground
from the dark back of a rib. Keep both real openings below the chest.
"""
import argparse
from collections import defaultdict
import json
from pathlib import Path
import subprocess

import cv2 as cv
import numpy as np

from survey import START, require


def targets():
    # Boxes and the return of each pointed corner are in camera units.
    locations = defaultdict(list)

    def add(frames, label, box, kind="covered"):
        for n in frames:
            locations[n].append((label, box, kind))

    add((4,19,219,234,249,264), "opening", (228,165,232,168), "ink")
    add((14,29,214,229), "closing", (230,182,241,185), "ink")
    add((7,11,22,26,211,222,226,237,241,252,256,267,272,462,477),
        "early-rib", (230,185,239,189))
    add((37,204,444), "step", (225,190,239,193))
    add((206,280,447), "return", (227,185,240,188))
    add((57,184,424), "chin", (224,207,242,213), "light")
    add((59,182,304), "seam", (224,211,238,216), "edge")
    add((78,163,323,403), "left-arc", (169,284,220,304))
    for n,x,y in [(85,363,197),(155,360,198),(156,357,198),
                  (331,362,198),(396,361,198),(397,356,199)]:
        add((n,), "upper-notch", (x-3,y-2,x+3,y+3))
    for n,x,y in [(85,377,273),(86,379,278),(155,374,275),(156,371,274),
                  (331,376,274),(332,380,281),(396,375,275),(397,370,274)]:
        add((n,), "lower-notch", (x-3,y-2,x+3,y+3))
    # At this particular point of the step the opening below the left
    # arc is taller than the one on the right. Neither can be cropped
    # by the upper surface as it follows the chin.
    add((39,284), "lower-left", (222,194,238,208), "opening")
    add((39,284), "lower-right", (249,191,265,202), "opening")
    return locations


def measure(view, kind):
    if kind == "opening":
        n, _, stats, _ = cv.connectedComponentsWithStats(np.uint8(view == 113))
        area = int(stats[1:, cv.CC_STAT_AREA].max()) if n > 1 else 0
        return area, area >= 37*36
    if kind == "ink":
        value = int(view.max())
        return value, value < 49
    if kind == "light":
        value = int((view >= 172).sum())
        return value, value >= 95*36
    if kind == "edge":
        value = int((view < 124).sum())
        return value, 12*36 <= value <= 34*36
    require(kind == "covered", "Unknown chin test")
    # A single antialiased edge can match the neutral field. Look for
    # adjacent samples of that exact field on two consecutive rows.
    p = view == 113
    value = int((p[1:,1:] & p[:-1,1:] & p[1:,:-1] & p[:-1,:-1]).sum())
    return value, value == 0


def observe(player, inventory):
    data = json.loads(inventory.read_text())
    clock = {i-START:(row["drawing"],i-row["first"]) for row in data["samples"]
             for i in range(row["first"],row["end"])}
    with subprocess.Popen([player,"2160","unlit"], stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE) as child:
        for n, tests in sorted(targets().items()):
            drawing, step = clock[n]
            child.stdin.write(f"{drawing} {step}\n".encode())
            child.stdin.flush()
            pieces = defaultdict(list)
            for y in range(0,2160,72):
                raw = child.stdout.read(2928*72*4)
                require(len(raw) == 2928*72*4, "Short unlit projection")
                strip = np.frombuffer(raw,np.uint8).reshape(72,2928,4)
                for name, (l,t,r,b), _ in tests:
                    top, bottom = max(y,t*6), min(y+72,b*6)
                    if top < bottom:
                        pieces[name].append(strip[top-y:bottom-y,l*6:r*6,0].copy())
            for name, (l,t,r,b), kind in tests:
                view = np.vstack(pieces[name])
                require(view.shape == ((b-t)*6,(r-l)*6), "Changed camera crop")
                yield f"{n+START}-{name}", view, kind
        child.stdin.close()
        require(not child.stdout.read(1) and child.wait(timeout=15) == 0,
                "Extra data after the last chin test")


def check(player, inventory, out, negative):
    require(not out.exists() and not out.resolve().is_relative_to(Path(__file__).resolve().parents[4]),
            "Write a fresh private check")
    previous, current = {}, {}
    for name, view, kind in observe(player, inventory):
        current[name] = measure(view, kind)
        if negative:
            path = negative/(name+".png")
            if path.exists():
                old = cv.imread(str(path), cv.IMREAD_GRAYSCALE)
                require(old is not None and old.shape == view.shape, f"Different crop at {name}")
                previous[name] = measure(old, kind)
    missed = [key for key, (_,ok) in current.items() if not ok]
    escaped = [key for key, (_,ok) in previous.items() if ok]
    if negative:
        expected = {path.stem for path in negative.glob("*.png")}
        require(expected == set(current) == set(previous), "Missing earlier observations")
    report = dict(book=json.loads(inventory.read_text())["sha256"],
                  previous=previous,current=current,missed=missed,escaped=escaped)
    with out.open("x") as f:
        json.dump(report,f,indent=1)
    print(len(current), "native areas and", len(previous), "earlier failures")
    require(not missed, f"Inspect moving contacts at {missed}")
    require(not escaped, f"Earlier contact errors escaped at {escaped}")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ("player","inventory","out"):
        cli.add_argument("--"+key, type=Path, required=True)
    cli.add_argument("--negative", type=Path)
    args = cli.parse_args()
    check(args.player,args.inventory,args.out,args.negative)
