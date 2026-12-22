"""Measure skull, jaw, empty apertures and the dark return of each cheek."""
import cv2 as cv
import numpy as np

from contours import SCALE, contour_of, extent
from creases import incisions
from dentition import short_edges, teeth

# In these drawings a single pen outline closes round the lower jaw. Keep
# the cuts and projecting tooth tips in its internal mouth contour.
CONTINUOUS = {5893, 5895, 5904, 5916, 6129, 6130, 6133}
CHIN = {
    5896: 15, 5906: 15, 5907: 14, 5908: 23, 5909: 16, 5910: 9,
    5911: 11, 5912: 13, 5913: 10, 5914: 11, 5915: 7, 5917: 5, 5918: 4,
    5919: 4, 5920: 4, 5921: 4, 5922: 3, 5923: 3, 5924: 3, 5925: 3,
    5926: 2, 5927: 1, 5928: 1, 5929: 1, 5931: 1, 5932: 1,
    5976: 15, 6087: 23, 6089: 18, 6091: 19, 6132: 22, 6135: 22,
    6200: 19, 6201: 16, 6202: 22, 6204: 26, 6212: 16
}

# The nose can touch the socket at one luma level. Read the three openings
# independently, using a lower ink level where the surviving bridge is thin.
# Crops refer to the registered measurement only. Keep the original offset.
# key: top of the left orbit, vertical end of the nose, central axis
SIGHT = {
    5893:(141,158,236), 5895:(138,155,236), 5896:(134,148,236), 5904:(138,155,234),
    5906:(144,161,241), 5907:(135,152,235), 5908:(128,145,235), 5909:(125,144,236),
    5910:(130,149,236), 5911:(136,157,237), 5912:(135,159,235), 5913:(125,149,234),
    5914:(116,140,235), 5915:(110,142,234), 5916:(119,150,236), 5917:(124,159,234),
    5918:(123,157,234), 5919:(105,147,235), 5920:(91,133,236), 5921:(84,145,238),
    5922:(85,151,237), 5923:(86,163,235), 5924:(82,164,235), 5925:(58,141,235),
    5926:(35,119,237), 5927:(32,131,237), 5928:(43,144,234), 5929:(49,170,237),
    5931:(34,144,235), 5932:(18,119,236), 5976:(142,160,235), 6087:(134,150,236),
    6089:(127,142,236), 6091:(121,136,234), 6129:(108,123,235), 6130:(92,106,235),
    6132:(120,137,235), 6133:(144,158,233), 6135:(120,135,235), 6200:(120,135,237),
    6201:(89,106,235), 6202:(62,78,236), 6204:(90,105,236), 6212:(128,141,234)
}


def apertures(ink, crown):
    key, z = ink.key, ink.field
    y0, y1, mid = SIGHT[key]
    l, t, r, b = extent(crown.vertices)
    x0, x1 = max(0, int(l*SCALE)), min(1952, int(r*SCALE)+1)
    y0, y1 = (y0-14)*SCALE, (y1+5)*SCALE
    part = z[y0:y1, x0:x1]
    interior = np.zeros_like(part, dtype=np.uint8)
    cv.fillConvexPoly(interior, cv.convexHull(
        np.rint(crown.vertices*SCALE-[x0, y0]).astype(np.int32)), 1)
    interior = cv.erode(interior, np.ones((9, 9), np.uint8))
    for level in (101, 88, 75, 63, 53, 43, 34):
        count, labels, stats, means = cv.connectedComponentsWithStats(
            np.uint8((part < level) & (interior > 0)), connectivity=4)
        items = []
        for i in range(1, count):
            a, d, w, h, area = stats[i]
            if area < SCALE*SCALE*7 or d <= 0 or d+h >= len(part):
                continue
            items.append((area, i))
        if len(items) < 3:
            continue
        triple = sorted((i for area, i in sorted(items, reverse=True)[:3]),
                        key=lambda i: means[i, 0])
        # In the middle distance the dark trough outside a temple is
        # another connected region. It is too narrow to be the actual orbit.
        span = (r-l)*SCALE
        if any(stats[i, cv.CC_STAT_WIDTH] < .19*span for i in (triple[0], triple[2])):
            continue
        if stats[triple[1], cv.CC_STAT_WIDTH] > .33*span:
            continue
        pos = (means[triple] + [x0, y0])/SCALE
        if not (pos[0, 0] < mid-4 and abs(pos[1, 0]-mid) < max(4, (r-l)*.05) and pos[2, 0] > mid+4
                and pos[1, 1] > max(pos[0, 1], pos[2, 1])):
            continue
        for role, ident in zip(("left-socket", "nose", "right-socket"), triple):
            ink.save(role, labels == ident, x0, y0, level,
                     min(1.35, max(.39, (r-l)*.004)), min_hole=10.)
        return
    raise ValueError(f"Resolve the three openings independently on {key}")


