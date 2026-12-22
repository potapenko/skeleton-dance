"""Record two-sided ink/ivory runs from the negative before projection.

Measure both faces, two rib fields, wrists and toes in the local frames of
their attachments. Coordinates are in camera pixels, never registered to
a candidate. Count only separated bands intersecting the given transect.
"""
import csv
import json
from pathlib import Path

from survey import FIRST, END, W, H, clock, read_score, original, tones, cv, np
from tempfile import TemporaryDirectory
import argparse


def samples(p):
    def across(a, b, t, half):
        v = b-a
        v = v / max(1., np.linalg.norm(v))
        normal = np.array([-v[1], v[0]])
        return a + t*(b-a), normal, half

    # The sockets and mouth are evaluated left and right independently.
    for start, stop, tag, width in ((0, 1, "face", 22), (1, 2, "ribs", 22)):
        for step in range(6):
            phase = (.20 + .16*step) if start == 0 else (.56 + .16*step)
            yield tag, step, across(p[start], p[stop], phase, width)
    for i, tag in ((4, "hand-a"), (7, "hand-b"), (10, "foot-a"), (13, "foot-b")):
        for step, phase in enumerate((.25, .45, .60, .75, .85)):
            yield tag, step, across(p[i+1], p[i+2], phase, 16 if i < 10 else 12)
    for side in (-1, 1):
        middle, horiz, _ = across(p[1], p[2], 1., 24)
        down = np.array([horiz[1], -horiz[0]])
        yield "rib-side", side, (middle + side*9*horiz, down, 26)


def transect(image, center, direction, span, level):
    along = np.arange(-span, span+.01, .25)
    points = center+along[:, None]*direction
    x, y = points.T
    good = (x >= .5) & (x < W-.5) & (y >= .5) & (y < H-.5)
    values = cv.remap(image, (points[None]-.5).astype(np.float32),
                      None, cv.INTER_CUBIC)[0]
    out = {}
    for material, match in (("light", values >= level), ("dark", values < level)):
        edges = np.flatnonzero(np.diff(np.r_[False, match & good, False]))
        out[material] = [[float(along[i]), float(along[j-1]+.25)]
                         for i, j in edges.reshape(-1, 2) if j-i >= 3]
    return out


def inventory(packet, study, dest):
    with TemporaryDirectory() as temp, dest.open("x") as output:
        frames = original(packet, temp)
        poses = read_score(study / "survey.txt")
        with (packet / "timeline.csv").open() as f:
            slots = {int(row["source_drawing"]): int(row["film_start"])
                     for row in csv.DictReader(f)}
        from survey import readings
        delta = {d: xy for _, offsets, _ in readings(frames, poses)
                 for d, xy in offsets.items()}
        for d in range(FIRST, END+1):
            k, change = clock(d)
            joints = poses[k][::-1 if change else 1] + np.array(delta[d])
            source = frames[d-FIRST]
            for actor, (pose, value) in enumerate(zip(joints, tones(source, joints))):
                for part, step, (c, u, width) in samples(pose):
                    cut = .59*float(value)
                    bands = transect(source, c, u, width, cut)
                    row = dict(drawing=d, start=slots[d], actor=("partner", "carrier")[actor],
                               pose=k, part=part, section=step, centre=c.round(2).tolist(),
                               axis=u.round(4).tolist(), level=round(cut, 2),
                               light_count=len(bands["light"]), dark_count=len(bands["dark"]),
                               **bands)
                    print(json.dumps(row, separators=(",", ":")), file=output)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for arg in ("packet", "study", "dest"):
        cli.add_argument(arg, type=Path)
    args = cli.parse_args()
    inventory(args.packet, args.study, args.dest)
