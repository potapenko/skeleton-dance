"""Compile the w27 private survey into local motion controls and closed paths."""
import argparse
from dataclasses import dataclass, field
from pathlib import Path

import cv2 as cv
import numpy as np

from measurements import (FIRST, STOP, check_survey, digest, exposure, foot_controls, guides,
                          islands, load, locate, locate_crown, paths, posture,
                          register, stations)
from animation import identify, write_score


@dataclass
class Key:
    n: int
    guides: np.ndarray
    head: np.ndarray
    hip: np.ndarray
    knees: np.ndarray
    foot: np.ndarray
    partner: np.ndarray
    braces: np.ndarray
    far_light: float
    curves: list = field(default_factory=list)


def supporting(f, selected, n):
    """Select interiors by the survey of the eight drawings of the second cel."""
    gain = exposure(f)-220
    panel = f[158:338, 209:488]
    y, x = np.mgrid[158:338, 209:488]
    level = 105 + np.clip((330-x)/60., 0, 1)*12 + gain*.75
    level -= ((y > 301) & (x >= 392) & (x <= 452))*23
    level += (y<251)*(x<421)*({6697:18,6811:9,6812:5,6834:5}.get(n,-3))
    level += ((x>413)&(y<300))*5
    level += (x>=331)*(y>296)*(x<389)*7
    level += ((y>295)&(x<=318))*(-4)
    level += {6812:12, 6860:4, 6835:4, 6859:-3, 6697:-1}.get(n, 0)
    surface = cv.resize(panel-level, None, fx=4, fy=4, interpolation=cv.INTER_CUBIC)
    count, labels, _, _ = cv.connectedComponentsWithStats(np.uint8(surface>0), connectivity=4)
    include = np.zeros(count, np.uint8)
    include[selected] = 1
    groups = paths(include[labels], np.array([209,158]), 4)
    return [g for g in groups if not (g[0][:,0].mean()<240 and
            ((g[0][:,1].mean()>311 and n==6812) or (g[0][:,1].mean()<222 and n==6697)))]


def anchored(planes, j, n):
    """Measure weave in the cel frame. Do not exchange the two actors."""
    a = register(planes[n], planes[j], (233, 256, 278, 319))[0]
    b = register(planes[n], planes[j], (429, 174, 478, 251) if n<6811 else
                 (430, 206, 480, 271) if n<6834 else (432, 232, 480, 288) if n<6858 else
                 (426, 261, 477, 326))[0]

    # Three head taps move the chin independently of the ribs. The
    # second drop exceeds ordinary gate weave by over ten camera pixels.
    # Measure it against the recovered head with room for the full recoil.
    if n in (6739, 6787, 6835):
        if n == 6835:
            wide = cv.copyMakeBorder(planes[n], 0, 0, 0, 14, cv.BORDER_REPLICATE)
            b = register(wide, planes[j], (432, 231, 480, 280), radius=14)[0]
        chest = register(planes[n], planes[j], (337, 221, 405, 259))[0]

        def place_hit(points):
            x = points[:, 0]
            torso = np.clip((x - 258) / 82, 0, 1)
            # The neck meets the head behind the cheek. Keep the hand
            # planted even while the shoulder behind the skull is moving.
            neck = np.clip((x - 398) / 32, 0, 1)
            neck *= np.clip((299 - points[:, 1]) / 30, 0, 1)
            if np.median(x)>429 and np.max(points[:,1])<307:
                neck[:] = 1.
            return points + a + np.outer(torso, chest-a) + np.outer(neck, b-chest)
        return place_hit

    def place(points):
        return points + a + np.outer(np.clip((points[:,0]-258)/172, 0, 1), b-a)
    return place


def flatten(groups, pose, place=None):
    for group in groups:
        if place is not None:
            layer = 1 if np.median(group[0][:, 0]) > 431 else 0
        else:
            layer = identify(group[0], pose)
        for i, loop in enumerate(group):
            pose.curves.append((layer, i>0, place(loop) if place else loop))


def feet(planes):
    # The extreme toe ends are held even on the low, knees-out poses.
    # Their ink gets lost against the second player's rear heel. Resolve
    # them on the cleanest exposure of this same stationary contact.
    f = planes[6745]
    crop = f[285:315,71:229].astype('float32')
    field = cv.resize(crop,None,fx=5,fy=5,interpolation=cv.INTER_CUBIC)
    _, labels, _, _ = cv.connectedComponentsWithStats(
        np.uint8(field>exposure(f)*.66), connectivity=4)
    # Three toes and one band on either side. No part of the heel
    # is borrowed. It rotates with the actual ankle on each drawing.
    select = [10,11,13,17,15,16,18,20]
    return paths(np.uint8(np.isin(labels,select)),np.array([71,285]),5)


