"""The hands and feet need a second, finer reading of a worn line.

Work inside the local camera windows below. Their lower edges may be
the edge of the print, especially on the first contact and the return.
"""
import cv2 as cv
import numpy as np

from contours import SCALE

HANDS = {
    5893:(169,260,191,307,275,265,298,302), 5895:(172,253,198,301,264,249,286,296),
    5896:(177,242,202,296,263,241,282,294), 5904:(171,251,195,301,262,247,284,295),
    5906:(161,267,186,321,285,274,307,323), 5976:(158,264,182,320,281,271,304,322),
    5907:(155,279,180,329,282,273,309,327), 5908:(145,292,184,337,281,291,319,339),
    5909:(143,286,180,342,285,283,320,348), 5910:(122,312,162,360,294,315,334,360),
    5911:(119,328,157,360,301,329,337,360), 5912:(113,329,155,360,300,327,339,360),
    5913:(126,345,161,360,302,349,340,360),
    6087:(167,244,192,297,272,249,297,295), 6089:(164,232,194,284,273,236,301,288),
    6091:(162,219,198,276,274,224,306,272), 6129:(160,271,203,320,271,263,308,321),
    6130:(166,284,208,345,272,284,308,345), 6132:(159,251,197,311,282,239,314,302),
    6133:(148,197,189,248,285,187,322,235), 6135:(155,243,196,308,280,237,322,305),
    6200:(149,208,193,249,283,207,325,248), 6201:(158,218,191,263,282,219,322,267),
    6202:(163,221,196,278,278,222,306,279), 6204:(162,224,196,274,279,221,305,272),
    6212:(156,216,191,267,278,220,308,269)
}
FEET = {k:(168,348,237,360,237,348,307,360)
        for k in (5893,5895,5896,5904,6087,6089,6091,6129,6130,6202,6204,6212)}
FEET.update({
    5906:(159,336,225,360,265,340,350,360), 5976:(153,334,225,360,262,338,346,360),
    5907:(161,330,222,360,282,335,391,360), 5908:(157,328,222,360,299,323,419,360),
    5909:(158,330,224,360,343,338,386,360), 5910:(158,331,218,360,302,331,370,360),
    5911:(158,331,218,360,302,331,370,360), 5912:(152,333,194,360,310,342,341,360),
    6132:(152,301,235,360,235,301,308,360), 6133:(183,246,235,310,235,246,274,310),
    6135:(155,307,235,355,235,307,310,355), 6200:(173,288,235,344,235,289,294,344),
    6201:(168,324,235,360,235,324,300,360)
})


def islands(ink, box, level):
    """Only count marked pieces with a visible dark border beside them."""
    l, t, r, b = (v*SCALE for v in box)
    clip = ink.field[t:b, l:r]
    n, ids, stats, means = cv.connectedComponentsWithStats(
        np.uint8(clip >= level), connectivity=4)
    for i in range(1, n):
        x, y, w, h, area = stats[i]
        if x == 0 or y == 0 or x+w == r-l or (y+h == b-t and b != 1440) or area < 1.4*16:
            continue
        region = ids == i
        surround = cv.dilate(np.uint8(region), cv.getStructuringElement(cv.MORPH_ELLIPSE, (11, 11)))
        if np.median(clip[(surround > 0) & ~region]) > 96:
            continue
        yield (means[i]+[l, t])/SCALE, region, l, t

