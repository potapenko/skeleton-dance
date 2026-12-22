"""Subpixel boundary measurements and labelled counts for the private drawing desk."""
import cv2 as cv
import numpy as np


def boundaries(selected, response):
    """Return closed rings, including captive holes. Units are camera pixels.

    Thresholding locates the region. Position between samples comes from
    the signed pen response. The 3x grid is temporary. Each surviving knot
    constrains the cubic drawn by the projector. Cap curvature smoothing at
    small distances so rapid returns behind fingers and teeth stay sharp.
    """
    if not selected.any():
        return []
    x, y, width, height = cv.boundingRect(selected.astype('u1'))
    x, y = max(x-2, 0), max(y-2, 0)
    crop = np.s_[y:y+height+4, x:x+width+4]
    field = np.clip(abs(response[crop]), 3, 68)
    signed = np.where(selected[crop], field, -field).astype('f')
    fine = cv.resize(signed, None, fx=3, fy=3, interpolation=cv.INTER_LINEAR)
    fine = cv.GaussianBlur(fine, (3, 3), .72)
    curves, _ = cv.findContours((fine > 0).astype('u1'), cv.RETR_LIST, cv.CHAIN_APPROX_NONE)
    result = []
    for curve in curves:
        if len(curve) < 5 or abs(cv.contourArea(curve)) < 2.5:
            continue
        points = curve[:, 0, :].astype('f')
        # Symmetric smoothing along the arc only. Preserve its registration.
        near = (np.roll(points, -1, 0) + np.roll(points, 1, 0))
        far = (np.roll(points, -2, 0) + np.roll(points, 2, 0))
        points = .32 * points + .23 * near + .11 * far
        if len(points) > 30:
            # Centre ink wobble without softening a short return. Radius
            # measured in thirds of a camera pixel along the same contour.
            laplacian = np.roll(points,-3,0)+np.roll(points,3,0)-2*points
            weight = np.clip(.30-.125*np.linalg.norm(laplacian,axis=1),0,.25)
            points += weight[:,None]*laplacian
        points = cv.approxPolyDP(points, .57, True).reshape(-1, 2)
        if len(points) < 3:
            continue
        points = (points+.5) / 3 + np.array([x, y], dtype='f')
        # The camera can clip the ends of limbs. Do not draw an inset
        # artificial ink edge right at the clipping plane.
        for axis, edge in enumerate((488, 360)):
            q = points[:, axis]
            q[q < .25] = -1
            q[q > edge-.25] = edge+1
        result.append(points)
    return result


def outline_events(curve, span=3.0):
    """Identify ordered tip/return pairs at the measured width of a pen line.

    Retain signed turns, inter-event distances and subpixel positions, even
    when a tip is not identifiable as an anatomical part in projection.
    """
    edges = np.roll(curve, -1, 0) - curve
    distance = np.cumsum(np.r_[0, np.linalg.norm(edges, axis=1)])
    length = distance[-1]
    if length < 4:
        return []
    at = distance[:-1]
    def sample(shift):
        return np.column_stack([np.interp((at+shift) % length, distance,
                               np.r_[q, q[0]]) for q in curve.T])
    radius = min(span, length*.21)
    a, b = curve-sample(-radius), sample(radius)-curve
    turn = np.degrees(np.arctan2(a[:, 0]*b[:, 1]-a[:, 1]*b[:, 0], np.sum(a*b, axis=1)))
    indices = []
    for i in np.argsort(-abs(turn), kind='stable'):
        if abs(turn[i]) < 53:
            break
        if not any(np.sign(turn[i]) == np.sign(turn[j]) and
                   min(abs(at[i]-at[j]), length-abs(at[i]-at[j])) < radius for j in indices):
            indices.append(int(i))
    ordered = sorted(indices)
    return [[i, round(float(turn[i])), round(float((at[i]-at[ordered[k-1]]) % length), 2)]
            for k, i in enumerate(ordered)]


def inventory(group):
    for kind, rings in group.items():
        records = []
        for points in rings:
            events = outline_events(points)
            x, y = points.min(0)
            x1, y1 = points.max(0)
            centre = (x+x1)/2
            # Include a zero for a genuinely smooth side, independent of
            # the other side. Ink holes have the opposite winding.
            counts = [[sum((points[i, 0] >= centre) == right and (angle > 0) == inward
                           for i, angle, _ in events) for inward in (False, True)]
                      for right in (False, True)]
            records.append(dict(box=[round(float(v), 2) for v in (x, y, x1, y1)],
                                hole=cv.contourArea(points, oriented=True) > 0,
                                sides=np.asarray(counts).tolist(), turns=events))
        yield kind, records
