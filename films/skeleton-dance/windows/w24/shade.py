"""Measure the distinct dark surfaces behind the bone fronts.

The dark back of a rib ends before the lateral gap. The arm must not
cut a hole in that gap when it passes the cage. Keep shadow boundaries
separate from the narrow ink contour around the bone.
"""
import cv2 as cv
import numpy as np

from anatomy import Feature
from contours import SCALE, contour_of, extent, trace


def shapes(ink, name, mask, origin, minimum, smoothing, scale=SCALE, *, holes=False):
    edges, tree = cv.findContours(np.uint8(mask), cv.RETR_CCOMP, cv.CHAIN_APPROX_SIMPLE)
    for i, edge in enumerate(edges):
        if tree[0, i, -1] != -1 or cv.contourArea(edge) < minimum*scale*scale:
            continue
        path = trace(edge, origin, smoothing)
        voids = []
        if holes:
            voids = [trace(loop, origin, smoothing) for j, loop in enumerate(edges)
                     if tree[0, j, -1] == i and cv.contourArea(loop) > minimum*scale*scale]
        tag = f"{name}-{i}"
        ink.features[tag] = Feature(tag, path, 0, voids)


def rib_back(ink):
    key = ink.key
    bones = [v.vertices for name, v in ink.features.items() if name.startswith("rib-")]
    # On the collapse the strips are drawn flat. There is daylight between them.
    if key == 6133:
        return
    if key in (6129, 6130, 6132, 6135):
        # Each dark half is above its own light strip. Stop at the next
        # gap. A symmetric search can pick up the following rib instead.
        for j, v in enumerate(bones[1:]):
            l, t, r, b = extent(v)
            x, y = map(int, (max(0, l-2)*4, max(0, t-10)*4))
            crop = ink.field[y:int((b+5)*4), x:int((r+2)*4)]
            p = np.rint(v*SCALE-[x, y]).astype(np.int32)
            core = np.zeros(crop.shape, np.uint8)
            cv.fillPoly(core, [p], 1)
            reach = cv.dilate(core, cv.getStructuringElement(cv.MORPH_RECT, (11, 31)),
                              anchor=(5, 1))
            dark = cv.morphologyEx(np.uint8((crop < 62) & (reach > 0)), cv.MORPH_OPEN,
                                   cv.getStructuringElement(cv.MORPH_ELLIPSE, (7, 7)))
            n, labels, _, _ = cv.connectedComponentsWithStats(np.uint8(dark))
            if n < 2:
                continue
            edge = cv.dilate(core, np.ones((9, 9), np.uint8))
            touch = np.bincount(labels[edge > 0].ravel(), minlength=n)
            i = 1+touch[1:].argmax()
            if touch[i] > 50:
                shapes(ink, f"back-{j}", labels == i, (x, y), 9, .65)
        return
    all_points = np.vstack(bones)
    x0, y0, x1, y1 = extent(all_points)
    x, y = max(0, int(x0-4)*4), max(0, int(y0-8)*4)
    crop = ink.field[y:int((y1+6)*4), x:int((x1+4)*4)]
    hull = cv.convexHull(np.rint(all_points*SCALE-[x, y]).astype(np.int32))
    envelope = np.zeros(crop.shape, np.uint8)
    cv.fillConvexPoly(envelope, hull, 1)
    envelope = cv.dilate(envelope, cv.getStructuringElement(cv.MORPH_ELLIPSE, (21, 25)))
    mask = np.uint8((crop < 53) & (envelope > 0))
    # The face can occupy much of the cage on the approach. Its own
    # internal ink must not follow a rib when the layers separate.
    if "lining" in ink.features:
        mouth = ink.features["lining"].vertices
        front = np.zeros_like(mask)
        cv.fillPoly(front, [np.rint(mouth*4-[x,y]).astype(np.int32)], 1)
        mask[cv.erode(front, np.ones((11,11), np.uint8)) > 0] = 0
    # The pen at the top of a rib belongs to the rib itself. Reading the
    # same edge a second time on the back causes a loose line on the turn.
    diameter = 17 if 5923 <= key <= 5932 else 7
    mask = cv.morphologyEx(mask, cv.MORPH_OPEN,
                           cv.getStructuringElement(cv.MORPH_ELLIPSE, (diameter, diameter)))
    shapes(ink, "back", mask, (x, y), 8, .68, holes=True)
    if key == 5926:
        # The upper left rib is continuous with the bright shoulder in
        # this exposure. Its dark underside lies outside the envelope
        # of the separately nominated strips. It ends under the jaw.
        ink.probe("back-left-return", (100,215,132,264), 57, dark=True,
                  seed=(114.5,236.5), smooth=.67, min_hole=200.)