# Each reading pairs its cutoff with the individual visible marks in scan
# order. A dot denotes every mark in an isolated group. Small detached
# knuckles and contacting shafts are distinct. A missed end is an error.
FINGERS = {
    5893: ("115.", "100."),
    5895: ("115.", "115."),
    5896: ("115.", "100."),
    5904: ("115.", "130.0123"),
    5906: ("130.", "115.012"),
    5907: ("130.", "115."),
    5908: ("130.", "115."),
    5909: ("115.", "100."),
    5910: ("115.", "115.0123"),
    5911: ("130.", "115."),
    5912: ("130.", "130."),
    5913: ("-", "115."),
    5976: ("130.", "115.012"),
    6087: ("115.", "115."),
    6089: ("145.", "145."),
    6091: ("130.012456789", "115.012356789a"),
    6129: ("145.", "115."),
    6130: ("100.", "100."),
    6132: ("145.01345", "115."),
    6133: ("145.01256", "145.12345"),
    6135: ("130.", "115."),
    6200: ("130.01257", "130.012346"),
    6201: ("145.0124", "115.01235"),
    6202: ("145.", "115."),
    6204: ("145.0134567", "115.0123567"),
    6212: ("165.", "145.")
}

TOES = {
    5893: (100, 100), 5895: (115, 100), 5896: (130, 115), 5904: (115, 100),
    5906: (100, 130), 5907: (115, 130), 5908: (115, 115), 5909: (115, 0),
    5910: (100, 0), 5911: (115, 0), 5912: (0, 0), 5976: (100, 130),
    6087: (115, 115), 6089: (115, 115), 6091: (115, 115), 6129: (115, 115),
    6130: (100, 100), 6132: (100, 82), 6133: (130, 130), 6135: (100, 100),
    6200: (130, 115), 6201: (130, 130), 6202: (115, 115), 6204: (115, 115),
    6212: (115, 115)
}


def details(ink):
    k = ink.key
    if k not in HANDS:
        return
    for i, side in enumerate(("left", "right")):
        h = HANDS[k][i*4:i*4+4]
        code = FINGERS[k][i]
        if code != "-":
            cutoff, indices = code.split(".")
            for j, (_, region, x, y) in enumerate(islands(ink, h, int(cutoff))):
                if not indices or "0123456789abcdef"[j] in indices:
                    ink.save(f"{side}-finger-{j}", region, x, y, int(cutoff), .32)
        t = TOES.get(k, (0, 0))[i]
        if t:
            box = FEET[k][i*4:i*4+4]
            for j, (_, region, x, y) in enumerate(islands(ink, box, t)):
                ink.save(f"{side}-toe-{j}", region, x, y, t, .31)
    # In the first release the tips touch the bottom edge of the print.
    # Read the left and right fragments outside the planted toe positions.
    extra = {
        5911: {"left-finger":[27]},
        5912: {"left-toe":[60]},
        5976: {"left-palm":[23]},
        6129: {"left-toe":[58,89], "right-toe":[71]},
        6130: {"left-toe":[48,65,68]},
    }
    for tag, ranks in extra.get(k, {}).items():
        for j, rank in enumerate(ranks):
            ink.ranked(f"{tag}-edge-{j}", rank, 109, .32)
    if k == 6132:
        # The central pair has a very short pen cut at its hinge. The
        # dark notch runs toward the centre of the tilted finger from both sides.
        ink.probe("left-finger-middle-root", (173.5,271.5,181,288.25), 132, smooth=.32)
        ink.probe("left-finger-middle-tip", (177,288.5,184.5,304.5), 130, smooth=.32)
    if k == 6201:
        ink.probe("left-palm-0", (166, 220, 186, 232), 163, smooth=.6)
    if k == 5893:
        # Both outer shafts turn away from the lamp. Use the continuous
        # narrow crest at each side and preserve the tiny knuckle below.
        for name in ("left-finger-1", "left-finger-4", "left-finger-8",
                     "right-finger-0", "right-finger-3"):
            del ink.features[name]
        ink.probe("left-finger-turn", (175,270.5,178.5,281.5), 94, smooth=.33)
        ink.probe("right-finger-turn", (286,266.5,291.5,279), 70, smooth=.37,
                  omit=((286,270,288.5,279), (289.5,266.5,291.5,271)))
        ink.probe("left-finger-knuckle", (174,282,177,285.5), 79, smooth=.3)
        ink.probe("left-finger-end", (183.5,287,187.5,292), 85, smooth=.29,
                  seed=(185.5,289.5))
    if k == 5896:
        # A very dark turning tip can be missed between the two side edges.
        del ink.features["right-finger-6"]
        ink.probe("right-finger-turn", (272, 282, 277, 288), 78, smooth=.32)
        # Here the turn happens inside one ink contour. The tiny pale
        # oval at its end has a dark base connecting it to the hand.
        ink.probe("right-grip", (269.5,276,280,289), 82, dark=True, smooth=.58,
                  seed=(276.5,282.5), min_hole=200.)
    if k == 5911:
        ink.probe("left-finger-camera", (140,354.5,149,360), 148, smooth=.41)
    if k == 5912:
        # The lower line of the palm touches two ends. Read each of the
        # three portions left by the frame line. The open interval beside
        # them belongs to the lawn between shin and wrist.
        del ink.features["left-finger-1"]
        ink.probe("left-palm-base", (125,340,149,358.5), 170, smooth=.72,
                  seed=(140.5,351.5))
        ink.probe("left-finger-first", (120,350,131.5,360), 148, smooth=.36)
        ink.probe("left-finger-middle", (131.5,353,140.25,360), 151, smooth=.36)
        ink.probe("left-finger-camera", (140.75,358.25,148,360), 142, smooth=.29)
    if k == 6089:
        for j, box in enumerate(((279,274,284,281.5), (285,274,288.5,282),
                                 (290,275.5,294,282.5))):
            del ink.features[f"right-finger-{7+j}"]
            ink.probe(f"right-finger-end-{j}", box, 85, smooth=.32)
    if k == 6133:
        # Only a narrow edge survives behind the folded knee. Follow the
        # finger down and left until it joins the pen on the shin.
        ink.probe("left-finger-behind-knee", (174.5,223.5,182,237), 104, smooth=.36,
                  seed=(178.5,225.5), omit=((174.5,223.5,176.25,226.5),
                  (179,227,182,230.5), (177.25,230.5,182,237)))
    if k == 6200:
        # The middle end is seen almost along its axis on the recoil.
        ink.probe("right-finger-end-on", (305,228.5,309,232), 134, smooth=.28)
    turning_feet(ink)