def turned_edges(ink):
    """On the distant closed grins a shaded jaw rail is barely a pen wide."""
    rails = {
        6087: ([(222.1,151), (222.6,155), (222.6,160)],
               [(250.7,151), (249.7,155), (249.2,159)]),
        6089: ([(221.9,143.5), (222.4,146), (222.5,150)],
               [(250.6,143), (249.7,146), (249.3,149)]),
        6091: ([(221.3,136.7), (221.7,143)],
               [(247.5,136.2), (247.3,140), (246.5,144.6)]),
        6132: ([(222.2,138.5), (222.6,147.9)],
               [(249.7,136.7), (249.3,140.5), (248.6,144)]),
        6135: (None, [(247.4,135.7), (248.4,142.4)]),
        6200: ([(224.5,138), (224.9,144)],
               [(252.3,137), (251,141.5), (249.9,147.3)]),
        6201: ([(220.5,105), (220.8,109.8)],
               [(247.8,105.5), (247.4,111.7)]),
        6202: ([(222.4,77.8), (222.7,85.5)], None),
        6204: ([(220.8,103.8), (221.5,110.6)],
               [(248.5,107.5), (246.8,115)]),
        6212: (None, [(247.6,143.5), (246.6,149)]),
    }
    for side, line in zip(("left", "right"), rails.get(ink.key, ())):
        if line:
            ink.ridge("rail-"+side, line, search=.57, limit=.94)
    # An inward hook at the far temple cuts off a tiny pale crescent.
    # Its outer edge is clearly visible against the dark sky.
    if ink.key == 6130:
        ink.ridge("rim-right", [(256.9,94.1), (257.4,96.5), (256.5,101.4)], search=.58, limit=.79)
    if ink.key == 6202:
        ink.ridge("rim-right", [(258.8,58.8), (259.2,60.3), (257.6,65.5)], search=.62, limit=.75)


def head(ink):
    key = ink.key
    if key in (5911, 5912):
        crown = ink.probe("crown", (185, 73, 283, 168), 160, smooth=.77)
    else:
        crown = ink.ranked("crown", int(key == 5909), 124,
                           1.07 if 5917 <= key <= 5932 else .59)
    if key in CONTINUOUS:
        # At the small scale the black mouth can touch a cheek notch or
        # the nose. Follow only the dark interior between the two white rails.
        box = {5893:(224,160,249,174), 5895:(221,155,249,181), 5904:(219,155,248,181),
               5916:(202,152,266,204), 6129:(222,120,249,144),
               6130:(221,106,248,133), 6133:(217,157,250,168)}[key]
        ink.probe("mouth", box, 121, dark=True, smooth=.38, min_hole=1000.)
    elif key == 5928:
        ink.probe("jaw", (102, 201, 362, 360), 156, smooth=1.)
    else:
        ink.ranked("jaw", CHIN[key], 120, .63 if 5914 <= key <= 5932 else .42)
        if key == 5908:
            ink.ranked("jaw-right", 37, 120)
    crown.holes.clear()
    apertures(ink, crown)
    if key in (5896, 5906, 5907, 5915, 5976, 6089, 6129, 6201, 6204, 6212):
        # A soft bridge can let a dark socket into the outer contour. Ink
        # the three measured holes separately over one bone surface.
        area = np.zeros(ink.field.shape, np.uint8)
        cv.fillPoly(area, [np.rint(crown.vertices*4).astype(np.int32)], 1)
        points = np.vstack([ink.features[n].vertices for n in ("nose","left-socket","right-socket")])
        patch = np.zeros_like(area)
        cv.fillConvexPoly(patch, cv.convexHull(np.rint(points*4).astype(np.int32)), 1)
        patch = cv.dilate(patch, cv.getStructuringElement(cv.MORPH_ELLIPSE, (9, 9)))
        crown.vertices = contour_of(area | patch, smooth=.36)
    teeth(ink)
    short_edges(ink)
    incisions(ink)
    turned_edges(ink)
