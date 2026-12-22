"""Recover w18's ink boundaries and joint tracks from the private packet.

Offline, single CPU. The projector uses only the vector book. Keep all
measurements (including the artist's joint picks) with the private print.
"""
import argparse
import csv
import hashlib
from tempfile import TemporaryFile
from contextlib import contextmanager
from pathlib import Path
import struct
import subprocess

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
FIRST, STOP = 4334, 4594
SOURCE = '3800e7ff02f28aac8f9f093fd413ac76bca7350e7929cbd167e99d9188f3f00b'
PLANES = '59d2f7adf0fdbf9b91e5e81f98703cbf978b33858121ae44b32751565b0cf8c6'
IDENTITY = np.eye(2, 3, dtype=np.float32)


class Negative:
    def __init__(self, stream):
        self.stream = stream

    def __getitem__(self, n):
        # Interleaved recurrences only need one drawing from the roll.
        size = 360 * 488
        self.stream.seek((n-4322)*size)
        return np.frombuffer(self.stream.read(size), np.uint8).reshape(360,488)


@contextmanager
def read_source(packet):
    with (packet.parent / 'source.webm').open('rb') as f:
        if hashlib.file_digest(f, 'sha256').hexdigest() != SOURCE:
            raise ValueError('Wrong edition')
    with (packet / 'timeline.csv').open() as f:
        rows = list(csv.DictReader(f))
    if ([int(r['source_drawing']) for r in rows] != list(range(4322, 4606)) or
            [int(r['source_drawing']) for r in rows if r['ownership'] == 'owned']
            != list(range(FIRST, STOP))):
        raise ValueError('Wrong reference interval')
    with TemporaryFile() as stream:
        subprocess.run([
            'ffmpeg', '-nostdin', '-xerror', '-v', 'error', '-threads', '1', '-filter_threads', '1',
            '-filter_complex_threads', '1', '-protocol_whitelist', 'file', '-i', packet / 'original.mkv',
            '-vf', 'format=gray', '-fps_mode', 'passthrough', '-threads:v', '1', '-f', 'rawvideo', '-'
        ], stdout=stream, timeout=60, check=True)
        stream.seek(0)
        if hashlib.file_digest(stream, 'sha256').hexdigest() != PLANES:
            raise ValueError('Changed drawing samples')
        yield Negative(stream)


def read_picks(path):
    # Four rows per orientation. Cranial vault, cage, pelvis, elbow and hand
    # twice, then knee, ankle and tip twice. Each x/y pair is in camera units.
    lines = path.read_text().splitlines()
    picks = {}
    for i in range(0, len(lines), 5):
        rows = [[(int(p[:3]), int(p[3:])) for p in line.split()] for line in lines[i+1:i+5]]
        picks[int(lines[i])] = np.asarray(rows, np.float32).reshape(4, 13, 2)
    return picks


def pose(n):
    if 4353 <= n <= 4355:
        return 4355-n+4350
    if 4356 <= n < 4360:
        return 4350
    if 4360 <= n < 4366:
        return n - n % 2
    if 4366 <= n < 4427:
        return 4366 + (n-4366) % 16
    if 4430 <= n <= 4490:
        return 4430 + (n-4430) % 16
    if 4494 <= n <= 4558:
        return 4366 + (4494-n) % 16
    if 4559 <= n <= 4561:
        return 4493 - (n-4559)
    if 4562 <= n <= 4590:
        return 4430 + (4590-n) % 16
    return n


def quarter(n):
    # A 16-drawing repeat advances the ring a quarter turn. In the second
    # chorus the very same sequence runs backwards. The other turns are
    # individual spins, not exchanges of place.
    if 4366 <= n < 4427:
        return (n-4366)//16
    if 4494 <= n <= 4558:
        return (4494-n)//16
    return 0


def contrast(a):
    lo, hi = np.percentile(a, [0.6, 99.65])
    return (a.astype(np.float32)-np.float32(lo)) * np.float32(196/(hi-lo)) + 14


