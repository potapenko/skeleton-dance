"""Locate w08 contours on the supplied 488 × 360 camera plane.

This is an offline measuring tool. No camera samples or masks are kept by
the projector. Search regions isolate the actor, the receiving surface and
the effects in this shot only. Inputs are never translated or retimed.
"""
import cv2 as cv
import numpy as np

orig: np.ndarray  # Decoded privately by rebuild.py
X, Y = np.meshgrid(np.arange(488, dtype='float32'), np.arange(360, dtype='float32'))



# Match densities in the moving cast and the surrounding set.

def source(f):
    return orig[f-1838]


def density(s):
    left = np.percentile(s[84:207, 53:174], 7.)
    right = np.percentile(s[84:207, 304:409], 7.)
    sky = np.median(s[55:80, 90:155])
    return float(left), float(right), float(sky)


def normalized(s):
    l, r, h = density(s)
    shadow = l+(r-l)*np.clip((X-167)/125, 0, 1)
    return (s-shadow)*(100/np.maximum(h-shadow, 55))


def backdrop():
    # Estimate the standing set solely to place the boundary of each drawing.
    samples = list(range(1850, 2092, 3))
    levels = np.empty((len(samples), 360, 488), np.float32)
    for i, f in enumerate(samples):
        levels[i] = normalized(source(f))
    field = np.empty_like(X)
    for y in range(0, 360, 10):
        field[y:y+10] = np.percentile(levels[:, y:y+10], 75, axis=0)
    return field


def ground(f):
    a = np.clip(f*.49, 5.0, 87)
    a[Y > 290] = np.clip(f[Y > 290]*.40, 2., 24.)
    a[(Y > 84)&(Y < 181)&(X > 81)&(X < 366)] = 51
    a[(Y > 181)&(Y < 197)&(X > 85)&(X < 159)] = 48
    a[(Y > 181)&(Y < 197)&(X > 311)&(X < 385)] = 45
    # Remove the edges of the slab from the selection itself.
    for x, s in [(85, 1), (383, -1)]:
        q = s*(X-x)
        rect = (q >= -3)&(q <= 68)&(Y >= 196)&(Y < 211)
        a[rect] = 56
    # Keep short features in front of dark branch and shrubs
    a[Y < 61] = np.minimum(a[Y < 61], 19)
    return a


def levels(plate, src):
    return plate-normalized(src)


# Exposure identities. A held actor does not stop a travelling effect.

def group(f, right):
    if 1870 <= f <= 1933 and (f-1870)%8 <= 4:
        base = f-(f-1870)%8
        return list(range(base, base+5))
    if 1934 <= f <= 1966:
        return list(range(1934+(f-1934)%4, 1967, 4))
    holds = (
        ((1850, 1854), (1857, 1862), (1865, 1867), (1970, 1982), (1982, 1984),
         (1984, 1986), (1986, 1988), (1988, 2003), (2021, 2024), (2029, 2054), (2077, 2102)),
        ((1850, 1854), (1854, 1856), (1856, 1858), (1858, 1860), (1860, 1865), (1865, 1867),
         (1974, 1979), (1982, 1987), (1989, 1994), (1997, 2022), (2022, 2024), (2024, 2042),
         (2042, 2044), (2044, 2046), (2046, 2048), (2048, 2092)))[right]
    for a, b in holds:
        if a <= f < b:
            # Uncovered exposures of the exact same held part.
            if not right and a == 1988:
                return list(range(1988, 1999))
            if not right and a == 2029:
                return list(range(2035, 2054))
            if not right and a == 2077:
                return [2077]+list(range(2089, 2100))
            if right and a == 1997:
                return list(range(2009, 2022))
            if right and a == 2048:
                return list(range(2048, 2089))
            if right and a == 1974:
                return [1976, 1977, 1978]
            return list(range(a, b))
    if not right and 2005 <= f <= 2017:
        return [2012+(f-2012)%4] if (f%4) > 1 else [2016+(f%4)]
    if not right and 2061 <= f <= 2073:
        return list(range(2061+(f-2061)%4, 2074, 4))
    return [f]


THROAT = {1865:268, 1867:273, 1868:256, 1869:238,
        1870:224, 1875:238, 1876:246, 1877:259, 1878:267,
        1883:255, 1884:245, 1885:225, 1886:211,
        1891:218, 1892:227, 1893:242, 1894:251,
        1899:232, 1900:218, 1901:221, 1902:195,
        1907:205, 1908:215, 1909:220, 1910:239,
        1915:213, 1916:204, 1917:191, 1918:182,
        1923:185, 1924:195, 1925:201, 1926:215,
        1931:190, 1932:183, 1933:170, 1934:163, 1935:162, 1936:161, 1937:160}


def median(f, right):
    poses = group(f, right)
    if len(poses) == 1:
        return source(f)
    return np.median(orig[np.array(poses)-1838], axis=0).astype(np.uint8)


def fill_polygon(a, poly, val):
    cv.fillPoly(a, [np.int32(poly)], val)


def stop(a, poly):
    fill_polygon(a, poly, -48)


def area(a, x, y, r, b):
    a[:y, :] = -48
    a[b:, :] = -48
    a[:, :x] = -48
    a[:, r:] = -48


# Constrain ambiguous crossings by the neighbouring readable tail and paw.

def limit(d, rect, spine, r=6, core=4):
    x0, y0, x1, y1 = rect
    bg = d[y0:y1, x0:x1]
    x = X[y0:y1, x0:x1]+.5
    y = Y[y0:y1, x0:x1]+.5
    radius = np.full_like(x, 1e6)
    for (a, b), (u, v) in zip(spine, spine[1:]):
        t = np.clip(((x-a)*(u-a)+(y-b)*(v-b))/((u-a)**2+(v-b)**2), 0, 1)
        radius = np.minimum(radius, np.hypot(x-a-t*(u-a), y-b-t*(v-b)))
    bg[:] = np.clip(bg, 10*(core-radius), 10*(r-radius))


