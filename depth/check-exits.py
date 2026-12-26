"""Read the side exits, the last lift and the dive on the registered prints."""
import argparse
from pathlib import Path
import subprocess as sp
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "engine"))
from media import CPU, LOCAL, packets, sha
from units import outside, read, require, within


# The length of a lit run is measured along the edge in camera units.
# Each member of a moving group can leave the field at a different time.
CONTACTS = {
    "w28": [(17731, "top", 231, 263, 4), (17734, "top", 149, 182, 16)],
    "w29": [(18445, "right", 146, 164, 6), (18450, "bottom", 45, 80, 2),
            (18454, "right", 153, 171, 7), (18457, "right", 163, 175, 2),
            (18474, "right", 153, 172, 7), (18492, "right", 157, 174, 7)],
    "w30": [(18990, "top", 170, 230, 24), (18990, "top", 273, 320, 10),
            (18995, "top", 162, 210, 18), (18995, "top", 255, 270, 3),
            (19000, "top", 193, 229, 2)],
}


def registered(folder, name):
    root = within(folder, name)
    image = within(root, "picture.mp4")
    info = read(within(root, "render.json"))
    require(info["candidate"] == sha(image) and not info["rehearsal"] and
            name == info["assignment"]["id"], "Use a complete registered movie")
    return image, info


def region(path, start, slots, box):
    l, t, r, b = [6*x for x in box]
    seek = "+".join(f"eq(n{chr(92)},{n-start})" for n in slots)
    args = CPU + LOCAL + [path, "-map", "0:v:0", "-an",
           "-vf", f"select={seek},extractplanes=y,crop={r-l}:{b-t}:{l}:{t}",
           "-frames:v", str(len(slots)), "-fps_mode", "passthrough",
           "-threads:v", "1", "-pix_fmt", "gray", "-f", "rawvideo", "pipe:1"]
    data = sp.check_output(args, timeout=135)
    return dict(zip(slots, np.frombuffer(data, np.uint8).reshape(len(slots), b-t, r-l)))


def edges(images, start, cases):
    for side, crop in (("top", (0, 0, 488, 2)), ("bottom", (0, 358, 488, 360)),
                       ("right", (486, 0, 488, 360))):
        slots = sorted({n for n, s, *_ in cases if s == side})
        if not slots:
            continue
        before, current = [region(movie, start, slots, crop) for movie in images]

        def exposed(frame, a, b):
            if side == "right":
                frame = frame.T
            border = frame[:6] if side == "top" else frame[-6:]
            return int((border[:, 6*a:6*b] > 145).any(axis=0).sum())

        for n, edge, a, b, minimum in cases:
            if edge != side:
                continue
            old, new = (exposed(data[n], a, b) for data in (before, current))
            print(n, edge, a, b, "lit lengths", round(old/6, 2), round(new/6, 2))
            require(old < 6*minimum <= new, f"Inspect the moving {edge} cut at {n}")


def solo(images, start):
    # Compare the leading side with all chords on its first eight units.
    # A convex outside arc never retreats inside its own chord.
    slots = [6463, 6466, 6467, 6468]
    earlier, current = [region(movie, start, slots, (175, 0, 250, 32)) for movie in images]

    def retreat(patch):
        light = patch[:49] > 145
        require(np.all(light.sum(axis=1) > 30), "Missing the soloist's forehead")
        x = light.argmax(axis=1)
        return max(float(np.max(x[i:j+1] - np.linspace(x[i], x[j], j-i+1)))
                   for i in range(len(x)-2) for j in range(i+2, len(x)))

    old, new = ([retreat(book[n]) for n in slots] for book in (earlier, current))
    print("Temple recess at the top of the solo jump", old, new)
    require(old[2] >= 4 and max(new) < 1.5, "Check the returning temple")
    require(all(np.array_equal(earlier[n], current[n]) for n in slots[:2]),
            "The approach to the release changed")
    for n in slots[2:]:
        sockets = np.s_[84:174, 48:370]
        require(float(np.abs(earlier[n][sockets].astype(int)-current[n][sockets]).mean()) < .3,
                "Change crossed into a socket")


