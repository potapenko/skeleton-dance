"""Follow the two fans and the visible set through the final descent."""
import argparse
from pathlib import Path
import subprocess as sp

import cv2 as cv
import numpy as np

from edition import private_module
from media import CPU, LOCAL, packets, sha
from units import outside, read, require, within

strokes = private_module(Path(__file__).with_name("check-strokes.py"))
S = 6
LEFT = 96
FRAME = (LEFT, 0, 244, 328)


def photograph(packet):
    """Read the dim filament from the supplied exposures, independently of the grade."""
    receipt = read(within(packet, "packet.json"))
    source = within(packet, "original.mkv")
    require(receipt["window"]["assignment"]["id"] == "w30"
            and receipt["window"]["context"] == [7576, 7936]
            and sha(source) == receipt["files"]["original.mkv"],
            "Use the original last-bone packet")
    cmd = CPU + LOCAL + [source, "-an", "-vf", "trim=start_frame=21,format=gray",
                         "-frames:v", "2", "-fps_mode", "passthrough", "-threads:v", "1",
                         "-f", "rawvideo", "pipe:1"]
    frames = np.frombuffer(sp.check_output(cmd, timeout=30), "u1").reshape(2, 360, 488)
    for d, image in enumerate(frames, 7597):
        profile = image[:, 191].astype(int)
        peaks = [max(profile[140:142]), max(profile[144:146]), profile[147]]
        require(min(peaks) >= 110 and max(profile[143], profile[146]) < 85
                and image[139, 199] > 175 and image[144, 199] > 140
                and image[147, 199] < 80, f"Check the shorter third end on {d}")
        print(d, "photographed centres", *peaks, "valleys", profile[143], profile[146])


def cut(frame, box):
    l, t, r, b = box
    return frame[t*S:b*S, (l-LEFT)*S:(r-LEFT)*S]


def complete(frame, box, across):
    """Count connected strokes spanning the entire common length of a fan."""
    region = cut(frame, box)
    if across:
        region = region.T
    _, _, data, _ = cv.connectedComponentsWithStats(np.uint8(region > 145), connectivity=8)
    return int(np.sum(data[1:, cv.CC_STAT_HEIGHT] == len(region)))


def fingers(old, new):
    # Follow the common length first. The outside third finger in
    # 7597 ends before the other two. Its far side is tested again.
    def span(a, stop, box, count, across=True, missed=True):
        for n in range(a, stop):
            if missed:
                require(complete(old[n], box, across) != count,
                        f"Missing the earlier loss at {n} in {box}")
            require(complete(new[n], box, across) == count,
                    f"Follow {count} connected edges at {n} in {box}")

    span(18992, 18995, (139, 156, 155, 178), 3, False)
    span(18992, 18995, (218, 37, 229, 55), 3)
    span(18992, 18995, (193, 94, 199, 115), 3)
    span(18996, 19000, (201, 21, 209, 34), 1, False)
    span(18996, 19000, (111, 164, 124, 174), 3, False)
    span(18996, 19000, (140, 198, 154, 214), 3, False)
    span(18996, 19000, (184, 118, 188, 134), 3)
    span(19001, 19005, (191, 79, 206, 96), 3)
    span(19001, 19005, (188, 143, 204, 163), 3)
    span(19001, 19005, (147, 135, 160, 146), 3, False)
    span(19007, 19010, (189, 175, 203, 194), 3)
    span(19007, 19010, (148, 170, 164, 179), 3, False)
    span(19007, 19010, (190, 108, 204, 124), 3, missed=False)
    span(19010, 19011, (189, 124, 200, 139), 3, missed=False)
    span(19011, 19015, (146, 69, 163, 84), 3, False)
    span(19011, 19015, (187, 136, 197, 150), 3)
    span(19011, 19015, (198, 136, 203, 150), 2)
    span(19011, 19015, (193, 202, 202, 221), 3)
    span(19015, 19016, (187, 144, 196, 161), 3)
    span(19015, 19016, (198, 137, 203, 161), 2)
    span(19016, 19017, (185, 138, 202, 157), 3)
    span(19017, 19020, (185, 144, 202, 161), 3, missed=False)
    span(19020, 19021, (186, 159, 199, 180), 3, missed=False)
    # The two lit ends visible on 7601 share their base. Only the
    # exposed part past the division has two separate cores.
    span(19021, 19022, (185, 179, 195, 196), 2, missed=False)
    span(19022, 19025, (182, 197, 195, 210), 2, missed=False)
    span(19022, 19025, (135, 119, 152, 139), 3, False)
    span(19026, 19030, (175, 242, 186, 263), 3, missed=False)
    span(19031, 19032, (155, 287, 180, 300), 3, False)
    span(19032, 19035, (156, 308, 177, 320), 3, False, False)
    # The lower group crosses the rear lip while the other hand
    # turns over. Their paths must stay independent at the crossing.
    for frame in (old[19030], new[19030]):
        for x in (162, 165):
            mark = cut(frame, (x, 285, x+1, 296)).mean(axis=1) > 160
            rows = np.flatnonzero(mark)
            require(len(rows) >= 34 and rows[0] <= 20 and np.all(np.diff(rows) == 1),
                    f"Flattened lower joint on 19030 at {x}")


def register(frame, x, top, bottom):
    profile = cut(frame, (x, top, x+1, bottom)).mean(axis=1)
    bands = np.flatnonzero(np.diff(np.r_[False, profile > 145, False])).reshape(-1, 2)
    # A band entering from above belongs to the bent arm or to the
    # piece of rail in the old print. Require both edges of the digit.
    bands = bands[(bands[:, 0] > 0) & (bands[:, 1] < len(profile))]
    return bands.mean(axis=1)/S+top


