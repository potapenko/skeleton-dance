"""Measure separate silhouette, comb, eyes, bill, throat and feet in section 27."""
import cv2 as cv
import numpy as np

Y, X = np.indices((360, 488), dtype=np.float32)
# Search windows for the red comb. These guide the measurement, not its outline.
APPROACH = [
    (7117, 68, 352), (7122, 56, 266), (7128, 74, 160),
    (7135, 138, 58), (7138, 199, 41), (7144, 334, 128),
    (7149, 380, 217), (7150, 380, 217), (7154, 330, 85),
    (7156, 259, 65), (7168, 183, 72), (7177, 185, 72),
    (7183, 252, 49), (7193, 243, 60), (7198, 313, 48),
    (7207, 282, 56), (7216, 330, 43), (7224, 403, 37), (7236, 405, 36)
]


def parts(values):
    return cv.connectedComponentsWithStats((values > 0).astype('u1'), connectivity=4)[1:]


def find_crest(n, light):
    at, x, y = zip(*APPROACH)
    target = np.array([np.interp(n, at, x), np.interp(n, at, y)])
    # Partial entry. At 7149 the white of the face passes in front of a post.
    # At 7195 the outer crest nearly meets the open sky.
    for level in ((12, 17, 23) if n in (7129, 7141) else (0, 9, 17, 24, 30)):
        ids, stats, centres = parts(light - level)
        close = np.linalg.norm(centres - target, axis=1) < 64
        choices = np.flatnonzero(close & (stats[:, 4] > 1050) &
                                 (stats[:, 4] < 4450) & (stats[:, 2] < 113))
        if len(choices):
            i = choices[np.argmax(stats[choices, 4])]
            return ids == i, stats[i, :4], level
    raise ValueError(f"Missing crest {n}")



def track_shins(n, value, field, feet):
    """Measure the two stems upwards from the tops of the pale shins.

    The value of the black paint varies across the photographed exposures.
    A global sky threshold cuts through the knee where it crosses the lawn.
    Along a planted leg use the contrast on each side of that leg instead.
    """
    if n < 7154:
        return
    for lo, hi in ((150,211), (211,269)):
        v, u = np.nonzero(feet[278:323,lo:hi])
        if not len(v):
            raise ValueError(f'Missing upper shin {n} {lo}')
        first = int(v.min())
        centre = float(lo + np.median(u[v < first+4]))
        end = 278 + first
        start = 244 if n < 7167 else 260
        for y in range(end-1, start-1, -1):
            # At the top of the leg the feathered body may fill the search
            # window. Retain the photographed outer edge in that case.
            x = int(np.rint(centre))
            row = value[y]
            mid = np.median(row[x-3:x+4])
            if mid > 66:
                # Ink of the shaft at a tilted joint can be offset.
                mid = np.percentile(row[x-8:x+9], 15)
            if mid > 67:
                continue
            outside = np.array([np.median(row[x-15:x-10]), np.median(row[x+11:x+16])])
            level = (mid + np.clip((outside-mid)*.45, 7, 42))
            samples = np.arange(x-13, x+14)
            response = np.where(samples < x,level[0],level[1]) - row[samples]
            hits = np.flatnonzero(response > 0)
            if len(hits) < 3:
                continue
            runs = np.split(hits, np.flatnonzero(np.diff(hits) != 1)+1)
            segment = min(runs, key=lambda run: abs(np.mean(run)-13)-.13*len(run))
            if len(segment) > 24 or abs(np.mean(segment)-13) > 6:
                continue
            field[y,samples] = np.minimum(response,-2)
            field[y,samples[segment]] = response[segment]
            centre += np.clip(np.mean(samples[segment])-centre, -1.4, 1.4)