def repair(d, s, f, right):
    n = normalized(s)
    if right:
        # The distant stone is behind the tail root. At its darkest
        # corner the plate alone can give a false opening in the coat.
        if f in (1860, 1865, 1876, 1877, 1894, 1917, 1987, 2024):
            loc = np.s_[144:157, 363:375]
            d[loc] = np.maximum(d[loc], 22.-n[loc])
        # The fence and brush beyond the haunch are visibly lighter on
        # this side. Their crossing must not follow the right shin.
        if f <= 1972 or 1981 <= f <= 2043:
            sl = np.s_[151:214, 381:411]
            d[sl] = np.minimum(d[sl], 10.8-n[sl])
            sl = np.s_[201:213, 379:396]
            d[sl] = np.minimum(d[sl], 10-n[sl])
            if 1867 <= f <= 1930:
                d[147:189, 396:444] = np.maximum(d[147:189, 396:444], 8.5-n[147:189, 396:444])
        if f < 1856:
            sl = np.s_[162:246, 407:466]
            d[sl] = np.minimum(d[sl], 26-n[sl])
        if 1967 <= f <= 1968:
            d[:91, :66] = -48
        if 1973 <= f <= 1978:
            d[60:132, 385:488] = np.where(
                np.abs(Y[60:132, 385:488]+.82*X[60:132, 385:488]-451) < 22,
                d[60:132, 385:488], -48)
        if 2044 <= f < 2095:
            sl = np.s_[191:245, 400:465]
            d[sl] = np.minimum(d[sl], 13-n[sl])
        if 2048 <= f <= 2092:
            limit(d, (397, 190, 470, 245), [(390, 192), (399, 207), (411, 217), (425, 222), (442, 222)], 6.5, 5.25)
        return
    # The left post darkens the field estimate across the loaded leg.
    # Read the two sides of its edge with a common local ink level.
    if f in (1850, 1854, 1855, 1867, 1868, 1984, 1986, 2059, 2074, 2075):
        loc = np.s_[179:196, 81:87]
        d[loc] = np.maximum(d[loc], 22.-n[loc])
    if f in (1869, 1877, 1878):
        loc = np.s_[174:208, 75:87]
        d[loc] = np.maximum(d[loc], 21.-n[loc])
    if f <= 1853:
        limit(d, (0, 65, 39, 145), [(17, 76), (27, 83), (47, 101)], 8, 5.4)
        d[226:] = -48
    if f == 1854:
        limit(d, (0, 72, 35, 139), [(2, 75), (25, 97), (43, 117)], 8.6, 6)
    if f == 1855:
        limit(d, (0, 77, 26, 163), [(10, 103), (17, 115), (32, 132)], 7.7, 5)
    if 1857 <= f <= 1917 or 1986 <= f <= 2002:
        # Keep the rounded tip independent of bark. Tangency with
        # the foreground tree is real on the strongest backwards pull.
        d[178:, :19] = -48
        if f <= 1868 or f >= 1988:
            d[191:, :42] = -48
        elif f <= 1885:
            d[201:, :42] = -48
        else:
            d[217:, :42] = -48
        sl = np.s_[145:220, 19:42]
        d[sl] = cv.GaussianBlur(d[sl], (5, 5), 1.0)
    if 1918 <= f <= 1985:
        # At maximum extension the heel curls back over the cap. The
        # smaller triangular opening above the toes stays on the sky side.
        for zone in (np.s_[146:175, 76:88], np.s_[176:197, 70:115],
                     np.s_[197:208, 68:89]):
            d[zone] = 29.-n[zone]
        sl = np.s_[180:250, 0:37]
        d[sl] = np.minimum(d[sl], 6-n[sl])
        if 1934 <= f <= 1981:
            d[:92, :41] = -48
            if f <= 1966:
                top = [(59, 74), (57, 73), (52, 71), (51, 73)][(f-1934)%4]
                limit(d, (31, 50, top[0]+9, 86), [top, (top[0]-6, top[1]+3), (top[0]-8, 87)], 10.5, 8.9)
                d[48:86, :73] = cv.GaussianBlur(d[48:86, :73], (5, 5), 1.25)
            else:
                d[:52, :76] = -48
                cv.fillPoly(d, [np.int32([(0, 0), (78, 0), (76, 50), (63, 53), (56, 59), (46, 58), (43, 72), (0, 76)])], -48)
            limit(d, (0, 188, 45, 261), [(13, 225), (28, 222), (42, 217), (55, 205)], 6.8, 5.25)
    if 2003 <= f <= 2019:
        # The two rear legs stay separated down to the foot as the
        # shoulders rise. Preserve the faint wedge against the dark post.
        d[173:204, 83:113] = 31.-n[173:204, 83:113]
        d[158:178, 72:89] = 26.-n[158:178, 72:89]
        d[:122, :23] = -48
        d[185:, :52] = -48
        d[149:185, :23] = cv.GaussianBlur(d[149:185, :23], (3, 3), .7)
        if f in (2003, 2004, 2012, 2013):
            a = d[116:214, 74:186]
            # Ignore long diagonal scratches from the foreground spray.
            a[:] = cv.morphologyEx(a, cv.MORPH_CLOSE, cv.getStructuringElement(cv.MORPH_ELLIPSE, (5, 5)))
    if 2020 <= f <= 2054:
        d[185:, :62] = -48
        d[:136, :28] = -48
        if 2029 <= f <= 2054:
            limit(d, (0, 134, 49, 200), [(19, 177), (35, 180), (48, 180), (62, 174)], 7., 5.)
    if 2055 <= f <= 2060:
        d[242:, :46] = -48
        d[:152, :34] = -48
    if 2061 <= f <= 2074:
        limit(d, (0, 155, 56, 261), [(16, 243), (36, 230), (47, 222), (55, 215), (69, 202)], 7., 5.7)
    if 2075 <= f <= 2076:
        limit(d, (0, 155, 48, 261), [(16, 226), (38, 216), (50, 209), (63, 201)], 7., 5.)
    if 2077 <= f <= 2101:
        limit(d, (0, 156, 53, 261), [(12, 221), (21, 212), (38, 205), (54, 201), (70, 197)], 6.7, 5.3)
    if f >= 2102:
        limit(d, (0, 134, 55, 261), [(14, 231), (32, 218), (46, 213), (55, 208), (69, 201)], 7., 5.)

    if 1850 <= f <= 1856:
        # The forward foot hangs beyond the lit edge on the first two poses.
        d[211:236, 109:145] = np.minimum(15.-n[211:236, 109:145], d[211:236, 109:145])
        d[224:236, 109:145] = -48
    if 1867 <= f < 1918:
        m = d[182:213, 15:62]
        m[:] = cv.morphologyEx(m, cv.MORPH_CLOSE, np.ones((3, 3), np.uint8))
        m[:] = cv.GaussianBlur(m, (5, 5), .94)
        if f < 1885:
            limit(d, (0, 165, 51, 215), [(29 if f < 1870 else 36, 189 if f < 1870 else 194), (44, 195), (52, 194), (62, 189)], 7.0, 4.8)
    if 1918 <= f < 1934:
        sl = np.s_[182:250, :52]
        d[sl] = cv.GaussianBlur(d[sl], (5, 5), .92)
        limit(d, (0, 187, 46, 249), [(24, 220), (35, 219), (47, 215), (55, 205)], 7.0, 4.8)
    # The arm at the point of release opens over the trunk.
    if 1967 <= f <= 1981:
        d[:82, :70] = 35-n[:82, :70]
        cv.fillPoly(d, [np.int32([(0, 0), (72, 0), (72, 45), (65, 48), (58, 49), (44, 62), (42, 78), (41, 95), (0, 95)])], -48)
        d[:45, :] = -48
        if f > 1967:
            d[46:58, 58:69] = np.minimum(d[46:58, 58:69], 8.-n[46:58, 58:69])
        d[:54, 69:] = -48
    if f in (1982, 1983, 1984, 1985):
        limit(d, (0, 175, 54, 252), [(16, 219), (32, 217), (44, 213), (54, 205)], 6., 5.)
    if 2003 <= f <= 2019:
        d[:147, :27] = -48
        if f in (2003, 2004):
            # A two-drawing lift before the tail fully bristles. Its tip
            # overlaps the trunk and the underside passes over the post.
            d[134:196, 12:86] = 25.-n[134:196, 12:86]
            limit(d, (12, 134, 80, 196),
                  [(17, 182), (30, 182), (45, 178), (58, 171), (64, 164),
                   (71, 156), (78, 152), (86, 148)], 11.8, 5.1)
            # Only the round tip belongs to the tail at the tree.
            d[:, :12] = -48
            tip = np.s_[132:198, 12:26]
            distance = np.hypot(np.minimum(X[tip]-20., 0.), Y[tip]-182.)
            d[tip] = np.minimum(d[tip], 10.*(7.-distance))
            d[134:196, 12:85] = cv.GaussianBlur(d[134:196, 12:85], (3, 3), .66)
            # The horizontal negative space under the belly is crossed
            # by the falling drops. Carry two separate forelegs through it.
            a = d[126:196, 99:172]
            a[:] = cv.morphologyEx(a, cv.MORPH_OPEN, cv.getStructuringElement(cv.MORPH_ELLIPSE, (3, 3)))
    if f == 2054:
        limit(d, (0, 136, 56, 201), [(19, 182), (32, 187), (49, 184), (64, 176)], 7., 5.0)
    if 2055 <= f <= 2060:
        y = [196, 203, 210, 215, 219, 226][f-2055]
        limit(d, (0, 158, 52, 250), [(15, y+2), (28, y), (45, y-8), (60, y-15)], 7.8, 5.6)
    if f >= 2104:
        limit(d, (0, 192, 65, 260), [(15, 244), (36, 233), (48, 227), (57, 219), (67, 209)], 7, 5.6)


