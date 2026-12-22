"""Find motion controls on the original bodies. Coordinates are on the camera.

Controls carry an attachment and a falloff in the drawing plane. The
projector evaluates their actions at its absolute time. There is no history
to warm up on a mid-stroke restart.
"""
import numpy as np

import acting
from strikes import guides


def moment(points, guess, radius):
    """Find the centre of the paper in a search disc, not the bounding box."""
    x, y = guess
    window = (points[:, 0]-x)**2 + (points[:, 1]-y)**2 < radius**2
    return points[window].mean(0) if window.any() else np.array(guess, 'f')


def feet(bone):
    # Splayed knees move independently above two nearly fixed toe rows.
    # The left foot steps further left as the player tosses both sticks.
    result = []
    for side in (1, -1):
        x = bone[298:308].any(0).nonzero()[0]
        x = x[x < 142] if side == 1 else x[x > 145]
        root = (x.min()+53 if side == 1 else min(223, x.max())-54) if len(x) else (120 if side == 1 else 170)
        y, x = np.nonzero(bone[216:281, :230])
        y += 216
        valid = (x > 32) & (x < 143) if side == 1 else (x > 150) & (x < 236)
        if valid.any():
            x, y = x[valid], y[valid]
            u = x.min() if side == 1 else x.max()
            knee = (u+side*7, np.median(y[abs(x-u) < 4]))
        else:
            knee = (root,252)
        result.extend([(root,302,26), (*knee,22)])
    return result


def player(n, bone):
    near, far, head = acting.player(n)
    y, x = np.nonzero(bone)
    points = np.column_stack((x+.5, y+.5)).astype('f')
    # The shoulder and pelvis can move under a held cranium.
    crown = moment(points, head + (0,-9), 31)
    left, knee, right, other = feet(bone)
    pelvis = moment(points, ((left[0]+right[0])*.5, 197), 38)
    chest = .52*pelvis + .48*crown
    result = [left, knee, right, other, (*pelvis,24), (*chest,26), (*crown,26)]
    # Independent elbow channels prevent crossing grips from swapping.
    # Infer wrist direction only inside a measured arc. The free sticks
    # have their own motion after leaving the hands.
    for i, mark in enumerate((near, far)):
        shoulder = crown + ((-42,12) if i == 0 else (28,23))
        if n >= 7051:
            elbow = (shoulder+mark)*.5
            end = mark+(mark-elbow)*.38
        else:
            end = guides(n)[i,1]
            elbow = (shoulder+mark)*.5
            elbow[1] -= 11 if i == 1 else 4
        elbow = moment(points, elbow, 24)
        wrist = moment(points, mark, 15)
        tip = moment(points, end, 10)
        result += [(*shoulder,21), (*elbow,18), (*wrist,18), (*tip,11)]
    return result


def bird(n, fields):
    def centre(key, fallback):
        y,x = np.nonzero(fields[key])
        return np.array([np.mean(x)+.5, np.mean(y)+.5]) if len(x) else fallback
    plume = centre('comb', (0,0))
    if n in (7117,7118):
        # The first comb is cut off by the lower camera edge. Its centre
        # of area moves more slowly than the crest. Track the tip instead.
        plume[1] = np.nonzero(fields['comb'])[0].min() + 35.
    eye = centre('face', plume+(22,45))
    y, x = np.nonzero(fields['body'])
    if not len(x):
        return [(*plume,33), (*eye,21)] + [(*plume,0)]*8
    points = np.column_stack((x+.5, y+.5))
    middle = np.median(points,axis=0)
    if n >= 7156:
        middle = moment(points, (222,198), 54)
    chin = moment(points, eye+(-23,28),22)
    root = moment(points, .4*eye+.6*middle, 27)
    tail = moment(points, (np.quantile(x, .02), np.median(y[x<=np.quantile(x,.08)])),21)
    elbow = moment(points,(np.median(x),np.quantile(y,.15)),32)
    legs = []
    for guess in ((183,286),(225,286)):
        if n >= 7145:
            legs.append((*moment(points, guess, 21), 17))
        else:
            legs.append((*middle,0))
    toes = centre('feet', middle)
    if n >= 7145:
        toes = (217.,347.)
    return [(*plume,33), (*eye,21), (*chin,16), (*root,25), (*middle,42),
            (*tail,23), (*elbow,22 if n < 7149 else 0), *legs, (*toes,31)]
