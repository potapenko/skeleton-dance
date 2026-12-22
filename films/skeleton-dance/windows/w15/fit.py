"""Offline construction of private drawing curves. No frame files at projection."""
import argparse
import hashlib
from pathlib import Path
import subprocess as sp

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
edition = "5e25cbfa4f4658a01275328233de6beabee8666220b6466534ec9743f6812355"


def read_original(packet):
    cmd = ["ffmpeg", "-loglevel", "error", "-nostdin", "-xerror",
           "-threads", "1", "-filter_threads", "1", "-filter_complex_threads", "1",
           "-i", packet/"original.mkv", "-an", "-pix_fmt", "gray", "-fps_mode",
           "passthrough", "-threads:v", "1", "-f", "rawvideo", "-"]
    # Read directly into a single buffer.
    data = bytearray(280*360*488)
    with sp.Popen(cmd, stdout=sp.PIPE) as child:
        n = child.stdout.readinto(data)
        if n != len(data) or child.stdout.read(1) or child.wait(timeout=8):
            raise ValueError("Incomplete source planes")
    if hashlib.sha256(data).hexdigest() != edition:
        raise ValueError("The camera planes differ from the assigned edition")
    return np.frombuffer(data, np.uint8).reshape(280, 360, 488)


# Search centres on the original camera. The head turns past the crop, twice.
# The first row of each arc leads away from a different patch of ground.
flight = [
    (489,171),(486,213),(484,250),(481,287),(478,325),(476,332),(476,325),(475,285),
    (475,245),(469,212),(463,186),(455,161),(445,154),(439,155),(432,156),(422,164),
    (414,184),(414,216),(405,247),(402,287),(397,316),(396,320),(394,315),(399,282),
    (401,247),(398,213),(395,185),(390,170),(382,153),(369,150),(365,151),(360,153),
    (350,172),(339,203),(333,242),(329,275),(326,295),(326,302),(328,296),(330,272),
    (329,240),(322,200),(321,172),(318,151),(306,137),(296,133),(287,133),(273,152),
    (266,173),(259,194),(257,225),(261,258),(263,285),(260,291),(261,285),(254,263),
    (251,233),(246,194),(244,168),(243,144),(236,128),(230,129),(225,129),(217,139),
    (206,160),(199,185),(191,220),(188,251),(186,270),(186,276),(186,270),(186,248),
    (186,221),(186,189),(184,150),(184,116),(184,81),(184,48),(184,21),(184,-7)]
hits = (3406, 3422, 3438, 3454, 3470)