def score(f, right, plate):
    s = median(f, right)
    key = group(f, right)[0]
    n = normalized(s)
    d = plate - n
    # Density against the stone bevels is much lower than against sky.
    for l, r in [(78, 161), (307, 393)]:
        for a, b in [(195, 201), (209, 214)]:
            d[a:b, l:r] = np.minimum(d[a:b, l:r], 22-n[a:b, l:r])
    # The weights of the black feet are visible against the cap.
    d[180:196, 86:153] = 46-n[180:196, 86:153]
    if not right and 1899 <= key <= 1917:
        # The bent hind leg overlaps its own shadow on the small stone.
        # The sky estimate ends at x=82 and the cap begins at x=86.
        # Measure the continuous hock across that entire overlap.
        d[173:198, 79:111] = 32.-n[173:198, 79:111]
        # A thin slice of the lighter post shows through at maximum bend.
        if key == 1902:
            d[174:194, 69:79] = 24.-n[174:194, 69:79]
    if not right and 1899 <= key <= 1930:
        # The contact overlaps a dark bevel too. Follow the loaded foot
        # through it without cutting a hole at the foot of the hock.
        d[197:207, 72:82] = 24.-n[197:207, 72:82]
    d[161:196, 332:383] = 29-n[161:196, 332:383]
    d[180:198, 381:396] = np.minimum(d[180:198, 381:396], 14-n[180:198, 381:396])
    d[200:211, 395:450] = np.minimum(d[200:211, 395:450], 11-n[200:211, 395:450])
    # Neither branch is part of the feline silhouette.
    split = THROAT.get(key, 265 if key == 1864 and not right else 245)
    topY = 42 if right and (f < 1856 or 1971 <= f <= 1980) else (44 if not right and 1967 <= f <= 1981 else 60)
    if right:
        area(d, split if f < 1967 else (53 if f <= 1972 else (266 if 1973 <= f <= 1978 else 240)), topY, 488 if 1972 <= f <= 1980 else 466, 253)
        if 1967 <= f <= 1972:
            if f == 1967:
                stop(d, [(0, 0), (57, 0), (79, 84), (145, 116), (145, 253), (0, 253)])
            else:
                stop(d, [(0, 0), (46, 0), (46, 83), (140, 135), (140, 254), (0, 254)])
            if f == 1967:
                d[:, :72] = -48
        if f < 1856:
            stop(d, [(301, 0), (386, 0), (387, 65), (301, 87)])
            stop(d, [(435, 0), (488, 0), (488, 188), (431, 155)])
        if f == 1854 or f == 1855:
            d[:78] = -48
        if 1856 <= f <= 1966 or 1981 <= f <= 2091:
            d[:82] = -48
        if 1972 <= f <= 1979:
            d[:60, :405] = -48
            if 1974 <= f <= 1978:
                stop(d, [(200, 0), (400, 0), (376, 105), (333, 137), (268, 132)])
                d[211:, 368:] = -48
        if 1972 <= f <= 1979:
            # body of the tree beyond the tip
            cut = {1972:465, 1973:469, 1979:481}.get(f, 488)
            d[:, cut:] = -48
        if f >= 2092:
            if 2092 <= f <= 2104:
                area(d, 277, 75, 478, 250)
            if f >= 2104:
                area(d, 275, 80, 465, 246)
    else:
        area(d, 0, topY, split if f <= 1966 else (156 if f < 1982 else 249), 261)
        if f < 1856:
            if f <= 1853:
                stop(d, [(0, 0), (25, 0), (25, 81), (0, 67)])
            stop(d, [(0, 0), (488, 0), (488, 74), (0, 74)])
        if 1856 <= f <= 1922 or 1982 <= f < 2102:
            d[:78, :] = -48
        if 1931 <= f <= 1981:
            d[0:73, 0:29] = -48
            d[:60, :] = -48
            d[:62, 70:] = -48
            d[:105, :34] = -48
            if f >= 1967:
                stop(d, [(70, 52), (171, 52), (171, 106), (66, 85)])
        if 1970 <= f <= 1981:
            d[:56, :] = -48
        if 2077 <= f <= 2101:
            d[:, 178:] = -48
        if 2102 <= f <= 2109:
            d[:97, :] = -48
            # Both drawings expose the same upward nose and the leading
            # edge of the elbow. Keep them on the actor side of the join.
            d[:, 171 if f <= 2103 else 158:] = -48
    repair(d, s, f, right)
    return d, s


# Subpixel ink edges and the two sides of each opening.

def contours(level, step=3, sigma=.44):
    # Negative means transparent. Recover the crossing before fitting.
    ys, xs = np.nonzero(level > 0)
    if not len(xs):
        return [], []
    l, t = max(0, xs.min()-2), max(0, ys.min()-2)
    a = level[t:ys.max()+3, l:xs.max()+3]
    a = cv.GaussianBlur(a, (3, 3), sigma)
    a = cv.resize(a, None, fx=step, fy=step, interpolation=cv.INTER_CUBIC)
    loops, relation = cv.findContours((a > 0).astype('uint8'), cv.RETR_TREE, cv.CHAIN_APPROX_NONE)
    result = []
    if not loops:
        return [], []
    for c in loops:
        pts = (c[:, 0, :].astype('float32')+.5)/step
        pts += np.float32([l, t])
        result.append(pts)
    return result, relation[0]


def bezier_knots(contour, tolerance=.45):
    # Short oscillations below the film grain are not sharp joints.
    a = cv.approxPolyDP(contour, tolerance, True).reshape(-1, 2)
    if len(a) < 3:
        return None
    return a