def turning_feet(ink):
    k = ink.key
    if k in (5906, 5976):
        # Each turn has a sloping toe in partial shade, and a small
        # projection behind the opposite ankle. Keep their actual arcs.
        del ink.features["right-toe-4"]
        if k == 5906:
            ink.probe("left-heel-turn", (220,348.5,226,354.5), 132, smooth=.39)
            path = [(310,350), (318,351.6), (325,352.9), (331,355.4), (336.2,360)]
        else:
            ink.probe("left-heel-turn", (218,346,224,352), 132, smooth=.39)
            path = [(308.8,346.7), (317,347.5), (325,349.8), (332,353.7), (335.7,360)]
        ink.ridge("right-toe-rear", path, search=.8 if k == 5906 else .56, limit=1.22)
    if k == 5908:
        del ink.features["left-toe-2"]
        ink.ridge("left-toe-rear", [(175,360), (183,357.6), (191,355.6), (202,354.5)],
                  search=.7, limit=1.07)
    if k == 6133:
        del ink.features["right-toe-3"], ink.features["right-toe-6"]
        ink.ridge("right-toe-inner", [(252.3,274.4), (254,278.5), (255.6,283.2)],
                  search=.55, limit=1.)
        ink.ridge("right-toe-end", [(256.3,284.8), (258.2,289), (259.6,293.7)],
                  search=.55, limit=1.)
    if k == 6200:
        # Two peaks on either side of a crease belong to one short toe.
        del ink.features["left-toe-2"], ink.features["left-toe-3"]
        ink.ridge("left-toe-rear", [(197,315.3), (201,314), (205.5,311.8)],
                  search=.7, limit=1.)
