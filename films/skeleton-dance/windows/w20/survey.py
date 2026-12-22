"""Measure exposed bone contours on the registered negative, off line.

The private field notes locate the two performers, including occlusions.
The projector consumes only the fitted paths and their joint controls.
"""
import argparse
import csv
from hashlib import sha256
import os
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
FIRST, END = 4874, 5134
W, H = 488, 360
CLIP = "c958976857e82f5cb589bd85084457cde35a590761630e1438e826c439df53b0"
TIMING = "e03bf5d9a890acc3b52b7a4ed4ab0af2a37de0bbd81f2a81bb4dca4521aa5e91"


def read_score(note):
    """Each row marks head, jaw, ribs, pelvis and four three-point chains."""
    lines = [s.split() for s in note.read_text().splitlines() if s and not s.startswith("#")]
    score = {}
    for a, b in zip(lines[::2], lines[1::2], strict=True):
        if len(a) != 17 or len(b) != 16:
            raise ValueError(f"Bad joint survey at {a[0]}")
        score[int(a[0])] = np.array([(int(x[:3]), int(x[3:])) for x in a[1:] + b],
                                   dtype=np.float32).reshape(2, 16, 2)
    return score


def clock(d):
    # The short, low bounce interrupts the longer rise twice. The wheel
    # returns after eight exposures but the hands change owners each time.
    if d in (4904, 5048):
        return 4904, False
    if d in (4953, 4969, 5017):
        return 4953, False
    if 4878 <= d < 5055:
        if 4926 <= d < 4942 or 4974 <= d < 5006:
            k = (d - 4878) % 8
            return (4878 + k if k < 5 else 4931 + k - 5), False
        return 4878 + (d - 4878) % 16, False
    if 5062 <= d < 5095:
        return 5062 + (d - 5062) % 8, bool(((d - 5062) // 8) % 2)
    return d, False


class Negative:
    def __init__(self, raw, offset):
        self.path, self.offset = raw, offset

    def __getitem__(self, index):
        if not 0 <= index <= END-FIRST:
            raise IndexError(index)
        with self.path.open("rb") as f:
            f.seek((index+self.offset)*H*W)
            return np.frombuffer(f.read(H*W), np.uint8).reshape(H, W)


def original(packet, directory):
    for name, digest in (("original.mkv", CLIP), ("timeline.csv", TIMING)):
        if sha256((packet / name).read_bytes()).hexdigest() != digest:
            raise ValueError("Different negative or exposure map")
    with (packet / "timeline.csv").open() as f:
        rows = list(csv.DictReader(f))
    owned = [r for r in rows if r["ownership"] == "owned"]
    if [int(r["source_drawing"]) for r in owned] != list(range(FIRST, END)):
        raise ValueError("Expected the balance exposure interval")
    start = int(rows[0]["source_drawing"])
    raw = Path(directory) / "reference.y"
    subprocess.run(["ffmpeg", "-v", "error", "-nostdin", "-n", "-threads", "1",
                    "-filter_threads", "1", "-filter_complex_threads", "1",
                    "-i", packet / "original.mkv", "-threads:v", "1",
                    "-fps_mode", "passthrough", "-f", "rawvideo", "-pix_fmt", "gray",
                    raw], check=True, timeout=30)
    if raw.stat().st_size != len(rows)*H*W:
        raise ValueError("Short camera study")
    return Negative(raw, FIRST-start)


def register(base, other, wheel):
    # Use sharp ink, not the moving horizon. Preserve the measured offset
    # in projection. Registration is used only for reading identical cels.
    x, y, r, b = (135, 143, 352, 345) if wheel else (160, 8, 346, 336)

    def detail(a):
        return cv.subtract(a, cv.GaussianBlur(a, (11, 11), 2), dtype=cv.CV_32F)

    template = detail(base)[y:b, x:r]
    region = detail(other)[y-7:b+7, x-7:r+7]
    values = cv.matchTemplate(region, template, cv.TM_CCOEFF_NORMED)
    _, peak, _, (u, v) = cv.minMaxLoc(values)
    if peak < .48 or not (0 < u < 14 and 0 < v < 14):
        raise ValueError(f"Pose no longer recurs, correlation {peak}")

    def shift(a, b):
        return .5 * (b-a) / max(1e-6, 2*peak-a-b)

    return [u-7+shift(values[v, u-1], values[v, u+1]),
            v-7+shift(values[v-1, u], values[v+1, u])]


def readings(frames, keys):
    for k in sorted(keys):
        exposures = []
        offsets = {}
        for d in range(FIRST, END+1):
            if clock(d)[0] != k:
                continue
            img = frames[d-FIRST]
            dx, dy = (0., 0.) if d == k else register(frames[k-FIRST], img, k >= 5062)
            offsets[d] = (float(dx), float(dy))
            m = np.float32([[1, 0, -dx], [0, 1, -dy]])
            exposures.append(cv.warpAffine(img, m, (W, H), flags=cv.INTER_CUBIC,
                                           borderMode=cv.BORDER_REPLICATE))
        # Never let the background of one return become a new landmark.
        yield k, offsets, np.median(exposures, axis=0).astype(np.uint8)

def near_joints(joints):
    """Distance to each measured chain, in units of the search width.

    These are search corridors only. They do not supply any boundaries,
    including at an occlusion.
    """
    y, x = np.indices((H, W), np.float32)
    result = []
    for p in joints:
        radius = np.full_like(x, 1000)

        def segment(i, j, width):
            s, v = p[i], p[j] - p[i]
            a = np.clip(((x-s[0])*v[0]+(y-s[1])*v[1])/max(1., v @ v), 0, 1)
            d = ((x-s[0]-a*v[0])**2+(y-s[1]-a*v[1])**2)/width**2
            np.minimum(radius, d, out=radius)

        segment(0, 0, 25)
        segment(0, 1, 15)
        segment(1, 2, 18)
        segment(2, 2, 31)
        segment(2, 3, 13)
        segment(3, 3, 25)
        for i in (4, 7, 10, 13):
            segment(1 if i < 10 else 3, i, 22 if i < 10 else 13)
            segment(i, i+1, 12)
            segment(i+1, i+2, 14 if i < 10 else 11)
        result.append(radius)
    return np.array(result)


def tones(img, joints):
    levels = []
    for p in joints:
        x, y = p[0].astype(int)
        levels.append(np.percentile(img[max(y-10, 0):y+10, x-11:x+11], 90))
    return np.float32(levels)


def isolate(img, joints, k, study):
    dist = near_joints(joints)
    owner = dist.argmin(0)
    area = dist.min(0)
    paper = tones(img, joints)
    # Read the midpoint between graphite and ivory, including narrow
    # stripes. Local contrast separates the same material from the lawn.
    shadow = cv.erode(img, cv.getStructuringElement(cv.MORPH_ELLIPSE, (7, 7)))
    white = cv.GaussianBlur(paper[owner], (17, 17), 4)
    cut = .53*white + .47*np.clip(shadow.astype(np.float32), 12, white)
    neg = cv.addWeighted(img, 1.43, cv.GaussianBlur(img, (5, 5), .92), -.43, 0,
                         dtype=cv.CV_32F)
    value = neg - cut
    # A broad patch of grass can be as bright as a thin bone. Inside
    # the margin require a local ridge across the incident light.
    floor = cv.GaussianBlur(img, (15, 15), 3)
    value -= np.clip((floor.astype(np.float32) - .41*white)*.45, 0, 16)
    # The thin, foreshortened foot and digit bands have no flat white
    # centre. Read them against the local pencil line on their own axis.
    tips = np.zeros_like(img)
    for pins in joints:
        for idx in (5, 8, 11, 14):
            a, b = pins[idx:idx+2].astype(int)
            cv.line(tips, a, b, 1, 19)
    # A bright verge outside an ink line has a dark neighbour on only
    # one side. Measure two-sided ridges, even when the whole fingertip
    # occupies just a couple of rows.
    shoulder = img.copy()
    for dx, dy in ((1,0),(0,1),(1,1),(1,-1),(2,1),(2,-1),(1,2),(-1,2)):
        lo, hi = img.copy(), img.copy()
        for j in range(1, (4 if abs(dx)+abs(dy)<3 else 3)):
            offset = (dy*j, dx*j)
            np.minimum(lo, np.roll(img, offset, axis=(0,1)), out=lo)
            np.minimum(hi, np.roll(img, (-dy*j,-dx*j), axis=(0,1)), out=hi)
        np.minimum(shoulder, np.maximum(lo, hi), out=shoulder)
    ridge = img-shoulder
    strength = cv.dilate(ridge, np.ones((3, 3), np.uint8))
    tip = cv.GaussianBlur(tips.astype(np.float32), (7,7), 1.5)
    value += tip * np.clip((strength.astype(np.float32)-19.)*.45, 0, 23)
    value -= np.maximum(0., (.16*white - ridge)*.78)
    value -= np.maximum(0., (.16*white - strength)*.7)
    core = (img > .82*white) & (area < 1.2)
    value[core] = np.maximum(value[core], (img-.82*white)[core])
    # Spread is evaluated at printing density, before extracting curves.
    # Read articulated vertebrae independently. Small changes of exposure
    # can put a narrow disc below the contiguous enamel level.
    spine = np.zeros_like(img)
    for pins in joints:
        a,b = pins[2:4].astype(int)
        cv.line(spine, a, b, 1, 26)
        a,b = pins[:2].astype(int)
        cv.line(spine, a, b, 1, 22)
    backbone = cv.GaussianBlur(spine.astype(np.float32), (9, 9), 2.)
    value = np.maximum(value, neg-(.69*white+.16*shadow) + 18*backbone)
    value += 8.*(strength > 34)*backbone + 5*tip
    value = cv.GaussianBlur(value, (5,5), .55)
    value[area > 1.8] = -90
    # Small, bright stage details inside the search corridors. Mark them
    # from the negative with the actors clear of each patch.
    for row in (study / "set.txt").read_text().splitlines():
        if row and not row.startswith("#"):
            first, last, *points = map(int, row.split())
            if first <= k <= last:
                polygon = np.int32([(a//1000, a%1000) for a in points])
                cv.fillPoly(value, [polygon], -72.)
    # At release the light tips run over the much darker tree. The
    # low returning grass below the hand must stay out of the fingers.
    if k == 5101:
        value[176:199, 216:258] = neg[176:199, 216:258]-134
    return value, owner, area, white, ridge, spine


def outlines(value, area, white, img, ridge, spine):
    """Retain both flanks and the holes of each exposed island."""
    scale = 4
    field = cv.resize(value, (W*scale, H*scale), interpolation=cv.INTER_CUBIC)
    solid = (field > 0).astype(np.uint8)
    contours, hierarchy = cv.findContours(solid, cv.RETR_CCOMP, cv.CHAIN_APPROX_NONE)
    shapes = []
    for i, outline in enumerate(contours):
        if hierarchy[0, i, 3] != -1:
            continue
        surface = cv.contourArea(outline)/scale**2
        if surface < .65:
            continue
        x, y, w, h = cv.boundingRect(outline)
        if surface < 1000:
            crop = np.zeros((h+16, w+16), np.uint8)
            cv.drawContours(crop, [outline], 0, 1, -1, offset=(8-x, 8-y))
            outside = cv.dilate(crop, cv.getStructuringElement(cv.MORPH_ELLIPSE, (13, 13)))
            ring = outside - cv.dilate(crop, np.ones((5, 5), np.uint8))
            ry, rx = np.where(ring)
            ix, iy = (rx+x-8)//scale, (ry+y-8)//scale
            use = (ix >= 0) & (iy >= 0) & (ix < W) & (iy < H)
            ix, iy = ix[use], iy[use]
            dark = np.mean(img[iy, ix] / white[iy, ix] < .62)
            if surface < 35 and dark < .48 or surface >= 35 and dark < .33:
                continue
            ix, iy = outline[:, 0].T//scale
            safe = img[iy, ix] / white[iy, ix]
            inside = cv.erode(crop, np.ones((3, 3), np.uint8))
            yj, xj = np.where(inside)
            jy, jx = ((yj+y-8)//scale).clip(0,H-1), ((xj+x-8)//scale).clip(0,W-1)
            ridge_energy = float(np.mean(ridge[jy, jx])) if len(jx) else 0.
            in_spine = np.mean(spine[iy, ix]) > .45
            if (dark < .42 and ridge_energy < 33 or
                    dark < .68 and ridge_energy < 18 and surface < 60):
                continue
            if (in_spine and surface >= 4 and ridge_energy > 20 or
                    surface > 9 and ridge_energy > 37):
                dark = 1.

            if (surface < 8 and dark < .81 and safe.max() < .84 or
                    surface < 12 and dark < .68 or
                    surface < 3 and dark < .88 or
                    surface < 35 and area[iy, ix].min() > .82):
                continue
        sub = [outline]
        hole = hierarchy[0, i, 2]
        while hole >= 0:
            if cv.contourArea(contours[hole]) >= .74*scale**2:
                sub.append(contours[hole])
            hole = hierarchy[0, hole, 0]
        paths = []
        for ring in sub:
            # Refine the crossing along the local normal before fitting.
            a = ring[:, 0].astype(np.float32)
            direction = np.roll(a, -2, axis=0) - np.roll(a, 2, axis=0)
            normal = np.stack([-direction[:, 1], direction[:, 0]], axis=1)
            normal /= np.maximum(1., np.linalg.norm(normal, axis=1, keepdims=True))
            a += normal * .46
            a = (a + .5) / scale
            a = (np.roll(a, 2, axis=0) + 4*np.roll(a, 1, axis=0) +
                 6*a + 4*np.roll(a, -1, axis=0) + np.roll(a, -2, axis=0)) / 16.
            vertices = cv.approxPolyDP(a, .22, True)[:, 0]
            if len(vertices) >= 3:
                paths.append(vertices)
        if paths:
            shapes.append(paths)
    # Reject edge reflections separated from any neighbouring bone by
    # more than an ink line. The smaller marks inside the jaw remain.
    solid.fill(0)
    for island in shapes:
        if cv.contourArea(island[0]) > 15:
            cv.fillPoly(solid, [np.int32(scale*island[0])], 1)
    close = cv.dilate(solid, cv.getStructuringElement(cv.MORPH_ELLIPSE, (23, 23)))
    accepted = []
    for island in shapes:
        x, y = np.int32(island[0]*scale).T
        if close[y.clip(0, H*scale-1), x.clip(0, W*scale-1)].any():
            accepted.append(island)
    return accepted


def corrections(study, k, shapes):
    """Very thin slivers below the local threshold are read by hand.
    A point can also reject a piece of scenery adjacent to a contour.
    """
    for row in (study / "marks.txt").read_text().splitlines():
        if not row or row.startswith("#"):
            continue
        anchor, mode, *marks = row.split()
        if int(anchor) != k:
            continue
        path = np.float32([v.split(",") for v in marks])
        if mode == "omit":
            for x, y in path:
                idx = max(range(len(shapes)), key=lambda i: cv.pointPolygonTest(
                    shapes[i][0], (float(x), float(y)), True))
                found = shapes[idx][0]
                if cv.contourArea(found) > 165 or cv.pointPolygonTest(
                        found, (float(x), float(y)), True) < -1.5:
                    raise ValueError(f"Check the set reading at {k} near {x},{y}")
                shapes.pop(idx)
        elif mode == "add" and len(path) > 2:
            shapes.append([path if cv.contourArea(path, oriented=True) < 0 else path[::-1]])
        else:
            raise ValueError("Unknown correction")



def ink_pockets(img, pose, white, shapes):
    """Measure the dark interior behind the teeth, sockets and ribs.

    A jaw or the bottom of a rib cage can open to the background. The
    closing operation bounds the search only. Negative density controls
    which parts of that search region receive the second ink contour.
    """
    paper = np.zeros_like(img)
    for shape in shapes:
        cv.fillPoly(paper, [np.int32(8*shape[0])], 1, shift=3)
    near = np.zeros_like(img)
    for p in pose:
        head, jaw, cage = p[:3].astype(int)
        cv.circle(near, head, 23, 1, -1)
        cv.line(near, head, jaw, 1, 28)
        cv.circle(near, cage, 28, 1, -1)
    cover = cv.morphologyEx(paper, cv.MORPH_CLOSE,
                            cv.getStructuringElement(cv.MORPH_ELLIPSE, (19, 19)))
    dark = ((img < .56*white) & (cover != 0) & (near != 0)) | (paper != 0)
    # Closing small internal seams preserves one connected bed of ink.
    bed = cv.morphologyEx(dark.astype(np.uint8), cv.MORPH_CLOSE,
                          cv.getStructuringElement(cv.MORPH_ELLIPSE, (5, 5)))
    bed &= near
    contours, _ = cv.findContours(bed, cv.RETR_EXTERNAL, cv.CHAIN_APPROX_NONE)
    result = []
    for path in contours:
        if cv.contourArea(path) < 18:
            continue
        a = path[:, 0].astype(np.float32)
        a = (np.roll(a, 2, axis=0)+np.roll(a, 1, axis=0)+a+
             np.roll(a, -1, axis=0)+np.roll(a, -2, axis=0))/5.
        result.append([cv.approxPolyDP(a+.5, .31, True)[:, 0]])
    return result


def player_key(d, pose, edge, owner):
    # The first pair is interlocked. Do not identify the rider's grip
    # or seat by the nearest shin, or the arms by the crossing heels.
    x, y = edge.astype(int).T
    key = int(owner[y.clip(0, H-1), x.clip(0, W-1)].mean() > .5)
    mid = edge.mean(0)
    if d <= 5055:
        hand = pose[0, [5,6,8,9]].mean(0)
        if abs(mid[0]-hand[0]) < 14 and abs(mid[1]-hand[1]) < 11:
            return 0
        if np.linalg.norm(mid - pose[1,2]) < 23:
            return 1
        if mid[1] > pose[1,1,1]-4:
            return 1
        if mid[1] > pose[1,2,1] and mid[0] < pose[1,2,0]-33:
            return 1
    return key


def write_study(packet, study, output):
    keys = read_score(study / "survey.txt")
    if set(keys) != {clock(d)[0] for d in range(FIRST, END+1)}:
        raise ValueError("Missing or unused anchor")
    with TemporaryDirectory() as temp, output.open("xb") as f:
        frames = original(packet, temp)
        f.write(struct.pack("<8sI", b"w20-ink1", len(keys)))
        table = {}
        for i, (d, offsets, measured) in enumerate(readings(frames, keys)):
            pose = keys[d]
            v, owner, area, white, ridge, spine = isolate(measured, pose, d, study)
            rings = outlines(v, area, white, measured, ridge, spine)
            corrections(study, d, rings)
            blacks = ink_pockets(measured, pose, white, rings)
            f.write(pose.astype("<f4").tobytes())
            f.write(struct.pack("<I", len(rings)+len(blacks)))
            for j, island in enumerate(blacks+rings):
                actor = player_key(d, pose, island[0], owner)
                f.write(struct.pack("<II", actor + 2*(j < len(blacks)), len(island)))
                for contour in island:
                    f.write(struct.pack("<I", len(contour)))
                    f.write(np.round(32*contour).astype("<i2").tobytes())
            for drawing, xy in offsets.items():
                table[drawing] = (i, clock(drawing)[1], *xy)
        for d in range(FIRST, END+1):
            f.write(struct.pack("<IIff", *table[d]))
    data = output.read_bytes()
    check = 14695981039346656037
    for b in data:
        check = ((check ^ b) * 1099511628211) & ((1 << 64)-1)
    print(f"{len(keys)} poses, {len(table)} samples, {check:#018x}, {sha256(data).hexdigest()}")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for arg in ("packet", "study", "output"):
        cli.add_argument(arg, type=Path)
    args = cli.parse_args()
    os.umask(0o077)
    write_study(args.packet, args.study, args.output)
