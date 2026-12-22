"""Fit camera measurements to closed curves for the private projection book."""
import argparse
from hashlib import sha256
import struct
from pathlib import Path

import cv2 as cv
import numpy as np

from camera import FIRST, STOP, exposures, need
from poses import Cast, pose, slide, registration
from calipers import visible

IVORY, CAVITY, ACTION = range(3)


def handles(pts):
    """Nonuniform cubic fit. Leave cusps sharp at a real reversal."""
    left = pts-np.roll(pts, 1, 0)
    right = np.roll(pts, -1, 0)-pts
    a = np.maximum(.01, np.linalg.norm(left, axis=1))[:, None]
    b = np.maximum(.01, np.linalg.norm(right, axis=1))[:, None]
    tangent = (left/a+right/b)/6
    cosine = ((left/a)*(right/b)).sum(1)
    tangent[cosine < -.26] = 0
    return np.hstack((pts-tangent*a, pts, pts+tangent*b))


def fit(field, selected, material):
    # Fit connected islands separately to keep the oversampled work
    # area bounded by the largest bone, not the entire camera.
    _, ids, boxes, _ = cv.connectedComponentsWithStats(np.uint8(selected))
    result=[]
    for i,(x,y,w,h,area) in enumerate(boxes[1:],1):
        if area<2: continue
        x0,y0,x1,y1=max(0,x-2),max(0,y-2),min(488,x+w+2),min(360,y+h+2)
        flags=ids[y0:y1,x0:x1]==i
        piece=field[y0:y1,x0:x1].astype(np.float32)
        result.extend(rings(piece,flags,x0,y0,material))
    return result


def rings(piece, flags, x0, y0, material):
    # Subpixel isolines, fitted on a local grid. A component can include
    # several holes. The direction of every inner ring survives the fit.
    piece[~flags] = np.minimum(-8., piece[~flags])
    piece[flags] = np.maximum(8., piece[flags])
    factor = 4
    fine = cv.resize(piece, None, fx=factor, fy=factor, interpolation=cv.INTER_CUBIC)
    shapes, _ = cv.findContours(np.uint8(fine > 0), cv.RETR_LIST, cv.CHAIN_APPROX_SIMPLE)
    result = []
    for shape in shapes:
        if cv.contourArea(shape) < .5*factor**2:
            continue
        coords = cv.approxPolyDP(shape, .31*factor, True)[:, 0].astype(np.float32)
        if len(coords)<3:
            continue
        pts = (coords+.5)/factor + (x0,y0)
        # The edge of the view truncates the foremost fingers. Don't
        # add a black return along the vertical edge of the camera.
        pts[pts[:,0] >= 487.84, 0] = 489.
        left = np.roll(pts, 1, 0)-pts
        right = np.roll(pts, -1, 0)-pts
        a = np.linalg.norm(left, axis=1)[:, None]
        b = np.linalg.norm(right, axis=1)[:, None]
        # Fit shallow bends without blunting a notch between digits.
        normal = (left*b + right*a)/(a+b)
        amount = np.clip(.28/np.maximum(.005, np.linalg.norm(normal, axis=1)), 0, .41)
        amount[(left*right).sum(1) > 0] = .025
        pts += amount[:, None]*normal
        result.append((material, handles(pts)))
    return result


class Book:
    def __init__(self):
        self.raw = bytearray(struct.pack('<HHH', 0x5752, 22, 1))

    def points(self, *groups):
        for points in groups:
            scaled = np.rint(np.asarray(points)*64)
            need(abs(scaled).max()<32768, 'Out of range knot')
            self.raw.extend(scaled.astype('<i2').tobytes())

    def paths(self, lines):
        self.raw.extend(struct.pack('<H',len(lines)))
        for material, knots in lines:
            self.raw.extend(struct.pack('<HH',material,len(knots)))
            self.points(knots)

    def save(self, path):
        digest = 14695981039346656037
        for b in self.raw:
            digest = ((digest^b)*1099511628211) & 0xffffffffffffffff
        print(f'{len(self.raw)} bytes, FNV-1a {digest:#018x}, sha256 {sha256(self.raw).hexdigest()}')
        with path.open('xb') as out:
            out.write(self.raw)


