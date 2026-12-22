"""Identify the photographed strokes and measure individual visible parts.

Area ranks nominate strokes within one exposure of this particular negative.
They have no meaning in a different edition. Checks on the private curve book
and the ordered inventories must be repeated if any nomination changes.
"""
from dataclasses import dataclass

import cv2 as cv
import numpy as np

from contours import SCALE, centre, diameter, extent, trace
from survey import require


@dataclass
class Feature:
    name: str
    vertices: np.ndarray
    level: int
    holes: list

    def report(self):
        l, t, r, b = extent(self.vertices)
        result = dict(name=self.name, box=[l, t, r, b],
                      centre=centre(self.vertices).tolist(), axes=diameter(self.vertices),
                      area=cv.contourArea(self.vertices.astype(np.float32)),
                      contours=1+len(self.holes), level=self.level)
        if "finger-" in self.name or "toe-" in self.name:
            # On a bent digit the centroid can fall outside the ink. Test
            # a witnessed interior point on the shaft as well as its ends.
            origin = np.floor([l*SCALE, t*SCALE])-3
            limits = np.ceil([r*SCALE, b*SCALE])-origin+3
            local = np.zeros(tuple(limits[::-1].astype(int)), np.uint8)
            outlines = [np.rint(v*SCALE-origin).astype(np.int32)
                        for v in [self.vertices]+self.holes]
            cv.fillPoly(local, outlines, 1)
            dist = cv.distanceTransform(local, cv.DIST_L2, 5)
            y, x = np.nonzero(dist >= .9*dist.max())
            sites = (np.column_stack((x, y)) + origin)/SCALE
            result["witness"] = sites[np.argmin(np.linalg.norm(sites-centre(self.vertices),
                                                                  axis=1))].tolist()
        return result