def extents(loop):
    return np.r_[loop.min(0), loop.max(0)]


def border_parts(d, minimum=2.5, main=True, errors=.47, scale=3):
    loops, links = contours(d, scale)
    if not loops:
        return []
    roots = {i for i in range(len(loops)) if links[i][3] < 0}
    if main:
        roots = {max(roots, key=lambda i:
        cv.contourArea(loops[i]))}
    keep = []
    for i, p in enumerate(loops):
        if (not main or i in roots or links[i][3] in roots) and cv.contourArea(p) >= minimum:
            knots = bezier_knots(p, errors)
            if knots is not None:
                keep.append(knots)
    return keep


# Face directions, covered apertures and local tooth divisions.

def brighten(s):
    # Central sky is substantially dimmer than a white detail, brighter than the coat.
    light = float(np.median(s[78:96, 179:212]))
    return s.astype('float32')-light-17


def bright(s, side, f):
    a = brighten(s)
    if side:
        area(a, 208, 93, 376 if f < 2030 else 414, 187)
        if f >= 2042:
            stop(a, [(382, 72), (448, 72), (448, 163), (405, 133), (385, 116)])
        if f == 2101:
            area(a, 357, 116, 389, 143)
        if f == 2102:
            area(a, 364, 117, 395, 145)
    else:
        area(a, 82, 85, 216, 186)
        if f >= 2104:
            area(a, 89, 103, 155, 151)
    return a


def find_face(s, side, f):
    a = bright(s, side, f)
    marks = np.uint8(a > 0)
    _, _, stats, _ = cv.connectedComponentsWithStats(marks)
    result = []
    for j, (x, y, w, h, size) in enumerate(stats):
        if j and 4 <= size <= 240 and max(w, h) < 28:
            if s[y:y+h, x:x+w].max() < 140:
                continue
            if np.percentile(s[y-4:y+h+4, x-4:x+w+4], 20) > 70:
                continue
            result.append([int(z) for z in (x, y, w, h)])
    return result


def allowed(f, right):
    # All coordinates define search areas, never replacement drawings.
    if right:
        if 2094 <= f <= 2099:
            return None
        if f == 2092:
            return (350, 119, 381, 144)
        if f == 2093:
            return (349, 139, 380, 151)
        if f == 2100:
            return (360, 123, 381, 145)
        if f == 2101:
            return (358, 116, 388, 141)
        if f == 2102:
            return (363, 116, 393, 143)
        if f == 2103:
            return (370, 117, 401, 145)
        if f == 2104:
            return (373, 118, 405, 148)
        if f == 2105:
            return (369, 116, 401, 143)
        if f == 2106:
            return (364, 114, 395, 143)
        if f == 2107:
            return (356, 116, 387, 147)
        if f == 2108:
            return (350, 116, 384, 146)
        if f >= 2109:
            return (358, 114, 394, 144)
        if f >= 2048:
            return (348, 110, 381, 146)
        if f >= 2046:
            return (330, 114, 360, 148)
        if f >= 2044:
            return (312, 117, 343, 151)
        if f >= 2042:
            return (301, 128, 329, 160)
        if 1994 <= f <= 2025:
            return (270 if f < 2022 else 277, 137, 322, 163)
        if 1971 <= f <= 1980:
            return (278, 141, 353, 184)
        if f == 1850:
            return (337, 105, 375, 142)
        if f < 1867:
            return (275, 110, 374, 164)
        return (212, 115, 317, 165)
    if f >= 2108:
        return (103, 111, 132, 140)
    if f >= 2106:
        return (108, 112, 142, 145)
    if f >= 2104:
        return (118, 109, 152, 147)
    if f >= 2102:
        return (137, 112, 157, 136)
    if f == 2077:
        return (148, 110, 164, 133)
    if f == 1850:
        return (123, 145, 150, 182)
    if f == 2003:
        return (150, 137, 181, 173)
    if f == 2004:
        return (152, 134, 180, 173)
    if 2012 <= f <= 2020:
        return (137, 122, 183, 170)
    if 2021 <= f <= 2054:
        return (154, 118, 201, 164)
    if f >= 2055:
        return (104, 88, 182, 148)
    return (84, 103, 220, 181)


def detects_teeth(f, side):
    if side:
        return f < 1858 or 1971 <= f <= 1981 or f in (1988, 1989) or f >= 2042
    return (f <= 1856 or 1862 <= f <= 1876 or 1883 <= f <= 1892 or 1899 <= f <= 1908 or 1915 <= f <= 1925
            or 1931 <= f <= 1984 or 2003 <= f <= 2054 or f >= 2104)