def turn(images, start):
    # The isolated chip was outside the profile in the clear sky on
    # just two frames. The second observation follows its old velocity.
    sky = [region(movie, start, [11511, 11512], (451, 90, 474, 112)) for movie in images]
    for n, x, y in [(11511, 459, 100), (11512, 464, 97)]:
        patch = np.s_[6*(y-90):6*(y-84), 6*(x-451):6*(x-447)]
        light = [int((frame[n][patch] > 145).sum()) for frame in sky]
        print(n, "separate deposit", light)
        require(light[0] > 300 and light[1] == 0, "Inspect the sky beside the head")

    temples = [region(movie, start, [11703, 11783], (303, 0, 353, 8)) for movie in images]
    for n, side in [(11703, 0), (11783, -1)]:
        def spread(frame):
            boundary = []
            for row in (0, 12):
                white = np.flatnonzero(frame[n][row] > 145)
                require(len(white) > 90, f"Missing upper contour at {n}")
                boundary.append(int(white[side]))
            return abs(boundary[0]-boundary[1])
        widths = [spread(frame) for frame in temples]
        print(n, "temple displacement at two units", widths)
        require(widths[0] < 7 <= widths[1], "Vertical corner on a descending crown")


def compare_blocks(earlier, movie, current, turns):
    prior, damaged = registered(earlier, current["assignment"]["id"])
    require(all(damaged[k] == current[k] for k in ("assignment", "before", "colour", "intervals"))
            and damaged["program"] != current["program"], "Use both versions of this depth take")
    first, stop = current["assignment"]["slots"]
    blocks = [(l, r) for l, r in current["intervals"] if any(l <= n < r for n in turns)]
    left, right = [packets(path, "v:0") for path in (prior, movie)]
    require(len(left) == len(right) == stop-first and all(
        a["data_hash"] == b["data_hash"] or any(l <= n < r for l, r in blocks)
        for n, (a, b) in enumerate(zip(left, right), first)),
        "The correction crossed into another block")
    return prior, first


def lifted_profile(earlier, movie, current):
    prior, first = compare_blocks(earlier, movie, current,
                                  (17731, *range(17736, 17750), *range(17816, 17867)))
    slots = [17730, 17731, 17732, 17733]
    a, b = [region(path, first, slots, (268, 0, 336, 43)) for path in (prior, movie)]
    def crest(frame):
        head = frame[:, 6*9:6*60] > 145
        rows = np.flatnonzero(head.sum(axis=1) > 5)
        require(len(rows) > 18, "Missing the descending head")
        first_row = rows[0]
        return int(first_row), int(head[first_row+18].sum())
    start, release, middle, end = [crest(b[n]) for n in slots]
    before = crest(a[17731])
    print("Top row and span three units below the apex", before, start, release, middle, end)
    require(before[0] == start[0] == 0 and before[1] > 30*6 and
            0 < release[0] < middle[0] < end[0] and
            16*6 < release[1] < 29*6, "Check the upper arc as the head leaves the gate")
    for n in (17730, 17732, 17733):
        require(np.abs(a[n].astype(float)-b[n]).mean() < .45,
                f"Moved a neighbour of the lifted profile at {n}")
    falling_hands(prior, movie, first)
    wing_contact(prior, movie, first)


def separation(values):
    spans = np.flatnonzero(np.diff(np.r_[0, values, 0])).reshape(-1, 2)
    return spans[spans[:, 1]-spans[:, 0] >= 4]