def player(f, key, top):
    # Suppress non-actor islands, then remove film flecks left over from
    # highlights in the clean background and the dark side of the slab.
    details = locate(f, key.guides, top, key.n==6739,key.head)
    m, offset, scale = islands(*details, scale=4)
    selected = []
    for g in paths(m, offset, scale):
        p = g[0]
        x,y = p.mean(0)
        width,height = np.ptp(p, axis=0)
        area = abs(cv.contourArea(p.astype('float32')))
        if y>310 or (y>290 and (x<116 or x>195)):
            continue
        if x < 94 and y < 185 and np.median(np.linalg.norm(p-key.guides[2],axis=1))>27:
            continue
        # Bright grass above the ankle on 6882 is separated from the
        # flexing tibia. It does not recur on the matching support.
        if key.n == 6882 and 170<x<180 and 290<y<296 and width<9 and height<7:
            continue
        if x>227 and y>275:
            continue
        if x>218 and y>191 and min(np.linalg.norm(p.mean(0)-a)
                                  for a in key.guides[[3,4,6,7]])>26 and width<22:
            continue
        if width<15 and height<13 and 227<x<330 and y>195 and min(np.linalg.norm(p.mean(0)-key.guides[3]),np.linalg.norm(p.mean(0)-key.guides[6]))>22:
            continue
        near = np.linalg.norm(p.mean(0)-key.guides[3])
        far = np.linalg.norm(p.mean(0)-key.guides[6])
        if area<5 and min(near,far)>21:
            continue
        # Separate the marker by its stationary footprint. On a crossing
        # the arm itself extends well beyond the left and right bevels.
        if p[:,0].min()>265 and p[:,0].max()<358 and p[:,1].min()>39 and p[:,1].max()<134:
            if 41<y<69 and p[:,1].max()<72 and p[:,0].max()<345 and height<25:
                continue
            if 320<x<353 and np.median(p[:,1])>72 and min(near,far)>20 and height>width*1.7 and height>27:
                continue
        if key.n == 6739 and x>230 and width<80 and far>18 and x<394:
            continue
        if key.n==6739 and x>213 and x<244 and y>115 and y<138 and width<25:
            continue
        selected.append(g)
    return selected


def darks(f, box, level, radius, min_area):
    x,y,r,b = box
    patch = cv.resize(f[y:b, x:r], None, fx=3, fy=3, interpolation=cv.INTER_CUBIC)
    shape = cv.getStructuringElement(cv.MORPH_ELLIPSE,(radius, radius))
    marks = cv.morphologyEx(np.uint8(patch<level), cv.MORPH_OPEN, shape)
    if not np.any(marks):
        return []
    return [g[0] for g in paths(marks,np.array([x,y]),3)
            if abs(cv.contourArea(g[0].astype('float32'))) >= min_area]