def scan(n, image):
    a = image.astype('f')
    value = a + .32 * (a - cv.GaussianBlur(a, (0, 0), .89))
    peak = cv.dilate(a, np.ones((7, 7), 'u1'))
    floor = cv.erode(a, np.ones((7, 7), 'u1'))
    light = value - np.clip(.56 * peak + .25 * floor + 9, 94, 139)
    comb, (x, y, w, h), delta = find_crest(n, light)
    # A painted surface must be enclosed by the black drawing. Never colour
    # a window through the curled tail or the space between the legs.
    if n in (7195, 7204):
        light = light - (37 if n == 7195 else 13)
    if n in (7149, 7150):
        light = light - 5
    ids, stats, centres = parts(np.where(comb, -1, light))
    role = np.zeros(len(stats), 'u1')
    for i in range(1, len(stats)):
        l, t, width, height, size = stats[i]
        u, v = centres[i]
        if size < 3 or width > 133 or height > 116:
            continue
        roi = np.s_[t:t+height, l:l+width]
        mean = value[roi][ids[roi] == i].mean()
        face = x+10 < u < x+w+32 and y+.44*h < v < y+h+54 and n >= 7119
        if n < 7177:
            face &= u >= x+31 and t <= y+92 and v < y+98 and height <= 47
            if 7146 <= n <= 7151:
                face &= t <= y+88 and height < 44
        if n == 7195:
            face &= (size > 276 and t > 55 and height < 40) or (274 < l < 287 and 84 < t < 94)
        if face and mean > 129 and width <= 74 and height <= 66:
            role[i] = 1
        elif n >= 7225 and 250 < u < x+34 and 64 < v < 179 and mean > 145:
            role[i] = 2
        elif n >= 7145 and 144 < u < 275 and t+height >= 308 and mean > 144:
            role[i] = 3
        elif 7126 <= n <= 7144 and v > y+h+38 and u < x+22 and mean > 162 and not (n <= 7141 and height > 36):
            role[i] = 3
    # Keep the dark body separate from the silhouette of the hedge and
    # from the timbers. The toe highlight turns down in front of the rail.
    dark = np.percentile(a, 1)
    sky = np.percentile(a[51:155, 58:438], 75)
    lawn = np.percentile(a[289:340, 44:158], 72)
    threshold = np.full_like(a, np.clip(sky*.47 + dark*.48, 70, 100))
    threshold[Y < 34] = np.minimum(threshold[Y < 34], 61)
    horizon = (Y > 218 + X*.19) | ((Y > 155) & (X < 25))
    threshold[horizon] = np.clip(lawn*.37 + dark*.59, 32, 49)
    # The tail curl hangs in the lit sky even after the chest touches
    # the horizon. The hedge is a separate stationary silhouette.
    threshold[(X < 185) & (Y < 243) & (Y > 125) & (X > 62)] = sky*.43 + dark*.51
    threshold[(X > 244) & (Y > 245)] = dark + 12
    threshold[(X < 112) & (Y > 222) & (Y < 280)] = dark + 15
    threshold[(Y > 185) & (X < 14) & (n > 7140)] = 22
    threshold[(Y > 214) & (X > 310)] = min(dark+14, 35)
    threshold[(Y < 117) & (X >= 430)] = 53
    if n >= 7142:
        # Both dark knees descend over a light section of the lawn.
        # Expose the complete tapered end before the pale shin starts.
        shins = (X >= 149) & (X <= 249) & (Y >= 211) & (Y <= 316)
        threshold[shins] = np.maximum(50, threshold[shins])
        if n > 7155:
            under = shins & (Y > 272)
            threshold[under] = np.clip(dark+17, 31, 44)
        if n == 7145:
            threshold[shins & (Y <= 270)] = 70
            threshold[shins & (Y > 270)] = 49
    if n == 7141:
        wings = (X > 85) & (X < 193) & (Y < 267)
        threshold[wings] = sky*.48
        threshold[wings & (Y >= 244)] = 45
    if 7132 <= n <= 7135:
        threshold[(X < 61) & (Y < 194)] = .5 * sky
    body_value = threshold - value
    body_value[(Y > 355 - .33*(X-216)) & (X > 205)] = -1
    body_value[(X >= 302) & (Y >= 264)] = -1
    if 7145 <= n <= 7151:
        # The head lies over the post. Follow the beak and wattle down,
        # keeping the lower edge of the wood outside the bird.
        chin = {7145: 238, 7146: 249, 7147: 275, 7148: 287,
                7149: 300, 7150: 300, 7151: 275}[n]
        over = ((X > 297) & (Y >= 170) & (X < x + 75) & (Y < chin))
        body_value[over] = np.minimum(47, dark + 20) - value[over]
        body_value[(X > 316) & (Y >= chin)] = -1
        if n in (7147,7148,7149,7150,7151):
            # Where both inks coincide, trim inside the known timber.
            # Keep the wattle in the opening to its left.
            post = ((X > 347 + .26*(Y-249)) & (X <= 379) & (Y >= 249))
            body_value[post & (Y > chin-14)] = -2
            right = (X > 416 - .50*(Y-249)) & (Y >= 244)
            body_value[right] = -1
        body_value[(X > 365) & (Y >= y+97)] = -1
        body_value[(X > 393) & (Y >= 240)] = -1
    # Where the wattle drops across the upper end grain at landing,
    # follow the comb. The rest of the timber stays on the set.
    if 7146 <= n <= 7151:
        body_value[(X >= 314) & (Y > 237) & (X > 380)] = -1
    elif n >= 7152:
        body_value[(X > 307) & (Y >= 223)] = -1
    if n > 7152:
        body_value[(X > 415) & (Y > 166)] = -1
        body_value[(X > 259) & (Y > 268)] = -1
        if n >= 7154:
            track_shins(n, value, body_value, role[ids] == 3)
    if n <= 7135:
        body_value[(X > x+w+28) | (Y > y+h+213)] = -1
        body_value[(X < 62) & (Y > 182)] = max(40, dark+29) - value[(X < 62) & (Y > 182)]
        body_value[(Y > 256) & (X > 135)] = -1
    dark_id, dark_stats, _ = parts(body_value)
    core = np.zeros(len(dark_stats), bool)
    for i in range(1, len(dark_stats)):
        l, t, width, height, size = dark_stats[i]
        if size < 48 or t < 3 and height < 26 or (n >= 7152 and l > 421 and t > 114):
            continue
        if n <= 7126:
            core[i] = t > y-12 and l < 119 and n >= 7119 and t+height > y+60
        elif n <= 7141:
            core[i] = t < (339 if n <= 7134 else 210) and l < x+w+10 and t+height > 40 and size>90
        elif n < 7153:
            core[i] = (l+width > 132 and t < y+93 and l < x+w and size>111)
        else:
            core[i] = l+width > 114 and t < 244 and (size>205 or l>96 and t<225)
    silhouette = core[dark_id]
    if n == 7133:
        tail = (X < 28) & (Y > 166) & (Y < 213)
        silhouette |= tail & (value < 81)
    if n <= 7136:
        # The wing beats against the field. Fill only the enclosed specks
        # inside the dark wing. Do not bridge the notches between tips.
        k, holes, areas, _ = cv.connectedComponentsWithStats((~silhouette).astype("u1"))
        silhouette |= (areas[:, 4] < 38)[holes] & (a < 63)
    # Both sides of the iris and the tiny white far sliver can separate
    # on paper. Fill only the enclosed dark pupil. Do not leave a window
    # onto the sky when its contour is not connected to the head.
    near_face = cv.dilate((role[ids] == 1).astype("u1"), np.ones((11,11),'u1')) > 0
    inside = (value < 79) & (X >= x+18)
    if 7146 <= n <= 7151:
        inside &= (X < x+61) & (Y < y+88)
    pupil = near_face & inside
    components, seeds, measures, _ = cv.connectedComponentsWithStats(pupil.astype('u1'))
    silhouette |= (measures[:,4] >= 16)[seeds] & pupil
    if n >= 7144:
        # Printed knees cross the lawn. Heal spots in the dark enamel of
        # the legs without joining the gap between them.
        small = cv.morphologyEx(silhouette.astype('u1'), cv.MORPH_CLOSE,
                              cv.getStructuringElement(cv.MORPH_ELLIPSE,(5,5)))
        silhouette |= (small > 0) & (X > 145) & (X < 249) & (Y > 221) & (a < 64)
    # The contour below the open bill is thinner and lighter than the
    # cavity. Follow its outer return from the last point of the tongue.
    facial = role[ids] == 1
    if n >= 7177 and facial.any():
        ys,xs = np.nonzero(facial)
        tip = xs.max()
        lower = (X > tip-51) & (X < tip-12) & (Y > ys.max()-19) & (Y <= ys.max()+5)
        if n >= 7215 or 7198 <= n <= 7206:
            narrow = lower & (value < 108)
            bridge = cv.morphologyEx((narrow|facial).astype('u1'), cv.MORPH_CLOSE,
                                    cv.getStructuringElement(cv.MORPH_ELLIPSE,(5,5)))
            silhouette |= (bridge > 0) & lower
    if 7120 <= n < 7194:
        # The moving eye and beak have a black backing where they touch.
        # Do not let the middle of the orange sky shine through a pupil.
        close = cv.morphologyEx((silhouette|facial|comb).astype('u1'),cv.MORPH_CLOSE,
                                cv.getStructuringElement(cv.MORPH_ELLIPSE,(5,5)))
        silhouette |= (close>0) & near_face & (value < 127)
    # The line around the comb already comes from its own pen.
    # Do not turn this thin edge into a second lit feather surface.
    edge = cv.dilate(comb.astype('u1'),np.ones((7,7),'u1')) > 0
    silhouette &= ~(edge & (Y < y+h*.50))
    return dict(body=silhouette, comb=comb, face=facial,
                shaft=role[ids] == 2, feet=role[ids] == 3), (body_value, light, delta)