def patches(f, side, s):
    if not allowed(f, side):
        return []
    l, t, r, b = allowed(f, side)
    def manual():
        if side and f == 1981:
            # One recovery drawing between the frontal grimace and the
            # held profile. The tooth slits still slope down to the right.
            return [(298, 142, 312, 164), (299, 165, 318, 177)]
        if not side:
            if f == 1854:
                return [(134, 146, 157, 168), (134, 168, 156, 178)]
            if f == 1855:
                return [(146, 145, 166, 165), (141, 165, 164, 176)]
            if f == 1856:
                return [(160, 140, 175, 165), (155, 166, 169, 174)]
            if f == 1886:
                return [(148, 122, 162, 141), (133, 142, 154, 151)]
            if f == 1907:
                return [(137, 117, 152, 137), (126, 137, 144, 146)]
            if f == 1909:
                return [(152, 118, 166, 138)]
            if f == 1908:
                return [(145, 116, 160, 139), (138, 139, 158, 149)]
            if f == 2003:
                return [(163, 143, 179, 159), (154, 160, 171, 169)]
            if f == 2004:
                return [(164, 142, 179, 158), (152, 158, 173, 170)]
            if f in (2016, 2014):
                return [(153, 139, 172, 156), (148, 158, 170, 169)]
            if f == 2015:
                return [(159, 139, 171, 155), (161, 158, 172, 166)]
            if f == 2017:
                return [(146, 139, 170, 158), (140, 158, 166, 170)]
            if f == 2018:
                return [(153, 134, 176, 154), (147, 155, 172, 165)]
            if f == 2019:
                return [(157, 131, 179, 150), (151, 150, 174, 160)]
            if f == 2020:
                return [(158, 124, 180, 140), (154, 144, 170, 154)]
            if f == 2021:
                return [(166, 124, 184, 136), (159, 137, 182, 147)]
            if f == 2024:
                return [(170, 130, 184, 140), (163, 140, 185, 150)]
            if f == 2025:
                return [(168, 126, 185, 142), (166, 143, 186, 152)]
            if f == 2026:
                return [(171, 123, 191, 141), (168, 143, 190, 153)]
            if f == 2027:
                return [(176, 127, 199, 149), (170, 149, 193, 159)]
            if f == 2028:
                return [(176, 132, 198, 154), (167, 154, 187, 163)]
            if f == 2035:
                return [(173, 134, 194, 156), (164, 156, 181, 164)]
        if side and f in (1988, 1989):
            return [(291, 140, 316, 163), (300, 163, 322, 175)]
        if side and f == 2093:
            return [(351, 136, 380, 138), (350, 140, 381, 150)]
        if f >= 2092 and side:
            y = {2092:131, 2093:138, 2100:137, 2101:131, 2102:132, 2103:133, 2104:136, 2105:131, 2106:130,
               2107:134, 2108:136, 2109:132, 2110:132}[f]
            return [(l, t, r, y), (l, y, min(r, 387 if f == 2109 else r), b)]
        if side and 2042 <= f <= 2048:
            y = {2042:149, 2044:141, 2046:137, 2048:130}[f]
            return [(l, t, r, y), (l, y, r, b)]
        if not side:
            if f >= 2102:
                y = {2102:136, 2103:136, 2104:138, 2105:138, 2106:130, 2107:131, 2108:129, 2109:129, 2110:129}[f]
                lip = {2104:(131, 138, 146, 144), 2105:(138, 139, 146, 144),
                       2107:(110, 131, 128, 141)}
                return [(l, t, r, y), lip.get(f, (l, y, r, b))]
            if 2003 <= f <= 2028:
                y = {2003:159, 2004:157, 2012:157, 2013:158, 2014:157, 2015:157, 2016:157, 2017:158, 2018:155,
                   2019:150, 2020:143, 2021:136, 2024:138, 2025:142, 2026:142, 2027:149, 2028:154}[f]
                return [(l, t, r, y), (l, y, r, b)]
            if f == 1850:
                return [(l, t, r, 167), (l, 168, r, b)]
        return None
    boxes = manual()
    if boxes:
        return boxes[:1+int(detects_teeth(f, side))]
    spots = [(x, y, w, h) for x, y, w, h in find_face(s, side, f) if l <= x < r and t <= y < b]
    if not spots:
        raise ValueError(f"No aperture in drawing {f}, side {side}")
    x, y, w, h = max(spots, key=lambda j:j[3]*min(j[2], 10))
    # Eye slits in the three-quarter turn sit side by side.
    if side and 1971 <= f <= 1980:
        return [(x-8, y-5, x+w+7, y+h+2), (x-9, y+h+2, x+w+9, y+h+19)]
    tongue = detects_teeth(f, side)
    eyes = (max(l, x-3), max(t, y-3), min(r, x+w+(8 if not side else 3)), min(y+h+2, b))
    if not tongue:
        return [eyes]
    mouth = (x-18, y+h, x+10, min(b, y+h+14)) if not side else (x, y+h, x+29, min(b, y+h+15))
    return [eyes, mouth]


def face_planes(f, right, s, windows):
    surfaces = []
    # Preserve pencil lines between neighbouring white apertures.
    for i, box in enumerate(windows):
        x, y, r, b = box
        if r <= x or b <= y:
            continue
        a = s[y:b, x:r].astype('float32')
        tone = np.percentile(a, 98)
        ink = np.percentile(a, 9)
        # The passing ink leaves only a dim fragment of the mouth.
        # Follow the two separate peaks into the last trace of light.
        dim = {2015:68, 2104:60, 2105:45, 2107:49}.get(f) if not right and i else None
        if tone < 65 and not dim:
            continue
        # Rediscover lines with local contrast even when the scan only
        # partially resolves the dark ink of a tooth separator.
        hi = cv.dilate(a, np.ones((5, 5), np.uint8))
        lum = a+.50*(a-hi)
        white = lum-((tone-ink)*(.422 if not i else .41)+ink)
        if right and f in (2048, 2092):
            # Both outer tooth divisions are narrower than the middle pair.
            white = (a+.26*(a-hi))-(87 if i else 102)
        if not right and f == 1865 and i:
            white = (a+.28*(a-hi))-72
        if dim:
            white = a-dim
            if f == 2104:
                # The smaller, earlier peak is considerably fainter.
                white[:, :6] += 6
        mask = np.uint8(white > 0)
        count, lab, stats, _ = cv.connectedComponentsWithStats(mask)
        chosen = np.zeros_like(white)
        for j in range(1, count):
            q = lab == j
            if (a[q].max() < (dim+6 if dim else max(85, tone*.65)) or q.sum() < 2):
                continue
            # A piece of sky can be visible even inside a face crop.
            if np.any(q[0]) or np.any(q[:, 0]) or np.any(q[-1]) or np.any(q[:, -1]):
                if a[q].max() < max(140, tone*.8) and f != 1865:
                    continue
                if i and f not in (1865, 1971, 1972, 1973, 1976, 1979, 1980) and (np.any(q[-1]) or np.any(q[:, 0]) or np.any(q[:, -1])):
                    continue
                if right and not i and f >= 2103 and (q[0].any() or q[:, -1].any()):
                    continue
                margin = np.median(s[60:83, 100:147])
                if np.count_nonzero(q[0])+np.count_nonzero(q[:, 0])+np.count_nonzero(q[-1])+np.count_nonzero(q[:, -1]) >= 4:
                    white[q] = np.minimum(white[q], a[q]-min(tone*.72, margin+16))
            chosen[q] = 1
        white = np.where(chosen, white, np.minimum(white, -25))
        field = np.full(s.shape, -70., 'float32')
        field[y:b, x:r] = white
        surfaces.append((i, field))
    return surfaces


# Pale spray across the face, then the return from the wrist.

def wash(f):
    if 1994 <= f <= 2016:
        i = f-1994
        l = [284, 257, 238, 224, 204, 185, 165, 141, 123, 90, 75, 53, 29, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0][i]
        r = [314, 315, 301, 295, 295, 295, 295, 295, 295, 295, 295, 296, 296, 278, 260, 250, 244, 216, 192, 193, 173, 151, 141][i]
        t = [162, 151, 144, 129, 112, 110, 108, 101, 95, 93, 92, 90, 90, 91, 94, 96, 96, 106, 132, 131, 213, 239, 276][i]
        b = [184, 191, 204, 215, 226, 244, 260, 288, 314, 348][i] if i < 10 else 360
        return l, t, r, b
    i = f-2029
    return (216+min(5, i)*4, [156, 162, 165, 178, 188, 201, 211, 226, 248, 276, 311, 319][i],
            [262, 271, 292, 303, 311, 320, 323, 333, 339, 342, 345, 349][i], min(360, 201+i*25))