def linings(groups, f, corner, extent, pose=0):
    """Measure only the dark spaces enclosed by adjacent ink edges.

    Two separately curved ink outlines can meet around an aperture not
    owned by either path. Resolve the interior from the local negative.
    The gap between the legs still sees the same lawn.
    """
    x0,y0=corner
    w,h=extent
    z=3
    mask = np.zeros((z*h,z*w),np.uint8)
    for group in groups:
        for index,curve in enumerate(group):
            q = np.rint((curve-corner)*z).astype(np.int32)
            cv.fillPoly(mask,[q],0 if index else 1)
    ink=cv.dilate(mask, cv.getStructuringElement(cv.MORPH_ELLIPSE, (7,7)))
    outlines, tree=cv.findContours(ink,cv.RETR_CCOMP,cv.CHAIN_APPROX_SIMPLE)
    for k,path in enumerate(outlines):
        if tree[0,k,3]==-1:continue
        x,y,b,d = cv.boundingRect(path)
        if b*d>z*z*1750:continue
        # The vertical space between the two shin bones shows ground,
        # even if it happens to be almost as dark as the internal ink.
        if pose:
            mx,my=x0+(x+.5*b)/z,y0+(y+.5*d)/z
            if 235<mx<277 and 243<my<303: continue
            if pose==6697 and 351<mx<392 and 258<my<302: continue
            if pose==6812 and 345<mx<386 and 262<my<300: continue
        elif x0+(x+.5*b)/z<135:
            continue
        if b*d>z*z*24:
            test=np.zeros((d,b),np.uint8)
            cv.fillPoly(test,[(path-[x,y]).astype(np.int32)],255)
            src=f[y0:y0+h,x0:x0+w]
            roi=src[y//z:(y+d+z-1)//z,x//z:(x+b+z-1)//z]
            detail=cv.resize(test,(roi.shape[1],roi.shape[0]),interpolation=cv.INTER_AREA)
            if cv.mean(roi,mask=np.uint8(detail>90))[0]>(92 if pose else 56):
                continue
        # Slight overlap under the contours removes antialiased cracks.
        pad=np.zeros((d+16,b+16),np.uint8)
        cv.fillPoly(pad,[(path-[x-8,y-8]).astype('int32')],1)
        pad=cv.dilate(pad,cv.getStructuringElement(cv.MORPH_ELLIPSE,(11,11)))
        for shape in paths(pad,np.array([x0+(x-8)/z,y0+(y-8)/z]),z):
            yield shape[0]


def private_cels(planes, study):
    selected = {int(r.split()[0]):list(map(int, r.split()[1:]))
                for r in (study/'regions.txt').read_text().splitlines()
                if r and not r.startswith('#')}
    cels = {}
    for n,j,_,top,cage,skull in stations(study/'stations.txt'):
        f = planes[j]
        light = supporting(f,selected[n],n)
        ink = darks(f,(317,196,488,320),53,11,8)
        ink.extend(linings(light,f,np.array([209,158]),(279,180),n))
        cels[n] = (j,top,cage,skull,light,ink)
    return cels


def stabilise(f, reference, current, fixed):
    # The pumping knees do not change the closed row of teeth. The
    # camera weave varies slightly at opposite sides of the same cel.
    # Use the repeated drawing at its measured registration.
    d0 = register(f,reference,(151,61,225,140))[0]
    d1 = register(f,reference,(297,19,408,116))[0]
    def place(loop):
        w = np.clip((loop[:,0]-194)/153,0,1)
        return loop + d0 + np.outer(w,d1-d0)
    def quiet(layer,loop):
        return layer in (3,4,5,6,9) and loop[:,1].max()<166
    def separate(key):
        a,b=[],[]
        bucket=b
        for tag,hole,loop in key.curves:
            if not hole:bucket=a if quiet(tag,loop) else b
            bucket.append((tag,hole,loop))
        return a,b
    still,_ = separate(fixed)
    active,kept = separate(current)
    if not still or not active:
        return
    def coverage(curves):
        return sum((-1 if hole else 1)*abs(cv.contourArea(loop.astype('float32')))
                   for _,hole,loop in curves)
    # A wrist can share a stroke with the changing hip, making those
    # paths indivisible. Keep the local exposure whenever that happens.
    if abs(coverage(still)-coverage(active))>95:
        return
    current.curves = kept
    current.curves.extend((tag,hole,place(loop))for tag,hole,loop in still)


def under_ink(f,key):
    # Read dark markings through the negative space. On a profile turn the
    # socket and the bridge can meet, with no reflected fleck at the seam.
    for layer,hole,p in tuple(key.curves):
        if layer not in (2,3,4,5,6) or not hole:
            continue
        x,y,w,h = cv.boundingRect(p.astype('float32'))
        if w*h>1300:
            continue
        samples = np.zeros((h,w),np.uint8)
        cv.fillPoly(samples,[np.int32(p-[x,y])],1)
        if w*h<24 or cv.mean(f[y:y+h,x:x+w],mask=samples)[0]<70:
            key.curves.append((9,False,p))
    # The far arm is attached behind the skull. At full extension the
    # first visible end and the face are separated only by their ink.
    if not key.guides[7,0]:
        return
    hx,hy=key.head
    candidates=[]
    for layer,hole,p in key.curves:
        if layer not in (3,4,5,6) or hole:continue
        if p[:,0].max()<hx+48 or p[:,0].min()>hx+41:continue
        if p[:,0].min()<hx+11:continue
        edge=p[np.argmin(p[:,0])]
        if hy+7<edge[1]<hy+50:
            candidates.append(edge)
    if candidates:
        x,y=min(candidates,key=lambda a:a[0])
        nearest=np.where(f[round(y),:int(x-2)]>exposure(f)*.77)[0]
        if len(nearest) and 1<x-nearest[-1]<9.5:
            q=nearest[-1]+.5
            key.curves.append((9,False,np.array([[q,y-1.5],[x+.7,y-1.6],[x+1,y+2.5],[q,y+1.8]])))


def retouch(study):
    """Measured edges of narrow forms softened by the film transfer."""
    parts = {}
    for row in (study/'ridges.txt').read_text().splitlines():
        if not row or row.startswith('#'):
            continue
        n, layer, *xy = row.split()
        parts.setdefault(int(n), []).append((int(layer),np.array(list(map(float,xy))).reshape(-1,2)))
    return parts


def make_poses(planes, study):
    braces = {int(line.split()[0]):np.array(list(map(int,line.split()[1:]))).reshape(-1,2)
              for line in (study/'braces.txt').read_text().splitlines()
              if line and not line.startswith('#')}
    accents = {int(line.split()[0]):np.array(list(map(float,line.split()[1:]))).reshape(-1,4)
               for line in (study/'accents.txt').read_text().splitlines()
               if line and not line.startswith('#')}
    gestures = guides(study/'gestures.txt')
    repairs = retouch(study)
    cels = private_cels(planes,study)
    toes = feet(planes)
    poses = []
    for n in range(FIRST,STOP+1):
        f = planes[n]
        j, top, cage, skull, light, ink = cels[max(k for k in cels if k<=n)]
        place = anchored(planes,j,n)
        a = gestures[n]
        knee = foot_controls(f)
        head = locate_crown(f)
        foot = register(f,planes[6745],(80,296,221,312))[0]
        # Follow the thigh rise independently of the player's held head.
        hi = np.where(f[171:235,121:198] > exposure(f)*.84)[0]
        hip = np.array([156., 171+hi.max()-17])
        key = Key(n,a,head,hip,knee,foot,place(np.array([skull]))[0],place(braces[max(k for k in cels if k<=n)]),.53 if n==6739 else 1.)
        flatten(light, key, place)
        for loop in ink:
            key.curves.append((8, False, place(loop)))
        # A dark field reads through the cage, not the lawn. The first
        # and last contour of the chest still come from the negative.
        key.curves.append((8,False,place(cage)))
        # The very first image is double printed. Use its immediate
        # repeat only to distinguish the two edges of the thighs.
        study_f=f
        if n == FIRST:
            leg_offset,_ = register(f,planes[n+1],(73,231,228,306))
            shifted=cv.warpAffine(planes[n+1],np.float32([[1,0,leg_offset[0]],
                                                         [0,1,leg_offset[1]]]),
                                  (488,360),flags=cv.INTER_CUBIC)
            study_f=f.copy()
            study_f[219:,65:230]=shifted[219:,65:230]
        groups = player(study_f,key,top)
        flatten(groups,key)
        for loop in linings(groups,f,np.array([55,28]),(222,183)):
            key.curves.append((9,False,loop))
        for group in toes:
            for i, loop in enumerate(group):
                key.curves.append((2,i>0,loop+foot))
        for loop in darks(f,(103,76,279,189),62,10,10):
            x,y = loop.mean(0)
            if (140<x<209 and 107<y<175 and loop[:,0].min()>134 and loop[:,1].min()>98 and np.ptp(loop[:,1])<36
                    and (np.ptp(loop[:,0])>11 or (y>129 and x>145)) or
                    head[0]-13 < x < head[0]+25 and head[1]+9 < y < head[1]+51):
                key.curves.append((9, False, loop))
        # At a few joints the ink is wider than its two exposed rims.
        # Recover small cavities and pivots without filling the scenery
        # visible around the limbs.
        under_ink(f,key)
        # At the crown tap the lower lip becomes smooth. The darkest
        # surviving strokes on it are part of the lip, not new teeth.
        if n in (6739,6740,6741,6787):
            key.curves = [(tag,hole,p) for tag,hole,p in key.curves
                          if not (tag==9 and 213 < p[:,0].mean() < 246
                                  and 118 < p[:,1].mean() < 141)]
            # A fine opening separates the two rows. The upper teeth
            # and the lower lip have independent banks of black ink.
            for contour in darks(f,(210,113,246,140),103,3,1.):
                x,y=contour.mean(0)
                if 214<x<244 and 115<y<138:
                    key.curves.append((9,False,contour))
        # Ink accents change as discrete drawings. Preserve their order
        # in front of the set and behind the hand when they intersect.
        for x,y,dx,dy in accents.get(n,[]):
            v=np.array([dx,dy])
            w=np.array([dy,-dx])*.83/np.linalg.norm(v)
            c=np.array([x,y])
            key.curves.append((7,False,np.array([c,c+.2*v+w,c+.8*v+w,
                                                 c+v,c+.8*v-w,c+.2*v-w])))
        for tag, edge in repairs.get(max(k for k in cels if k<=n),[]):
            if tag in (0,8):
                key.curves.append((tag,False,place(edge)))
        for tag,edge in repairs.get(n,[]):
            if tag not in (0,8):
                key.curves.append((tag,False,edge))
        poses.append(key)
    for key in poses:
        j = posture(key.n)
        if j!=key.n:
            stabilise(planes[key.n],planes[j],key,poses[j-FIRST])
    return poses


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('packet',type=Path)
    parser.add_argument('study',type=Path)
    parser.add_argument('output',type=Path)
    args=parser.parse_args()
    if args.output.exists():
        raise ValueError('Use a new output for a fresh reading')
    check_survey(args.study)
    planes,_ = load(args.packet)
    poses=make_poses(planes,args.study)
    write_score(args.output,poses)
    print('Private curves SHA256',digest(args.output))


if __name__=='__main__':
    main()
