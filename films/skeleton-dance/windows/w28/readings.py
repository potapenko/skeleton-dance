"""Read the foreground surfaces and retain the original positions of individual marks."""
import json
import cv2 as cv
import numpy as np

import acting
import bones
import rooster
from support import resolve
from contours import boundaries, inventory
from packet import CUT, FIRST, END


def cavity(n, image, surface, second):
    # Only actual blue-black recesses, including the space inside the rib cage
    # and jaw, get an opaque backing. A window between limbs reveals the set.
    dark = 63 - image.astype('f')
    kernel = cv.getStructuringElement(cv.MORPH_ELLIPSE, (27, 27))
    bridge = cv.morphologyEx(surface.astype('u1'), cv.MORPH_CLOSE, kernel,
                            borderType=cv.BORDER_CONSTANT, borderValue=0)
    candidate = (dark > 0) & (bridge > 0) & ~surface
    y, x = np.indices(surface.shape)
    if second:
        _, centre, skull, _, _ = acting.fall(n)
        ribs = ((x-centre[0])/58)**2 + ((y-centre[1])/48)**2 < 1
        face = ((x-skull[0])/46)**2 + ((y-skull[1])/52)**2 < 1
    else:
        _, _, skull = acting.player(n)
        face = ((x-skull[0])/39)**2 + ((y-skull[1])/53)**2 < 1
        centre = (skull[0]*.43+76, skull[1]+53)
        ribs = ((x-centre[0])/53)**2 + ((y-centre[1])/55)**2 < 1
    if not second:
        # True socket and jaw ink stops short of the outer crown. Never
        # introduce the dark tree behind an upturned face as another mark.
        face &= (y > skull[1]-21) & (x > skull[0]-26)
        ribs &= (y > skull[1]+1) & (x > centre[0]-42)
        if n >= 7093:
            ribs &= (y > 69) & (x > 128) & (x < 203)
        if 7040 <= n <= 7054:
            ribs &= x > 128
        if 7064 <= n <= 7072:
            ribs |= ((x-172)/41)**2 + ((y-174)/34)**2 < 1
    candidate &= (ribs | face)
    # Thin marks are already represented by the edges of adjacent enamel.
    k, labels, stats, _ = cv.connectedComponentsWithStats(candidate.astype('u1'))
    inside = cv.erode(candidate.astype('u1'), np.ones((3,3), 'u1')) > 0
    valid = (np.bincount(labels[inside], minlength=k) > 1) & (stats[:,4] >= 14)
    valid[0] = False
    # A short tooth divider can enclose an entire pinhole. Back the ink
    # before the ivory so the sky never appears inside the jaw.
    narrow = cv.morphologyEx(surface.astype('u1'), cv.MORPH_CLOSE,
                              cv.getStructuringElement(cv.MORPH_ELLIPSE,(7,7)))
    gaps = (narrow > 0) & (face | ribs) & ~surface & (image < 120)
    recess = valid[labels] | gaps
    # A cheek aperture and a nostril touch on a few dark exposures.
    # Back them together without covering the pale divider or leaving
    # a pinhole onto the illuminated tree behind them.
    closed = cv.morphologyEx((surface|recess).astype('u1'), cv.MORPH_CLOSE,
                              cv.getStructuringElement(cv.MORPH_ELLIPSE,(5,5)))
    recess |= (closed>0) & face & (image<85)
    return recess, dark


def surfaces(n, image, *, support=None):
    if n >= CUT:
        regions, (body, light, _) = rooster.scan(n, image)
        return {name: (selected, body if name == 'body' else light)
                for name, selected in regions.items()}
    white, control = bones.scan(n, image)
    if support is not None:
        support.update(resolve(n, image, white, control))
    front, rear = acting.split(n, white)
    return {'player': (front, control), 'partner': (rear, control),
            'sockets': cavity(n, image, front, False), 'hollows': cavity(n, image, rear, True),
            'accent': bones.impact_marks(n, image)}


def profile(mask, box, vertical=False):
    """All runs by row, plus the widths of the spaces between them."""
    l, t, r, b = [int(v) for v in box]
    origin = t if vertical else l
    view = mask[t:b, l:r]
    if vertical:
        view = view.T
    changes = np.diff(np.pad(view.astype('i1'), ((0, 0), (1, 1))), axis=1)
    result = []
    for j in range(len(view)):
        index = np.flatnonzero(changes[j])+origin
        if index.size:
            result.append([j+(l if vertical else t), index.size//2, index.tolist()])
    return result


def regions(n, fields):
    if n < CUT:
        a, b, head = acting.player(n)
        hip, ribs, skull, toe, hand = acting.fall(n)
        return [('player-face', 'player', head, 46, 58), ('player-left', 'player', a, 46, 41),
                ('player-right', 'player', b, 46, 41), ('feet', 'player', (125,301), 118, 17),
                ('rib-cage', 'player', (164,133), 75, 61),
                ('jaw', 'partner', skull, 48, 53), ('bars', 'partner', ribs, 63, 49),
                ('hips', 'partner', hip, 65, 41), ('digits', 'partner', hand, 40, 29),
                ('toes', 'partner', toe, 50, 33)]
    points = np.argwhere(fields['comb'][0])
    y, x = points.mean(0)
    return [('comb', 'comb', (x, y), 70, 60), ('eye-bill', 'face', (x+27,y+40), 55, 45),
            ('exposed-neck', 'shaft', (337,125), 98, 87),
            ('claws', 'feet', (144,270), 144, 90), ('plumage', 'body', (244,180), 244, 180)]


def assess(n, image):
    detail = {}
    fields = surfaces(n, image, support=detail)
    curves = {name: boundaries(*pair) for name, pair in fields.items()}
    for kind, strokes in detail.items():
        # All separate support strokes expose enamel. Match the outside
        # winding of the measured contours in the private feature ledger.
        strokes = [ring[::-1].copy() if cv.contourArea(ring, oriented=True)>0 else ring
                   for ring in strokes]
        curves[kind].extend(strokes)
        # Read the same subpixel supports in the run inventory.
        for ring in strokes:
            grid = np.rint((ring-.5)*32).astype('i4')
            fill = np.zeros(image.shape, 'u1')
            cv.fillPoly(fill,[grid],1,shift=5)
            fields[kind][0][:] |= fill > 0
    marks = {}
    for name, kind, (x, y), w, h in regions(n, fields):
        box = np.clip(np.rint([x-w,y-h,x+w,y+h]),0,[488,360,488,360]).astype(int).tolist()
        marks[name] = dict(box=box, horizontal=profile(fields[kind][0], box),
                           vertical=profile(fields[kind][0], box, True))
    rings = dict(inventory(curves))
    for kind in rings:
        for item, curve in zip(rings[kind], curves[kind]):
            item['knots'] = np.rint(32*curve).astype(int).tolist()
    return dict(drawing=n, pose=acting.representative(n), marks=marks, rings=rings)


def measure(camera, output, first=FIRST, end=END):
    output.mkdir(mode=0o700, parents=False, exist_ok=True)
    for n in range(first, end):
        reading = assess(n, camera[n])
        reading['slots'] = [camera.at[n],camera.at[n+1]]
        with (output/f'{n}.json').open('x') as stream:
            json.dump(reading,stream,separators=(',', ':'))
