"""Tooth identification, screen left to right in each row.

These are nominations in the measured ink, not indices into a generic set of
teeth. A narrow exposed top face on a lower tooth gets a separate reading.
Some small drawings have a continuous light edge, or only a few cuts into it.
Never split one of those into an assumed row of separate white surfaces.
"""

# A negative nomination denotes a shared stroke of both rows. The first
# and last strokes can be just a sliver at the corner of the mouth.
ROWS = {
    5893: ("50 52 74", "58 55 51 47 73"),
    5895: ("70 63 66 49 62", "73 52 43 46 51"),
    5896: ("79 68 50 38 58", "85 65 62 48 80"),
    5904: ("67 59 64 45 58", "70 50 42 44 51"),
    5906: ("74 61 56 54 82", "75 53 45 50 67"),
    5907: ("62 80 65 60 79 94", "51 63 56 55 57"),
    5908: ("47 57 51 56 50 89", "69 65 53 58 61"),
    5909: ("53 46 52 44 47 59", "58 49 50 48 54"),
    5910: ("66 44 43 40 42 53 73", "61 56 55 47 49 48"),
    5911: ("73 50 45 42 43 48 58", "65 54 44 53 47 55 63"),
    5912: ("56 34 44 35 39 42 52", "51 58 37 54 38 53 50"),
    5913: ("62 50 36 38 30 41 49", "48 31 32 35 40"),
    5914: ("56 45 34 37 28 35 41 62", "50 33 29 31 25 42"),
    5915: ("40 33 27 28 22 21 34 44", "30 25 24 20 23 18"),
    5916: ("35 34 27 28 20 32 38 43", "23 24 21 29 31 36"),
    5917: ("-21 23 30 26 24 34 48", "33 31 27 35 29 28"),
    5918: ("-20 37 26 25 19 23 34 32 39", "43 40 27 29 36 35 30 38"),
    5919: ("36 31 27 18 12 20 22 29 33", "34 24 19 13 11 14 21"),
    5920: ("24 25 23 18 14 22 26 27", "31 17 15 19 21 16 29"),
    5921: ("28 15 25 26 13 16 22 24 21", "23 20 12 17 14 19 29 30"),
    5922: ("23 20 17 14 8 7 11 19 25", "26 18 15 10 12 9 13 16 24"),
    5923: ("26 19 9 14 10 -6 13 18 21", "28 20 16 15 12 17 23 24"),
    5924: ("23 26 13 17 12 -8 18 21 20", "28 24 19 22 14 15 25 27"),
    5925: ("20 18 17 14 9 11 10 13 16", "29 24 23 12 15 19 27 26"),
    5926: ("17 12 11 10 8 6 7 16 20", "21 22 18 13 15 14 19 23"),
    5927: ("12 15 16 11 9 10 13 20 22", "24 19 21 14 18 17 23 25"),
    5928: ("24 21 16 9 8 11 10 19 26 30", "23 22 20 17 15 18 12 27 29 28"),
    5929: ("26 21 17 13 8 6 5 9 18 19 28 25 32", "31 27 22 20 16 14 10 11 12 15 23 24 29 30 33"),
    5931: ("25 21 17 13 9 8 7 12 20 22 30 27 36", "34 26 23 19 16 14 11 10 15 18 24 28 29 32 37"),
    5932: ("26 24 21 14 8 6 5 10 20 25 28 30 33", "36 32 22 17 18 15 9 12 11 16 23 27 29 37 39"),
    5976: ("66 56 51 50 82", "64 53 44 48 58"),
    6087: ("101 66 65 74 79", "92 59 57 75 80"),
    6089: ("71 57 65 55 87", "96 53 67 47 77"),
    6091: ("91 52 70 56 64", "98 69 72 84 65"),
    6132: ("106 71 79 86 85", "114 93 94 102 104"),
    6135: ("85 82 92 91", "111 104 106 110 98"),
    6200: ("-74 64 76 66 -56", "67 78 73"),
    6201: ("-63 -38 -44 -49 64", "69"),
    6202: ("75 69 73 67 -45", "78 58 64 66"),
    6204: ("78 -56 62 -54 71", "77 64 91"),
    6212: ("-77 88 75 84", "65 56 66")
}
FACETS = {
    5909: "75", 5914: "78", 5915: "50 57 61", 5919: "50",
    5920: "52 47 36 50", 5925: "39 41 32 37",
    5926: "37 30 36 31 32 38 35 33", 5927: "34 29 28 32 31 33 30 35",
    5928: "31 36 34 35 33 32 39 38 45"
}


def teeth(ink):
    near = 5914 <= ink.key <= 5932
    for section, selection in zip(("upper", "lower"), ROWS.get(ink.key, ("", ""))):
        for j, i in enumerate(map(int, selection.split())):
            name = ("shared" if i < 0 else section) + "-" + str(j)
            ink.ranked(name, abs(i), 125 if near else 112, .53 if near else .33)
    for j, i in enumerate(map(int, FACETS.get(ink.key, "").split())):
        ink.ranked("facet-"+str(j), i, 122, .28)


def short_edges(ink):
    """Recover shallow dividers which do not produce a separate nomination."""
    k = ink.key
    if k == 5893:
        # The very first left top projects directly from the maxilla.
        ink.probe("upper-corner", (224, 160, 228, 166.5), 124, smooth=.31)
        ink.probe("upper-second", (228, 161, 232.5, 166.5), 132, smooth=.34)
    if k == 5917:
        ink.probe("upper-inner", (242, 166, 250, 180), 155, smooth=.49)
    if k == 6135:
        ink.probe("upper-corner", (221.5, 138, 225.5, 144), 93, smooth=.31)
    if k == 5923:
        del ink.features["shared-5"]
        ink.probe("upper-5", (236, 177, 254, 214), 158, smooth=.56)
        ink.probe("lower-centre", (236, 211, 254, 250), 158, smooth=.56)
    if k == 5924:
        del ink.features["shared-5"]
        ink.probe("upper-5", (236, 174, 254.5, 217), 159, smooth=.56)
        ink.probe("lower-side", (252, 213, 267, 255), 159, smooth=.56)