# The outer jaw is sometimes only a couple of camera pixels beyond a
# socket. Pin the far side of that gap even when the teeth are in shadow.
# Stops are local limits, independent of motion in the frame.
jaw_stops = {
    3401:[(-20,-10),(-22,4),(-25,13),(-25,17),(-13,20)],
    3402:[(-23,-7),(-20,4),(-18,16),(-14,23)],
    3403:[(-17,10),(-5,18),(-5,27),(3,23)],
    3404:[(-20,12),(-6,21),(-3,26),(6,26)],
    3405:[(-5,18),(7,18)], 3406:[(-13,9),(-5,9),(0,10),(5,10),(12,10)],
    3408:[(-7,21),(5,21),(13,18),(16,1)],
    3409:[(2,21),(9,19),(13,19)],
    3410:[(17,-15),(20,-5),(21,1),(16,10)],
    3411:[(1,-20),(13,-19),(20,-16),(21,-5)],
    3412:[(-9,-18),(5,-25),(14,-23),(17,-15)],
    3413:[(-18,-7),(-11,-18),(-3,-26),(4,-22),(11,-18)],
    3414:[(-16,-17),(-9,-23)], 3415:[(-17,-17),(-10,-20)],
    3416:[(-25,-11),(-18,-9),(-7,-18)],
    3417:[(-23,2),(-26,8),(-10,18)],
    3418:[(-19,-6),(-18,5),(-25,11),(-22,15)],
    3419:[(-20,-1),(-19,7),(-26,12),(-18,17)],
    3420:[(-19,3),(-15,10),(-25,14),(-23,18)],
    3421:[(-29,6),(-12,14)], 3422:[(-30,0),(-17,-10)],
    3423:[(-25,4),(-25,9),(-12,12)],
    3424:[(-19,-1),(-18,6),(-24,15),(-12,21)],
    3425:[(-20,3),(-20,11),(-22,17)], 3426:[(-19,1)],
    3432:[(20,-3),(24,3),(20,12),(8,19)],
    3433:[(19,-7),(21,0),(13,12)],
    3434:[(13,-18),(24,-10),(22,2),(14,11)],
    3435:[(22,-6),(16,12)],3436:[(20,-5),(17,11)],
    3437:[(22,0),(20,10)],3438:[(25,0),(16,10)],
    3439:[(20,-6),(21,5),(17,13)],
    3440:[(-3,-22),(13,-24),(22,-16),(21,5)],
    3441:[(-7,-20),(7,-25),(15,-23),(21,-3)],
    3442:[(-10,-19),(6,-25),(15,-24),(19,-8)],
    3443:[(-9,-22),(4,-23),(16,-14),(22,-3)],
    3444:[(0,-24),(10,-22),(18,-8)],
    3445:[(-16,-13),(-5,-25),(11,-19)],
    3446:[(-15,-13),(-5,-22),(6,-25),(16,-16)],
    3447:[(-16,-10),(-11,-21),(1,-25),(8,-23)],
    3448:[(-20,-5),(-17,-15),(-10,-22)],
    3449:[(-23,-9),(-25,2),(-18,10)],
    3450:[(-20,-10),(-18,-14)],3451:[(-18,-9),(-11,14)],
    3452:[(-21,-2),(-18,11),(-13,18),(-7,12),(1,11)],
    3453:[(-23,11),(-16,15),(0,16),(13,17)],
    3454:[(-34,1),(-28,5),(-4,10),(14,11)],
    3455:[(-21,13),(0,16),(10,18)],
    3456:[(-19,0),(-16,10),(-21,16),(-12,20),(9,13)],
    3457:[(-17,10),(-20,17),(-9,21)],3458:[(-14,17)],
    3459:[(-11,19),(1,26),(16,16)],3460:[(-17,14),(-6,21)],
    3461:[(18,-4),(18,11)],3462:[(16,-13),(22,1),(14,14)],
    3463:[(14,-17),(23,-4),(19,8)],3464:[(12,-17),(22,-11),(20,8)],
    3465:[(9,-21),(21,-12)],3466:[(-7,-19),(4,-23),(10,-19)],
    3467:[(-16,-14),(-15,-25),(-2,-25),(8,-20)],
    3468:[(-22,-5),(-18,-18),(-11,-23),(7,-20)],
    3469:[(-20,-7),(-18,-15),(-10,-22),(0,-20)],
    3470:[(-19,-10),(-8,-13),(3,-13)],
    3471:[(-22,-6),(-14,-17),(-8,-21),(2,-21)],
    3472:[(-18,-15),(-2,-18)],3473:[(-18,-10),(-11,-13)],
    3474:[(-21,3),(-22,13),(-9,20)],
    3475:[(-15,15),(-14,21),(0,24),(13,19)],
    3477:[(12,17),(16,9)],3478:[(18,1),(17,12),(12,19),(1,23)],
    3479:[(18,0),(17,9),(13,17),(3,23)],3480:[(15,10),(12,19),(2,22)]
}


