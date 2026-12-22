"""Subpixel profile measurements in the original camera's coordinate space."""
import math

import cv2 as cv
import numpy as np

from survey import require

SCALE = 4


def perimeter(points):
    return np.linalg.norm(np.roll(points, -1, axis=0) - points, axis=1)


def resample(points, n):
    """Uniform arclength parameters on a closed path, with no repeated endpoint."""
    d = np.r_[0., np.cumsum(perimeter(points))]
    t = np.arange(n) * (d[-1] / n)
    loop = np.vstack((points, points[:1]))
    return np.column_stack([np.interp(t, d, v) for v in loop.T])


def trace(contour, origin, smooth=.53):
    """Return a closed line of knots. Retain the registration of the ink edge.

    The boundary of a contour of sample centres is half a pitch inside the
    printed region. Move it back on its own outward normal before fitting.
    Reduce noise along the path, never through a gap to its opposite side.
    """
    p = (contour.reshape(-1, 2).astype(float) + np.array(origin) + .5) / SCALE
    if cv.contourArea(contour, oriented=True) < 0:
        p = p[::-1]
    arc = perimeter(p).sum()
    require(arc > .5, "Empty curve")
    p = resample(p, max(12, round(arc*SCALE)))
    tangent = np.roll(p, -2, 0) - np.roll(p, 2, 0)
    normal = np.column_stack([tangent[:, 1], -tangent[:, 0]])
    p += normal * (.5/SCALE / np.maximum(.01, np.linalg.norm(tangent, axis=1)))[:, None]
    radius = round(3*smooth*SCALE)
    if radius:
        u = np.arange(-radius, radius+1) / (smooth*SCALE)
        weight = np.exp(-.5*u*u)
        q = np.pad(p, ((radius, radius), (0, 0)), mode="wrap")
        p = np.column_stack([np.convolve(v, weight/weight.sum(), mode="valid") for v in q.T])
    tol = min(.21, max(.065, arc*.0025))
    v = cv.approxPolyDP(p.astype(np.float32), tol, True).reshape(-1, 2)
    if len(v) < 6:
        v = resample(p, 8)
    return v.astype(float)


def extent(v):
    return np.r_[v.min(axis=0), v.max(axis=0)]


def centre(v):
    m = cv.moments(v.astype(np.float32))
    if abs(m["m00"]) < 1.e-9:
        return v.mean(axis=0)
    return np.array([m["m10"]/m["m00"], m["m01"]/m["m00"]])


def contour_of(region, x=0, y=0, smooth=.53):
    contours, _ = cv.findContours(np.uint8(region), cv.RETR_EXTERNAL, cv.CHAIN_APPROX_NONE)
    require(len(contours), "Missing feature")
    return trace(max(contours, key=cv.contourArea), (x, y), smooth)


def profile(q, row, level):
    """Endpoints of ordered light runs at the requested camera height."""
    z = q[int(row*SCALE)].astype(float) - level
    crossing = np.flatnonzero((z[:-1] > 0) != (z[1:] > 0))
    pos = (crossing + .5 + z[crossing]/(z[crossing]-z[crossing+1])) / SCALE
    if z[0] > 0:
        pos = np.r_[0., pos]
    if z[-1] > 0:
        pos = np.r_[pos, len(z)/SCALE]
    return pos.reshape(-1, 2)


def diameter(v):
    """Major and minor projected axes, plus the tilt in degrees."""
    p = resample(v, 64)
    u, axis = np.linalg.eigh(np.cov(p.T))
    roll = math.degrees(math.atan2(axis[1, 1], axis[0, 1])) % 180
    return [*np.ptp(p @ axis, axis=0)[::-1], roll]