def align(template, reading):
    # Compare high frequencies. A differently exposed patch of lawn must
    # not drag a dancer off its real registration.
    def high(a):
        return a - cv.GaussianBlur(a, (15, 15), 3.)
    a, b = high(template), high(reading)
    scores = cv.matchTemplate(b, a[14:-14, 14:-14], cv.TM_CCOEFF_NORMED)
    shift = IDENTITY.copy()
    shift[:, 2] = np.array(cv.minMaxLoc(scores)[3])-14
    return cv.findTransformECC(a, b, shift, cv.MOTION_AFFINE,
                               (cv.TERM_CRITERIA_COUNT | cv.TERM_CRITERIA_EPS, 24, 1e-5), None, 3)


def register(source, key):
    initial = contrast(source[key])
    members = [n for n in range(FIRST, STOP+1) if pose(n) == key]
    transforms, samples = {}, []
    for n in members:
        img = contrast(source[n])
        if key == n:
            score, tx = 1., IDENTITY
        else:
            score, tx = align(initial, img)
        # Do not introduce projector jitter during actual holds.
        if n > FIRST and pose(n-1) == key:
            tx = transforms[n-1]
        transforms[n] = tx
        samples.append(cv.warpAffine(img, tx, (488, 360),
                                     flags=cv.INTER_CUBIC | cv.WARP_INVERSE_MAP,
                                     borderMode=cv.BORDER_REPLICATE))
        if score < .76 or np.max(np.abs(tx[:, :2]-IDENTITY[:, :2])) > .02:
            print('Inspect registration', n, key, round(score, 3), tx.round(3).tolist())
    return np.median(np.stack(samples), axis=0), transforms


def radius(r):
    return cv.getStructuringElement(cv.MORPH_ELLIPSE, (2*r+1, 2*r+1))


def distances(picks):
    # Conservatively search beyond each edge. These envelopes only assign
    # visible ink and reject the set, never paint a limb.
    out = []
    for p in picks:
        field = np.zeros((360, 488), np.uint8)
        def line(i, j, w):
            cv.line(field, tuple(np.rint(p[i]).astype(int)), tuple(np.rint(p[j]).astype(int)), 1, w)
        line(0, 0, 40)
        line(0, 1, 28)
        line(1, 1, 47)
        line(1, 2, 18)
        line(2, 2, 35)
        for i in (3, 5):
            line(1, i, 31)
            line(i, i+1, 10)
            line(i+1, i+1, 21)
        for i in (7, 10):
            line(2, i, 19)
            line(i, i+1, 8)
            line(i+1, i+2, 10)
        out.append(cv.distanceTransform(1-field, cv.DIST_L2, 5))
    return np.minimum.reduce(out)



