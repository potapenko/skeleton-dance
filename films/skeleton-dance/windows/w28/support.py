"""Resolve thin digits whose interiors are darker than the surrounding grass."""
import numpy as np


def crests(image):
    # The upper member of the stack is half in shade. Read the narrow
    # returns on each side of the middle finger. Do not borrow the jaw.
    light = image[:,419:434].astype('f').mean(1)
    anchor = 321 + int(np.argmax(light[321:327]))
    candidates = []
    for low in range(max(anchor-1,321), min(anchor+2,328)):
        for mid in range(low-5,low-2):
            for high in range(mid-5,mid-2):
                peaks = high,mid,low
                relief = sum(light[i]-.45*(light[i-2]+light[i+2]) for i in peaks)
                candidates.append((relief+light[low]*.47-8*abs(anchor-low),peaks))
    fingers = max(candidates)[1]
    # Two fine ink valleys divide the three exposed toes at screen left.
    # Exclude the upward stroke of the ankle on the other side of the joint.
    slab = image[:,91:102].astype('f').mean(1)
    candidates = []
    for i in range(290,297):
        for j in range(i+3,i+6):
            for k in range(j+3,j+6):
                if k>306 or k<299:
                    continue
                score = (slab[i]+slab[j]+slab[k] - slab[i-2] - slab[k+2]
                         - slab[i+1:j].min() - slab[j+1:k].min())
                candidates.append((score,(i,j,k)))
    return fingers, max(candidates)[1]


def stroke(start, stop, centre, above, below, drop):
    # The outer tips bend towards the floor. Two different bearings at
    # the ends preserve the short turn under the wrist and the longer
    # taper out towards the free tip. Points are on the 488 x 360 plane.
    a,b = start,stop
    y = centre+.5
    m = .51*a+.49*b
    return np.array([(a,y+.06), (a+.48,y-.81*above), (a+2.4,y-above),
                     (m,y-.95*above), (b-3.6,y+drop-.85*above),
                     (b-.72,y+drop-.55*above), (b,y+drop+.08),
                     (b-.84,y+drop+.68*below), (b-3.1,y+drop+.90*below),
                     (m,y+below), (a+1.62,y+.80*below),
                     (a+.35,y+.55*below)],dtype='f')


def resolve(n, image, paper, response):
    """Replace just the ambiguous strokes with measured subpixel curves.

    Keep the ordering across all 96 drawings. At the first buckle both
    groups change shape, so stop before that exposure.
    """
    if 7021 <= n < 7117:
        from folding import supports
        return supports(n, image, paper, response)
    if not 6925 <= n < 7021:
        return {}
    fingers, toes = crests(image)
    patches = {}
    for name,levels,spans in [
        ('partner', fingers, [(414.2,445.,1.09,.95,.73),
                              (414.1,448.5,1.22,1.23,1.16),
                              (414.5,437.3,1.17,1.45,.69)]),
        ('player', toes, [(84.,103.2,1.17,1.21,.32),
                          (79.2,102.4,1.36,1.38,.23),
                          (80.,103.8,1.76,2.15,.43)])]:
        rings = []
        for j, (y,(left,right,upper,lower,drop)) in enumerate(zip(levels,spans)):
            a = image[y-1:y+2,round(left)+3:round(right)-3].astype('f').mean(1)
            # The light peak is often between samples. Use its two
            # shoulders to recover a subpixel offset at the fixed support.
            shift = np.clip((a[2]-a[0])/max(36.,2*a[1]-a[0]-a[2])*.4,-.19,.19)
            if j:
                upper = min(upper, (y-levels[j-1]-1.42)*.5)
            if j<2:
                lower = min(lower, (levels[j+1]-y-1.42)*.5)
            rings.append(stroke(left,right,y+shift,upper,lower,drop))
        patches[name] = rings
    # Keep the returning finger that crosses in front of the chin
    # separate from the cheek, and the nearer toe clear of the ankle.
    paper[fingers[0]-2:fingers[2]+3,414:436] = False
    paper[fingers[0]-1:fingers[1]+3,436:449] = False
    paper[toes[0]-2:toes[2]+4,78:103] = False
    return patches
