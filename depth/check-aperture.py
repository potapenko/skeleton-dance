"""Register clipped and fully visible profiles on the actual depth movies."""
import argparse
from pathlib import Path
import subprocess as sp
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "engine"))
from media import CPU, LOCAL, sha, packets
from units import outside, read, require, within


# Global film slots with a measured, straight closure still in the frame.
# Interleave real releases so a frozen tip cannot pass the contact check.
RIGHT = (11656, 11658, 11660, 11663, 11678, 11680, 11696, 11698, 11718,
         11736, 11738, 11758, 11760, 11776, 11778, 11798)
LEFT = (11896, 11898, 11918, 11920, 11936, 11938, 11958, 11960,
        11976, 11978, 11998, 12000, 12038)
TOP = {
    "w11": [(6463, 185, 245), (6467, 185, 245)],
    "w18": [(10865, 0, 488), (10867, 0, 488)],
    "w19": [(n, 300, 357) for n in RIGHT] + [(n, 114, 176) for n in LEFT],
    "w20": [(n, 252, 316) for n in (12233, 12273, 12313, 12393, 12433,
                                    12552, 12554, 12592, 12594, 12632, 12634)],
    "w21": [(n, 159, 217) for n in (12872, 12874, 12912, 12914, 13034,
                                    13074, 13194, 13234, 13274)],
}
RELEASE = {
    "w11": [(6460, 185, 245), (6470, 185, 245)],
    "w18": [(10864, 0, 488), (10870, 0, 488)],
    "w19": [(11665, 300, 357), (11666, 300, 357)],
    "w20": [(12309, 252, 316), (12316, 252, 316)],
    "w21": [(12876, 159, 217), (13037, 159, 217)],
}


def shot(folder, key):
    root = within(folder, key)
    book = read(within(root, "render.json"))
    movie = within(root, "picture.mp4")
    require(book["candidate"] == sha(movie) and book["rehearsal"] is False
            and book["assignment"]["id"] == key, "Stale or partial projection")
    return movie, book


def strip(movie, first, frames):
    # Read the first sixteen original rows at full delivery scale. Use
    # the native luma plane and the actual frame number, without seeking
    # across a presentation-time rounding boundary.
    frames = sorted(set(frames))
    select = "+".join(f"eq(n{chr(92)},{n-first})" for n in frames)
    cmd = CPU + LOCAL + [movie, "-an", "-map", "0:v:0", "-vf",
          f"select={select},extractplanes=y,crop=2928:96:0:0",
          "-frames:v", str(len(frames)), "-fps_mode", "passthrough",
          "-threads:v", "1", "-pix_fmt", "gray", "-f", "rawvideo", "pipe:1"]
    rows = sp.check_output(cmd, timeout=120)
    return dict(zip(frames, np.frombuffer(rows, "u1").reshape(len(frames), 96, 2928)))


def first_row(image, x, right):
    white = image[:, x*6:right*6] > 145
    hits = np.flatnonzero(white.sum(axis=1) > 6)
    return int(hits[0]) if len(hits) else 96


def side_contacts(movie, first):
    # Follow the exposed ribs and the pelvis at both sides. During an
    # exit the two dancers travel in opposite directions on the same beat.
    controls = [(11513, 171, 204, 210, 223), (11516, 170, 201, 161, 193),
                (11521, 186, 218, 129, 161)]
    select = "+".join(f"eq(n{chr(92)},{n-first})" for n, *_ in controls)
    cmd = CPU + LOCAL + [movie, "-an", "-map", "0:v:0", "-vf",
          f"select={select},extractplanes=y,crop=2928:600:0:750",
          "-frames:v", str(len(controls)), "-fps_mode", "passthrough",
          "-threads:v", "1", "-pix_fmt", "gray", "-f", "rawvideo", "pipe:1"]
    raw = sp.check_output(cmd, timeout=120)
    panels = np.frombuffer(raw, "u1").reshape(len(controls), 600, 2928)
    return [(n, first_row(panel.T[:96], a-125, b-125),
             first_row(panel.T[::-1][:96], c-125, d-125))
            for panel, (n, a, b, c, d) in zip(panels, controls)]


