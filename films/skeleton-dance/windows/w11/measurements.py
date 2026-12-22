"""Measure the private w11 drawing curves. No colour or picture synthesis here.

Run under the film's one-job guard. Keep the negative, hand survey, and the
result together outside the checkout. See readme.md for the rebuild procedure.
"""

from collections import defaultdict
from pathlib import Path

import cv2 as cv
import numpy as np

cv.setNumThreads(0)
cv.ocl.setUseOpenCL(False)
FIRST, AFTER = 2554, 2758
SHAPE = (360, 488)

# Survey radii are generous search regions, never drawn shapes. A guide
# gives an origin and extent to each chain in the artist's exposure list.
CHAINS = (
    (0, 1, 32), (1, 2, 13), (2, 3, 31), (3, 4, 15), (4, 4, 28),
    (2, 5, 9), (5, 6, 15), (6, 7, 9), (7, 8, 29),
    (2, 9, 9), (9, 10, 15), (10, 11, 9), (11, 12, 29),
    (4, 13, 11), (13, 14, 10), (14, 15, 15), (15, 16, 34),
    (4, 17, 11), (17, 18, 10), (18, 19, 15), (19, 20, 34),
)


def frame(cache, drawing):
    size = 488 * 360
    with cache.open("rb") as stream:
        stream.seek((drawing - 2542) * size)
        return np.frombuffer(stream.read(size), np.uint8).reshape(SHAPE)


def camera_delta(a, b):
    """Track the set in independent strips, rejecting moving parts of the actor."""
    findings = []
    for x, y, w, h in (
        (24, 20, 60, 130), (412, 25, 54, 163), (22, 182, 58, 115),
        (403, 206, 64, 125), (83, 40, 42, 61), (365, 40, 42, 71),
        (70, 70, 54, 95), (161, 7, 187, 45), (137, 325, 151, 29),
    ):
        left, right = max(0, x-39), min(x+w+39, 488)
        patch, field = a[y:y+h, x:x+w], b[y-5:y+h+5, left:right]
        scores = cv.matchTemplate(field, patch, cv.TM_CCOEFF_NORMED)
        _, score, _, (u, v) = cv.minMaxLoc(scores)

        def refine(q, j):
            if 0 < j < len(q)-1:
                s, t, z = map(float, q[j-1:j+2])
                if s - 2*t + z < 0:
                    return .5 * (s-z) / (s - 2*t + z)
            return 0

        if score > .58:
            findings.append((score, u+left-x+refine(scores[v], u), v-5+refine(scores[:, u], v)))
    if len(findings) < 2:
        raise ValueError("Lost the pan")
    return np.median(np.array(sorted(findings, reverse=True)[:6])[:, 1:], axis=0)


def key_at(keys, n):
    # The running steps recur under a different part of the lawn.
    if 2662 <= n <= 2693:
        return n - 32
    if 2705 <= n <= 2729:
        return 2701 + (n-2701) % 4
    return max(key for key in keys if key <= n)


def survey(key, points):
    mask = np.zeros(SHAPE, np.uint8)
    for i, (a, b, radius) in enumerate(CHAINS):
        cv.line(mask, tuple(points[a].astype(int)), tuple(points[b].astype(int)),
                i+1, radius*2+6)
    if key <= 2564:
        y = round(points[0, 1])
        cv.rectangle(mask, (195, y-65), (277, y+19), 4, -1)
    if 2559 <= key <= 2575:
        # The limbs separate on impact. Include the chips on the left.
        top = min(211 + max(0, key-2563)*3, 227)
        cv.rectangle(mask, (132 if key >= 2564 else 148, top), (308, 332), 4, -1)
    return mask


