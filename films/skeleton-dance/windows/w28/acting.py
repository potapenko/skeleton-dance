"""Correspondence guides for the two performers and the bird.

Search centres, not drawing data. A feature is measured on its own exposure.
The discontinuities are as important as the motions. The stick is no longer
a child of the wrist on release, for example.
"""
import cv2 as cv
import numpy as np

from strikes import guides


def representative(n):
    # True holds checked on the exposure sheet. No easing through a stop.
    for first, stop, pose in [(7045,7051,7048), (7056,7059,7057),
                              (7066,7072,7068), (7079,7086,7082),
                              (7097,7117,7106), (7149,7151,7149),
                              (7156,7161,7157), (7168,7177,7170),
                              (7182,7184,7182)]:
        if first <= n < stop:
            return pose
    return n


# The wrists cross on the discard. The moving skull and folded legs pass
# in front of the player on the way down. Each column keeps its identity.
# Columns are near hand, far hand and the player's head.
RELEASE = {
    7051: (118,161, 244,177, 195,85),
    7052: ( 96,138, 190,161, 190,76),
    7053: ( 65,109, 140,132, 179,67),
    7054: ( 46,103, 109,111, 177,62),
    7058: ( 46,103, 109,111, 177,62),
    7059: ( 91, 51, 156, 67, 183,68),
    7060: (153, 33, 216, 57, 197,72),
    7061: (218, 42, 271, 60, 199,91),
    7062: (272, 76, 325, 88, 208,99),
    7063: (296,133, 356,137, 210,112),
    7064: (289,195, 365,190, 210,130),
    7065: (270,247, 351,233, 210,143),
    7066: (249,289, 342,277, 212,150),
    7071: (249,289, 342,277, 212,150),
    7072: (251,263, 341,237, 208,143),
    7073: (244,209, 342,186, 205,127),
    7074: (233,165, 331,148, 198,111),
    7075: (206,115, 310,121, 190,94),
    7076: (185, 86, 279,100, 184,81),
    7077: (159, 57, 251, 80, 178,66),
    7078: (132, 18, 238, 58, 167,55),
    7079: (101,  5, 227, 38, 156,44),
    7085: (101,  5, 227, 38, 156,44),
    7086: (130, 12, 249, 52, 177,51),
    7087: (157, 19, 278, 62, 191,60),
    7088: (177, 30, 287, 59, 197,61),
    7089: (166, 42, 284, 54, 194,59),
    7090: (129, 25, 282, 53, 191,55),
    7091: (111, 20, 267, 44, 184,53),
    7092: (110, 19, 266, 38, 177,52),
    7093: ( 72, 15, 234, 16, 151,49)
}
# Pelvis, rib centre, skull, toes and fingertips of the other dancer.
FALL = {
    6925: (265,221, 374,286, 448,283, 287,320, 421,320),
    7020: (265,221, 374,286, 448,283, 287,320, 421,320),
    7021: (262,236, 374,286, 448,284, 287,320, 431,320),
    7027: (262,236, 374,286, 448,284, 287,320, 431,320),
    7028: (244,260, 374,286, 448,284, 287,320, 425,325),
    7032: (244,260, 374,286, 448,284, 287,320, 425,325),
    7033: (238,286, 368,296, 446,288, 287,320, 410,335),
    7038: (238,286, 368,296, 446,288, 287,320, 410,335),
    7039: (258,296, 366,297, 445,287, 300,326, 405,339),
    7040: (270,302, 363,303, 444,289, 303,336, 399,348),
    7071: (270,302, 363,303, 444,289, 303,336, 399,348),
    7072: (261,268, 368,275, 455,254, 285,341, 397,348),
    7073: (252,215, 359,219, 429,205, 287,338, 401,340),
    7074: (229,166, 339,179, 413,158, 248,298, 373,306),
    7075: (207,117, 308,142, 393,148, 193,250, 355,288),
    7076: (179, 87, 282,106, 371,115, 170,215, 324,250),
    7077: (163, 57, 257, 72, 344, 77, 147,194, 292,224),
    7078: (130, 15, 244, 35, 321, 52, 125,155, 275,192),
    7079: (103,  4, 213, 18, 280, 28,  96,140, 236,169),
    7085: (103,  4, 213, 18, 280, 28,  96,140, 236,169),
    7086: (138, 11, 240, 29, 312, 49,  77,123, 209,148),
    7087: (173, 26, 261, 51, 337, 93,  65, 98, 197,138),
    7088: (201, 35, 280, 86, 355,127,  83, 74, 194,120),
    7089: (237, 53, 303,114, 367,169, 110, 48, 212,106),
    7090: (271, 79, 326,157, 372,211, 148, 38, 223,116),
    7091: (297,113, 344,193, 375,255, 202, 56, 249,132),
    7092: (318,148, 352,233, 377,302, 241, 84, 274,154),
    7093: (338,189, 356,272, 372,329, 270,104, 298,173),
    7094: (313,230, 344,278, 378,322, 298,144, 275,222),
    7095: (299,264, 343,293, 373,307, 301,206, 263,258),
    7096: (287,282, 340,293, 370,300, 291,243, 258,280),
    7097: (280,294, 339,287, 367,298, 286,268, 242,297),
}