def drops(f):
    s = source(f).astype('float32')
    floor = cv.morphologyEx(s, cv.MORPH_OPEN, cv.getStructuringElement(cv.MORPH_ELLIPSE, (9, 9)))
    d = np.minimum(s-floor-39, s-108.)
    if f >= 2029:
        d = np.minimum(s-floor-26, s-85.)
    if f <= 2017:
        d[214:] = np.minimum(s[214:]-floor[214:]-28, s[214:]-68.)
    if f in (2012, 2013):
        # Small highlights still pass over the back and hock, well
        # above the larger streaks falling past the cap.
        zone = np.s_[132:181, 35:126]
        d[zone] = np.minimum(s[zone]-floor[zone]-33, s[zone]-78.)
    area(d, *wash(f))
    # Remove the stationary stone tops, eyes, canopy and recurring tree knot.
    if f < 2029:
        d[190:222, 25:50] = -50
        if f < 2003:
            d[134:162, 172:190] = -50
        if f == 2000:
            d[130:143, 162:171] = -50
        if f == 2001:
            d[153:157, 189:195] = -50
        if 1994 <= f <= 2007:
            l = [295, 285, 277, 270][min(3, f-1994)]
            d[:161 if f <= 1996 else 157, l:] = -50
        if 2005 <= f <= 2017:
            old = source(2014+(f-2014)%4)
            face = (X >= 139)&(X <= 174)&(Y >= 139)&(Y <= 169)&(old > 100)
            d[face] = -50
        if f in (2003, 2004):
            d[141:158, 163:179] = -50
        if f == 2003:
            # The small triangle between the two ear tips is exposed
            # sky. It stays with the ears as the spray moves left.
            d[132:141, 151:158] = -50
        if f in (2012, 2013):
            # Below the receding spray front both lids and the tooth
            # row are fully visible again. Protect them from double ink.
            d[132:170, 138:173] = -50
            d[:144, :28] = -50
    # Reject repeatable marks on stone. Preserve a moving streak that
    # actually passes over the bright top.
    steady = np.maximum(source(2071), source(2080))
    d[(Y > 194)&(s < steady.astype("float32")+25)] = -50
    d[(Y > 194)&(Y < 207)&(X > 180)&(X < 282)&(s < steady.astype("float32")+49)] = -50
    if f < 2029:
        d[(X < 52)&(s < steady.astype("float32")+51)] = -50
        d[(Y > 190)&(X > 276)] = -50
        d[(Y > 184)&(X < 40)] = -50
        if f >= 2003:
            pose = source(2014+(f-2014)%4).astype("float32")
            d[(X >= 50)&(X < 167)&(Y > 103)&(Y < 212)&(s < pose+31.)] = -50
    else:
        d[(Y > 194)&(X > 300)&(s < source(2039).astype("float32")+40.)] = -50
    drops = []
    for p in contours(d, 4, .25)[0]:
        if cv.contourArea(p) < 1.2:
            continue
        l, t, r, b = extents(p)
        if max(r-l, b-t) > 32 or (t > 193 and b-t < 2.25):
            continue
        vec = cv.fitLine(p, cv.DIST_L2, 0, .01, .01).ravel()[:2]
        if t > 183 and abs(vec[0]) < .14:
            continue
        if t > 183 and vec[0]*vec[1]*(1 if f < 2029 else -1) > 0:
            continue
        if t > 108 and f < 2029 and t > 128 and vec[0]*vec[1] > .24 and l < 209:
            continue
        if 1994 <= f <= 1996 and l > 284-(f-1994)*11+16:
            continue
        if t > 202 and (b-t) < (r-l)*.41:
            continue
        if f < 2029 and 121 < l < 145 and 156 < t < 194 and abs(vec[1]) > .92:
            continue
        if t > 220 and max(r-l, b-t) < 2.9:
            continue
        if t > 273 and r-l > 19:
            continue
        if l < 40 and t > 215 and f > 2011:
            continue
        if t > 180 and 26 < l < 53:
            continue
        q = bezier_knots(p, .38)
        if q is not None:
            drops.append(q)
    return drops


# The two outgoing strokes and the ring that obscures the seated cat.

def subtract_left(f, art):
    # The burst comes forward, crossing the seated cat. Exclude its
    # measured pose, then restore interrupted streaks across it.
    who = {2102:2102, 2103:2102, 2104:2105, 2105:2104, 2106:2107, 2107:2106, 2108:2110, 2109:2110}.get(f, 2077)
    base = source(who)
    if f in (2102, 2103):
        art[:, :156] = -48
        # The eye turns before the next ink strand arrives. The slanted
        # strip between elbow and drop narrows towards the wrist.
        stop(art, [(153, 112), (170, 112), (170, 137), (163, 141),
                   (161, 151), (158, 157), (155, 162), (153, 162)])
    if f in (2104, 2105, 2106, 2107, 2108, 2109):
        ref = source(2110)
        x = 163
        if f <= 2105:
            region = (base[:, :x] < 56)&(Y[:, :x] > 98)&(Y[:, :x] < 222)
            if f == 2105:
                # The earlier drop is still above the nose. It must
                # not cut a notch in this one as their paths cross.
                region[108:137, 150:] = False
            art[:, :x][region] = -48
        elif f <= 2107:
            region = (ref[:, :x] < 56)&(Y[:, :x] > 98)&(Y[:, :x] < 218)
            region[106:147, 130:] = False
            art[:, :x][region] = -48
            # The transient ear and muzzle belong to the earlier profile.
            # Exclude them from the wash even where they stick out past
            # the head in the following seated pose.
            stop(art, [(108, 105), (117, 105), (125, 110), (133, 116),
                       (140, 126), (146, 128), (144, 132), (130, 143),
                       (117, 147), (104, 135), (104, 114)])
        else:
            art[:, :x][(ref[:, :x] < 57)&(Y[:, :x] > 93)&(Y[:, :x] < 221)] = -48
    return art