def crowns(sequence):
    # Each head is different. Check the span three drawing units below
    # its own crest on the cropped pose, the release and the complete pose.
    for l, r in ((58, 115), (119, 171), (293, 349), (351, 408)):
        offsets, spans = [], []
        for n in (10868, 10869, 10870):
            image = sequence[n]
            row = first_row(image, l, r)
            require(row + 18 < len(image), f"Missing crown at {n}, x{l}")
            offsets.append(row)
            spans.append(int((image[row + 18, l*6:r*6] > 145).sum()))
        print("Crown", l, "first rows", offsets, "widths", [round(x/6, 2) for x in spans])
        require(offsets[0] < offsets[1] < offsets[2], f"Displaced return at x{l}")
        require(.86 * min(spans[0], spans[2]) <= spans[1] <= 1.10 * max(spans[0], spans[2]),
                f"Compressed or enlarged crown at x{l}")


def compare_crest(earlier, current, printed, revised):
    # Frame 10869 is the last in its encoder block. All other packets
    # should survive byte for byte, including the two half-visible poses.
    prev, info = shot(earlier, "w18")
    require(all(info[k] == printed[k] for k in ("assignment", "before", "colour", "intervals")),
            "Unrelated return comparison")
    start = printed["assignment"]["slots"][0]
    a, b = (packets(p, "v:0") for p in (prev, current))
    require(len(a) == len(b) == printed["assignment"]["slots"][1] - start and
            [n for n, (x, y) in enumerate(zip(a, b), start) if x["data_hash"] != y["data_hash"]]
            == [10869], "Changed neighbouring drawings on the return")
    narrow = strip(prev, start, [10868, 10869, 10870])
    try:
        crowns(narrow)
    except ValueError as error:
        if "Compressed or enlarged crown" not in str(error):
            raise
        print("Earlier issue reproduced", error)
    else:
        raise ValueError("The narrower return was not detected")
    require(np.array_equal(narrow[10868], revised[10868]) and
            np.array_equal(narrow[10870], revised[10870]), "Changed a neighbouring crown")


def check(before, after, key, pointed=None):
    previous, locked = shot(before, key)
    current, printed = shot(after, key)
    require(locked["assignment"] == printed["assignment"] and
            locked["before"] == printed["before"] and locked["colour"] == printed["colour"]
            and locked["program"] != printed["program"], "Compare the same drawings")
    positions = [n for n, _, _ in TOP[key] + RELEASE[key]]
    if key == "w18":
        positions += [10866, 10868, 10869]
    if key == "w19":
        positions += [11664]
    origin = printed["assignment"]["slots"][0]
    earlier, revised = (strip(m, origin, positions) for m in (previous, current))
    gaps = [(n, first_row(earlier[n], l, r), first_row(revised[n], l, r))
            for n, l, r in TOP[key]]
    print(key, "first lit row, before and after", gaps)
    require(any(a >= 6 for _, a, _ in gaps), "No earlier floating closure")
    require(all(b < 6 for _, _, b in gaps), "Lost the top of a cropped pose")
    for n, l, r in RELEASE[key]:
        require(first_row(revised[n], l, r) >= 6, f"Unexpected contact at {n}")
    if key == "w18":
        crowns(revised)
        if pointed is not None:
            compare_crest(pointed, current, printed, revised)
        counts = [int((revised[n][:6] > 145).sum()) for n in range(10865, 10870)]
        print("Four heads across the leap", counts)
        require(0 < counts[0] < counts[1] and counts[2] > counts[3] > counts[4] == 0,
                "Inspect the partial crowns on the upward and returning paths")
        require(first_row(revised[10869], 0, 488) < first_row(revised[10870], 0, 488),
                "The rounded heads did not clear the frame in order")
    if key == "w19":
        require(0 < first_row(revised[11664], 300, 357) < first_row(revised[11665], 300, 357),
                "The round release became a piece of the aperture")
        sides = [side_contacts(m, origin) for m in (previous, current)]
        print("Left and right border clearance before and after", sides)
        require(all(min(l, r) >= 6 for _, l, r in sides[0]),
                "Missing the earlier moving side cuts")
        require(all(max(l, r) < 6 for _, l, r in sides[1]),
                "Detached rib or pelvis at a side exit")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("window", choices=TOP.keys())
    parser.add_argument("--earlier", required=True, type=Path)
    parser.add_argument("--current", required=True, type=Path)
    parser.add_argument("--pointed", type=Path, help="Earlier w18 with the narrow return")
    args = parser.parse_args()
    check(outside(args.earlier), outside(args.current), args.window,
          outside(args.pointed) if args.pointed else None)
