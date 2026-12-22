"""Anatomical reading of the changing chest, supports and four limbs.

Entries nominate visible strokes of the private exposure in area order.
A slash separates screen sides. A plus does not imply an extra joint.
Where a single pen contour travels over a joint keep its actual notch.
"""
from anatomy import Ink

# Each column is a material group. Upper and lower shafts may be continuous.
# The hand is occluded by the nearer thigh on the approach. Keep the stub
# on each side of the crossing. The lower leg disappears out of the camera.
# key   ribs          spine       pelvis    clavicles  arms       legs
TRUNK = {
    5893: ("4 35 45", "25 24 28", "2", "-/18", "11 14/9 15", "6 12/8 7"),
    5895: ("9 40 55 30 36", "25 26", "1", "-", "6/8", "7/3"),
    5896: ("56 87 36 47 25 24 18 17", "34 31", "1", "-", "5/6", "8 9/7 11"),
    5904: ("9 35 52 27 34", "23 24", "1", "-", "6/8", "7/5"),
    5906: ("10 48 49 35 40", "42 43 41", "2", "22/-", "8/11 13", "6/3"),
    5907: ("9 54 38 45 26 31", "44 36 42", "1", "-/16", "3/6 25", "5/7 8"),
    5908: ("13 15 48 33 32 28 29", "41 36", "3", "-/10", "2/6 8", "5/1"),
    5909: ("12 13 37 30 26 25 27", "24 23", "2", "-/11", "0/3", "8/4 9"),
    5910: ("5 24 25 14 26", "21", "1", "-", "2/3", "7/4"),
    5911: ("2 16 57", "20 18", "0", "-", "1/3", "9 12/5"),
    5912: ("0 14 20", "24 15 21", "1", "10/12", "3/2", "11 16 23/7"),
    5913: ("3 33 15 14 26 34", "19 17 22", "2", "-/8", "1 11/4", "5 9/7"),
    5914: ("4 36 24 13 17", "14 15 19", "2", "9/-", "5 8 12/1", "3/7"),
    5915: ("4 9 15 12", "14 11 13", "3", "6/-", "2/1", "8/10"),
    5916: ("1 18 15 8 9", "10 11 16", "3", "7/6", "2/4", "-"),
    5917: ("1 14", "10 13 12 19", "4", "7/8", "2/3", "-"),
    5918: ("1 13 11", "15 9 12", "10", "7/6", "3 8/2", "-"),
    5919: ("1 10 9 6 5 17", "8", "-", "-", "2/3", "-"),
    5920: ("2 12 11 8 9 5 6", "-", "-", "-/7", "1/3", "-"),
    5921: ("1 11 10 7 8 6 5", "-", "-", "-", "3/2", "-"),
    5922: ("1 4 5 27", "-", "-", "-", "-/2", "-"),
    5923: ("1 8 11 22 29", "-", "-", "-/5", "2/4", "-"),
    5924: ("1 6 10 9", "-", "-", "-/5", "2/4", "-"),
    5925: ("1 6 7 22 8", "-", "-", "-/5", "2/4", "-"),
    5926: ("3 5 9 28", "-", "-", "-", "1/4", "-"),
    5927: ("5 4 7 6 8 26", "-", "-", "-", "2/3", "-"),
    5928: ("4 13 14 25", "-", "-", "-", "3/2 7", "-"),
    5929: ("7 4", "-", "-", "-", "3/2 34", "-"),
    5931: ("6 4 5 38", "-", "-", "-", "3 35 33/2 31 41", "-"),
    5932: ("13 7 4 31", "-", "-", "-", "3 34 35/2 19", "-"),
    5976: ("8 33 37 47 49", "36 40 38", "1", "-", "6/9 11", "7/2"),
    6087: ("7 40 44", "27 33 28", "2", "20/19", "4/12 15", "8 9/10 11"),
    6089: ("6 34 36", "25 29 27", "2", "16/-", "5/4", "11 9/3"),
    6091: ("7 28 39", "22 27 25", "3", "16/17", "11 8/6", "12 10/5"),
    6129: ("13 42 22 21 30 31 36 24 25 26 32", "35", "2", "15/18", "6 7/10 14", "8 9/11 12"),
    6130: ("9 22 23 18 26 31 32 21 25 24 30", "33", "3", "13/11", "6 8/7 14", "12 15/16 10"),
    6132: ("18 47 27 24 29 38 46 26 30 36 42", "43", "2", "11/16", "8 10/7 6", "13 9/12 15"),
    6133: ("43 51 41 52 23 34 57 30 39 33 48", "58", "9", "10/12", "2/6", "4/5"),
    6135: ("17 47 25 19 28 36 46 24 26 30 38", "44", "2", "8/15", "10 11/13 12", "9 14/6 7"),
    6200: ("6 31 36", "24", "7", "-", "1/3", "11 10/8"),
    6201: ("2", "43 19", "4", "11/-", "-/6 10", "8 7/5"),
    6202: ("4", "42 23 20", "5", "15/-", "10 9/2", "12 13/8"),
    6204: ("2", "38 29 27", "3", "19/18", "11 12/15 13", "8 14/10 7"),
    6212: ("8 31 51 24", "20 27 23", "3", "-/18", "1/11 9", "10 12/7"),
}


def read_ranks(ink, prefix, text, level=122):
    if text == "-":
        return
    for i, rank in enumerate(map(int, text.split())):
        ink.ranked(f"{prefix}-{i}", rank, level, .55)


def large_bones(ink: Ink):
    ribs, spine, pelvis, clavicles, arms, legs = TRUNK[ink.key]
    for name, text in (("rib", ribs), ("spine", spine), ("pelvis", pelvis)):
        read_ranks(ink, name, text)
    for name, text in (("collar", clavicles), ("arm", arms), ("leg", legs)):
        if text == "-":
            continue
        for side, half in zip(("left", "right"), text.split("/"), strict=True):
            read_ranks(ink, side+"-"+name, half)


def collisions(ink):
    """Read light strokes over light scenery independently of the main list."""
    k = ink.key
    if k == 5893:
        ink.probe("left-collar-0", (187, 138, 214, 157), 159)
        # The stone beside the fourth rib almost touches its lower edge.
        del ink.features["rib-0"]
        ink.probe("rib-0", (208, 172, 266, 211), 146,
                  omit=((208,198,214,205),))
    elif k == 5912:
        ink.probe("left-knee", (133, 297, 154, 324), 155)
    elif k == 5922:
        ink.probe("left-arm-0", (30, 169, 173, 360), 172, smooth=1.)
    elif k == 6201:
        ink.probe("left-arm-0", (147, 120, 194, 176), 190, smooth=.54)
        ink.probe("left-arm-1", (148, 173, 184, 224), 179, smooth=.51)
    elif k == 5928:
        # The projection at the lower margin runs into the jaw for less
        # than a pixel in this print. Read the two surfaces separately.
        ink.probe("rib-left-corner", (33, 267, 191, 360), 158, seed=(58,305))
