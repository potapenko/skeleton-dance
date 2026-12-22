"""Closed, subpixel contours and a separate inventory for review at camera scale."""
from dataclasses import dataclass
import cv2 as cv
import numpy as np


@dataclass
class Outline:
    knots: np.ndarray
    inside: bool
    owner: int = 0

    def extent(self):
        return np.r_[self.knots.min(0), self.knots.max(0)]


def outlines(field, *, minimum=.68, scale=4):
    """Locate zero crossings between the sampled peaks and valleys.

    Each sample is at a pixel centre. At a boundary the fitted curve
    passes between the last inside and first outside sample. Recover
    corners before choosing the cubic tangents at projection.
    """
    field=cv.GaussianBlur(field,(3,3),.43)
    up = cv.resize(field, None, fx=scale, fy=scale, interpolation=cv.INTER_CUBIC)
    lines, tree = cv.findContours(np.uint8(up>0), cv.RETR_CCOMP, cv.CHAIN_APPROX_NONE)
    if not lines:
        return
    for path, (_, _, _, parent) in zip(lines, tree[0]):
        if cv.contourArea(path) < minimum*scale**2:
            continue
        # The radius of a return can be considerably smaller than the
        # width of a tooth. Keep the knots on both sides of the gap.
        p = path[:,0].astype('f')
        normal = np.roll(p,-2,0)-np.roll(p,2,0)
        normal = np.column_stack((normal[:,1], -normal[:,0]))
        normal *= (.5/np.maximum(np.linalg.norm(normal,axis=1),1.))[:,None]
        # External boundaries run counterclockwise in y-down coordinates.
        p = (p + .5 - normal) / scale
        p = (p*.50 + np.roll(p,-1,0)*.25 + np.roll(p,1,0)*.25)
        if np.ptp(p,0).min() < .23:
            continue
        k = cv.approxPolyDP(p, .19 if len(p)<95 else .27, True).reshape(-1,2)
        if len(k) < 3:
            continue
        yield Outline(np.round(k*64).astype(np.int16)/64., parent >= 0)


def intersections(p, axis, position):
    q = np.roll(p,1,axis=0)
    valid = (p[:,axis]>position)!=(q[:,axis]>position)
    a,b = p[valid],q[valid]
    t = (position-a[:,axis])/(b[:,axis]-a[:,axis])
    return sorted(a[:,1-axis]+(b[:,1-axis]-a[:,1-axis])*t)


def turns(p):
    # Use the original two sides of each turn. Measure the amount and
    # direction of the bend independently on each side.
    h = np.roll(p,1,0)-p
    j = np.roll(p,-1,0)-p
    sine = h[:,0]*j[:,1]-h[:,1]*j[:,0]
    cosine = -(h*j).sum(1)
    return np.degrees(np.arctan2(sine,cosine))


def inventory(writer, n, material, data):
    """Full coordinates, traversal order, signed bends and occluded gaps."""
    for i, c in enumerate(data):
        p = c.knots
        x,y,r,b = c.extent()
        bends = turns(p)
        coords = " ".join(f"{u:.2f}/{v:.2f}/{turn:.0f}" for (u,v),turn in zip(p,bends))
        writer.writerow([n,c.owner,material,i,'inside' if c.inside else 'outside',
                        f'{x:.2f}',f'{y:.2f}',f'{r-x:.2f}',f'{b-y:.2f}',
                        len(p),int((bends>30).sum()),int((bends< -30).sum()),coords])
