"""Check the exposed obelisk on the travelling roll at native delivery scale."""
import argparse
from pathlib import Path
import subprocess as sp
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "engine"))
from media import CPU, LOCAL, sha
from units import outside, read, require, within


# Upper left of a 50 by 90 camera-unit crop, in delivery pixels, from
# the measured paper positions. Use the same register on all three prints.
# Include the step before a long hold and both senses of the moving roll.
SITES = {
    "w11": ((6392, 254, 448), (6393, 254, 448), (6394, 254, 448),
            (6430, 253, 447), (6488, 255, 444), (6573, 248, 442)),
    "w12": ((7159, 252, 444), (7160, 253, 443), (7161, 253, 443),
            (7192, 253, 443), (7214, 253, 443), (7233, 253, 443),
            (7246, 458, 443), (7271, 2047, 444), (7272, 2124, 443),
            (7273, 2178, 444), (7436, 669, 448), (7437, 746, 449),
            (7438, 803, 451)),
}


def record(base, name):
    directory = within(base, name)
    book, movie = read(within(directory, "render.json")), within(directory, "picture.mp4")
    require(book["assignment"]["id"] == name and book["rehearsal"] is False
            and book["candidate"] == sha(movie), "Use the complete registered " + name)
    return book, movie


def luminance(path, local, x, y, count=1):
    spec = f"extractplanes=y,crop=300:540:{x}:{y}:exact=1"
    raw = sp.check_output(CPU + ["-ss", f"{local/60:.9f}", *LOCAL, path, "-map", "0:v:0",
             "-an", "-vf", spec, "-frames:v", str(count), "-fps_mode", "passthrough",
             "-threads:v", "1", "-pix_fmt", "gray", "-f", "rawvideo", "pipe:1"], timeout=45)
    return np.frombuffer(raw, "u1").reshape(count, 540, 300)


def profile(frame):
    # Average along a level line. The almost uniform pale side and
    # the long diagonal on the front face must both survive.
    side = frame[240:408, 186:204].astype("f")
    line = side.mean(axis=1)
    peak = float(np.max(np.abs(line[4:] - line[:-4])))
    grain = float(side.std(axis=1).mean())
    face = frame[150:398, 78:96].mean(axis=1)
    return peak, grain, float(face[0] - face[-1])


def check(colour, earlier, current):
    for name, sites in SITES.items():
        (base, first), (old, second), (new, third) = [
            record(parent, name) for parent in (colour, earlier, current)]
        require(base["candidate"] == old["colour"] == new["colour"]
                and base["before"] == old["before"] == new["before"]
                and old["assignment"] == base["assignment"] == new["assignment"]
                and old["program"] != new["program"], "Compare the same registered drawing")
        start = base["assignment"]["slots"][0]
        for n, x, y in sites:
            views = [luminance(path, n - start, x, y)[0] for path in (first, second, third)]
            a, b, c = [profile(view) for view in views]
            print(n, "peak steps", *(round(v[0], 3) for v in (a, b, c)),
                  "new grain and fall", round(c[1], 3), round(c[2], 3))
            require(a[0] <= 1. and b[0] >= 2.5, f"Lost the earlier bands at {n}")
            require(c[0] <= 1.25 and c[1] <= 1.0 and 30 <= c[2] <= 39,
                    f"Inspect the obelisk at {n}")
            if n == 7437:
                def jump(v):
                    line = v[731-y:736-y, 921-x:939-x].mean(axis=1)
                    return abs(line[-1] - line[0])
                values = list(map(jump, views))
                print("At 7437 on rows 731 and 735", values)
                require(values[0] < .5 and values[1] >= 2.5 and values[2] <= .75,
                        "Revisit the leading horizontal band")
        if name == "w12":
            run = luminance(third, 7160 - start, 253, 443, 74)
            held = run[:, 240:408, 186:204].astype("f")
            delta = np.abs(np.diff(held, axis=0)).mean(axis=(1, 2))
            print("Largest held step", float(delta.max()), "at", 7161 + int(delta.argmax()))
            require(delta.max() <= 1., "The light moves while the scenery is held")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("colour", "earlier", "current"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    check(*(outside(path) for path in (args.colour, args.earlier, args.current)))
