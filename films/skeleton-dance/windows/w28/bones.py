"""Measure bone surfaces independently of the ink and registered cemetery."""
import cv2 as cv
import numpy as np

Y, X = np.indices((360, 488), dtype=np.float32)


def belongs(n, box, centre, contrast, luma, peak):
    x, y, w, h, area = box
    u, b = centre
    r, bottom = x+w, y+h
    if area < 3 or contrast <= 55 or luma <= 106 or peak <= 119:
        return False

    # Do not pick up the glint on the fork behind the released sticks.
    if (n in (7052, 7053) and y < 78 and bottom <= 97 and (x < 66 or x >= 73)
            or 7054 <= n <= 7058 and 68 <= x < 86 and 59 <= y < 83 and h > 13
            or 7074 <= n <= 7078 and 72 <= x <= 84 and 66 <= y < 82 and bottom < 99
            or n >= 7091 and 72 <= x < 108 and 76 <= y < 98 and bottom < 101):
        return False
    if n == 7062 and x >= 283 and r <= 315 and 45 <= y < 65:
        return False
    # The spine goes up past the oblique glint on the central tree.
    # Two openings in the raised figure expose it. The same diagonal
    # is present before either opening and belongs to the common set.
    if n in (7076,7078) and 234<=x<=239 and 72<=y<=80 and r<=248 and bottom<=93:
        return False
    # The flat triangle showing above the forearm is the top of the
    # small marker. Preserve the actual forearm crossing below it.
    if n==7078 and 192<=x<198 and 56<=y<=60 and 217<r<225 and bottom<=72:
        return False

    # Loose digits in front of the lawn are dimmer than the palm.
    if 7040 <= n <= 7071 and y >= 232 and x > 174 and contrast > 56 and luma > 117:
        return True

    # Eliminate the left stone, flower and low rock. The two discarded
    # sticks pass in front of the first stone. The hand goes with them.
    if (x >= 440 and y < 196) or (x < 58 and bottom > 145 and u < 75 and y < 235):
        return False
    if (132 < y <= 196 and r <= 121) or (149 < y and bottom < 242 and r < 96):
        return False
    if (n < 7043 and r < 125 and bottom < 188) or (n < 7052 and y < 168 and u > 428):
        return False
    if (y < 32 and bottom < 75 and n < 7052) or (y < 32 and x > 355):
        return False
    if y < 163 and x < 91 and w < 65 and h > 40 and contrast < 89:
        return False
    if 7060 <= n <= 7073 and x < 118 and y < 89:
        return False

    # Bright vertical strips on the trees and top plane of the marker.
    # The lifted skull crosses the same marker twice with a strong pen edge.
    trunk = x >= 214 and r <= 248 or 99 < x and r < 138 or r < 70
    if y < 94 and trunk and contrast < 88 and (h > 21 or area < 40):
        return False
    if 7051 <= n <= 7074 and x > 306 and b < 100 and n not in (7062, 7063):
        return False
    if y < 151 and x >= 255 and r <= 372 and contrast < 105:
        if y < 70 and x >= 268 and r < 369 and (h > 49 or contrast < 86 or
                                                 (w > 30 and 35 < y and bottom < 67)):
            return False
        if h > 57 and x >= 306 or contrast < 89 and y < 127 and luma < 168:
            return False
    if y < 147 and x >= 222 and contrast < 71 and (n < 7052 or n >= 7093) and area < 122:
        return False
    if y < 160 and contrast < 75 and x < 268 and luma < 160 and n < 7052:
        return False

    # Reject the return on the *outside* of a line. The ground, unlike
    # the exposed bone, has no second ink edge on its opposite side.
    if w > 280 or h > 275 or area > 5900 or (area > 410 and contrast < 62
                                             and not (x >= 394 and y >= 245)):
        return False
    if n < 7052 and area < 65 and (contrast < 67 or luma < 115) and (x < 200 or y < 200):
        return False
    if 95 < y < 288 and x < 320 and contrast < 78 and luma < 161 and n < 7062 and area < 510:
        return False
    if y > 118 and bottom < 291 and area > 39 and contrast < 68 and peak < 184 and n < 7062 and x > 160:
        return False
    if 129 < b < 268 and u < 360 and contrast < 70 and area < 404 and peak < 172 and n < 7091:
        return False

    # A weak, elongated stationary reflection remains behind the lifted legs.
    if y < 85 and w >= 18 and contrast < 71 and h > 40:
        return False
    if y < 167 and contrast < 64 and n > 7051 and (n < 7073 or n >= 7091) and r < 85:
        return n >= 7091 and bottom < 44
    if y < 120 and (x < 90 or x > 340) and area < 72 and contrast < 78 and not 7052 <= n <= 7063:
        return False
    if n >= 7074 and x < 112 and contrast < 86:
        if (y < 98 and w < 14 and h > 21 and luma < 145) or (90 < y < 157 and r <= 91
                                                            and area < 158 and contrast < 78):
            return False
    return True