class Ink:
    """Contrast on both sides of a line distinguishes it from a patch of lawn."""
    def __init__(self, key, field):
        self.key = key
        self.field = field
        self.labels, self.boxes, self.centres = self.regions(135)
        self.regions_by_area = self.nominations()
        self.features = {}

    def regions(self, level):
        _, labels, boxes, centres = cv.connectedComponentsWithStats(
            np.uint8(self.field >= level), connectivity=4)
        return labels, boxes, centres

    def nominations(self):
        table = []
        s = SCALE
        near = 5914 <= self.key <= 5932
        # Keep only the strip needed for this component and its six-sample
        # neighbourhood. A second full contrast plane has no other consumer.
        kernel = cv.getStructuringElement(cv.MORPH_ELLIPSE, (13, 13))
        for i in np.argsort(-self.boxes[:, 4]):
            x, y, w, h, area = self.boxes[i]
            cx, cy = self.centres[i]/s
            if not i or area < 1.45*s*s or (not near and (cx < 85 or cx > 423 or cy < 31)):
                continue
            region = self.labels[y:y+h, x:x+w] == i
            eroded = cv.erode(np.uint8(region), np.ones((3, 3), np.uint8),
                              borderType=cv.BORDER_CONSTANT, borderValue=0)
            u, v = max(x-6, 0), max(y-6, 0)
            local = cv.erode(self.field[v:y+h+6, u:x+w+6], kernel)
            edge = local[y-v:y-v+h, x-u:x-u+w][region & (eroded == 0)]
            del local
            enclosed = x > 0 and y > 0 and x+w < 1951 and y+h < 1439
            if np.median(edge) > 99 or (np.percentile(edge, 80) > 138 and enclosed):
                continue
            if self.field[y:y+h, x:x+w][region].max() < 147:
                continue
            table.append(int(i))
        return table

    def save(self, name, image, x, y, level, smooth=.48, min_hole=.7):
        edges, hierarchy = cv.findContours(np.uint8(image), cv.RETR_CCOMP, cv.CHAIN_APPROX_NONE)
        require(edges, f"No ink on {self.key} {name}")
        outer = max(range(len(edges)), key=lambda j: cv.contourArea(edges[j]))
        loop = trace(edges[outer], (x, y), smooth)
        inner = [trace(c, (x, y), min(smooth, .48)) for i, c in enumerate(edges)
                 if hierarchy[0, i, 3] == outer and cv.contourArea(c) > min_hole*SCALE*SCALE]
        require(name not in self.features, f"Duplicate {self.key} {name}")
        self.features[name] = Feature(name, loop, level, inner)
        return self.features[name]

    def ranked(self, name, rank, level=135, smooth=.5, min_hole=.7):
        ident = self.regions_by_area[rank]
        x, y, w, h, _ = self.boxes[ident]
        region = self.labels[y:y+h, x:x+w] == ident
        if level != 135:
            # Recover the duller rim of the bone, but stop at its own pen line.
            u, v = max(0, x-10), max(0, y-10)
            crop = self.field[v:y+h+10, u:x+w+10]
            seed = np.zeros_like(crop, dtype=np.uint8)
            seed[y-v:y-v+h, x-u:x-u+w] = region
            border = cv.dilate(seed, cv.getStructuringElement(cv.MORPH_ELLIPSE, (5, 5)))
            _, labels = cv.connectedComponents(np.uint8((crop >= level) & (border > 0)),
                                               connectivity=4)
            indices = np.bincount(labels[seed > 0].ravel())
            require(len(indices) > 1, f"No centre for {name} at {self.key}")
            region = labels == (1+indices[1:].argmax())
            x, y = u, v
        if name == "crown":
            region = cv.morphologyEx(np.uint8(region), cv.MORPH_CLOSE,
                                     cv.getStructuringElement(cv.MORPH_ELLIPSE, (11, 11)))
        return self.save(name, region, x, y, level, smooth, min_hole)

    def probe(self, name, bounds, level, *, dark=False, smooth=.4, omit=(), min_hole=.7, seed=None):
        """A measured local maximum, never a substitute for invisible anatomy."""
        l, t, r, b = (int(z*SCALE) for z in bounds)
        crop = self.field[t:b, l:r]
        region = crop < level if dark else crop >= level
        if omit:
            for a, c, d, e in omit:
                region[int(c*SCALE)-t:int(e*SCALE)-t, int(a*SCALE)-l:int(d*SCALE)-l] = False
        if seed is not None:
            _, labels = cv.connectedComponents(np.uint8(region), connectivity=4)
            i = labels[int(seed[1]*SCALE)-t, int(seed[0]*SCALE)-l]
            require(i, f"Lost the interior of {name} on {self.key}")
            region = labels == i
        return self.save(name, region, l, t, level, smooth, min_hole)

    def ridge(self, name, guides, *, search=.9, limit=1.9):
        """Measure a pale strip against the two troughs flanking it.

        A foreshortened toe can be darker than the surrounding lawn. Its
        line stays continuous even when the central samples of the pale
        surface disappear at a single level. Read across the shaft. The
        guide identifies the run and the direction of its turn.
        """
        guide = np.asarray(guides, float)
        arc = np.r_[0., np.cumsum(np.linalg.norm(np.diff(guide, axis=0), axis=1))]
        count = max(8, round(arc[-1]*SCALE))
        along = np.linspace(0., arc[-1], count)
        axis = np.column_stack([np.interp(along, arc, v) for v in guide.T])
        delta = np.gradient(axis, axis=0)
        tangent = cv.GaussianBlur(delta, (1, 9), 1.8)
        normal = np.column_stack([-tangent[:, 1], tangent[:, 0]])
        normal /= np.linalg.norm(normal, axis=1)[:, None]
        distances = np.arange(-28, 29)/8.
        sites = (axis[:, None, :]+normal[:, None, :]*distances[None, :, None])*SCALE-.5
        cross = cv.remap(self.field, sites.astype(np.float32), None,
                         cv.INTER_LINEAR, borderMode=cv.BORDER_REPLICATE)
        # Follow local contrast. The next fingertip can be much brighter
        # than the intended one at a bend or near an overlap.
        band = np.flatnonzero(abs(distances) <= search)
        peaks = band[(cross[:, band]-distances[band]**2*20).argmax(axis=1)]
        sides = []
        for sign in (-1, 1):
            edges = []
            for i, top in enumerate(peaks):
                section = cross[i, top::sign]
                floor = section[:round(limit*8)+4].min()
                fall = .5*(section[0]+floor)
                reach = np.flatnonzero(section <= fall)
                n = min(round(limit*8), int(reach[0]))
                edges.append(distances[top]+sign*n/8.)
            sides.append(axis+normal*np.array(edges)[:, None])
        polygon = np.rint(np.vstack((sides[0], sides[1][::-1]))*SCALE-.5).astype(np.int32)
        polygon[:, 1] = np.clip(polygon[:, 1], 0, self.field.shape[0]-1)
        x, y, w, h = cv.boundingRect(polygon)
        region = np.zeros((h, w), np.uint8)
        cv.fillPoly(region, [(polygon-[x,y]).astype(np.int32)], 1)
        return self.save(name, region, x, y, 0, smooth=.51, min_hole=100.)