def outer_edge(field, plate, rail, root, tip):
    """Track the outside of a shaded cheek down to the visible jaw.

    The cheek overhang hides the start of the curve. Beginning its turn
    at the top of the search window narrows the mouth at full size.
    Follow the dark line between the stone or sky and the back plane.
    """
    shadow = np.flatnonzero(plate[:tip, int(root)])
    start = int(shadow[-1]) if len(shadow) else 0
    end = min(tip + SCALE*5, len(field)-1)
    y = np.arange(end+1)
    u = np.maximum(0., (y-start)/max(1, end-start))
    distal = float(np.argmax(rail[end]))
    forecast = root + (distal-root)*(2*u-u*u)
    offsets = np.arange(-24, 25)
    x = np.rint(forecast[:, None]).astype(int)+offsets
    x = np.clip(x, 0, field.shape[1]-1)
    light = cv.GaussianBlur(field[:end+4], (7, 15), 1.2, sigmaY=3.)
    costs = light[y[:, None], x]+.065*offsets**2
    center = x[y, costs.argmin(axis=1)]+SCALE*.8
    # Keep one smooth arc where another contour meets the cheek.
    active = slice(start, end+1)
    focus = u[active]
    edge = center[active]
    weights = np.ones(len(edge))
    for _ in range(3):
        curve = np.polynomial.Polynomial.fit(focus, edge, 3, w=weights)
        weights = 1./np.maximum(1., abs(curve(focus)-edge)/SCALE)
    observed = curve(u)
    observed += (distal-observed[-1])*u**3
    return np.clip(np.rint(observed).astype(int), 0, rail.shape[1]-1)


def side_planes(ink, jaw):
    """Follow the grey return between the illuminated jaw and the upper rib.

    This surface continues below the cheek. The dark outline beside the
    stone becomes an internal boundary against the much brighter rib.
    Its position differs between the three stages of the laugh.
    """
    turns = {
        5927: ((188, 221, 109, 111, 114), (187, 212, 353, 350, 346)),
        5929: ((223, 289, 92, 93, 95), (225, 265, 370, 370, 369)),
        5931: ((227, 288, 93, 93, 93), (215, 280, 371, 371, 371)),
        5932: ((220, 295, 91, 92, 90), (215, 281, 372, 371, 371)),
    }
    planes = []
    for sign, reading in zip((1, -1), turns.get(ink.key, ())):
        start, stop, top, middle, end = reading
        origin = min(top, middle, end)-14
        offset = np.array([origin, start])*SCALE
        crop = ink.field[start*SCALE:stop*SCALE, origin*SCALE:(origin+30)*SCALE]
        bright = np.zeros(crop.shape, np.uint8)
        cv.fillPoly(bright, [np.rint(jaw.vertices*SCALE-offset).astype(np.int32)], 1)
        # Search on a smooth normal to the almost vertical turnover.
        y = np.arange(len(crop))
        t = (y+.5)/len(y)
        prediction = np.interp(t, [0., .55, 1.], [top, middle, end])
        shifts = np.arange(-10, 11)
        x = np.rint((prediction-origin)[:, None]*SCALE).astype(int)+shifts
        z = cv.GaussianBlur(crop, (5, 17), 1.2, sigmaY=3.)
        costs = z[y[:, None], x]+.21*shifts**2
        edge = (x[y, costs.argmin(axis=1)]+.5)/SCALE+origin
        outer = np.polynomial.Polynomial.fit(t, edge, 3)(t) + sign*.62
        # The inner portion disappears under the measured light surface.
        lip = bright[:, ::sign]
        limit = (np.argmax(lip, axis=1)+.5)/SCALE
        visible = np.any(lip, axis=1)
        limit = np.interp(y, y[visible], limit[visible])
        inner = origin+(limit if sign > 0 else 30.-limit)+sign*1.5
        inner = outer + sign*np.clip(sign*(inner-outer), .7, 11.)
        height = start+(y+.5)/SCALE
        both = np.vstack([np.column_stack([outer, height]),
                          np.column_stack([inner, height])[::-1]])
        curve = cv.approxPolyDP(both.astype(np.float32), .16, True).reshape(-1, 2)
        planes.append(curve.astype(float))
    return planes