def crown(gray, k):
    """Follow the outside ink valley around a squashing, turning volume."""
    x, y = flight[k-3401]
    ang = np.arange(144) * (2*np.pi/144)
    rx, ry = (21, 21)
    if k in hits:
        rx, ry = [(30,10),(29,14),(26,14),(29,11),(27,13)][hits.index(k)]
    if min(abs(k-n) for n in hits) == 1:
        rx, ry = (22.5, 18)
    base = np.stack([rx*np.cos(ang),ry*np.sin(ang)],1)
    radial = np.linalg.norm(base, axis=1)
    direction = base/radial[:,None]
    offsets = np.arange(-10.,12.01,.5)
    rays = radial[:,None] + offsets
    def sample(step):
        p = [x-.5, y-.5] + (rays+step)[:,:,None]*direction[:,None,:]
        return cv.remap(gray, p.astype('f'), None, cv.INTER_CUBIC,
                        borderMode=cv.BORDER_CONSTANT, borderValue=125).astype(float)
    grey = sample(0.)
    interior = (sample(-2)+sample(-4))*.5
    out = sample(2.25)
    score = (interior-grey)*.70 + .33*(out-grey) + .15*(120.-grey)
    score -= .47*offsets**2
    for u, v in jaw_stops.get(k, ()):
        t = np.arctan2(v/ry,u/rx)
        radius = np.hypot(u,v)
        d = abs((ang-t+np.pi) % (2*np.pi)-np.pi)
        n = np.exp(-.5*(d/.084)**2)
        score -= 19*n[:,None]*(rays-radius)**2
    # Select one continuous boundary. A dark socket must not pull the
    # forehead line inwards, even while it touches the edge of the dome.
    step = np.subtract.outer(offsets,offsets)
    penalty = 5*step**2 + abs(step)
    history = []
    value = score[0]
    for line in np.vstack([score[1:],score,score[:1]]):
        available = value[:,None]-penalty
        history.append(available.argmax(0))
        value = line + available.max(0)
    m = value.argmax()
    chosen = []
    for row in history[::-1][:len(ang)]:
        m = row[m]
        chosen.append(m)
    a = offsets[chosen[::-1]]
    return np.array([x,y]) + direction*(radial+a)[:,None]


def soften(q, sigma):
    n = max(1,int(sigma*3))
    weights = np.exp(-.5*(np.arange(-n,n+1)/sigma)**2)
    return sum(np.roll(q, j, 0)*v for j,v in zip(range(-n,n+1),weights/weights.sum()))


def loops(field, level, origin, scale=4, size=.7, precision=.38):
    """Fit a cyclic spline to each closed return, including nested holes."""
    # A narrow gap may be less than one reference pixel. Find both crossings
    # before reducing the number of tangent controls on a smooth arc.
    contours = cv.findContours(np.uint8(field > level), cv.RETR_LIST, cv.CHAIN_APPROX_NONE)[0]
    result = []
    for c in contours:
        if abs(cv.contourArea(c)) < size*scale**2 or len(c) < 6:
            continue
        q = soften(c[:,0,:].astype(float), .33*scale)
        q = cv.approxPolyDP(q.astype('f'), precision*scale, True)[:,0,:]
        if len(q) >= 3:
            result.append((q+.5)/scale+origin)
    return result