def ridge(photo):
    out = np.zeros_like(photo)
    p = cv.copyMakeBorder(photo, 5, 5, 5, 5, cv.BORDER_REPLICATE)
    def read(x, y):
        return p[5+y:365+y,5+x:493+x]
    for x, y in [(1,0),(1,1),(0,1),(1,-1),(2,1),(1,2),(2,-1),(1,-2)]:
        ahead, behind = photo, photo
        for k in range(1, 1+4//max(x,abs(y))):
            ahead = np.minimum(ahead, read(k*x, k*y))
            behind = np.minimum(behind, read(-k*x, -k*y))
        out = np.maximum(out, photo - np.maximum(ahead, behind))
    return out


def separate(a, plate, picks):
    extent = distances(picks)
    photo = a + .59*(a-cv.GaussianBlur(a,(5,5),.85))
    peak = cv.dilate(photo, radius(2))
    # Reject landmarks of the set independently of actor illumination.
    delta = cv.GaussianBlur(cv.absdiff(plate,a),(5,5),1.4)
    strong = cv.erode(plate,radius(2))
    reserve = (delta>24) | ((delta>17)&(photo>162)&(strong<125))
    reserve &= ((photo>106) | (delta>29))
    low = cv.erode(photo, radius(2))
    crest, trough = ridge(photo), ridge(-photo)
    noon = cv.GaussianBlur(plate,(11,11),2.)
    limit = cv.dilate(plate, radius(3))
    changed = photo-limit
    seed = (changed > 26) & (photo > 115) & ((crest > 49) | (photo > 165))
    seed |= (crest > 70) & (photo > 93) & (limit < 164)
    seed |= (crest > 75) & (changed > -8)
    seed |= (crest > 58) & (photo > 93) & (changed > 25)
    seed &= (extent < 8) & reserve
    outer = cv.dilate(seed.astype(np.float32), radius(3))
    # Thick smooth interiors have no ridge. The smooth centre of the skull
    # can coincide with the bright rim of the stone.
    torso = np.zeros_like(photo)
    detail = np.zeros_like(photo)
    for p in picks:
        for i,size in [(0,15),(2,11)]:
            cv.circle(torso,tuple(p[i].astype(int)),size,1,-1)
        for i in [4,6,8,9,11,12]:
            cv.circle(detail,tuple(p[i].astype(int)),13,1,-1)
    field = np.clip(.46*peak+.54*low, 72, 151)
    centre = np.zeros_like(photo)
    for q in picks:
        x, y = np.int32(q[0])
        cv.ellipse(centre,(int(x),int(y)+8),(15,18),0,0,360,1,-1)
    centre = cv.GaussianBlur(centre,(9,9),2.2)
    cutoff = np.minimum(143,.63*noon+51) - np.clip((delta-21)*.95,0,24)
    signal = photo-np.maximum(field,cutoff)
    signal = np.maximum(signal, np.minimum(crest-40, photo-66)*.9)
    signal = np.minimum(signal, np.maximum(30-trough, photo-145))
    signal = np.minimum(signal, np.maximum(outer*140-70, torso*110+photo-270))
    signal = np.minimum(signal, np.maximum.reduce([photo-152, crest-29, delta*2.-56]))
    # In profile the foot often has two thin bright runs. Exclude lawn
    # by requiring a true local ridge, then restore the complete measured ends.
    shins = np.zeros_like(photo)
    for q in picks:
        for i in [8,11]:
            cv.line(shins,tuple(q[i].astype(int)),tuple(q[i+1].astype(int)),1,12)
    ankle = shins*(noon>88)*(delta>15)
    heel = np.minimum.reduce([crest-27,photo-70,photo-.41*peak-.59*low,22.-trough])
    signal = np.maximum(signal, ankle*heel-(1-ankle)*70)
    # At the nose the very narrow ivory bridge can be weaker than either
    # cheek. Read both rims separately, including partial apertures.
    inner = photo-np.clip(.39*peak+.61*low,61,133)
    inner = np.maximum(inner,np.minimum(crest-24, photo-50))
    select = .87*centre*np.clip((delta-18)/17.,0,1)
    signal += select*(inner-signal)
    # A short continuous tooth line can sit above a much paler mandible.
    # Retain troughs between the tiny individual teeth.
    signal = np.minimum(signal,np.maximum(58-trough,photo-104))
    # The thin terminal digits in the sky are much darker than the
    # palm. Look along both sides of a crest and protect the intervening ink.
    thin = np.zeros_like(photo)
    for q in picks:
        for x,y in q[[4,6]]:
            if y<110 or (185<x<293 and y<177):
                cv.circle(thin,(int(x),int(y)),22,1,-1)
    thin *= (noon<123) & (limit<149)
    fine = np.minimum.reduce([crest-35,photo-59,delta*2.-33,photo-.34*peak-.66*low,14-trough])
    signal = np.maximum(signal, thin*fine - (1-thin)*70)
    return signal, (photo,crest,changed,delta,detail,thin)


def bone_mask(signal, scale, inputs):
    photo,crest,changed,delta,detail,thin=inputs
    level = cv.resize(signal, None, fx=scale, fy=scale, interpolation=cv.INTER_CUBIC)
    level = cv.GaussianBlur(level, (5, 5), .28*scale)
    labels, ids, stats, _ = cv.connectedComponentsWithStats((level > 0).astype(np.uint8))
    y,x=np.nonzero(ids)
    idx=ids[y,x]
    def mean(a):
        return np.bincount(idx,weights=a[y//scale,x//scale],minlength=labels)/stats[:,cv.CC_STAT_AREA]
    size=stats[:,cv.CC_STAT_AREA]/(scale*scale)
    height=np.maximum(stats[:,cv.CC_STAT_WIDTH],stats[:,cv.CC_STAT_HEIGHT])/scale
    contrast=mean(crest)
    lighting=mean(photo)
    change=mean(changed)
    tips=mean(detail)>.5
    edge = mean(delta)
    keep = (size>22) & ((edge>23) | (lighting>168) | (contrast>93))
    keep |= (size>3.0)&((lighting>160)&(change>16)|(contrast>67)&(lighting>93)) & (edge>28)
    keep |= (size>1.2)&(contrast>77)&(edge>31)
    keep |= (size>2)&(height>2.8)&(contrast>42)&tips&(edge>24)
    keep |= (size>9)&(height>5)&((contrast>35)|(change>24))&(edge>24)
    keep &= (edge>30) | (size>55) | (contrast>90) | ((edge>24)&(contrast>54)&tips)
    keep |= (mean(thin)>.65) & (size>2.) & (height>2.5) & (contrast>32) & (edge>18)
    keep |= tips & (size>4) & (contrast>39) & (edge>22) & (height>4)
    keep[0]=False
    clean=keep[ids].astype(np.uint8)
    contours = cv.morphologyEx(clean,cv.MORPH_CLOSE,radius(1))
    return contours


def knots(contour, scale):
    # Subpixel centres, smoothed in arc order before fitting. No smoothing
    # between contours, across a tooth cleft or between animation frames.
    q = (contour[:, 0].astype(np.float32)+.5) / scale
    if len(q) < 4:
        return None
    q = (.4*q + .23*(np.roll(q, 1, 0)+np.roll(q, -1, 0)) +
         .07*(np.roll(q, 2, 0)+np.roll(q, -2, 0)))
    nodes = cv.approxPolyDP(q, .205, True).reshape(-1, 2)
    if len(nodes) < 3:
        return None
    return nodes


def ownership(picks, notes):
    # The back row sometimes appears *inside* the width of a front cage.
    # Use limb direction, not screen order, to decide where each arc belongs.
    labels = []
    sizes = [18, 21, 16, 4, 9, 4, 9, 5, 4, 3, 5, 4, 3]
    parent = [0, 0, 1, 1, 3, 1, 5, 2, 7, 8, 2, 10, 11]
    for p in picks:
        field = np.full((360, 488), 50, np.float32)
        for i, q in enumerate(p):
            for start, end, bias in [(p[parent[i]], q, 2.5), (q, q, sizes[i])]:
                x, y = np.maximum(np.floor(np.minimum(start, end)-33).astype(int), 0)
                r, b = np.minimum(np.ceil(np.maximum(start, end)+33).astype(int), [488, 360])
                dy, dx = np.ogrid[y:b, x:r]
                dx, dy = np.float32(dx+.5-start[0]), np.float32(dy+.5-start[1])
                vx, vy = end-start
                t = np.clip((dx*vx+dy*vy)/max(.01, vx*vx+vy*vy), 0, 1)
                dist = np.hypot(dx-t*vx, dy-t*vy)
                view = field[y:b, x:r]
                np.minimum(view, dist-.62*bias, out=view)
        labels.append(field)
    field = np.argmin(np.stack(labels), axis=0).astype(np.uint8)
    # An overlap of the two centres carries little information about
    # depth. Restore occlusion priority at the particular observed turn.
    for name, width, points in notes:
        if name.startswith('front-'):
            index = int(name[-1])-1
            line = np.rint(points).astype(np.int32)
            cv.polylines(field,[line], False, index, round(width))
    return field


def paths(mask, labels, scale):
    all_paths, tree = cv.findContours(mask, cv.RETR_CCOMP, cv.CHAIN_APPROX_NONE)
    curves = []
    for i, contour in enumerate(all_paths):
        if tree[0, i, 3] >= 0:
            continue
        ring = knots(contour, scale)
        if ring is None:
            continue
        x, y = np.floor(ring).astype(int).T
        actor = np.bincount(labels[y, x]).argmax()
        curves.append((actor, ring))
        k = tree[0, i, 2]
        while k >= 0:
            hole = knots(all_paths[k], scale)
            if hole is not None:
                curves.append((actor, hole))
            k = tree[0, k, 0]
    return curves


def split(bone, labels, scale, response):
    # The near skull can briefly touch its partner. Flood each side from
    # its solid interior. Split only a component with positive evidence
    # for two substantial pieces, and keep the smaller phalanges whole.
    count, ids, stats, _ = cv.connectedComponentsWithStats(bone)
    y, x = np.nonzero(bone)
    index = ids[y,x]
    votes = np.bincount(index*4 + labels[y//scale, x//scale], minlength=4*count).reshape(-1, 4)
    assigned = np.argmax(votes, axis=1).astype(np.uint8)[ids]
    uncertain = np.flatnonzero((votes > 51*scale**2).sum(axis=1)>1)
    for component in uncertain:
        x0,y0,w,h,size = stats[component]
        area = np.s_[y0:y0+h, x0:x0+w]
        body = (ids[area] == component).astype(np.uint8)
        # Erosion is used for seed placement only. The measured edge stays.
        core = cv.erode(body, radius(2*scale), borderType=cv.BORDER_CONSTANT, borderValue=0)
        yy,xx = np.ogrid[y0:y0+h, x0:x0+w]
        yy,xx = yy//scale,xx//scale
        source = labels[yy,xx]
        sure = (core & (response[yy,xx] > 9)).astype(np.uint8)
        # Do not split a single solid skull when its silhouette passes
        # in front of a distant face. Each core gets its majority reading.
        ncore, ci, cs, _ = cv.connectedComponentsWithStats(sure)
        tally = np.bincount((ci*4+source).ravel(), minlength=ncore*4).reshape(-1,4)
        core_id = np.argmax(tally, axis=1)
        sure[cs[ci, cv.CC_STAT_AREA]<5*scale**2]=0
        source=core_id[ci]
        vc = np.bincount(source[sure!=0], minlength=4)
        actors = np.flatnonzero(vc >= 12*scale**2)
        if len(actors)<2:
            continue
        keep = (sure & np.isin(source,actors)).astype(np.uint8)
        _, owner = cv.distanceTransformWithLabels(1-keep,cv.DIST_L2,5,labelType=cv.DIST_LABEL_PIXEL)
        lookup = np.zeros(owner.max()+1, np.uint8)
        lookup[owner[keep!=0]] = source[keep!=0]
        grown = lookup[owner]
        here = assigned[area]
        here[body!=0] = grown[body!=0]
    return assigned


def bone_ownership(mask, labels, scale, response, notes):
    # A hand can touch a shoulder belonging to a different moving body.
    # Read the ownership of visible bone before assigning the recessed ink.
    actors = split(mask, labels, scale, response)
    for name,width,points in notes:
        if name.startswith('hold-'):
            chain = np.rint(points*scale-.5).astype(np.int32)
            cv.polylines(actors,[chain],False,int(name[-1])-1,round(width*scale))
    return actors


def ink_ownership(bone, actors):
    # Carry each section of the underprint with its nearest ivory rim.
    # A single dark trough can cross several bodies where they meet in
    # projection. Moving it as one object pulls a dark patch into the set
    # on the very next sample.
    _, nearest = cv.distanceTransformWithLabels(
        1-bone, cv.DIST_L2, 5, labelType=cv.DIST_LABEL_PIXEL)
    lookup = np.zeros(nearest.max()+1, np.uint8)
    visible = bone != 0
    lookup[nearest[visible]] = actors[visible]
    return lookup[nearest]


def cast_paths(mask, labels, scale, actors):
    curves = []
    for slot in range(4):
        part = mask & (actors == slot)
        curves.extend((slot, loop) for _,loop in paths(part, labels, scale))
    return curves


def recesses(bone, a, picks, scale):
    # Follow the dark centre of each socket and cage. A crescent of ink
    # continues below the last pair of ribs. Its lower arc can be several
    # pen widths from the nearest bone and still cover the scenery.
    coverage = np.zeros_like(bone)
    middle = np.zeros_like(bone)
    for p in picks:
        for index, dx, dy, offset in [(0, 19, 24, 6), (1, 23, 25, 0)]:
            x, y = p[index]
            centre = (round(x*scale), round((y+offset)*scale))
            cv.ellipse(coverage, centre, (dx*scale, dy*scale), 0, 0, 360, 1, -1)
        x, y = p[1]
        down = p[2]-p[1]
        angle = float(np.degrees(np.arctan2(-down[0], down[1])))
        cv.ellipse(middle, (round(x*scale), round(y*scale)), (17*scale, 22*scale),
                   angle, 0, 360, 1, -1)

    level = cv.resize(a, None, fx=scale, fy=scale, interpolation=cv.INTER_CUBIC)
    edge = cv.dilate(bone, radius(scale-1))
    envelope = cv.morphologyEx(edge, cv.MORPH_CLOSE, radius(6*scale))
    field = coverage & envelope
    troughs = (field & (level<71)) | (middle & (level<66))
    dark = cv.morphologyEx(troughs, cv.MORPH_CLOSE, radius(scale))

    # A folded knee can enclose a small patch of lawn. Keep a recess
    # only when the negative has ink in the opening itself.
    rooms = cv.dilate(bone, radius(round(.8*scale)))
    count, ids, stats, _ = cv.connectedComponentsWithStats(1-rooms)
    sizes = stats[:, cv.CC_STAT_AREA]
    small = sizes < 180*scale**2
    small[0] = False
    deposit = np.bincount(ids[small[ids] & (level<78)], minlength=count)
    enclosed = small & (deposit > sizes*.31)
    dark |= enclosed[ids].astype(np.uint8)

    # Between adjacent fingers a trough can be wider than the pen.
    # Leave the actual perimeter stroke to Cairo.
    between = cv.morphologyEx(edge, cv.MORPH_CLOSE, radius(2*scale))
    dark |= between & (level<58)
    inside = dark | (field & bone)
    inside = cv.morphologyEx(inside, cv.MORPH_CLOSE, radius(scale))
    inside = cv.morphologyEx(inside, cv.MORPH_OPEN, radius(scale))
    return cv.erode(inside, radius(1))


def pack_curves(curves, f):
    f.write(struct.pack('<I', len(curves)))
    for actor, nodes in curves:
        f.write(struct.pack('<II', actor, len(nodes)))
        f.write(np.asarray(nodes, dtype='<f4').tobytes())


def corrections(path):
    # Hand readings of individual low-contrast lines and set intrusions.
    # Operations are applied on the measurement grid before vector fitting.
    table = {}
    for line in path.read_text().splitlines():
        fields = line.partition('#')[0].split()
        if fields:
            n, kind, width, *points = fields
            if kind not in ('trim', 'recover', 'divide', 'expose',
                            'front-1','front-2','front-3','front-4',
                            'hold-1','hold-2','hold-3','hold-4','window'):
                raise ValueError('Unknown retouch')
            table.setdefault(int(n), []).append(
                (kind, float(width), np.array(points, float).reshape(-1, 2)))
    return table


# Match the narrow, dim interiors to their own surrounding dark edges
# instead of letting the glare of a broad surface set the threshold.
def local_ink(signal, raw, measures):
    for op, cutoff, coords in measures:
        if op != 'expose':
            continue
        (x,y),(r,b)=coords.astype(int)
        roi = np.s_[y:b,x:r]
        original = raw[roi]
        detail = original - cv.GaussianBlur(original, (5,5), .8)
        grid = (original - cutoff + detail*.26)
        # Continue a photographed stroke from its neighbouring marks only.
        # Work at the centre of a measured opening, inside its outer edge.
        near = cv.dilate((signal[roi]>0).astype(np.uint8),radius(3))
        signal[roi] = np.where(near,grid,signal[roi])


def read_windows(bone, a, readings, scale):
    # Inside each picked region read the local pale crest at its own
    # exposure. A tooth, fingertip or toe can be much dimmer than the
    # vault above it. The region limits the search, the light determines
    # the edge. The short hand readings in refine() follow this step.
    windows = [(level, points) for op, level, points in readings if op=='window']
    if not windows:
        return
    lit = a+.38*(a-cv.GaussianBlur(a, (5, 5), .85))
    sample = cv.resize(lit, None, fx=scale, fy=scale, interpolation=cv.INTER_CUBIC)
    for level, points in windows:
        if (not 0 < level < 255 or len(points)<2 or not np.isfinite(points).all()
                or (points<0).any() or (points>[488,360]).any()):
            raise ValueError('Bad local exposure window')
        bounds = np.rint(points*scale-.5).astype(np.int32)
        if len(bounds)==2:
            (x, y), (r, b) = bounds
            bounds = np.array([(x,y), (r,y), (r,b), (x,b)], np.int32)
        x, y, w, h = cv.boundingRect(bounds)
        target = np.s_[y:y+h, x:x+w]
        area = bone[target]
        support = np.zeros_like(area)
        cv.fillPoly(support, [bounds-np.array([x,y], np.int32)], 1)
        inside = support.astype(bool)
        area[inside] = sample[target][inside]>level


def refine(bone, readings, scale):
    for op, width, steps in readings:
        if op in ('expose','window') or op.startswith(('front-', 'hold-')):
            continue
        points = np.rint(steps*scale-.5).astype(np.int32)
        for a,b in zip(points, points[1:]):
            cv.line(bone, tuple(a), tuple(b), int(op=='recover'), max(1, round(width*scale)-1))
    return bone


def build(packet, picks_path, destination):
    edits = corrections(picks_path.with_name("details.txt"))
    picks = read_picks(picks_path)
    with read_source(packet) as source:
        write_book(source, picks, edits, destination)


def write_book(source, picks, edits, destination):
    if set(picks) != {pose(n) for n in range(FIRST, STOP+1)}:
        raise ValueError('Incomplete inspection of poses')
    # Two disjoint unoccupied regions, solely to reject the illuminated
    # markers and lawn in calibration. No scenery is stored in the book.
    plate = contrast(source[4334])
    plate[223:] = contrast(source[4342])[223:]
    transforms = {}
    scale = 3
    with destination.open('x+b') as f:
        f.write(b'FR18CUR2'+bytes(8))
        for key, cast in picks.items():
            a, tx = register(source, key)
            transforms.update(tx)
            response, materials = separate(a, plate, cast)
            local_ink(response, a, edits.get(key, []))
            notes = edits.get(key, [])
            bone = bone_mask(response, scale, materials)
            del materials
            read_windows(bone, a, notes, scale)
            bone = refine(bone, notes, scale)
            ink = recesses(bone, a, cast, scale)
            labels = ownership(cast, notes)
            f.write(cast.astype('<f4').tobytes())
            actors = bone_ownership(bone, labels, scale, response, notes)
            shadows = ink_ownership(bone, actors)
            pack_curves(cast_paths(ink, labels, scale, shadows), f)
            pack_curves(cast_paths(bone, labels, scale, actors), f)
            del a, response, bone, ink, labels, actors, shadows
        for n in range(FIRST, STOP+1):
            f.write(struct.pack('<II', list(picks).index(pose(n)), quarter(n)%4))
            f.write(transforms[n].astype('<f4').tobytes())
        check = 14695981039346656037
        f.seek(16)
        while data := f.read(65536):
            for b in data:
                check = (check ^ b)*1099511628211 & ((1<<64)-1)
        f.seek(8)
        f.write(struct.pack('<Q', check))
        f.seek(0)
        print('w18', hashlib.file_digest(f, 'sha256').hexdigest())


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('packet', type=Path)
    cli.add_argument('picks', type=Path)
    cli.add_argument('destination', type=Path)
    args = cli.parse_args()
    build(args.packet, args.picks, args.destination)
