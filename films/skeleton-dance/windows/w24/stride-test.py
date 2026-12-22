"""Check the loaded step and the exposed rib shadows before the wide laugh."""
import argparse
import json
from pathlib import Path
import subprocess

import cv2 as cv
import numpy as np

from survey import START, require


# Camera windows at the locations of the old breaks. At a supported
# joint the two light shapes share a pen edge. A separate piece is
# intentional later, when both arms and legs come apart.
JOINTS = {
    41: ("bottom vertebra", (239,224,258,242)),
    44: ("near hip", (244,282,268,304)),
    54: ("outgoing hip", (225,333,250,355)),
    194: ("spine return", (222,264,241,283)),
    196: ("far hip", (200,276,227,299)),
}
REPEATS = {
    "left crescent": ((83,84,157,158,159,328,329,398,399,400), (112,230,118,240)),
    "near shoulder": ((87,154,394), (355,250,395,269)),
    "opposite shoulder": ((87,154,394), (65,263,100,281)),
    "under the chin": ((41,44,197,289), (226,190,247,195)),
}


def patch(grey, box):
    l,t,r,b = box
    return grey[2*t:2*b,2*l:2*r]


def evaluate(grey, n):
    values = {}
    if n in JOINTS:
        name, box = JOINTS[n]
        view = patch(grey, box)
        _, _, stats, _ = cv.connectedComponentsWithStats(np.uint8(view != 113), connectivity=8)
        pieces = int(np.count_nonzero(stats[1:,4] >= 16))
        values[name] = (pieces, pieces == 1)
    for name,(slots,box) in REPEATS.items():
        if n not in slots:
            continue
        view = patch(grey, box)
        open_set = view == 113
        uncovered = int(np.count_nonzero(open_set[:-1,:-1] & open_set[1:,:-1]
                                          & open_set[1:,1:] & open_set[:-1,1:]))
        values[name] = (uncovered, uncovered == 0)
    return values


def test(player, inventory, out, negative):
    require(not out.exists() and not out.resolve().is_relative_to(Path(__file__).resolve().parents[4]),
            "Choose a private output")
    data = json.loads(inventory.read_text())
    rows = {n-START:r for r in data["samples"] for n in range(r["first"],r["end"])}
    wanted = sorted(set(JOINTS).union(*(v[0] for v in REPEATS.values())))
    prior, current = {}, {}
    if negative:
        for n in (*JOINTS,83,84,87,154):
            old = cv.imread(str(negative/f"{START+n}.png"), cv.IMREAD_GRAYSCALE)
            require(old is not None and old.shape == (720,976), f"Missing evidence on {n+START}")
            prior[n+START] = evaluate(old, n)
    with subprocess.Popen([player,"720","unlit"], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as app:
        for n in wanted:
            r = rows[n]
            app.stdin.write(f'{r["drawing"]} {n+START-r["first"]}\n'.encode())
            app.stdin.flush()
            raw = app.stdout.read(720*976*4)
            frame = np.frombuffer(raw,np.uint8).reshape(720,976,4)
            current[START+n] = evaluate(frame[:,:,0], n)
        app.stdin.close()
        require(not app.stdout.read(1) and app.wait(timeout=12)==0, "Truncated pose inspection")
    faults = [(n,name,k) for n,row in current.items() for name,(k,ok) in row.items() if not ok]
    escapes = [n for n,row in prior.items() if all(ok for _,ok in row.values())]
    with out.open("x") as f:
        json.dump(dict(book=data["sha256"],prior=prior,current=current,
                       failed=faults,escapes=escapes),f,indent=1)
    print("Support witnesses",len(current),"views,",len(prior),"earlier failures")
    require(not escapes, f"Earlier defects escaped at {escapes}")
    require(not faults, f"Revisit the photographed contacts at {faults}")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for arg in ("player","inventory","out"):
        cli.add_argument("--"+arg, required=True, type=Path)
    cli.add_argument("--negative",type=Path)
    args = cli.parse_args()
    test(args.player,args.inventory,args.out,args.negative)