def register(cache, key, drawings, mask):
    """Obtain a consensus for a reused cel, retaining each measured translation."""
    ref = frame(cache, key)
    batch = np.empty((len(drawings), *SHAPE), np.float32)
    offsets = {}
    for i, n in enumerate(drawings):
        a = frame(cache, n)
        shift = np.zeros(2, np.float32)
        if n != key:
            use = cv.erode(np.uint8(mask > 0), np.ones((5, 5), np.uint8))
            use *= np.uint8(ref > np.percentile(ref, 88))
            xx = cv.goodFeaturesToTrack(ref, 125, .009, 4., mask=use)
            yy, valid, _ = cv.calcOpticalFlowPyrLK(ref, a, xx, None, winSize=(13, 13), maxLevel=1)
            v = (yy[valid > 0]-xx[valid > 0]).reshape(-1, 2)
            shift = np.round(np.median(v, axis=0)*32.) / 32.
            mat = np.float32([[1, 0, -shift[0]], [0, 1, -shift[1]]])
            a = cv.warpAffine(a, mat, (488, 360), flags=cv.INTER_CUBIC, borderMode=cv.BORDER_REPLICATE)
        offsets[n] = shift
        batch[i] = a.astype(np.float32) / np.percentile(a[mask > 0], 99.)
    return np.median(batch, axis=0, overwrite_input=True), offsets