def scan(n, image):
    v = image.astype('f')
    # These two exposures are thin across both characters and the set.
    # Restore contrast only on the measuring desk, before locating ink.
    if n in (7062, 7063):
        v = (v-24) * (1.39 if n == 7062 else 1.23) + 24
    high = cv.dilate(v, np.ones((9, 9), 'u1'))
    low = cv.erode(v, np.ones((7, 7), 'u1'))
    level = v + .31 * (v - cv.GaussianBlur(v, (0, 0), .86))
    distance = level - np.clip(high*.51 + low*.36 + 10, 90, 149)
    e = cv.erode(v, cv.getStructuringElement(cv.MORPH_ELLIPSE, (5, 5)))

    # On the grass behind the elbow the paper reaches the brightness
    # of a phalanx. The component boundary still carries an ink line.
    distance[(v < 166) & (high < 183) & (low >= 79) & (Y < 286) & (Y > 128) & (X < 326)] = -1
    distance[(low > 94) & (v < 170) & (Y >= 112) & (Y < 298) & (X < 398)] = -1
    distance[((high-v) > 17) & (v < 149) & (e > 85) & (Y < 280) & (X < 397)] = -4
    # The window between spine and elbow reveals the fixed stone.
    if n == 7077:
        distance[(Y < 68) & (Y > 42) & (X >= 192) & (X < 238) & (v < 169)] = -1
    if n == 7033:
        # The bright ground briefly joins the downward stick arm. Stop
        # at the first dark line beyond the luminous centre of the shaft.
        for row in range(134, 234):
            arm = np.flatnonzero(v[row,225:276] > 176) + 225
            if len(arm):
                line = np.flatnonzero(v[row,arm[-1]:280] < 89)
                if len(line):
                    distance[row,arm[-1]+line[0]:280] = -1
    bright = (distance > 0).astype('u1')
    count, regions, stats, centres = cv.connectedComponentsWithStats(bright, connectivity=4)
    ring = bright > cv.erode(bright, np.ones((3, 3), 'u1'))
    ids = regions[ring]
    counts = np.maximum(1, np.bincount(ids, minlength=count))

    def edge(field):
        return np.bincount(ids, weights=field[ring], minlength=count) / counts

    diff = edge(v-e)
    av = np.bincount(regions.ravel(), weights=v.ravel(), minlength=count) / stats[:, 4]
    peak = edge(high)
    keep = np.zeros(count, bool)
    for i in np.flatnonzero((stats[:, 4] >= 3) & (diff > 55) & (av > 106)):
        keep[i] = belongs(n, stats[i], centres[i], diff[i], av[i], peak[i])
    # A thread of grass can look like a second pale arm when it follows
    # the outside of the ink. Test for a dark return around the whole part.
    halo = cv.getStructuringElement(cv.MORPH_ELLIPSE, (5,5))
    for i in np.flatnonzero(keep):
        x, y, w, h, area = stats[i]
        left, top = max(0,x-3), max(0,y-3)
        roi = np.s_[top:y+h+3,left:x+w+3]
        part = (regions[roi] == i).astype('u1')
        fringe = (cv.dilate(part,halo) > part)
        outside = v[roi][fringe]
        dark = np.mean(outside < av[i]*.63)
        if dark < .48 and av[i] < 164:
            keep[i] = False
        if n <= 7038 and y < 169 and x >= 224 and dark < .73 and area < 52:
            keep[i] = False
        if n <= 7038 and 268 <= x and x+w <= 360 and 36 < y <= 63 and y+h <= 70 and (w>1.75*h or dark<.84):
            keep[i] = False
        if n < 7052 and x < 215 and y > 147 and area < 17 and av[i] < 167:
            keep[i] = False
        if y < 165 and area < 24 and x < 250 and av[i] < 167 and dark < .68:
            keep[i] = False
        if n > 7065 and y > 120 and x < 196 and av[i] < 159 and dark < .62:
            keep[i] = False
        if 7040 <= n < 7072 and area > 60 and x > 185 and y > 232 and av[i] < 141 and dark < .58:
            keep[i] = False
        if n == 7062 and y < 155 and x > 343:
            keep[i] = False
    # Detached marks can be genuine foreshortened fingers. Locate the
    # three dim fans against the adjacent tips, not against the meadow.
    for i in range(1,count):
        x,y,w,h,area = stats[i]
        if (n >= 7093 and 79 <= x <= 86 and 18 <= y <= 21 and 23 <= w <= 37 and 5 <= h <= 13
                or n == 7092 and 270 <= x <= 280 and 30 <= y <= 39 and 20 <= w <= 36 and h < 7
                or n == 7054 and 5 <= x <= 11 and 78 <= y <= 82 and w > 13 and h < 11):
            keep[i] = True
    keep[0] = False
    bone = keep[regions]
    # Restore pale interiors separated by local illumination, leaving
    # authentic dark marks and ink dividers in place.
    count, holes, sizes, _ = cv.connectedComponentsWithStats((~bone).astype('u1'))
    mean = np.bincount(holes.ravel(), weights=v.ravel(), minlength=count) / sizes[:, 4]
    bone |= ((mean > 119) & (sizes[:, 4] < 200))[holes] & (v > 100)
    return pen_response(n, image, bone, distance)


