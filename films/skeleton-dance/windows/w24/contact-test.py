"""Inspect the moving rib, jaw and collar intersections on both close approaches."""
import argparse
import json
from pathlib import Path
import subprocess

import cv2 as cv
import numpy as np

from survey import START, require


# Interior points of overlap only. Outside the shoulder and in the triangular
# spaces below the arms the set is visible by design. Never fill those spaces.
SITES = {
    "under-left-arch": (73,289,94,308),
    "under-right-arch": (373,302,393,316),
    "left-jaw": (83,267,100,291),
    "right-jaw": (365,274,389,292),
    "left-shoulder": (55,320,94,349),
    "right-shoulder": (370,344,384,357),
    "lower-left": (102,338,131,360),
    "lower-right": (331,343,364,360),
}
NEGATIVES = {
    14836: "left-jaw", 14841: "under-left-arch", 14843: "left-jaw",
    14844: "left-shoulder", 14845: "jaw-corner", 14898: "lower-left",
    15139: "upper-ink",
}


def sites(grey, n):
    result = {}
    for name, (l,t,r,b) in SITES.items():
        exposed = grey[t*2:b*2, l*2:r*2] == 113
        # One antialiased boundary pixel can have exactly the grey value of
        # the empty stage. A complete square of four half-pixels cannot.
        square = exposed[1:,1:] & exposed[:-1,1:] & exposed[1:,:-1] & exposed[:-1,:-1]
        result[name] = int(square.sum())
    if n in (14898, 15082, 15139):
        # The visible edge above the left rib is a single stroke. On a
        # faulty withdrawal the entire dark backing rises above that edge.
        window = grey[420:553,136:168]
        height = []
        for column in window.T:
            light = np.flatnonzero(column > 176)
            require(len(light), f"No upper rib on frame {n}")
            height.append(int(np.count_nonzero(column[:light[0]] < 57)))
        result["upper-ink"] = round(float(np.median(height))*.5, 2)
    if 90 <= n-START <= 150 or 336 <= n-START <= 391:
        # The cheek rolls round the jaw in a single taper. A separate
        # outline on the side plane used to leave a square ledge there.
        left = grey[408:486,136:226]
        right = grey[408:486,701:803][:, ::-1]
        maxima = []
        for side in (left, right):
            ink = side < 60
            require(np.all(ink.any(1)), f"Missing jaw contour on {n}")
            x = np.argmax(ink, axis=1)
            maxima.append(float(abs(x[2:]-x[:-2]).max())*.5)
        result["jaw-corner"] = max(maxima)
    return result


def passes(name, value):
    return value <= {"upper-ink":3.5, "jaw-corner":2.}.get(name, 0)


def check(player, inventory, negative, out):
    require(not out.exists() and not out.resolve().is_relative_to(Path(__file__).resolve().parents[4]),
            "Choose a fresh private measurement")
    info = json.loads(inventory.read_text())
    rows = info["samples"]
    prior = {}
    if negative:
        for n, label in NEGATIVES.items():
            old = cv.imread(str(negative/f"{n}.png"), cv.IMREAD_GRAYSCALE)
            require(old is not None and old.shape == (720,976), f"Missing old contact on {n}")
            prior[n] = sites(old,n)
            require(not passes(label,prior[n][label]), f"Earlier {label} escaped on {n}")
    current = {}
    with subprocess.Popen([player, "720", "unlit"], stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE) as app:
        for row, following in zip(rows, rows[1:]):
            if not {row["key"],following["key"]} <= {5928,5929,5931,5932}:
                continue
            for n in range(row["first"],row["end"]):
                app.stdin.write(f'{row["drawing"]} {n-row["first"]}\n'.encode())
                app.stdin.flush()
                raw = app.stdout.read(720*976*4)
                grey = np.frombuffer(raw,np.uint8).reshape(720,976,4)[:,:,0]
                current[n] = sites(grey,n)
        app.stdin.close()
        require(not app.stdout.read(1) and app.wait(timeout=15)==0, "Invalid contact stream")
    expected = {START+j for j in (*range(88,153), *range(333,393))}
    require(set(current) == expected, "Check all positions of each close-up")
    missed = [(n,k,v) for n,r in current.items() for k,v in r.items() if not passes(k,v)]
    with out.open("x") as f:
        json.dump(dict(book=info["sha256"],sites=SITES,prior=prior,current=current,failed=missed), f)
    for n, scores in prior.items():
        k = NEGATIVES[n]
        print(n,k,scores[k],"to",current[n][k])
    print(len(current),"positions,",len(missed),"misses")
    require(not missed,f"Inspect the moving contacts at {missed[:8]}")


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    for arg in ("player","inventory","out"):
        cli.add_argument("--"+arg,type=Path,required=True)
    cli.add_argument("--negative",type=Path)
    args=cli.parse_args()
    check(args.player,args.inventory,args.negative,args.out)