def motion(old, new):
    for n in range(19001, 19006):
        box = (208, 0, 238, 2)
        require(cut(old[n], box).max() < 145 and np.count_nonzero(cut(new[n], box) > 145) > 90,
                f"Lost the diagonal at the upper aperture on {n}")
    require(cut(new[19007], (159, 0, 219, 7)).max() < 145, "Tips must clear the frame")
    for n in range(19011, 19015):
        centre = register(new[n], 191, 136, 150)
        require(len(centre) == 3 and max(abs(centre - [141., 145., 147.7])) < .85
                and len(register(new[n], 199, 136, 150)) == 2, "Check the two ink gaps")
    # The wrist is slower than the spine for three slots. At the
    # change of drawing the old leading arc briefly travelled back up.
    before, after = [np.array([register(f[n], 191, 137, 161)[0]
                               for n in range(19014, 19018)]) for f in (old, new)]
    print("Leading edge", before, after)
    require(min(np.diff(before)) < -5 and min(np.diff(after)) > 2
            and max(np.diff(after)) < 4.4, "Reversal in the folding wrist")


def fixed_set(old, new, movie):
    """A rail behind the hand must agree with itself after the hand has passed."""
    clear = strokes.window(movie, 19107, 19108, FRAME)[19107]
    # On the fractions, follow where the old programme put each false
    # patch. In the new print compare it with the uncovered set at that
    # screen position. At 19020 the real forearm covers the right half
    # of the former patch. Its left end still exposes the rail.
    marks = [
        (18996, 19000, [(170.4, 126.6)]),
        (19000, 19001, [(169.6, 143.6)]),
        (19001, 19005, [(156.1, 176.9), (104.6, 126.1)]),
        (19005, 19006, [(156.6, 188.1), (104.9, 137.1)]),
        (19006, 19007, [(160.4, 149.6), (166.6, 157.1), (186.9, 119.4), (176.4, 118.6)]),
        (19007, 19010, [(160.9, 160.9), (166.9, 167.9), (185.6, 128.9), (175.1, 128.4)]),
        (19010, 19011, [(159.4, 178.1), (165.6, 185.6), (182.6, 144.4), (171.9, 143.6)]),
        (19011, 19015, [(191.4, 128.1), (160.4, 169.9), (124.6, 160.4), (122.4, 164.1)]),
        (19015, 19016, [(187.4, 137.9)]), (19016, 19017, [(185.1, 118.1)]),
        (19017, 19020, [(158.1, 164.1), (190.6, 127.1), (154.4, 125.9), (166.6, 202.9),
                        (171.9, 126.4), (155.9, 180.6), (133.9, 134.9), (125.4, 157.6)]),
        (19020, 19021, [(156.9, 171.9), (182.5, 135.8)]),
        (19022, 19025, [(152.6, 195.9), (150.9, 202.1), (164.4, 160.4)]),
    ]
    errors = []
    for first, end, points in marks:
        for n in range(first, end):
            for x, y in points:
                u, v = int((x-LEFT)*S), int(y*S)
                patch = np.s_[v-1:v+2, u-1:u+2]
                a, b, c = [float(np.median(img[patch])) for img in (old[n], new[n], clear)]
                errors.append(abs(b-c))
                require(a > 200 and a-c > 30 and abs(b-c) < 9,
                        f"Check rail, trunk or stone at {n}, {x}, {y}: {a}, {b}, {c}")
    print(len(errors), "exposed set positions, largest difference", max(errors))
    arm = cut(new[19020], (187, 134, 192, 139))
    require(np.count_nonzero(arm > 175) > S*S*6, "Keep the forearm over the rail")
    # A source survey which excluded the rail also split the near
    # pelvis. Its rounded lobe belongs in front, even at the crossing.
    for n in range(19007, 19010):
        a, b = [cut(pic[n], (121, 137, 126, 142)) for pic in (old, new)]
        require(a.max() < 180 and b.min() > 190, "Open pelvic edge above the first elbow")


def compare(earlier, current, lit, before_cover):
    old, a = strokes.registered(earlier)
    movie, b = strokes.registered(current)
    require(a["program"] != b["program"] and
            all(a[k] == b[k] for k in ("assignment", "before", "colour", "intervals")),
            "Use the two complete screenings at the same grade")
    # The only altered animation is after the initial transfer and
    # before drawing 7607. Preserve the two actual opening packets and
    # every packet from the next full block, including all the impacts.
    first, stop = strokes.START, strokes.STOP
    require(b["intervals"][:2] == [[first, 19013], [19013, 19037]], "Use 24-frame blocks")
    p, q = [packets(video, "v:0") for video in (old, movie)]
    require(len(p) == len(q) == stop-first and p[:2] == q[:2] and p[48:] == q[48:],
            "Changed the arrival or a block after the fall")
    before, after = [strokes.window(m, first, 19037, FRAME) for m in (old, movie)]
    fingers(before, after)
    motion(before, after)
    fixed_set(before, after, movie)
    # The wrist still crosses in front of the same dark ribs and lid.
    strokes.connections(strokes.registered(lit)[0], movie)
    strokes.lid_marks(strokes.registered(before_cover)[0], movie)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ("earlier", "current", "lit", "before-cover", "packet"):
        cli.add_argument("--"+key, type=Path, required=True)
    args = cli.parse_args()
    photograph(outside(args.packet))
    compare(outside(args.earlier), outside(args.current),
            outside(args.lit), outside(args.before_cover))