def cheek_return(ink):
    """Join the two photographed jaw rails inside the black mouth.

    The tip of a rail is sometimes in shadow. Read the dark side plane up
    to the cheek rather than extending a lit strip through it.
    """
    key = ink.key
    jaw = ink.features.get("jaw")
    if not jaw:
        return
    l, t, r, b = extent(jaw.vertices)
    if key == 5908:
        r = extent(ink.features["jaw-right"].vertices)[2]
    # The back edge of the upper corners is only visible on the approach.
    corners = {
        5918:(188,274,151), 5919:(181,286,141), 5920:(173,291,129),
        5921:(167,300,132), 5922:(159,302,144), 5923:(151,309,157),
        5924:(144,315,155), 5925:(123,344,145), 5926:(110,363,126),
        5927:(101,365,128), 5928:(86,384,143), 5929:(84,387,158),
        5931:(77,393,145), 5932:(71,402,134)
    }
    edge = ink.features["nose"].vertices[:, 1].max()
    cl, cr, top = corners.get(key, (l+.4, r-.4, edge-2))
    x0 = max(0, int(min(l, cl)-2)*4)
    x1 = min(488, int(max(r, cr)+3))*4
    y0 = max(0, int(top)*4)
    y1 = min(1440, int(b*4))
    jaw_field = np.zeros((y1-y0, x1-x0), np.uint8)
    rail = np.zeros_like(jaw_field)
    # One outer contour turns continuously from the overhang down the
    # shaded side of the jaw. Follow its outer edge, not the inner limit
    # of the light. Drawing those two shapes separately leaves a square
    # ledge where their pen outlines meet.
    wall = np.zeros_like(jaw_field)
    for plane in side_planes(ink, jaw):
        cv.fillPoly(wall, [np.rint(plane*SCALE-[x0, y0]).astype(np.int32)], 1)
    rail |= wall
    jaw_field |= wall
    for name, part in ink.features.items():
        if name.startswith("jaw") or name.startswith(("upper-", "lower-", "shared-")):
            line = np.rint(part.vertices*4-[x0, y0]).astype(np.int32)
            cv.fillPoly(jaw_field, [line], 1)
            if name.startswith("jaw"):
                cv.fillPoly(rail, [line], 1)
    z = ink.field[y0:y1, x0:x1]
    inside = np.zeros_like(jaw_field)
    plate = np.zeros_like(jaw_field)
    crown = ink.features["crown"].vertices
    cv.fillPoly(plate, [np.rint(crown*SCALE-[x0,y0]).astype(np.int32)], 1)
    for j, v in enumerate(jaw_field):
        occupied = np.flatnonzero(v)
        if len(occupied):
            inside[j, occupied[0]:occupied[-1]+1] = 1
    # Stop at the lit outer edge instead of inventing anatomy behind the rail.
    for flip, anchor in [(False, cl), (True, cr)]:
        side = rail[:, ::-1] if flip else rail
        a = (x1-anchor*4) if flip else (anchor*4-x0)
        half = side.shape[1]//2
        near = side[:, :half].copy()
        tip = np.flatnonzero(near[:, :max(1, int(half*.41))].any(1))
        if not len(tip):
            continue
        target = int(tip[0])
        distal = int(np.argmax(near[target]))
        outer = inside[:, ::-1] if flip else inside
        if 5925 <= key <= 5932:
            step = -1 if flip else 1
            xs = outer_edge(z[:, ::step], plate[:, ::step], near, a, target)
            for y, x in enumerate(xs):
                outer[y, x:half+1] = 1
            continue
        for y in range(target+1):
            f = y/max(1, target)
            x = int(round((1-f)*a+f*distal))
            outer[y, max(0, x):half+1] = 1
    # Crop off the bottom rim, which is already inked on the moving chin.
    inside = cv.morphologyEx(inside, cv.MORPH_CLOSE, np.ones((9, 5), np.uint8))
    v = contour_of(inside, x0, y0, .63)
    ink.features["lining"] = Feature("lining", v, 0, [])
    if key not in corners:
        return
    hidden = np.zeros_like(inside)
    for name, part in ink.features.items():
        if name in ("jaw", "jaw-right", "crown") or name.startswith(("upper-", "lower-", "shared-")):
            cv.fillPoly(hidden, [np.rint(part.vertices*4-[x0, y0]).astype(np.int32)], 1)
    yy, xx = np.ogrid[:len(z), :z.shape[1]]
    sides = np.abs(xx-(z.shape[1]-1)*.5) > .15*z.shape[1]
    # On the left the print lifts the ink above 32. The two dark slits
    # are visible against planes of level 60 and above. Only those planes
    # which originate at the overhang belong to the return of the cheek.
    half = np.uint8((z > 51) & (inside > 0) & (hidden == 0) & sides & (yy < len(z)*.62))
    half = cv.morphologyEx(half, cv.MORPH_OPEN, cv.getStructuringElement(cv.MORPH_ELLIPSE, (5, 5)))
    _, labels = cv.connectedComponents(half, connectivity=8)
    under_cheek = cv.dilate(plate, np.ones((25, 13), np.uint8))
    near = np.unique(labels[(under_cheek > 0) & (half > 0)])
    half = np.uint8(np.isin(labels, near)) | wall
    if wall.any():
        half = cv.morphologyEx(half, cv.MORPH_CLOSE,
                               cv.getStructuringElement(cv.MORPH_ELLIPSE, (9, 13)))
    shapes(ink, "cheek", half, (x0, y0), max(5, (cr-cl)*.15), .83)