def material(f, zone):
    """Measure enclosed ivory at several densities. Sample the two sides of
    each edge along its normal. Thin dimmed fingers and broad skull plates
    have very different profiles. The sixfold print never reads this field.
    """
    g = f + .88*(f-cv.GaussianBlur(f, (5, 5), .8))
    image = cv.resize(g, None, fx=3, fy=3, interpolation=cv.INTER_CUBIC)
    mask = np.zeros(image.shape, np.uint8)
    dx = cv.Sobel(image, cv.CV_32F, 1, 0)
    dy = cv.Sobel(image, cv.CV_32F, 0, 1)
    div = np.maximum(.0001, np.hypot(dx, dy)) / 3.
    dx /= div
    dy /= div
    del div
    for cutoff in (.78, .70, .645, .595, .519, .432, .345):
        test = np.uint8(image > cutoff)
        count, labels, stats, _ = cv.connectedComponentsWithStats(test, connectivity=4)
        y, x = np.where(test > cv.erode(test, np.ones((3, 3), np.uint8)))
        p = labels[y, x]
        lengths = np.bincount(p, minlength=count)

        def sample(d):
            # Remap has a 32767-pixel dimension limit.
            def pad(q):
                return np.pad(q.astype(np.float32), (0, -len(q) % 100)).reshape(-1, 100)
            return cv.remap(image, pad(x-d*dx[y, x]), pad(y-d*dy[y, x]),
                            cv.INTER_LINEAR, borderMode=cv.BORDER_REPLICATE).ravel()[:len(x)]

        def average(z):
            return np.bincount(p, z, minlength=count) / (lengths + .00001)

        trough = np.minimum(sample(1.13), sample(.85))
        peak = sample(-.8)
        low, high, sharp = average(trough), average(peak), average(peak-trough)
        area = stats[:, 4]
        touch = average((trough < .42) & (peak > .7))
        tone = np.bincount(labels[image > .876], minlength=count) / area
        density = np.bincount(p, zone[y//3, x//3] > 0, minlength=count) / (lengths + .001)
        if cutoff >= .595:
            keep = ((low < .42) & (sharp > .432) & (area >= 9) & (high > .736))
            keep |= (high > .858) & (sharp > .39) & (area >= 40) & (touch > .42)
            keep |= (area > 8500) & (high > .873) & (sharp > .328)
            keep |= (tone > .47) & (low < .54) & (high > .82) & (area >= 22)
            keep &= (area < 51000) & ((tone > .22) | ((area < 215) & ((sharp > .51) | (high > .76))))
            keep &= (sharp > .32) & (density > .80)
            keep |= (area > 90) & (density > .96) & (tone > .72) & (high > .79) & (low < .59)
        else:
            runs = labels.ravel()[::3]
            prev = np.bincount(runs, mask.ravel()[::3], minlength=count)
            cover = prev / (np.bincount(runs, minlength=count) + .1)
            keep = ((area > 7) & (area < 840) & (high > cutoff+.045) & (low < .29)
                    & (sharp > .31) & (cover < .53) & (density > .80))
        if cutoff >= .519:
            keep |= ((density > .98) & (high > .712) & (sharp > .28) & (area < 3100)
                     & (area > 27) & (tone > .42) & (low < .53))
        keep[0] = False
        mask[keep[labels]] = 1
    return mask


def foreshortening(f, h, recess, row):
    # A back toe is much darker than the one under it. Trace both sides
    # of the receding crest between the pencilled horizontal limits. The
    # outer dark edges can be closer together at the tip than at the root.
    for l, r, y in row.astype(int).reshape(-1, 3):
        strip = f[y-9:y+9, l:r]
        image = cv.resize(strip, None, fx=3, fy=3, interpolation=cv.INTER_CUBIC)
        q = cv.GaussianBlur(image, (11, 3), 1.6)
        t = np.arange(q.shape[0])[:, None]
        columns = np.arange(q.shape[1])

        def smooth(p):
            return cv.GaussianBlur(p.astype(np.float32)[None], (19, 1), 3.55)[0]

        top = smooth(np.argmin(q[5:23], axis=0)+5)
        base = smooth(np.argmin(q[32:50], axis=0)+32)
        # Discard a crossing shin above the measured top and any grass
        # stem below it. Follow the curved knuckle between those limits.
        top = np.maximum(top, np.median(top)-4.)
        base = np.minimum(base, np.median(base)+4.)
        span = base-top
        u = (t-top) / span
        # Read the core of the lower digit first. Its upper edge
        # survives even where two ink lines on the far toe have merged.
        near = np.argmax(np.where((u > .48) & (u < .93), q, -1.), axis=0)
        far = np.argmax(np.where((u > .16) & (u < .46), q, -1.), axis=0)
        dark = q[np.rint(top).astype(int),columns]
        rim = q[far,columns]
        light = q[near,columns]
        gap = np.argmin(np.where((u > .36) & (u < .64), q, 2.) + .36*(u-.48)**2, axis=0)
        joint = smooth(np.where(gap > far, gap, top+.44*span))
        # Carry a faint contour to the end only where the neighbouring
        # samples still show two ridges. Keep the natural end taper.
        measured = (rim-dark > .059) & (light > .51) & (span > 17)
        coverage = smooth(measured)
        if coverage.mean() < .085:
            continue
        start = top + np.clip(.14*span, 2.8, 5.)
        web = np.minimum(joint, near-2.4)
        valid = (span > 14) & (light > .392)
        # At a round end the two edges converge. The brighter ridge
        # can protrude a little beyond its receding neighbour.
        ends = np.minimum(columns, columns[::-1])
        cap = np.clip(1.-ends/6, 0., 1.)**2
        edge = (t > start+2.5*cap) & (t < web-1.7-2.*cap) & valid
        front = ((t > web+1.7+1.5*cap) & (t < base-2.9-2.*cap)
                 & (q > dark+.37*(light-dark)))
        group = h[3*(y-9):3*(y+9), 3*l:3*r]
        distance = recess[3*(y-9):3*(y+9), 3*l:3*r]
        replace = (t > top) & (t < base) & valid
        group[replace] = np.uint8((edge | front)[replace])
        distance[edge] = 1


def fine_lines(f, h, points, i):
    # On the first exposure the individual phalanges are much thinner
    # than the leg shafts. Find ridges with ink on both sides of the digit.
    u, v = points[i:i+2].astype(int)
    x, y = np.maximum((u+v)//2 - (43, 36), 0)
    r, b = min(x+86, 488), min(y+72, 360)
    a = f[y:b, x:r]
    g = a + .75*(a-cv.GaussianBlur(a, (5, 5), .78))
    q = cv.resize(g, None, fx=3, fy=3, interpolation=cv.INTER_CUBIC)
    score = np.full_like(q, -1)
    for dy, dx in ((5, 0), (5, 2), (4, 4), (2, 5), (0, 5), (-2, 5), (-4, 4), (-5, 2)):
        first = np.roll(q, (dx, dy), axis=(0, 1))
        last = np.roll(q, (-dx, -dy), axis=(0, 1))
        floor = np.maximum(first, last)*.69 + (first+last)*.155
        score = np.maximum(score, np.minimum(q-floor, .47-floor))
    crop = h[3*y:3*b, 3*x:3*r]
    ridges = np.uint8((score > .112) & (q > .375))
    ridges[:6] = ridges[-6:] = ridges[:, :6] = ridges[:, -6:] = 0
    outside = cv.dilate(crop, np.ones((3, 3), np.uint8)) == 0
    count, labels, stats, _ = cv.connectedComponentsWithStats(np.uint8(ridges & outside))
    close = cv.dilate(crop, np.ones((15, 15), np.uint8))
    margin = np.bincount(labels[close > 0], minlength=count)
    valid = (stats[:, 4] > 10) & (stats[:, 4] < 260) & (margin > .34*stats[:, 4])
    valid[0] = False
    local = np.zeros_like(crop)
    mid = (u+v)*.5
    cv.circle(local, tuple(np.rint((mid-(x,y))*3).astype(int)), 85, 1, -1)
    crop |= np.uint8(valid[labels] & (local > 0))


def study_rows(path):
    rows = defaultdict(list)
    for text in path.read_text().splitlines():
        if text.strip() and not text.startswith("#"):
            values = np.fromstring(text, sep=" ")
            rows[int(values[0])].append(values[1:])
    return rows


def delineate(key, points, f, zone, details, toes, exclusions, reject):
    yy, xx = np.where(zone > 0)
    top, left = max(0, yy.min()-10), max(0, xx.min()-10)
    b, r = min(360, yy.max()+10), min(488, xx.max()+10)
    mask = np.zeros((1080, 1464), np.uint8)
    mask[3*top:3*b, 3*left:3*r] = material(f[top:b, left:r], zone[top:b, left:r])
    for j in (7, 11, 15, 19):
        # Hands cluster when the arms cross. Protect fine light only
        # within the actual hand, not the grass along the lower leg.
        if j in (7, 11) or (key <= 2564 and j in (15, 19)):
            fine_lines(f, mask, points, j)
    recess = np.zeros_like(mask)
    for row in toes[key]:
        foreshortening(f, mask, recess, row)
    for rect in exclusions[key]:
        x, y, r, b = rect.astype(int)
        mask[3*y:3*b, 3*x:3*r] = 0
        recess[3*y:3*b, 3*x:3*r] = 0
    for stroke in details[key]:
        path = np.rint(stroke[1:].reshape(-1, 2)*3+1).astype(np.int32)
        width = max(1, round(abs(stroke[0])*3)-1)
        cv.polylines(mask, [path], False, 1, width)
        if stroke[0] < 0:
            cv.polylines(recess, [path], False, 1, width)
    # Eliminate detached grains too small for a visible stroke outside
    # the marked hands, without suppressing loose pieces of the landing.
    count, label, stats, centers = cv.connectedComponentsWithStats(mask)
    fine = np.full(count, False)
    for j in (7, 11, 15, 19):
        fine |= np.linalg.norm(centers/3 - points[j], axis=1) < 38
    size = stats[:, 4]
    small = (size < 35) & ~fine
    small |= (size < (10 if key < 2565 else 16))
    # Isolate emulsion specks away from fine digit and vertebra strokes.
    away = np.minimum(np.linalg.norm(centers/3-points[7], axis=1),
                      np.linalg.norm(centers/3-points[11], axis=1))
    if 2576 <= key <= 2758:
        small |= (size < 42) & (away > 37) & (centers[:, 1] < 300*3)
        small |= (size < 82) & (away > 42) & (centers[:, 1] < (points[0,1]+4)*3)
    if key >= 2576:
        small |= (size < 55) & ~fine & (centers[:, 1] < points[0, 1]*3)
    for x, y, area in reject[key]:
        distance = np.linalg.norm(centers/3 - (x, y), axis=1)
        if area < 0:
            # Narrow openings between ribs and curled fingers can have
            # almost the same centre as a real bone. For these the private
            # reading records the exact support on the threefold survey.
            hit = np.flatnonzero((distance < .018) & (size == -area))
            if len(hit) != 1 or small[hit[0]]:
                raise ValueError(f"Changed opening at {key} near {x}, {y}")
            small[hit[0]] = True
            continue
        match = np.flatnonzero((distance < 3.5) & (size > area*4) & (size < area*16))
        if len(match) == 1:
            small[match[0]] = True
    mask[small[label]] = 0
    # Clean pinholes in broad chalk (an isolated mote on the forehead
    # must not turn into a new socket). Thin joints retain their ink.
    broad = cv.morphologyEx(mask, cv.MORPH_CLOSE, np.ones((3, 3), np.uint8))
    bg = cv.erode(broad, np.ones((9, 9), np.uint8))
    if key >= 2565:
        mask[bg > 0] = 1
    return mask, recess


def facial_ink(key, points, f, mask):
    """Cut the dark hollows and the meeting of the teeth separately.
    An aperture may touch the edge of the cheek in profile or during
    a turn. Winding alone cannot distinguish it from an empty gap.
    """
    out = np.zeros_like(mask)
    if key < 2560:
        return out
    x, y = points[0].astype(int)
    left, right = -24, 25
    if key in (2560, 2561, 2562, 2563):
        left, right = -16, 28
    elif 2592 <= key <= 2623 or key >= 2732:
        left, right = -29, 9
    elif 2627 <= key <= 2704:
        left, right = -8, 30
    region = np.s_[3*(y-2):3*(y+45), 3*(x+left):3*(x+right)]
    a = f[y-2:y+45, x+left:x+right]
    image = cv.resize(a, None, fx=3, fy=3, interpolation=cv.INTER_CUBIC)
    local = mask[region]
    # Densities along both sides of a shallow groove distinguish it
    # from the cheek and preserve the narrow vertical cuts in a grin.
    lower = cv.GaussianBlur(image, (13, 13), 2.9)
    valley = ((image < .75) & (image+.088 < lower))
    mid = cv.morphologyEx(local, cv.MORPH_CLOSE,
                          cv.getStructuringElement(cv.MORPH_ELLIPSE, (15, 15)))
    local[valley & (mid > 0)] = 0
    # The enamel seam survives in the photograph as a very fine trough.
    # Pick it up from both directions, even when it falls between samples.
    horizontal = np.minimum(np.roll(image, 5, axis=0), np.roll(image, -5, axis=0))
    vertical = np.minimum(np.roll(image, 5, axis=1), np.roll(image, -5, axis=1))
    trough = (image < .824) & (np.maximum(horizontal, vertical) > image + .111)
    trough[:5] = trough[:, :5] = trough[-5:] = trough[:, -5:] = False
    tooth = (np.arange(image.shape[0])[:, None] > 23*3) & (mid > 0)
    local[tooth & trough] = 0
    if 2565 <= key <= 2590 or 2624 <= key <= 2627 or 2730 <= key <= 2731:
        # The bridge changes width across the turn and the lift. Read
        # the bright ridge on each side, down to a single light sample.
        y0, y1 = ((3, 22) if key == 2565 else (5, 23))
        x0 = image.shape[1]//2
        xx = slice(x0-36, x0+36)
        region_nose = np.s_[y0*3:y1*3, xx]
        patch = image[region_nose]
        dark_neighbour = cv.erode(patch, np.ones((7, 7), np.uint8))
        local[region_nose] |= np.uint8((patch > .39) & (patch > dark_neighbour+.105))
    # Open mouths do not always have a complete ivory rim.
    dark = np.uint8(image < .395)
    # Keep contiguous depth only behind face material, never out into the set.
    around = cv.copyMakeBorder(local, 52, 52, 52, 52, cv.BORDER_CONSTANT)
    inner = cv.morphologyEx(around, cv.MORPH_CLOSE,
                            cv.getStructuringElement(cv.MORPH_ELLIPSE, (79, 79)))[52:-52, 52:-52]
    inner = cv.dilate(inner, np.ones((7, 7), np.uint8))
    shade = dark & inner
    if 2579 <= key <= 2588:
        mid_x = image.shape[1]//2
        # The broad front-facing mouth is open even when a two-pixel
        # arc on one side nearly disappears at the top of the jump.
        q = image[22*3:, mid_x-14*3:mid_x+14*3]
        shade[22*3:, mid_x-14*3:mid_x+14*3] |= np.uint8(q < .39)
    shade = cv.morphologyEx(shade, cv.MORPH_CLOSE, np.ones((5, 5), np.uint8))
    if 2579 <= key <= 2588:
        # Exclude the sky outside the two narrow jaw struts.
        j = np.arange(image.shape[1])
        runs = np.where(local > 0, j, image.shape[1]).min(axis=1)
        end = np.where(local > 0, j, -1).max(axis=1)
        interior = (j[None, :] > runs[:, None]) & (j[None, :] < end[:, None])
        middle = np.abs(j-image.shape[1]//2) < 33
        shade[23*3:] &= np.uint8(interior[23*3:] | middle[None, :])
    if 2574 <= key <= 2578:
        # Free the neck from the dark side of the tilted grave when the
        # jaw lifts clear of it.
        shade[23*3:, :11*3] = 0
        shade[23*3:, -10*3:] = 0
    out[region] = shade
    return out


def finger_ink(key, points, image, chalk, ink):
    # Follow the very dark links around the metacarpals. Film density
    # varies along them even when the knuckles are held. A light core is
    # not an isolated dot floating in front of the dark grass.
    for joint in (7, 11, 15, 19):
        root, end = points[joint:joint+2]
        mid = (root+end)*.5
        left, top = np.maximum(mid.astype(int) - (41, 37), 0)
        right, bottom = min(488,left+82), min(360,top+74)
        roi = np.s_[top*3:bottom*3, left*3:right*3]
        a = image[top:bottom, left:right]
        q = cv.resize(a, None, fx=3, fy=3, interpolation=cv.INTER_CUBIC)
        local = chalk[roi]
        near = cv.dilate(local, cv.getStructuringElement(cv.MORPH_ELLIPSE, (17, 17)))
        gap = cv.morphologyEx(local, cv.MORPH_CLOSE,
                              cv.getStructuringElement(cv.MORPH_ELLIPSE, (14,14)))
        detail = np.uint8((q < .38) & (near > 0) & (gap > 0))
        if 2554 <= key < 2565 and joint < 13:
            detail |= np.uint8((q < .31) & (near > 0))
        ink[roi] |= detail


def jaw_depth(ink, contours):
    """Keep the moving rail visible through the mouth.

    The same running pose passes across the tree, both rails and a lit
    stone. The variable part of the gap belongs to the set. The dark
    return under the teeth stays with the skull on every recurrence.
    """
    for row in contours:
        value = int(row[0])
        path = np.rint(row[1:].reshape(-1, 2)*3+1).astype(np.int32)
        if value not in (0, 1) or len(path) < 3:
            raise ValueError("Invalid mouth boundary")
        cv.fillPoly(ink, [path], value)


def curves(mask):
    # Smooth a third of a camera pixel of digitisation. Keep the corners,
    # visits to the frame edge and internal loops, including broken teeth.
    smooth = cv.GaussianBlur(mask.astype(np.float32), (5, 5), .95)
    loops, _ = cv.findContours(np.uint8(smooth > .38), cv.RETR_LIST, cv.CHAIN_APPROX_NONE)
    contours = []
    for loop in loops:
        if len(loop) < 7 or abs(cv.contourArea(loop)) < 5:
            continue
        q = loop.reshape(-1, 2).astype(np.float32)
        q = (np.roll(q, -1, axis=0) + q*2 + np.roll(q, 1, axis=0)) * .25
        path = cv.approxPolyDP(q, .824, True).reshape(-1, 2)
        if len(path) < 3:
            continue
        # Source samples have their centres half a camera pixel from the
        # frame edge. Keep 1/48-unit precision for the fitted knots.
        path = np.rint((path+.5)*16).astype(int)
        path[path[:, 1] <= 16, 1] = 0
        contours.append(path)
    return contours


def build(cache, guide, out, page):
    keys = {int(r[0]): r[1:].reshape(21, 2).astype(np.float32)
            for r in np.loadtxt(guide / "guide.txt")}
    details = study_rows(guide / "details.txt")
    bridge = study_rows(guide / "bridges.txt")
    apertures = study_rows(guide / "apertures.txt")
    toes = study_rows(guide / "toes.txt")
    exclusions = study_rows(guide / "cleanup.txt")
    reject = study_rows(guide / "reject.txt")
    groups = defaultdict(list)
    cameras = {}
    offsets = {}
    pos = np.zeros(2)
    for n in range(FIRST, AFTER+1):
        if page == 0 and n != FIRST:
            pos += camera_delta(frame(cache, n-1), frame(cache, n))
        cameras[n] = pos.copy()
        groups[key_at(keys, n)].append(n)

    with out.open("x", encoding="ascii") as stream:
        if page == 0:
            with (cache.parent / "pan").open("x") as pan:
                for n, pos in cameras.items():
                    print(n, *np.rint(pos*1024).astype(int), file=pan)
            print("w11-v3", len(keys), file=stream)
        for key, points in list(keys.items())[page:page+4]:
            zone = survey(key, points)
            image, moves = register(cache, key, groups[key], zone)
            offsets.update(moves)
            shape, recess = delineate(key, points, image, zone, details, toes, exclusions, reject)
            black = facial_ink(key, points, image, shape)
            finger_ink(key, points, image, shape, black)
            jaw_depth(black, apertures[key])
            for stroke in bridge[key]:
                path = np.rint(stroke[1:].reshape(-1, 2)*3+1).astype(np.int32)
                # The signed survey also follows narrow slivers of
                # scenery where two real strokes almost touch.
                width = max(1, round(abs(stroke[0])*3)-1)
                cv.polylines(shape, [path], False, int(stroke[0] > 0), width)
            ink = curves(black)
            paths = curves(shape)
            tones = curves(recess & shape)
            print(key, len(paths), len(ink), len(tones), file=stream)
            print(*points.astype(int).ravel(), file=stream)
            for path in paths + ink + tones:
                print(len(path), *path.ravel(), file=stream)
        for n in offsets:
            # No film weave within a genuine hold. Returns separated by
            # other drawings retain their own independent registration.
            k = key_at(keys, n)
            i = k if k <= n < k + 31 and not (2701 <= k <= 2704) else n
            with (cache.parent / "placements").open("a") as shifts:
                print(n, k, i, *np.rint(offsets[i]*1024).astype(int), file=shifts)


if __name__ == "__main__":
    import sys
    cache, folder, part, page = sys.argv[1:]
    build(Path(cache), Path(folder), Path(part), int(page))