def falling_hands(prior, movie, first):
    slots = list(range(17735, 17750))
    before, after = [region(path, first, slots, (112, 0, 328, 90)) for path in (prior, movie)]

    def fingers(n, frame):
        if n <= 17744:
            # The fourth tip is shorter on the first rising hand.
            radius = 28. if n <= 17737 else 30.5
            x, y = (278, 44) if n == 17744 else (286, 54)
            angles = np.deg2rad(np.arange(-98., -18., .125))
            u = (6*(x-112+radius*np.cos(angles))).astype(int)
            v = (6*(y+radius*np.sin(angles))).astype(int)
            line = frame[v, u]
        else:
            x = 266 if n == 17749 else 286
            line = frame[5*6:45*6, (x-112)*6+3]
        return len(separation(line > 145))

    previous, current = [[fingers(n, sheet[n]) for n in slots] for sheet in (before, after)]
    print("Separate right fingers from 17735", previous, current)
    require(max(previous[3:12]) < 4 and set(current) == {4},
            "Check the four fingers as the hand turns")

    def reach(frame):
        l = frame[16*6:24*6, 12*6:22*6] > 145
        # The pale bevel behind the returning right wrist was already
        # lit in the older print. Only the shaft has a narrow ink rim
        # on both sides of each transverse section.
        shaft = 0
        for row in frame[55*6:70*6, 154*6:169*6]:
            for a, b in separation(row > 145):
                if (b-a >= 12 and (row[max(0, a-6):a] < 60).sum() >= 2
                        and (row[b:b+6] < 60).sum() >= 2):
                    shaft += b-a
        spread = frame[:27*6, 32*6+3] > 145
        return int(l.sum()), int(shaft), len(separation(spread))
    old, new = reach(before[17744]), reach(after[17744])
    print("Wrist contacts and left spread", old, new)
    require(old[0] < 20*36 and old[1] == 0 and new[0] > 40*36 and new[1] > 55*36
            and new[2] == 4, "Check both wrists as the ankle passes")
    # A clean dome is exposed between the lifted feet. The earlier
    # drawing dragged this part of the head away with the leg.
    light = [(s[17744][42*6:53*6, 55*6:77*6] > 145).mean() for s in (before, after)]
    print("Exposed dome", light)
    require(light[0] < .10 and light[1] > .85, "Missing forehead between the feet")


def wing_contact(prior, movie, first):
    frames = [17855, 17856, 17857]
    a, b = [region(path, first, frames, (0, 90, 16, 164)) for path in (prior, movie)]
    def covered(field):
        return [int((field[n][23*6:63*6, :6].reshape(40, 36).mean(axis=1) < 65).sum())
                for n in frames]
    old, new = covered(a), covered(b)
    print("Dark wing on the left border", old, new)
    require(old[1] == 0 and new[:2] == [40, 40] and new[2] == old[2],
            "Inspect wing contact and the feather openings on release")


def sockets(lift, movie, current):
    """Keep the returning bridge with the skull and the eye behind the leg."""
    prior, start = compare_blocks(lift, movie, current, range(17742, 17747))
    slots = list(range(17741, 17748))
    a, b = [region(path, start, slots, (168, 42, 232, 97)) for path in (prior, movie)]

    def crop(frame, x, y, w, h):
        l, t, width, height = (round(6*v) for v in (x-168, y-42, w, h))
        return frame[t:t+height, l:l+width]

    # On the turn only a narrow band remains visible above the shin.
    for n, box in ((17742, (208, 80, 9, 3)), (17743, (208, 81, 10, 4)),
                   (17744, (199, 79, 4, 1)), (17745, (188, 60.5, 4, .5)),
                   (17746, (187, 60, 4, .5))):
        light = [float(np.median(crop(f[n], *box))) for f in (a, b)]
        print(n, "exposed hollow", light)
        require(light[1] < 39 < light[0], f"Light passing through the cheek at {n}")
    for n, x, y in ((17742, 207, 75.5), (17743, 207, 76.75)):
        patch = crop(b[n], x-2., y-1.5, 4., 3.)
        require((patch > 145).sum() >= 36, "Missing the small bridge under the ankle")
        for u, v in ((208, 82), (211, 83)):
            levels = [int(np.median(crop(f[n], u-1, v-1, 3, 3))) for f in (a, b)]
            print(n, u, v, "far edge", levels)
            require(levels[1] < 39 < levels[0], "The far socket still exposes the ground")
    # Its old position lay inside the near eye and then on open sky.
    for n, x, y in ((17742, 199., 74.5), (17744, 223.5, 85.5)):
        counts = [int((crop(f[n], x-1., y-1., 2., 2.) > 145).sum()) for f in (a, b)]
        print(n, "detached light", counts)
        require(counts[0] > 36 and counts[1] == 0, "Loose bridge on the passing leg")
    for n in (17741, 17747):
        require(np.abs(a[n].astype(float)-b[n]).mean() < .45,
                f"Moved the adjoining cheek at {n}")