def forehead(ink):
    """Retain the shallow shade between the orbits and both temple turns."""
    key = ink.key
    if not 5918 <= key <= 5932:
        return
    skull = ink.features["crown"].vertices
    nose = ink.features["nose"].vertices
    left = ink.features["left-socket"].vertices
    right = ink.features["right-socket"].vertices
    a = int((left[:, 0].max()-np.ptp(left[:, 0])*.25)*4)
    b = int((right[:, 0].min()+np.ptp(right[:, 0])*.25)*4)
    top = int(max(0., min(left[:, 1].min(), right[:, 1].min())-4)*4)
    floor = int((nose[:, 1].min()+np.ptp(nose[:, 1])*.18)*4)
    valley = ink.field[top:floor, a:b]
    # The upper plane on 5925 is distinctly darker. The higher cutoff
    # in the rest of the approach follows emulsion noise into the dome.
    threshold = 158 if key == 5925 else 171
    bridge = cv.GaussianBlur(valley, (15, 15), 3.) < threshold
    bridge[-int(np.ptp(nose[:, 1])*.72)-1:] = False
    brow = contour_of(bridge, a, top, 1.85)
    ink.features["brow-0"] = Feature("brow-0", brow, threshold, [])

    # Trace the outer ink line at the temples. The dark line through the
    # tree is very close to the actual return. Use two different searches
    # constrained by its observed onset, greatest width and point of return.
    limits = {
        5918: ((98, 122, 130, 2, 5), (96, 117, 128, 2, 5)),
        5919: ((86, 111, 123, 1, 6), (86, 112, 121, 1, 6)),
        5920: ((61, 102, 124, 2, 9), (66, 110, 129, 2, 11)),
        5921: ((46, 107, 128, 2, 10), (43, 112, 132, 2, 12)),
        5922: ((36, 104, 125, 2, 9), (42, 106, 130, 2, 11)),
        5923: ((39, 107, 135, 1, 11), (43, 106, 133, 1, 11)),
        5924: ((21, 98, 120, 2, 11), (32, 103, 131, 2, 12)),
        5925: ((0, 90, 126, 8, 13), (0, 98, 126, 3, 15)),
        5926: ((0, 79, 111, 3, 11), (0, 89, 119, 5, 12)),
        5927: ((0, 78, 111, 4, 13), (0, 94, 121, 6, 17)),
        5928: ((0, 89, 118, 6, 12), (0, 90, 127, 3, 20)),
        5929: ((0, 74, 115, 9, 15), (0, 62, 126, 13, 19)),
        5931: ((0, 69, 119, 7, 15), (0, 58, 124, 18, 18)),
        5932: ((0, 74, 117, 8, 16), (0, 56, 125, 14, 19))
    }
    contour = np.zeros(ink.field.shape, np.uint8)
    cv.fillPoly(contour, [np.rint(skull*SCALE).astype(np.int32)], 1)
    for sign, side, section in zip((1, -1), ("left", "right"), limits[key]):
        start, crest, end, opening, depth = section
        y0, y1 = start*4, end*4
        inside = np.argmax(contour[y0:y1, ::sign], axis=1) / 4.
        y = np.arange(y0,y1)/4.
        search = np.interp(y, [start, crest, end], [opening, depth, 1.])
        dark = cv.GaussianBlur(ink.field[y0:y1, ::sign], (7, 17), 1.35, sigmaY=3.)
        candidates = np.rint(4*(inside-search)).astype(int)[:,None] + np.arange(-20,21)
        values = dark[np.arange(len(y))[:,None], candidates]
        penalty = np.square(np.arange(-20,21)*.28)
        offset = np.argmin(values+penalty[None,:],axis=1)
        observed = (candidates[np.arange(len(y)), offset]+2)/4.
        # A photographed taper is a single uninterrupted arc. Reject
        # branch crossings and carry the fitted edge through their ink.
        along = (y-start)/(end-start)
        fit = np.polynomial.Polynomial.fit(along,observed,4)
        for _ in range(3):
            w = 1./np.maximum(1.,np.abs(fit(along)-observed))
            fit = np.polynomial.Polynomial.fit(along, observed, 4, w=w)
        rim = np.minimum(inside,fit(along))
        fade = np.clip((end-y)/9.,0,1)
        if start:
            fade *= np.clip((y-start)/8.,0,1)
        rim = inside+(rim-inside)*fade
        border = np.column_stack([rim,y])
        hidden = np.column_stack([inside+3.,y])[::-1]
        points = np.vstack([border,hidden])
        if sign < 0:
            points[:,0] = 488.-points[:,0]
        curve = cv.approxPolyDP(points.astype(np.float32),.29,True).reshape(-1,2)
        name = side+"-temple-0"
        ink.features[name] = Feature(name,curve.astype(float),0,[])