def ink(f, plate):
    s = source(f).astype('float32')
    p = source(2110).astype('float32')
    n = normalized(s)
    z = np.percentile(s[70:247, 165:483], 4)
    if f >= 2106:
        z = np.percentile(s[33:220, 45:169], 4)
    field = plate.copy()
    # Use exposed sky around the stationary cast. At the bottom the
    # same ink can be darker or lighter than foreground foliage.
    field[:200] = np.maximum(field[:200], 13)
    d = np.minimum(74., field+z)-s
    d[:175, 91:375] = 67-s[:175, 91:375]
    d[:80, 15:425] = 57-s[:80, 15:425]
    d[:170, 375:465] = np.minimum(92., field[:170, 375:465]*1.2+z)-s[:170, 375:465]
    d[:193, 311:401] = 60-s[:193, 311:401]
    d[201:] = z+np.clip((p[201:]-19.)*.4, 1., 39.)-s[201:]
    d[201:218, 301:392] = z+32.-s[201:218, 301:392]
    if f >= 2102:
        d = subtract_left(f, d)
    if f <= 2096:
        left = [208, 222, 240, 258, 253][f-2092]
        top = [61, 60, 56, 48, 29][f-2092]
        d[:top] = -48
        d[:, :left] = -48
        d[240:] = -48
        d[:90, :370][s[:90, :370] > 51] = -48
    elif f <= 2101:
        left = [230, 207, 194, 178, 176][f-2097]
        lower = [239, 263, 286, 306, 323][f-2097]
        d[:, :left] = -48
        d[lower:] = -48
    else:
        if f >= 2104:
            # The performer is visible in the clearing. Its paw passes
            # over the light disc. It is painted on its own layer.
            poly = [(289, 85), (435, 85), (447, 165), (443, 211), (409, 223), (337, 212), (283, 211)]
            if f >= 2105:
                poly = [(279, 84), (446, 81), (475, 157), (457, 251), (331, 247), (295, 215)]
            stop(d, poly)
        if f >= 2106:
            d[80:238, 260:] = -48
        if f >= 2107:
            d[:, 266:] = -48
    if f <= 2095 or f >= 2104:
        # Close local dark crossing without picking up the whole marker.
        if f < 2100:
            d[197:250, 372:459] = np.maximum(d[197:250, 372:459], z+10-s[197:250, 372:459])
    # The burst fans away from the common centre. Exclude the shadows
    # and stalks below its measured lower envelope.
    if 2097 <= f <= 2109:
        low = [(0, 234), (488, 234)]
        if f == 2097:
            low = [(0, 203), (245, 207), (318, 243), (396, 234), (488, 234)]
        if f == 2098:
            low = [(0, 189), (245, 213), (304, 264), (396, 241), (488, 219)]
        if f == 2099:
            low = [(0, 198), (206, 186), (302, 287), (422, 281), (488, 229)]
        if f == 2100:
            low = [(0, 190), (201, 190), (295, 291), (370, 310), (488, 259)]
        if f == 2101:
            low = [(0, 198), (181, 207), (287, 286), (378, 320), (488, 303)]
        if f == 2102:
            low = [(0, 169), (167, 208), (236, 279), (296, 296), (363, 360), (488, 351)]
        if f == 2103:
            low = [(0, 145), (129, 197), (204, 252), (276, 301), (351, 380), (488, 369)]
        if f == 2104:
            low = [(0, 124), (99, 158), (175, 241), (207, 273), (249, 313), (296, 383), (488, 391)]
        if f == 2105:
            low = [(0, 171), (113, 176), (153, 236), (217, 321), (260, 380), (488, 391)]
        if f == 2106:
            low = [(0, 181), (104, 202), (147, 246), (207, 351), (246, 379), (488, 399)]
        if f == 2107:
            low = [(0, 154), (81, 221), (120, 288), (154, 340), (260, 392), (488, 401)]
        if f == 2108:
            low = [(0, 185), (75, 256), (136, 303), (187, 360), (247, 394), (488, 400)]
        if f == 2109:
            low = [(0, 208), (70, 265), (129, 309), (163, 360), (201, 391), (488, 400)]
        stop(d, [*low, (488, 380), (0, 380)])
        # The branches behind the burst are thin and have their own timing.
        k = cv.getStructuringElement(cv.MORPH_ELLIPSE, (5, 5))
        d[:64] = cv.morphologyEx(d[:64], cv.MORPH_OPEN, k)
        cutoff = [(294, 59), (294, 50), (267, 45), (213, 38), (197, 35), (157, 38), (118, 25), (78, 22), (63, 12), (45, 7), (26, 1), (6, 0), (0, 0)][f-2097]
        d[:cutoff[1], :cutoff[0]] = -48
        if f >= 2104:
            d[:76, :35] = -48
            d[:235, :15] = -48
            if f <= 2106:
                d[:110, :max(25, 67-(f-2104)*26)] = -48
            if f >= 2107:
                d[:78, 193:] = -48
            if f >= 2108:
                d[:134, 159:] = -48
        if f >= 2106:
            d[285:] = np.minimum(d[285:], z+2.5-s[285:])
        d[214:] = cv.morphologyEx(d[214:], cv.MORPH_OPEN, k)
        d[196:] = cv.GaussianBlur(d[196:], (5, 5), .93)
    if f <= 2096:
        # Only the falling tear, the upper lobe and the flying arc.
        d[:91, 445:] = -48
        d[:, 459:] = -48
        d[:186, 445:] = np.minimum(d[:186, 445:], z+9-s[:186, 445:])
        d[196:, :315] = -48
        d[:70, :365] = -48 if f >= 2094 else d[:70, :365]
        if f == 2096:
            d[:55, :374] = -48
    if f >= 2097:
        # Use the actual dark face of the lower stone where the comparison
        # also contains the next tail pose.
        d[195:240, 289:458] = np.minimum(z+np.clip((plate[195:240, 289:458])*.9, 5, 35), z+29)-s[195:240, 289:458]
        if 2098 <= f <= 2103:
            d[190:287, 205:452] = np.maximum(d[190:287, 205:452], z+8.5-s[190:287, 205:452])
        if f == 2097:
            d[211:243, 360:415] = z+5-s[211:243, 360:415]
        if f >= 2104:
            stop(d, [(285, 185), (450, 179), (456, 216), (413, 218), (344, 211), (280, 210)])
        if f >= 2105:
            d[172:248, 280:467] = -48
        if f >= 2106:
            d[140:285, 280:] = -48
        if f >= 2107:
            d[250:, :] = np.minimum(d[250:, :], z-2.-s[250:, :])
        if f >= 2108:
            d[256:, :] = -48
            d[165:, :51] = -48
        if f == 2100:
            d[:, :183] = -48
        if f == 2101:
            d[:, :177] = -48
        if f in (2102, 2103):
            d[:, :122] = -48
        if f in (2104, 2105):
            d[:, :43] = -48
        if f == 2106:
            d[:, :26] = -48
        if f in (2107, 2108):
            d[:, :14] = -48
        if f <= 2102:
            x = [316, 285, 261, 228, 190, 176][f-2097]
            d[:60, :x] = -48
        if f >= 2106:
            d[:18, max(64, 225-37*(f-2106)):] = -48
        if f >= 2104:
            d[:88, :121] = np.minimum(d[:88, :121], z+14-s[:88, :121])
        if f == 2109:
            d[112:188, 68:] = -48
    return d


def motion_point(pieces):
    lids = [p for k, parts in pieces if k == 1 for p in parts]
    if not lids:
        return (0., 0.)
    a = max(lids, key=cv.contourArea)
    return (a.min(0)+a.max(0))*.5


