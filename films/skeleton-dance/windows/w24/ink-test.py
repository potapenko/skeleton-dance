"""Replay each pen control on the print where it failed and its replacement."""
import argparse
from collections import defaultdict
import json
from pathlib import Path
import subprocess

import cv2 as cv
import numpy as np

from survey import END, FFMPEG, START, require, sha256


def examine(picture, rule):
    x, y, r, b = rule["box"]
    patch = picture[y:b, x:r]
    if rule["kind"] == "quiet":
        span = int(np.ptp(patch))
        return span, span <= rule["max_span"]
    require(rule["kind"] == "visibility" and rule["material"] in ("dark", "light")
            and not rule.get("largest"), "Expected a local reading of the pen")
    level = rule["levels"][1]
    pixels = int((patch < level if rule["material"] == "dark" else patch > level).sum())
    low, high = rule["area"]
    return pixels, low <= pixels <= high


def replay(path, controls):
    # Use the same camera grid and area reduction as the editorial sheets.
    wanted = defaultdict(list)
    for item in controls:
        for n in item["frames"]:
            wanted[n].append(item)
    command = FFMPEG + ["-i", path, "-an", "-map", "0:v:0",
        "-vf", "scale=488:360:flags=area,format=bgr24",
        "-fps_mode", "passthrough", "-threads:v", "1", "-f", "rawvideo", "-"]
    readings = defaultdict(list)
    with subprocess.Popen(command, stdout=subprocess.PIPE) as app:
        for n in range(END-START):
            frame = app.stdout.read(360*488*3)
            require(len(frame) == 360*488*3, "Short picture")
            if n not in wanted:
                continue
            image = np.frombuffer(frame, np.uint8).reshape(360, 488, 3)
            grey = cv.cvtColor(image, cv.COLOR_BGR2GRAY)
            for rule in wanted[n]:
                value, ok = examine(grey, rule)
                readings[rule["name"]].append([n+START, value, bool(ok)])
        require(not app.stdout.read(1) and app.wait(timeout=10) == 0, "Extra picture")
    return {"sha256": sha256(path), "readings": readings}


def compare(prior, movie, out, group):
    here = Path(__file__).resolve()
    require(not out.exists() and not out.resolve().is_relative_to(here.parents[4]),
            "Select a fresh private observation")
    spec = json.loads(here.with_name("review.json").read_text())
    # The original chin-and-teeth rule measures colour across three
    # surfaces on every full cycle. Replay only the local pen observations
    # here against the specific earlier take where they failed.
    controls = [r for r in spec["checks"] if r["name"].startswith(group+"-")
                and r["kind"] in ("quiet", "visibility")]
    require(controls and all(r.get("frames") for r in controls), "Missing pen positions")
    evidence = {"controls": controls, "prior": replay(prior, controls), "current": replay(movie, controls)}
    with out.open("x") as f:
        json.dump(evidence, f, indent=1)
    for rule in controls:
        name = rule["name"]
        before, after = [evidence[take]["readings"][name] for take in ("prior", "current")]
        expected = [n+START for n in rule["frames"]]
        require([v[0] for v in before] == [v[0] for v in after] == expected, "Missing return")
        failures = [[n for n, _, good in group if not good] for group in (before, after)]
        print(name, len(before), "views,", len(failures[0]), "earlier misses,", len(failures[1]), "now")
        require(failures[0], f"Original pen fault escaped on {name}")
        require(not failures[1], f"Reopen {name} at {failures[1]}")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for k in ("prior", "movie", "out"):
        cli.add_argument("--"+k, type=Path, required=True)
    cli.add_argument("--group", choices=("ink", "rush", "chin"), default="ink",
                     help="Use the print where the respective ink, approach or chin issue arose.")
    args = cli.parse_args()
    compare(args.prior, args.movie, args.out, args.group)