def stage(a, shot):
    """Identify landscape edges and brush marks only on empty exposures."""
    if shot == 17:
        ids = (3397,3398,3399,3400,3481,3482,3483,3484,3519,3521,3523,3524)
    else:
        ids = (3525,3526,3527,3528,3529,3544,3545,3560,3561,3576,3577,3592,
               3593,3645,3646,3648,3651)
    field = np.median(a[np.array(ids)-3385], axis=0).astype('f')
    # Smooth photographic grain before measuring the boundaries of the
    # separate washes. No scanned intensity or image grid goes to the player.
    narrow = cv.GaussianBlur(field,(0,0),.57)
    wide = cv.GaussianBlur(field,(0,0),4.6)
    delta = narrow-wide
    y,x = np.mgrid[:360,:488]
    if shot == 17:
        sky = y < np.interp(x,[0,37,115,215,294,397,488],[136,121,114,122,117,92,82])
        grove = ((x<82)|(x>203)) & sky
        grass = ~sky
        cap = (x>28)&(x<120)&(y>168)&(y<300)
        grass &= ~cap
    else:
        sky = y < np.interp(x,[0,40,102,170,300,420,488],[173,167,190,217,225,190,164])
        grove = ((x<69)|((x>387)&(y>130))) & sky
        grass = ~sky
        cap = (x>170)&(x<299)&(y>189)&(y<336)
        grass &= ~cap
    def find(z, cutoff, region, area=3, precision=.52):
        v = cv.resize(np.where(region,z,cutoff-12).astype('f'),None,fx=3,fy=3,
                      interpolation=cv.INTER_CUBIC)
        return loops(v,cutoff,(0,0),3,area,precision)
    # Back to front. Three masses of foliage, a twig layer, then the
    # shapes of the grass banks, their internal accents and the flowers.
    yield find(-narrow,-(58 if shot==17 else 67),grove,6)
    yield find(-narrow,-(45 if shot==17 else 48),grove,5)
    yield find(-narrow,-(26 if shot==17 else 28),grove,4)
    yield find(-delta,10,grove,2,.35)
    yield find(wide,142,grass,18,1.3)
    yield find(-wide,-89,grass,12,1.2)
    yield find(-narrow,-62,grass,4,.54)
    yield find(-narrow,-36,grass,3,.4)
    yield find(delta,11,grass,2,.45)
    yield find(delta,22,grass,2,.43)
    yield find(-delta,13,grass,2,.42)
    yield find(-delta,28,grass,2,.33)
    yield find(narrow,174,grass,3,.36)
    # Do not use the rectangular exclusion around an occluding slab to
    # shape the grass standing in front of its base.
    if shot == 18:
        foot = (x>137)&(x<326)&(y>315)
        slope = (y>185)&~cap
    else:
        foot = (x>9)&(x<179)&(y>np.interp(x,[12,52,86,128,168],[247,281,245,231,305]))
        slope = grass & (x<264) & (y>137)
    yield find(-delta,11.6,foot,1.35,.32)
    yield find(-delta,24.8,foot,1.7,.31)
    yield find(delta,18.6,foot,1.6,.31)
    yield find(-narrow,-46.,foot,2,.33)
    yield find(-narrow,-27.,foot,2,.32)
    yield find(-delta,7.4,slope,1.02,.32)
    yield find(delta,8.6,slope,1.23,.3)
    if shot==18:
        stone = (x>179)&(x<292)&(y>220)&(y<321)
        yield find(-delta,5.2,stone,2,.39)
        yield find(-delta,10.,stone,1.5,.35)
        yield find(delta,6.,stone,2,.36)
    else:
        yield find(-delta,16,cap,2,.38)
        yield find(-delta,29,cap,2,.38)
        yield find(delta,14,cap,2,.4)


def build(a, destination):
    """Write editable spline knots on a 1/32 camera-pixel grid."""
    data = ['w15-v1']
    def emit(q):
        numbers = np.rint(q*32.).astype(int).ravel()
        data.append(str(len(q))+' '+' '.join(map(str,numbers)))
    for k,(x,y) in enumerate(flight,3401):
        boundary = soften(crown(a[k-3385],k),1.75)
        data.append(f'{x} {y}')
        emit(boundary[::3]-(x,y))
    for shot in (17,18):
        for paths in stage(a,shot):
            data.append(str(len(paths)))
            for path in paths:
                emit(path)
    payload = ('\n'.join(data)+'\n').encode('ascii')
    print('sha256',hashlib.sha256(payload).hexdigest())
    check = 14695981039346656037
    for byte in payload:
        check = ((check ^ byte) * 1099511628211) % (1<<64)
    print('fnv64',hex(check),len(payload),'bytes')
    if destination.exists():
        if destination.read_bytes()!=payload:
            raise ValueError('Keep the prior curves and choose a new file')
    else:
        with destination.open('xb') as out:
            out.write(payload)


if __name__ == '__main__':
    cmd = argparse.ArgumentParser(description=__doc__)
    cmd.add_argument('packet',type=Path)
    cmd.add_argument('destination',type=Path)
    args = cmd.parse_args()
    if args.destination.resolve().is_relative_to(Path(__file__).resolve().parents[4]):
        cmd.error("Keep measured curves outside the film repository")
    build(read_original(args.packet),args.destination)