def impact_marks(n, image):
    """The short dotted lines are deliberate single-exposure accents."""
    from strikes import guides
    ink = 82 - image.astype('f')
    if n >= 7041 or (n < 7021 and (n-6925) % 6 not in (0,5)):
        return np.zeros_like(image, bool), ink
    end = guides(n)[:,1]
    lower = end[np.argmax(end[:,1])]
    k, ids, stats, centre = cv.connectedComponentsWithStats((ink>0).astype('u1'))
    keep = np.zeros(k, bool)
    for i in range(1,k):
        x,y,w,h,area = stats[i]
        u,v = centre[i]
        if (2 <= area <= 27 and w <= 6 and 2 <= h <= 8 and y>98
                and -34 < u-lower[0] < 44 and -64 < v-lower[1] < -1):
            keep[i] = True
    return keep[ids], ink

def pen_response(n, image, bone, response):
    """Separate neighbouring dark shapes across very fine paper bridges."""
    v = image.astype('f')
    # A broad white area can contain a pen stroke only one original
    # sample wide. Determine its width independently of exterior contrast.
    inner = cv.morphologyEx(bone.astype('u1'), cv.MORPH_CLOSE,
                            cv.getStructuringElement(cv.MORPH_ELLIPSE,(7,7)))
    inside = cv.erode(inner,np.ones((5,5),'u1')) > 0
    dark = cv.erode(v,np.ones((5,5),'u1'))
    high = cv.dilate(v,np.ones((5,5),'u1'))
    gap = v - cv.GaussianBlur(v, (0,0), .91)
    line = v + .26*gap - (.4*high+.39*dark+4)
    # Work only on the near face and on the visible jaw of the heap.
    # An adjustment across another material can join the raised fingers.
    from acting import player, fall
    sx,sy = player(n)[2]
    skull = ((X-sx)/38)**2 + ((Y-sy)/54)**2 < 1
    if n >= 7093:
        skull &= (Y >= 31) & (X > 129)
    if n >= 7097:
        u, w = fall(n)[2]
        skull |= ((X-u)/29)**2 + ((Y-w)/30)**2 < 1
    valid = skull & inside & (high>125) & (dark<98) & (high-dark>66)
    # Keep the ink on the arm where it crosses the white of the skull.
    # Do not promote a dark sample beside a single outer edge.
    pairs = np.zeros_like(v)
    for dx,dy in ((0,2),(2,0),(2,2),(-2,2)):
        pairs = np.maximum(pairs, np.minimum(
            np.roll(v,(dy,dx),(0,1)),np.roll(v,(-dy,-dx),(0,1))))
    seam = inside & (pairs>138) & (gap < -21) & (v < pairs*.73)
    line[seam]=np.minimum(line[seam], -28)
    # Preserve the pen separating two adjacent pieces of the same tone.
    # Its luminance minimum can fall between two camera samples.
    if n < 7037:
        for x in np.arange(int(sx)-23,int(sx)+21):
            ridge = np.flatnonzero(seam[:,x] & skull[:,x] & (Y[:,x] < sy+4))
            if len(ridge):
                line[ridge,x] = -58
                valid[ridge,x] = True
    response[valid] = line[valid]
    bone[valid] = line[valid] > 0
    return bone,response