def stance(m, d):
    """Separate pelvic travel and leg flexion from motion of the upper body."""
    def middle(l, t, r, b):
        y, x = np.where(m[t:b, l:r])
        need(len(x)>0, f'Unresolved support on {d} in {(l,t,r,b)}')
        return np.array((x.mean()+l+.5, y.mean()+t+.5))
    def bend(left):
        v, u = np.where(m[236:281, 82:226])
        u += 82
        edge = u.min() if left else u.max()
        near = abs(u-edge)<=7
        return u[near].mean()+.5, v[near].mean()+236.5
    a,b = bend(True),bend(False)
    # The broadest inscribed disk can jump from the hip to a low
    # hand or rib. Use actual flexion to keep the search on the hip.
    if d<5425:
        expected=213 if d<5399 or 5407<=d<5421 else 205
    elif d<5473:
        expected=180+1.26*(121-a[0])
    else:
        expected=194+1.17*(115-a[0])
    y0,y1=round(expected)-10,round(expected)+10
    beam=cv.distanceTransform(np.uint8(m),cv.DIST_L2,5)
    strip=beam[y0:y1,135:185]
    y,x=np.where(strip>.8*strip.max())
    hip=np.array((x.mean()+135.5,y.mean()+y0+.5))
    return np.asarray((hip, a, b, middle(120,294,154,312),
                       middle(161,294,195,312)))


def interiors(a, flags, head, chest, player, d):
    """Dark comic interiors and real intervening set have different owners."""
    boxes = np.zeros_like(a)
    def patch(center, dx, dy):
        cv.ellipse(boxes, tuple(np.rint(center).astype(int)), (dx, dy), 0, 0, 360, 1, -1)
    if player:
        patch(head+(0, 18), 31, 34)
        patch(chest, 40, 38)
    else:
        patch(head+(7, 21), 28, 29)
        patch(chest, 53, 31)
    # Large dark gaps cannot be inferred by connecting convex hulls.
    # Follow the local black shape where the original ink is surrounded
    # by visible ribs, teeth, or socket margins.
    dark = (a < 60) & (boxes>0)
    enclosed = np.zeros_like(a)
    for angle in (0., np.pi/2, np.pi/4, -np.pi/4):
        line = np.zeros((37,37),np.uint8)
        stop = (18+int(round(18*np.cos(angle))),18+int(round(18*np.sin(angle))))
        cv.line(line, (18,18), stop, 1, 1)
        two = cv.dilate(flags.astype(np.uint8), line) & cv.dilate(flags.astype(np.uint8), line[::-1,::-1])
        enclosed += two
    black = dark & (enclosed>0)
    if player:
        # Empty air between the raised collar bones and the jaw is
        # separate from the dark inside of the rib cage.
        yy,xx=np.ogrid[:360,:488]
        if 5421<=d<5471:
            black &= ~((abs(xx-head[0])>20) & (yy<head[1]+42) & (yy>head[1]+6))
        inside = cv.morphologyEx(flags.astype(np.uint8),cv.MORPH_CLOSE,
                                 cv.getStructuringElement(cv.MORPH_ELLIPSE,(24,24)))
        black &= (inside>0)

    # Fill from the stroke inwards. The narrower exterior edge is
    # painted separately in Cairo, leaving limb clearances unfilled.
    ink = cv.morphologyEx(black.astype(np.uint8),cv.MORPH_CLOSE,np.ones((3,3),np.uint8))
    n, index, stats, _ = cv.connectedComponentsWithStats(ink)
    take = stats[:,4]>=10
    take[0] = False
    return fit(60.-a.astype(np.float32), take[index], CAVITY)


def read_trails(study):
    series={}
    for row in (study/'trails.txt').read_text().splitlines():
        if not row or row.startswith('#'):
            continue
        k,*numbers=row.split()
        series[int(k)]=np.asarray(numbers,dtype=float).reshape((-1,5))
    return series


def strokes(d, a, player, hints):
    """Project only individually read marks, including a split trail."""
    if d not in hints:
        return []
    out=[]
    for x,y,dx,dy,r in hints[d]:
        x0,y0=int(x)-4,int(y)-4
        patch=a[y0:y0+9,x0:x0+9].astype(np.float32)
        contrast=cv.morphologyEx(patch,cv.MORPH_CLOSE,np.ones((6,6),np.uint8))-patch
        gy,gx=np.indices(patch.shape)
        # Centre the fitted mark on the ink, constrained to the locality
        # of the reading. Never draw across the occluding hand.
        weights=np.maximum(0,contrast-20)*np.exp(-.27*((gx+x0-x)**2+(gy+y0-y)**2))
        weights[player[y0:y0+9,x0:x0+9]]=0.
        if weights.sum() < 3:
            print('ambiguous trail', d, x, y)
            continue
        p=np.array([(gx*weights).sum()/weights.sum()+x0+.5,
                    (gy*weights).sum()/weights.sum()+y0+.5])
        axis=np.array([dx,dy])*.5
        side=np.array([-dy,dx])*r/np.hypot(dx,dy)
        pts=np.stack([p-axis,p+side*.90,p+axis,p-side*.97])
        tangents=np.stack([side,axis,-side,-axis])*.55228
        out.append((ACTION,np.hstack([pts-tangents,pts,pts+tangents])))
    return out