def half_steps(earlier, movie, current, before_rail):
    """The returning left pair shares the elbow and the two long toe ends."""
    turns = (18457, 18477, 18495)
    # The same take also restores the three held frames of the
    # descending chest, checked across the splice in check-dive.py.
    # Compare packet hashes with the light held fixed. Read the
    # actual shoulder, hand and foot from the final print below.
    proof, note = registered(before_rail, "w29") if before_rail else (movie, current)
    if before_rail:
        require(note["program"] != current["program"] and
                all(note[k] == current[k] for k in ("assignment", "before", "colour", "intervals")),
                "Expected the two matching versions of the returning pair")
    prior, first = compare_blocks(earlier, proof, note, (*turns, 18986, 18987, 18988))
    slots = [n+j for n in turns for j in (-1, 0, 1)]
    before, after = [region(path, first, slots, (0, 108, 176, 308)) for path in (prior, movie)]

    def crop(frame, l, t, r, b):
        return frame[6*(t-108):6*(b-108), 6*l:6*r]

    def streaks(frame, l, r, y):
        return len(separation(crop(frame, l, y, r, y+1)[3] > 145))

    for n in turns:
        a, b = before[n], after[n]
        for j in (-1, 1):
            require(np.abs(before[n+j].astype(float)-after[n+j]).mean() < .45,
                    f"Changed neighbouring pose at {n+j}")
        faces = [crop(frame, 15, 129, 49, 177) for frame in (a, b)]
        require(faces[0].std() > 24 and np.abs(faces[0].astype(float)-faces[1]).mean() < .6,
                f"Changed the arriving temple at {n}")
        if n != turns[-1]:
            arms = [crop(frame, 67, 183, 95, 204) > 145 for frame in (a, b)]
            shoulder = crop(b, 61, 166, 77, 175) > 145
            fingers = [streaks(b, 68, 92, y) for y in (224, 225, 226)]
            print(n, "forearm pixels", *(int(x.sum()) for x in arms), "finger runs", fingers)
            require(not arms[0].any() and arms[1].sum() > 40*36 and arms[1].any(1).all()
                    and shoulder.sum() > 30*36 and min(fingers) >= 4,
                    f"Check the shoulder, forearm and hand together at {n}")
        else:
            foot = [crop(frame, 88, 268, 107, 284) > 145 for frame in (a, b)]
            toes = [streaks(b, 84, 108, y) for y in (272, 274)]
            print(n, "lifted foot pixels", *(int(x.sum()) for x in foot), "toe runs", toes)
            require(not foot[0].any() and foot[1].sum() > 85*36 and min(toes) >= 3,
                    "Check both long tips and the short inner bone")


def test(name, earlier, final, first_depth, first_lift, before_rail):
    a, old = registered(earlier, name)
    b, new = registered(final, name)
    require(old["assignment"] == new["assignment"] and old["before"] == new["before"]
            and old["candidate"] != new["candidate"], "The two prints do not match")
    start = new["assignment"]["slots"][0]
    if name in ("w11", "w19"):
        require(old["colour"] == new["colour"], "Use the same colour source for both profiles")
        (solo if name == "w11" else turn)((a, b), start)
    else:
        require(old["candidate"] == new["colour"], "Use the bound ordinary colour version")
        edges((a, b), start, CONTACTS[name])
    if name in ("w28", "w29"):
        require(first_depth is not None, "Include the first depth projection")
        if name == "w28":
            lifted_profile(outside(first_depth), b, new)
            if first_lift:
                sockets(outside(first_lift), b, new)
        else:
            half_steps(outside(first_depth), b, new, outside(before_rail) if before_rail else None)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("name", choices=["w11", "w19", *CONTACTS])
    cli.add_argument("--earlier", type=Path, required=True)
    cli.add_argument("--current", type=Path, required=True)
    cli.add_argument("--first-depth", type=Path)
    cli.add_argument("--first-lift", type=Path)
    cli.add_argument("--before-rail", type=Path)
    args = cli.parse_args()
    test(args.name, outside(args.earlier), outside(args.current), args.first_depth,
         args.first_lift, args.before_rail)