def prepare(f, right, plate):
    key = group(f, right)[0]
    d, s = score(f, right, plate)
    if right and f >= 2092:
        d = ink(f, plate)
        if f <= 2096:
            lower = score(f, right, plate)[0]
            lower[208:, :356] = -48
            lower[190:, 397:] = cv.GaussianBlur(lower[190:, 397:], (5, 5), 1.15)
            d[185:] = lower[185:]
            d[191:, :303] = -48
            if f == 2093:
                d[173:198, 318:332] = 54.-s[173:198, 318:332]
        elif f < 2100:
            d[:47, :327] = -48
        if f == 2097:
            d[:50, :356] = -48
        if f == 2098:
            d[:26, :345] = -48
        if 2100 <= f <= 2103:
            # Solid dark centre travelling over the cap.
            d[195:235, 334:419] = np.maximum(d[195:235, 334:419], 35.-s[195:235, 334:419])
    if not right and 2102 <= f <= 2107:
        # The arm and ears move behind the burst. Recover the hold from
        # the adjacent exposed edges. Leave the foreground streaks separate.
        mate = source(f+1 if f%2 == 0 else f-1)
        if f <= 2105:
            d = np.minimum(d, levels(plate, mate))
            if f in (2102, 2103):
                d[183:194, 82:87] = np.maximum(d[183:194, 82:87], 22.-normalized(s)[183:194, 82:87])
            if f >= 2104:
                d[:104, :155] = -48
            if f == 2105:
                # The moving elbow is clear of the streak at its outside
                # bend. Use its own exposure for that change in angle.
                bend = np.s_[146:171, 131:153]
                d[bend] = levels(plate, s)[bend]
                stop(d, [(152, 159), (152, 172), (142, 172),
                         (145, 165), (149, 161)])
        else:
            ref = source(2110)
            d[:114] = np.minimum(d[:114], levels(plate, ref)[:114])
            ear = np.s_[104:115, 106:133]
            d[ear] = np.minimum(levels(plate, s)[ear], levels(plate, mate)[ear])
            d[183:, :] = np.minimum(d[183:, :], levels(plate, ref)[183:, :])
            d[:, 146:] = -48
            d[146:, 137:] = -48
            d[108:193, 100:156] = np.minimum(d[108:193, 100:156], levels(plate, mate)[108:193, 100:156])
            # Only the exposed area of the eye changes at the crossing.
            # The earlier, smaller opening is bounded by solid pigment.
            d[116:134, 127:137] = np.maximum(d[116:134, 127:137], 18.)
            d[136:142, 116:127] = np.maximum(d[136:142, 116:127], 18.)
            d[132:138, 112:119] = np.maximum(d[132:138, 112:119], 18.)
        if f in (2104, 2105):
            d[121:134, 139:147] = np.maximum(d[121:134, 139:147], 18.)
            d[139:143, 137:143] = np.maximum(d[139:143, 137:143], 18.)
        limit(d, (0, 192, 66, 260), [(15, 244), (36, 233), (48, 227), (57, 219), (67, 209)], 7, 5.6)
    if not right and f in (2003, 2004):
        # The leading edge of the spray breaks across a still dark back.
        # Rejoin the two sides of the same foreleg under the white streaks.
        # Keep drops independent of the limbs. A full bright stroke may
        # otherwise hollow the leg and a dark stroke can join both wrists.
        standing = score(1988, False, plate)[0]
        # Use the earlier clear view only on the two legs. The raised
        # tail has changed angle and must stay attached at the hip.
        for zone in (np.s_[126:174, 91:153], np.s_[164:184, 82:150],
                     np.s_[173:217, 82:167]):
            d[zone] = standing[zone]
        # The tail of the earlier pose passed through this patch of
        # air. It has now lifted away, leaving a gap above the heel.
        d[164:183, 76:89] = 25.-normalized(s)[164:183, 76:89]
        d[146:157, 164:174] = np.maximum(d[146:157, 164:174], 18.)
        d[116:162, 97:156] = cv.morphologyEx(d[116:162, 97:156], cv.MORPH_CLOSE, np.ones((5, 5), np.uint8))
        d[145:189, 141:188] = cv.morphologyEx(d[145:189, 141:188], cv.MORPH_OPEN, np.ones((4, 4), np.uint8))
        if f == 2003:
            d[132:141, 151:158] = 60.-s[132:141, 151:158]
        d[:, 182:] = -48
        d[188:, 167:] = -48
        d[102:147, 88:161] = cv.GaussianBlur(d[102:147, 88:161], (5, 5), 1.2)
    if not right and f == 2103:
        s = source(2102)
    if not right and f == 2015:
        # A thin, dim mouth line is all that survives this turn.
        d[159:164, 163:171] = np.maximum(d[159:164, 163:171], 18.)
    features = face_planes(key, right, s, patches(key, right, s))
    marks = []
    for i, white in features:
        inked = cv.dilate(np.uint8(white > 0), cv.getStructuringElement(cv.MORPH_ELLIPSE, (5, 5)))
        if inked.any():
            d[inked > 0] = np.maximum(d[inked > 0], 18.)
            marks.append((i+1, border_parts(white, .8, False, .21, 5)))
    if not right and f in (1850, 1854):
        d[222:] = -48
    if not right and f == 1865:
        d[155:165, 195:216] = np.maximum(d[155:165, 195:216], 9.)
    if not right and f in (2003, 2004):
        d[123:181, 139:186] = cv.GaussianBlur(d[123:181, 139:186], (5, 5), 1.1)
    if not right and (f == 1988 or 2003 <= f <= 2017):
        # The rear foot rolls across a light corner. The thin dark edge
        # of the stone below it must remain on the set as the heel bends.
        stop(d, [(68, 195), (82, 195), (84, 199), (87, 203),
                 (90, 206), (94, 209), (99, 214), (68, 214)])
    if right and f == 1936:
        d[191:201, 240:272] = 61.-s[191:201, 240:272].astype('float32')
    if right and f >= 2100:
        d[230:] = cv.GaussianBlur(d[230:], (7, 7), 1.28)
    if right and f == 2096:
        d[22:66, 353:384] = 43.-s[22:66, 353:384].astype('float32')
        d[24:86, 354:382] = cv.morphologyEx(d[24:86, 354:382], cv.MORPH_OPEN, np.ones((4, 4), np.uint8))
    if not right and f in (1968, 1969, 1970):
        # The hand opens against a black fork.
        d[:51, :72] = -48
    if right and f >= 2092:
        paths = border_parts(d, 6, False, .56)
        return [(0, [p for p in paths if cv.contourArea(p) > 19 or (p[:, 1].min() > 115 and p[:, 1].max() < 160)])]+marks
    return [(0, border_parts(d, 3))]+marks


def spill(f, plate):
    if f < 2104:
        return []
    d = ink(f, plate)
    if f >= 2104:
        if f >= 2107:
            d[246:, 140:] = -48
        if f == 2106:
            d[:40, 219:] = -48
        if f == 2109:
            d[:12, 78:] = -48
        if f >= 2108:
            d[133:226, 20:91] = -48
        if f == 2105:
            stop(d, [(100, 143), (154, 143), (153, 159), (146, 165),
                     (140, 173), (133, 179), (122, 185), (112, 199), (100, 199)])
        elif f == 2107:
            # The last broad stroke meets the dark forearm. Its point
            # is hidden there until the arm has come to rest.
            stop(d, [(101, 159), (147, 159), (134, 172), (121, 187),
                     (109, 199), (101, 199)])
        elif f <= 2106:
            # Leave the descending stroke intact as it clears the arm.
            # Its left edge passes the elbow, then crosses the stone.
            stop(d, [(102, 159), (139, 159), (132, 170), (125, 180),
                     (114, 199), (102, 199)])
    paths = border_parts(d, 9, False, .50)
    return [q for q in paths if cv.contourArea(q) > (5 if f < 2092 else 34)]


def collect(plate):
    cast = {}
    scenes = {}
    for f in range(1850, 2110):
        frame = []
        for side in (0, 1):
            if (side and f >= 2104) or (not side and f >= 2108):
                frame.append((0, 0))
                continue
            key = group(f, side)[0]
            if (side, key) not in cast:
                cast[side, key] = prepare(key, side, plate)
            frame.append((side, key))
        spray = drops(f) if 1994 <= f <= 2016 or 2029 <= f <= 2040 else []
        paint = spill(f, plate)
        scenes[f] = (frame, spray, paint)
    return cast, scenes