def separate(d, a, p, q, annotations):
    """Assign a visible island once, including when the fingers cross the thigh."""
    pu, first = visible(a,d,p,True)
    pv, second = visible(a,d,q,False)
    # Ink between two adjacent fingers can be crossed diagonally at the
    # original resolution. Keep four-neighbour contours for this decision.
    count, labels, rectangles, center = cv.connectedComponentsWithStats(
        np.uint8(first | second),connectivity=4)
    n1 = np.bincount(labels[first], minlength=count)
    n2 = np.bincount(labels[second], minlength=count)
    near = n1 > n2
    near[0] = False
    for i in range(1,count):
        x,y,w,h,area=rectangles[i]
        if (d,x,y) in annotations:
            near[i]=annotations[d,x,y]
        elif n1[i] and n2[i]:
            # A forearm that reaches a hand is still the upper actor.
            if x < 220 and y < 279:
                near[i]=True
            elif y>=270 and x>=220:
                near[i]=False
    # The triangular region between the extracted bone and the spine
    # is exposed ground, which the lower grey threshold also admitted.
    # At the high pause the grass between the legs has only a few
    # grey levels less than the bone beside it. At the closed grip it
    # is the small wedge between a finger and the near thigh.
    background=np.zeros(count,bool)
    for key, l, top in ((5401,248,193),(5413,255,193),(5419,289,199)):
        if d==key:
            background |= (rectangles[:,0]==l)&(rectangles[:,1]==top)
            need(background.any(), f'Recheck the exposed gap on {d}')
    upper = near[labels] & ~background[labels]
    lower = (~upper) & (labels!=0) & ~background[labels]
    # Use only the measured side of a contour. No extrapolation
    # underneath the fingers, even on the isolated partner test.
    shared=np.where(first & second, (pu+pv)*.5, np.where(first,pu,pv))
    if d==5419:
        # The hand is behind the hip on this single drawing. Only the
        # narrow approach to the tail is visible between the ink lines.
        cv.line(upper.view(np.uint8),(235,198),(241,199),1,3)
        cv.line(lower.view(np.uint8),(242,199),(250,196),1,2)
        shared[upper|lower]=np.maximum(8,shared[upper|lower])
    return ((shared,upper),(shared,lower))


def read_owners(study):
    owners={}
    for row in (study/'overlaps.txt').read_text().splitlines():
        if not row or row.startswith('#'): continue
        d,side,*coords=row.split()
        for item in coords:
            x,y=map(int,item.split(','))
            owners[int(d),x,y]=side=='hand'
    return owners



def finger_line(points):
    xy = points[:,:2]
    half = points[:,2:]
    normal = np.gradient(xy,axis=0)
    normal /= np.linalg.norm(normal,axis=1)[:,None]
    edge = np.stack([-normal[:,1],normal[:,0]],axis=1)*half
    tip = xy[-1]+normal[-1]*half[-1]
    root = xy[0]-normal[0]*half[0]
    pts = np.vstack([xy+edge,tip,(xy-edge)[::-1],root])
    return IVORY, handles(pts)


def shoe(art, toes, d):
    # The two low rows of toes continue under a much dimmer exposure
    # than the foot. Restore each end rather than bridging their gaps.
    left,l,a,b,c,right,r,e,f,g = toes[max(k for k in toes if k<=d)]
    lines = []
    for base, stop, high, middle, low, side in (
            (left,l,a,b,c,-1),(right,r,e,f,g,1)):
        if side<0:
            art[289:314,:int(base)] = False
        else:
            art[293:314,int(base):] = False
        for start, end, y, radius, bow in (
            (base+side,stop-side*5.4,high,.96,-.55),
            (base+side*1.65,stop,middle,1.13,-.51),
            (base+side*2.,stop-side*2.1,low,1.47,-.29)):
            pts=np.array([(start,y,radius),(start*.64+end*.36,y+bow,radius*1.06),
                          (start*.21+end*.79,y+bow-.2,radius),(end,y-.12,radius*.87)])
            lines.append(finger_line(pts))
    return lines


def upper_pose(d, a, markers, trails, measurement, toes):
    level, art = measurement
    head, chest = markers[:2]
    distal=shoe(art,toes,d)
    outline = interiors(a,art,head,chest,True,d)
    outline.extend(fit(level,art,IVORY))
    outline.extend(distal)
    outline.extend(strokes(d,a,art,trails))
    return outline, stance(art,d)



