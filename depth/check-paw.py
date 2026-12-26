"""Observe the two tips of the rear paw on its one exposed turn."""
import argparse
import os
from pathlib import Path
import shlex
import subprocess as sp
from tempfile import TemporaryDirectory

import numpy as np

from projection import ROOT, TEST
from edition import player, private_module
from media import CPU, LOCAL, compute, packets, sha
from units import DEFAULT, Plan, outside, read, require, within
from windows import select_windows


def read_tip(movie, start, count, scale):
    # Observe the dark silhouette independently of the light claw.
    # Use the same luma conversion on the negative and both full-size prints.
    left, top, width, height = 238, 278, 52, 58
    command = CPU + LOCAL + [movie, "-an", "-map", "0:v:0", "-vf",
        f"trim=start_frame={start},crop={width*scale}:{height*scale}:{left*scale}:{top*scale},format=gray",
        "-frames:v", str(count), "-fps_mode", "passthrough", "-threads:v", "1",
        "-f", "rawvideo", "pipe:1"]
    data = sp.check_output(command, timeout=90)
    images = np.frombuffer(data, np.uint8).reshape(count, height*scale, width*scale)

    def sample(i, l, t, r, b):
        return images[i, (t-top)*scale:(b-top)*scale, (l-left)*scale:(r-left)*scale]
    return sample


def check_turn(source, unit, movies):
    paper = read_tip(source, 6299, 1, 1)
    mark = np.nonzero(paper(0, 267, 330, 278, 331)[0] < 42)[0]
    require(0 < len(mark) <= 3, "Check the point in the photographed turn")
    tip = 267 + .5 + mark.mean()
    old, new = [read_tip(movie, 15762-unit.start, 6, 6) for movie in movies]
    for at, l, y in ((15763, 267, 330), (15764, 264, 321)):
        def dark(view):
            return np.nonzero(view(at-15762, l, y, l+11, y+1)[3] < 42)[0]
        a, b = dark(old), dark(new)
        require(not len(a) and 0 < len(b) < 24, f"Check the turning tip on {at}")
        x = l + (.5+b.mean())/6
        print(at, "lower tip", round(x, 2), "width", round(len(b)/6, 2))
        if at == 15763:
            require(abs(tip-x) < 1.5, "Misplaced rear point")
        else:
            require(2. < tip-x < 6., "The tip has not followed the pad")
    for i, x, y in ((1, 269, 319), (2, 266, 311), (3, 261, 296)):
        # The pale mark must remain in the same place as the paw rises.
        a, b = [s(i, x-2, y-3, x+11, y+6) > 165 for s in (old, new)]
        require(a.sum() > 160 and np.count_nonzero(a ^ b) < .05*a.sum(),
                f"Lost the other claw on {15762+i}")
    for i in (0, 3, 4, 5):
        # The foreleg covers the lower tip before the frontal landing.
        a, b = [s(i, 238, 278, 290, 336).astype(float) for s in (old, new)]
        require(abs(a-b).mean() < .5, f"Changed the overlap on {15762+i}")


def check(source, calibration, packet, earlier, current):
    plan = select_windows(Plan(DEFAULT, source))
    unit = plan.get("w25")
    movies, records = [], []
    for register in (earlier, current):
        root = within(register, unit.name)
        movie = within(root, "picture.mp4")
        info = read(within(root, "render.json"))
        require(info["assignment"] == unit.contract() and not info["rehearsal"]
                and info["candidate"] == sha(movie), "Use complete registered bow prints")
        movies.append(movie)
        records.append(info)
    a, b = records
    require(all(a[k] == b[k] for k in ("before", "colour", "intervals"))
            and a["program"] != b["program"], "Compare the same performance")
    first, last = next((l, r) for l, r in b["intervals"] if l <= 15763 < r)
    left, right = [packets(movie, "v:0") for movie in movies]
    require(len(left) == len(right) == 601 and all(
        first <= n < last or x["data_hash"] == y["data_hash"]
        for n, (x, y) in enumerate(zip(left, right), unit.start)),
        "Changes outside the paw's encoder block")
    check_turn(plan.source, unit, movies)

    # Replay the original isolation checks with the production geometry.
    checker = private_module(unit.folder / "continuity.py")
    require(read(within(packet, "packet.json"))["window"]["assignment"] == unit.contract(),
            "Wrong bow packet")
    cues = list(checker.cues(packet))
    require([c[0] for c in cues] == list(range(15708, 16309)), "Wrong bow times")
    with TemporaryDirectory(prefix="hind-paw-") as tmp:
        root = Path(tmp)
        with player(plan, unit, root, calibration, TEST) as app:
            headers = ["clock.hpp", "press.hpp", "exposure_table.hpp", "program.hpp"]
            flags = shlex.split(sp.check_output(
                ["pkg-config", "--cflags", "--libs", "cairo", "libswscale", "libavutil"],
                timeout=10, text=True))
            exe = root / "continuity"
            compute([os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra",
                     "-Werror", "-O2", "-I", app.parent, "-I", ROOT / "engine",
                     *(arg for h in headers for arg in ("-include", h)),
                     unit.folder / "continuity.cpp", *flags, "-o", exe], 80, small=True)
            checker.run(exe, cues)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for field in ("source", "calibration", "packet", "earlier", "current"):
        cli.add_argument("--" + field, type=Path, required=True)
    opts = cli.parse_args()
    check(opts.source, outside(opts.calibration), outside(opts.packet),
          outside(opts.earlier), outside(opts.current))
