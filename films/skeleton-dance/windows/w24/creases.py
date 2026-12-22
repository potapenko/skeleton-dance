"""Read the pen where a tapered stroke enters the pale face.

The plate, apertures and tooth rows have independent contours. A narrow
stroke running in from the silhouette is liable to vanish when fitting
the plate to the outer edge. Revisit only the photographed incisions.
The pairs below are search windows on the left and right of the screen.
An absent window can also mean the mark is already part of the outline.
"""
import cv2 as cv
import numpy as np

from contours import SCALE
from survey import require


CHEEKS = {
    5895: ((217,153,226,158), (247,153,255,158)),
    5904: ((215,153,224,158), (244,153,252,158)),
    5907: ((216,150,222,154), (245,149,253,154)),
    5908: ((215,143,220,147), (248,145,255,150)),
    5909: ((213,144,222,149), None),
    5910: ((214,149,224,154), (247,150,255,154)),
    5913: ((208,147,221,156), (248,148,260,155)),
    5914: ((206,140,217,149), (248,139,263,149)),
    5915: ((199,144,213,154), (253,144,262,154)),
    5916: ((196,149,210,158), (260,147,269,156)),
    5917: ((199,154,214,162), (246,154,263,164)),
    5918: (None, (253,154,259,160)),
    5919: (None, (257,139,265,145)),
    5920: ((201,132,207,137), (260,125,266,132)),
    5921: ((187,137,206,146), (267,140,279,148)),
    5922: (None, (263,150,277,156)),
    5923: ((185,160,193,166), (263,165,276,171)),
    5924: (None, (267,164,275,169)),
    5925: (None, (300,143,307,148)),
    5926: ((153,128,181,136), (301,125,318,133)),
    5927: ((157,137,198,148), (302,140,316,148)),
    5928: ((165,148,182,156), (299,155,310,161)),
    5929: ((156,162,178,176), (295,165,328,185)),
    5931: ((148,154,168,166), (299,149,325,165)),
    5932: ((143,113,173,146), (294,118,329,144)),
    6129: ((215,121,221,124), (247,121,254,125)),
    6130: ((216,105,223,110), (246,105,254,110)),
    6133: ((213,154,223,158), (242,154,252,159)),
    6201: ((216,102,224,106), None),
    6204: ((216,100,225,106), None),
    6212: ((216,139,225,143), None),
}

TEMPLES = {
    5893: ((213,140,216.5,149), (254,140,258,148)),
    5896: (None, (256,139,260,146)),
    5906: ((215,142,219,152), (261,141,265,153)),
    5907: (None, (258,140,261,148)),
    5908: (None, (260,135,264,142)),
    5909: (None, (262,135,266,141)),
    5910: ((203,137,207,144), None),
    5913: ((191,134,195,142), (270,131,275,139)),
    5914: ((189,134,194,142), (274,122,280,134)),
    5915: ((187,134,192,143), (276,130,282,139)),
    5916: ((184,133,189,140), (280,129,285,137)),
    5917: ((176,124,180,136), (282,123,287,132)),
    5918: ((170,122,176,132), (289,121,295,130)),
    5976: ((209,141,213.5,151), (256,139,260,150)),
    6087: ((213,131,217,142), (254,130,258,140)),
    6089: ((213,124,217,136), (254,125,258,136)),
    6091: ((212,119,216,128), (252,117,256,128)),
    6129: ((212,110,217,119), None),
    6130: ((211,97,215,107), None),
    6132: ((214,117,218,130), (253,117,257,129)),
    6133: ((208,142,212,151), None),
    6135: ((213,118,217,129), None),
    6200: ((215,119,219,127), None),
    6201: ((212,88,216,97), None),
    6202: ((214,61,218,70), None),
    6204: ((212,88,216,97), (253,89,257,98)),
    6212: (None, (252,130,257,139)),
}


def incisions(ink):
    for part, regions in (("cheek", CHEEKS), ("temple", TEMPLES)):
        for side, box in zip(("left", "right"), regions.get(ink.key, ())):
            if box is None:
                continue
            x, y, r, b = (int(n*SCALE) for n in box)
            plane = ink.field[y:b, x:r]
            visible = np.zeros(plane.shape, np.uint8)
            boundary = ink.features["crown"].vertices*SCALE - [x, y]
            cv.fillPoly(visible, [np.rint(boundary).astype(np.int32)], 1)
            # Carry the dark end fractionally under the outside nib so
            # that the two strokes stay joined when the skull opens.
            visible = cv.dilate(visible, cv.getStructuringElement(cv.MORPH_ELLIPSE, (5, 5)))
            # The opposite side is not free to expand into the orbit.
            # Retain the light bridge where the negative resolves it.
            holes = np.zeros(plane.shape, np.uint8)
            for name in (side+"-socket", "nose"):
                boundary = ink.features[name].vertices*SCALE - [x, y]
                cv.fillPoly(holes, [np.rint(boundary).astype(np.int32)], 1)
            if ink.key != 5916 or side != "right":
                gap = 9 if part == "temple" else 5
                holes = cv.dilate(holes, np.ones((gap, gap), np.uint8))
            visible[holes > 0] = 0
            level = 143 if part == "cheek" else 131
            line = np.uint8((plane < level) & (visible > 0))
            line = cv.morphologyEx(line, cv.MORPH_CLOSE, np.ones((3, 3), np.uint8))
            count, labels, stats, _ = cv.connectedComponentsWithStats(line, connectivity=8)
            tag = f"crease-{part}-{side}"
            require(count > 1, f"Unresolved {tag} on {ink.key}")
            selected = 1+stats[1:, cv.CC_STAT_AREA].argmax()
            ink.save(tag, labels == selected, x, y, level, smooth=.48, min_hole=100.)