def centres(row, n):
    key = max(k for k in row if k <= n)
    return np.array(row[key], 'f').reshape(-1, 2)


def fall(n):
    return centres(FALL, n)


def player(n):
    if n > 7050:
        return centres(RELEASE, n)
    a, b = guides(n)[:, 0]
    # The lean over the skeleton's skull starts on the second reply.
    head = (228,109) if 6939 <= n <= 7020 else (198,99)
    return np.array([a, b, head], 'f')


def split(n, mask):
    """Two separately suppressible actors. A hand on the hip is still
    part of the player. Use component ownership at ambiguous crossings."""
    y, x = np.indices(mask.shape, dtype='f')
    if n <= 7038:
        spine = fall(n)[0]
        height = np.interp(x, [180, 228, 278, 352, 402, 414],
                           [spine[1]-20, spine[1]-20, spine[1]-23, 229, 255, 224])
        where = (y > height) & (x > (217 if n <= 7020 else 202))
    elif n <= 7071:
        where = (x > 188) & (y > 231) & ((x > 218) | (y > 298))
    elif n >= 7093:
        where = (x > 211) & (y > 91)
    else:
        hip, ribs, skull, toe, hand = fall(n)
        # Screen distance to the moving hip and hanging skeleton, not
        # the sign of x after it has moved across the player's face.
        second = np.full(mask.shape, 255, dtype='u1')
        for a, b in ((hip, ribs), (ribs, skull), (hip, toe), (ribs, hand)):
            cv.line(second, tuple(a.astype(int)), tuple(b.astype(int)), 0, 17)
        first = np.full_like(second, 255)
        near, far, head = player(n)
        for a, b in ((head, (161,183)), ((161,183), (98,300)),
                     ((161,183), (195,300)), (head, near), (head, far)):
            cv.line(first, tuple(map(int, a)), tuple(map(int, b)), 0, 12)
        where = cv.distanceTransform(second, cv.DIST_L2, 3) <= cv.distanceTransform(first, cv.DIST_L2, 3)
    k, labels, stats, _ = cv.connectedComponentsWithStats(mask.astype('u1'), connectivity=4)
    vote = np.bincount(labels.ravel(), weights=where.ravel(), minlength=k) / stats[:, 4]
    role = vote > .5
    for i in range(1,k):
        l, t, width, height, size = stats[i]
        r, bottom = l+width,t+height
        if n <= 7038:
            # The flared striking end touches the moving back.
            for wrist, tip in guides(n):
                if (l-4 <= tip[0] <= r+4 and t-4 <= tip[1] <= bottom+4
                        and r-l < 95 and bottom < tip[1]+18 and t < tip[1]-8):
                    role[i] = False
        elif 7064 <= n <= 7071 and t < 220:
            role[i] = False
        elif 7074 <= n <= 7086:
            a, b, head = player(n)
            hip, ribs, skull, toe, hand = fall(n)
            if abs(l-head[0]) < 53 and abs(t-head[1]) < 46 and bottom < head[1]+50 and l > hip[0]+5 and r < ribs[0]-9:
                role[i] = False
            if t > head[1]+7 and height < 32 and r < ribs[0]+1 and l < head[0]+33:
                role[i] = False
            if t <= head[1]+26 and l < hip[0]-7 and r <= hip[0]+8 and bottom < head[1]+67:
                role[i] = False
            if t <= head[1]+28 and width > 45 and l < head[0]-13 and r >= head[0]+9:
                role[i] = False
        elif 7090 <= n <= 7092 and t < 75 and (l < 116 or l > 236):
            if bottom < 102 and width < 108:
                role[i] = False
        # Far wrist and visible eye during the lift. The narrow upper
        # horizontal strips are spine. The vertical strips are near legs.
        if n == 7077:
            if 130 < l < 191 and t < 44 and (height > 12 or r < 170):
                role[i] = False
            if 145 <= l <= 175 and t < 36 and width < 15:
                role[i] = False
            if 186 <= l <= 246 and t <= 45 and height < 15:
                role[i] = True
            if 130 < l < 161 and t >= 59 and t < 170 and r <= 174:
                role[i] = True
            if 95 <= l <= 106 and t > 48:
                role[i] = False
        if 7079 <= n <= 7085:
            if 65 <= l < 130 and t <= 7 and width > 42:
                role[i] = False
            if 85 <= l <= 110 and 7 < t < 168 and width <= 24:
                role[i] = True
            if 100 < l < 222 and t > 29 and height < 38:
                role[i] = False
            if bottom > 80 and r <= 117 and t < 165 and l >= 66:
                role[i] = True
            if l >= 203 and r < 264 and 77 < t < 169:
                role[i] = True
            if l > 213 and height > 49:
                role[i] = True
        if 7072 <= n < 7093 and bottom > 292 and r < 220:
            role[i] = False
        if n==7078 and 74<=l<100 and r<=115 and 73<=t<94 and width>21:
            role[i] = False
        if n == 7092 and t<43 and l>245:
            role[i] = False
    partner = role[labels] & mask
    return mask & ~partner, partner