def fingers(study,d,art):
    lines=[]
    for row in (study/'touches.txt').read_text().splitlines():
        if not row or row.startswith('#'):
            continue
        owner, first, stop, *values=row.split()
        need(owner=='lower', 'Unexpected foot control')
        if not int(first)<=d<int(stop):
            continue
        points=np.asarray(values, dtype=np.float64).reshape((-1,3))
        if d<5425:
            x,y,_=points[0]
            top,bottom=(305,319) if y<319 else (319,342)
            if x<329:
                art[top:bottom,int(x):324]=False
            elif 5419<=d<=5420 and y<319:
                for j in range(305,319):
                    art[j,max(381,379+round(1.25*(j-308))):]=False
            elif 5421<=d<=5422 and y<319:
                # The near arm crosses in front of the dark rear hand.
                # Its edge runs diagonally from the base to the wrist.
                for j in range(305,319):
                    art[j,max(387,383+round(1.8*(j-308))):]=False
            else:
                cut=373 if d<5399 and x<380 else int(x)
                art[top:bottom,cut:]=False
        if points[0,0]>414:
            points[:,2]*=.88
        lines.append(finger_line(points))
    return lines


def lower_pose(d, a, markers, study, measurement):
    level, art = measurement
    head, hip, front, rear = markers[:4]
    cage = (front+rear)*.5+(0,11)
    if d==5425:
        art[307:320,276:309]=False
        art[320:336,292:325]=False
        art[305:319,430:470]=False
        art[319:340,452:]=False
    distal=fingers(study,d,art)
    if 5419<=d<=5420:
        # The two roots are separated by a dark valley. Follow the
        # narrowing arm to the last visible edge of the near wrist.
        cv.line(art.view(np.uint8),(371,305),(390,321),1,4,cv.LINE_8)
        level[art]=np.maximum(9.,level[art])
    if 5421<=d<=5422:
        # Join the visible elbow to the wrist on the two blurred
        # landing drawings. Follow the diagonal above the splayed hand.
        cv.line(art.view(np.uint8),(377,311),(399,322),1,4,cv.LINE_8)
        # Preserve the part of the distant palm which is visible
        # between the tip of the elbow and the long fingers.
        cv.line(art.view(np.uint8),(387,309),(401,311),1,5,cv.LINE_8)
        cv.line(art.view(np.uint8),(389,311),(397,313),1,4,cv.LINE_8)
        level[art]=np.maximum(9.,level[art])
    if 5423<=d<=5424:
        art[318:322,411:438]=False
        cv.line(art.view(np.uint8),(396,311),(409,312),1,3,cv.LINE_8)
    if d==5425:
        art[318:323,415:440]=False
        art[320:323,411:415]=False
    for row in (study/'occlusion.txt').read_text().splitlines():
        if not row or row.startswith('#'): continue
        key,*values=row.split()
        if d==int(key):
            _,knots=finger_line(np.asarray(values, dtype=np.float64).reshape((-1,3)))
            distal.append((ACTION,knots))
    return interiors(a,art,head,cage,False,d)+fit(level,art,IVORY)+distal


def build(packet, study, output):
    clock, images=exposures(packet)
    cast=Cast(images,study)
    hints=read_trails(study)
    book=Book()
    owners=read_owners(study)
    toes={int(row[0]):row[1:] for row in np.loadtxt(study/'extremities.txt')}
    joints={}
    for d in range(FIRST,STOP+1):
        key = pose(d)
        p = cast.player[key]
        q = cast.partner[min(key,5425)]
        body = cast.delta[d]
        ground = cast.rest.get(d,body)
        if key==d:
            plate=cast.exposure(key)
            if d<5425:
                active, support = separate(d,plate,p,q,owners)
            else:
                active=visible(plate,d,p,True)
                support=visible(cast.base,d,q,False) if d==5425 else None
            upper,joints[key]=upper_pose(key,plate,p,hints,active,toes)
            if d<=5425:
                if d in (5419,5420):
                    # The upper figure moves on ones. The hands planted
                    # below stay in the same bent pose for both drawings.
                    # Read both impressions in the lower partner's space.
                    old=images[d]
                    other=images[10839-d]
                    shift,score=registration(other,old,(334,267,468,338))
                    need(score>.90, 'The partner left the held position')
                    dual=cv.addWeighted(old,.5,slide(other,shift),.5,0)
                    local,lower_hand=visible(dual,d,q,False)
                    support[0][268:,325:]=local[268:,325:]
                    support[1][268:,325:]=lower_hand[268:,325:]
                lower=lower_pose(d,cast.base if d==5425 else plate,q,study,support)
            else:
                lower=[]
        book.raw.extend(struct.pack('<HH',clock[d],key))
        book.points(body,ground,p,joints[key],q)
        if key==d:
            book.paths(upper)
            book.paths(lower)
    book.save(output)


if __name__=='__main__':
    arg=argparse.ArgumentParser(description=__doc__)
    arg.add_argument('--packet',required=True,type=Path)
    arg.add_argument('--study',required=True,type=Path)
    arg.add_argument('--out',required=True,type=Path)
    args=arg.parse_args()
    build(args.packet,args.study,args.out)
