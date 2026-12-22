"""Test the interior of each distinct projected piece through all 961 slots.

The drawing answers a different question from the camera comparison. It
locates the internal marks, including moving gaps that do not exist in the
left photographic key. Check those sites in a new decode of the print.
"""
import argparse
from pathlib import Path
import json
import subprocess

import cv2 as cv
import numpy as np

from survey import START, END, FFMPEG, require, sha256

H, W = 720, 976


def witnesses(region):
    # Work at twice the original camera size. Insist on an interior, away
    # from the half-covered edge. Tiny tips get a separate subpixel reading
    # on the measured shaft in readback.py.
    crop = cv.erode(region, np.ones((3, 3), np.uint8))
    n, labels, stats, _ = cv.connectedComponentsWithStats(crop, connectivity=4)
    if n == 1:
        return []
    distance = cv.distanceTransform(region, cv.DIST_L2, 5)
    spots = []
    for i in range(1, n):
        x, y, w, h, area = stats[i].tolist()
        if not area:
            continue
        clip = np.s_[y:y+h,x:x+w]
        _, _, _, (u,v) = cv.minMaxLoc(distance[clip], mask=np.uint8(labels[clip] == i))
        spots.append((x+u, y+v))
    return spots


def controls(player, samples):
    result = []
    with subprocess.Popen([player, str(H), "unlit"], stdin=subprocess.PIPE,
                          stdout=subprocess.PIPE) as proc:
        for row in samples:
            for step in range(row["end"] - row["first"]):
                proc.stdin.write(f"{row['drawing']} {step}\n".encode())
                proc.stdin.flush()
                image = proc.stdout.read(H*W*4)
                require(len(image) == H*W*4, "Incomplete unlit observation")
                grey = np.frombuffer(image, np.uint8).reshape(H,W,4)[:,:,0]
                # Each coordinate fits in 16 bits on this grid. Keep
                # every witness when replaying the two full prints.
                lights = np.asarray(witnesses(np.uint8(grey >= 179)), dtype=np.uint16)
                ink = np.asarray(witnesses(np.uint8(grey <= 62)), dtype=np.uint16)
                result.append((lights, ink))
        proc.stdin.close()
        require(proc.wait(timeout=15) == 0, "Failed to read the unlit performance")
    require(len(result) == END-START and all(len(a) and len(b) for a,b in result), "Empty exposure")
    return result


def replay(movie, events):
    command = FFMPEG+["-i",movie,"-map","0:v:0","-an","-vf",
        f"scale={W}:{H}:flags=area,format=gray","-threads:v","1",
        "-fps_mode","passthrough","-f","rawvideo","-"]
    misses = []
    total = 0
    with subprocess.Popen(command,stdout=subprocess.PIPE) as reader:
        for n,(light,ink) in enumerate(events,START):
            plane = reader.stdout.read(H*W)
            require(len(plane) == H*W, "Incomplete print")
            grey = np.frombuffer(plane,np.uint8).reshape(H,W)
            for name,points in (("bone",light), ("ink",ink)):
                total += len(points)
                x,y = points.T
                values = grey[y,x]
                failed = values < 137 if name=="bone" else values > 89
                for i in np.flatnonzero(failed):
                    misses.append([n,name,int(x[i]),int(y[i]),int(values[i])])
        require(not reader.stdout.read(1) and reader.wait(timeout=10)==0, "Wrong frame count")
    return dict(total=total, misses=misses, movie=sha256(movie))


def check(player,inventory,baseline,movie,out):
    require(not out.exists() and not out.resolve().is_relative_to(Path(__file__).resolve().parents[4]),
            "Select a new private record")
    data = json.loads(inventory.read_text())
    events = controls(player, data["samples"])
    result = {"grid":[W,H], "positions":"zero-based from upper left",
              "book":data["sha256"], "slots":[START,END],
              "counts":[[len(a),len(b)] for a,b in events]}
    for name,path in (("earlier",baseline),("current",movie)):
        row = replay(path, events)
        result[name] = row
        print(name, row["total"], "observations,", len(row["misses"]), "disagreements")
        print(row["misses"][:6])
    with out.open("x") as f:
        json.dump(result,f,separators=(",",":"))
    require(not result["current"]["misses"],"Review lost marks in the current print")


if __name__=="__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ("player","inventory","baseline","movie","out"):
        cli.add_argument("--"+name,type=Path,required=True)
    args = cli.parse_args()
    check(args.player,args.inventory,args.baseline,args.movie,args.out)
