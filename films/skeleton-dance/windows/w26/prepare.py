"""Read the private packet. Fit each part in the camera plane and keep curves only."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
import subprocess as sp

import cv2 as cv
import numpy as np

from blocking import action, BENDS, FANS, SEARCH, THUMB

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
EDITION = '527023115b7513d6d90da08e9b5a184160b6b833a2d0d01900095422c0dde627'
NEGATIVE = '7a790be563f791e0c1d64a65f723958e2d2689acb341b0de9740959902dab1aa'
FIRST = 6517


def negative(packet):
    path = packet / 'original.mkv'
    with path.open('rb') as stream:
        if hashlib.file_digest(stream, 'sha256').hexdigest() != NEGATIVE:
            raise ValueError('Wrong split negative')
    data = sp.check_output(['ffmpeg','-nostdin','-v','error','-xerror','-threads','1',
        '-filter_threads','1','-filter_complex_threads','1','-i',path,'-an',
        '-pix_fmt','gray','-fps_mode','passthrough','-threads:v','1','-f','rawvideo','-'],
        timeout=30)
    if hashlib.sha256(data).hexdigest()!=EDITION:
        raise ValueError('Changed camera sample')
    return np.frombuffer(data,np.uint8).reshape(204,360,488)[12:192]


def length(p):
    return np.hypot(p[...,0],p[...,1])


def unit(p):
    return p / np.maximum(length(p)[...,None],1e-6)


def normal(p):
    return p[...,::-1]*[-1,1]


def remap(image,xy):
    at=np.float32(xy-.5)
    return cv.remap(image,at,None,cv.INTER_CUBIC,borderMode=cv.BORDER_REPLICATE)


def positions(points,m):
    return points@m[:,:2].T+m[:,2]


def registration(negative):
    """Measure the same ink on each return without moving different poses together.

    Fit the small exposure-to-exposure change from light ridges. A robust
    second fit rejects bright stones and rail edges. A hold is a rigid cel,
    so it gets only the photographed registration, no extra joint motion.
    """
    def ridges(frame):
        v=frame.astype('f')
        d=v-cv.GaussianBlur(v,(0,0),3.5)
        return np.uint8(np.clip((d-8)*2.7,0,255))
    result=np.tile(np.eye(2,3),(len(negative),1,1))
    for k in SEARCH:
        a=ridges(negative[k])
        region=np.zeros_like(a)
        body,*limbs=SEARCH[k]
        for path in [body]+limbs:
            pts=np.int32(path).reshape(-1,2)
            cv.polylines(region,[pts],False,255,80 if path==body else 23)
        corners=cv.goodFeaturesToTrack(a,320,.025,4,mask=region,blockSize=6)
        for n,frame in enumerate(negative):
            if action(n)!=k or n==k:continue
            b=ridges(frame)
            pts,ok,err=cv.calcOpticalFlowPyrLK(a,b,corners,None,winSize=(19,19),maxLevel=2)
            valid=(ok[:,0]!=0)&(err[:,0]<49)&(length((pts-corners)[:,0])<14)
            p,q=corners[valid,0]+.5,pts[valid,0]+.5
            xy=np.c_[p,np.ones(len(p))]
            m=result[n].copy()
            m[:,2]=np.median(q-p,axis=0)
            for scale in (3,2,1.5,1):
                residual=length(positions(p,m)-q)
                weights=1/(1+(residual/scale)**2)
                m=np.linalg.lstsq(xy*weights[:,None],q*weights[:,None],rcond=None)[0].T
            if (weights>.5).sum()<20 or abs(np.linalg.det(m[:,:2])-1)>.08:
                raise ValueError(f'Lost the return at {FIRST+n}')
            result[n]=m
    return result


def readings(negative,mats,k):
    """A second exposure can resolve a break in the first. Discard the
    photographic samples after fitting. A different drawing has no vote.
    """
    h=np.array(SEARCH[k][0][:2])
    a=[]
    for n in range(len(negative)):
        if action(n)!=k:continue
        shift=mats[n][:,:2]@np.array([.5,.5])-.5
        m=mats[n].copy()
        m[:,2]+=shift
        view=cv.warpAffine(negative[n],m,(488,360),
            flags=cv.INTER_CUBIC | cv.WARP_INVERSE_MAP, borderMode=cv.BORDER_REPLICATE)
        x,y=h
        white=np.percentile(view[y-16:y+7,x-18:x+18],75)
        black=np.percentile(view[y+10:y+48,x-25:x+25],8)
        a.append((view.astype('f')-black)/(white-black))
    return np.clip(np.median(a,axis=0),0,1.12)


def respace(points,count,loop=False):
    if loop:points=np.vstack([points,points[:1]])
    distance=np.r_[0,np.cumsum(length(np.diff(points,axis=0)))]
    wanted=np.linspace(0,distance[-1],count,endpoint=not loop)
    return np.column_stack([np.interp(wanted,distance,s) for s in points.T])


def guide(points,count):
    """Keep the apex of an arm that bends around an elbow."""
    p=np.array(points,float)
    z=np.vstack([2*p[0]-p[1],p,2*p[-1]-p[-2]])
    pieces=[]
    for a,b,c,d in zip(z,z[1:],z[2:],z[3:]):
        t=np.linspace(0,1,41)[:,None]
        pieces.append(b+(c-b)*t*t*(3-2*t)+.5*t*(1-t)*((1-t)*(c-a)-t*(d-b)))
    return respace(np.vstack(pieces),count)


def regularise(data,weight,stiffness):
    n=len(data)
    d=np.diff(np.eye(n),n=2,axis=0)
    return np.linalg.solve(np.diag(weight)+stiffness*d.T@d,weight*data)


def profile(view,seeds,radius,count=23):
    """Fit two light/ink transitions along normals to one bone.
    The ridge search prefers an uninterrupted shaft to nearby details.
    At an occlusion use tangents from the exposed portions.
    """
    centre=guide(seeds,count)
    prior=np.broadcast_to(radius,(count,))
    width=prior.copy()
    for step in [9.,4.75,2.75]:
        direction=normal(unit(np.gradient(centre,axis=0)))
        # Contrast with both ink edges, including on the pale grass.
        offs=np.arange(-17,17.001,.25)
        cross=remap(view,centre[:,None]+direction[:,None]*offs[None,:,None])
        grid=np.arange(-step,step+.01,.25)
        r=np.arange(.75,5.26,.5)
        u=(grid[:,None]+17)*4
        def take(offset):
            return cross[:,np.int32(np.rint(u+4*offset))]
        score=(take(0)*.52+.24*(take(.52*r)+take(-.52*r))
             -.48*(take(r+.85)+take(-r-.85))-.035*abs(grid[None,:,None])
             -.12*abs(r-prior[:,None,None]))
        best=np.argmax(score.reshape(count,-1),axis=1)
        e=score.max((1,2))
        shift=grid[best//len(r)]
        choose=r[best%len(r)]
        weight=np.clip((e-.06)*2.6,.015,1)
        weight[(centre[:,1]<1)|(centre[:,1]>359)]=0
        weight[:2]*=.1
        weight[-2:]*=.1
        anchors=np.zeros(count)
        anchors[[0,-1]]=40
        delta=regularise(shift*weight/(weight+.03+anchors),weight+.03+anchors,6.5)
        centre+=direction*delta[:,None]
        width=regularise((choose*weight+.24*prior)/(weight+.24),weight+.24,2.8)
    return np.column_stack([centre,width])


def shafts(view,k,marks):
    strips=[]
    for i,arm in enumerate(marks[1:3]):
        for j in range(2):
            chain=[arm[j],*BENDS.get(k,{}).get(2*i+j,()),arm[j+1]]
            strip=profile(view,chain,2.62 if k<=62 else 2.21)
            if k in [5,6,7] and j==0:
                # At the crossing the inner arm disappears behind the
                # jaw. Its continuation must not follow the dark eye.
                ctrl={(0,5):(223,168),(1,5):(268,168),
                      (0,6):(235,174),(1,6):(262,172),
                      (0,7):(241,186),(1,7):(260,184)}
                arc=guide([arm[0],ctrl[i,k],arm[1]],len(strip))
                off=strip[:,:2]-arc
                strip[:,:2]=arc+off*np.minimum(1.,1.35/(length(off)[:,None]+1e-6))
                strip[:,2]=np.clip(strip[:,2],2.2,3.2)
            strips.append(strip)
    for i,leg in enumerate(marks[3:]):
        for j in range(2):
            strips.append(profile(view,leg[j:j+2],2.76 if j else 2.5))
    return np.stack(strips)


def distal(view,base,tips,halfwidth,bend=0):
    """Locate thin phalanges independently. Dark valleys separate them
    even where the background and the centres are similar in tone.
    """
    d=unit(tips.mean(0)-base)
    v=normal(d)
    tips=tips[np.argsort((tips-base)@v)]
    fingers=[]
    for j,target in enumerate(tips):
        start=base+v*(j-1)*halfwidth
        mid=(start+target)*.5+v*bend
        line=guide([start,mid,target],13)
        for reach in [3.5,1.5]:
            norm=normal(unit(np.gradient(line,axis=0)))
            offsets=np.arange(-reach,reach+.01,.25)
            at=line[:,None]+norm[:,None]*offsets[None,:,None]
            level=remap(view,at)
            delta=norm[:,None]*2.05
            contrast=level-.5*(remap(view,at+delta)+remap(view,at-delta))-.048*abs(offsets)
            weights=np.clip(contrast.max(1)*2.4,.015,1.)
            weights[line[:,1]<0]=0
            k=weights+.12
            k[[0,-1]]+=[6,1]
            steps=offsets[np.argmax(contrast,axis=1)]
            line+=norm*regularise(steps*weights/k,k,4)[:,None]
        fingers.append(line)
    # Separate two reads of the same bright edge when the intermediate
    # channel is thin. Limit the correction to the folded part of the fan.
    fan=np.array(fingers)
    tangent=unit(np.gradient(fan.mean(0),axis=0))
    local=normal(tangent)
    for _ in range(4):
        for j in range(2):
            distance=((fan[j+1]-fan[j])*local).sum(axis=1)
            change=np.maximum(0.,3.68-distance)[:,None]*local*.5
            fan[j]-=change
            fan[j+1]+=change
    return fan


def hands(view,k,marks):
    fingers=[]
    for i,arm in enumerate(marks[1:3]):
        bend=0
        if k<20:bend=-3.2 if i==0 else 3.2
        if k in [72,73] and i==1:bend=5
        if k in [78,79] and i==0:bend=-5
        if k==68 and i==1:bend=-8
        fingers.append(distal(view,arm[3],arm[4:],3.75 if k<20 else 6.1,bend))
    return np.stack(fingers)


def feet(view,k,marks):
    """Track the sole separately from the shank. The toe pads turn
    through front view and land pointing the other way.
    """
    out=[]
    for side,leg in enumerate(marks[3:]):
        ankle=leg[2]
        fan=FANS.get((k,side))
        if fan:
            p=np.reshape(np.asarray(fan,float),(-1,2))
            strips=distal(view,p[0],p[1:],5,0)
            out.append(np.vstack([p[0],strips.reshape(-1,2)]))
            continue
        sign=1 if side else -1
        if (side and 71<=k<=73) or (not side and 77<=k<=79):
            sign=-sign
        # Probe both parallel toe channels between the black sole
        # and the upper arch. Locate the overhanging end independently.
        x,y=ankle
        xs=x+sign*np.arange(-6,68,.25)
        ys=y+np.arange(-2,17,.25)
        field=remap(view,np.stack(np.meshgrid(xs,ys),axis=-1))
        bottom=np.argmin(field[32:61,75:152].mean(1)) + 32
        heel=np.clip(ys[bottom]-1,y+8,y+11)
        centre=heel-3.8
        edge=field[(ys>centre-1.3)&(ys<heel+.4),:].mean(0)
        reach=xs[195+np.argmin(edge[195:])]
        reach=x+sign*np.clip(sign*(reach-x),51,63)
        base=np.array([x+sign*28,centre])
        depth=1 if sign>0 else -1
        # Two levels remain readable in side view. Store the overlapping
        # path at the lower level for the turn, but never paint it twice.
        tips=np.array([[reach,heel-2.5],[reach,heel-1.7],[reach,heel-1.7]])
        mid=(x+sign*(abs(reach-x)+28)*.5)
        upper=guide([base-[0,1.9],[mid,centre-1.55],tips[0]],13)
        lower=guide([base+[0,1.9],[mid,centre+2],tips[1]],13)
        strips=[upper,lower,lower] if depth>0 else [lower,lower,upper]
        out.append(np.vstack([base,*strips]))
    return np.array(out)


def curves(field,origin,scale,minimum=1.,tol=.24):
    """Fit closed polylines on an oversampled subpixel measurement.
    The painter passes smooth spans through these points and keeps cusps.
    """
    contours,tree=cv.findContours(np.uint8(field),cv.RETR_TREE,cv.CHAIN_APPROX_NONE)
    for j,raw in enumerate(contours):
        if cv.contourArea(raw)<minimum*scale**2:continue
        pts=cv.approxPolyDP(raw,tol*scale,True)[:,0]
        if len(pts)>=3:
            yield (pts.astype(float)+.5)/scale+origin,tree[0,j,3]>=0


def layer(view,centre,half,scale=5):
    dx,dy=half
    x,y=centre
    origin=np.int32([x-dx,y-dy])
    f=view[y-dy:y+dy,x-dx:x+dx]
    f=cv.resize(f,None,fx=scale,fy=scale,interpolation=cv.INTER_CUBIC)
    yy,xx=np.indices(f.shape,dtype='f')
    return f,origin,(xx+.5)/scale-dx,(yy+.5)/scale-dy


def extrema(profile,threshold):
    """Count both teeth and the intervening dark breaks, including the end marks."""
    lows=[];highs=[]
    mode=0
    lo=hi=0
    for j,val in enumerate(profile):
        if val<profile[lo]:lo=j
        if val>profile[hi]:hi=j
        if mode>=0 and profile[hi]-val>=threshold:
            highs.append(hi)
            mode=-1
            lo=j
        elif mode<=0 and val-profile[lo]>=threshold:
            lows.append(lo)
            mode=1
            hi=j
    return lows,highs


def collect(view,k):
    marks=[np.array(m,float).reshape(-1,2) for m in SEARCH[k]]
    bones=shafts(view,k,marks)
    digits=hands(view,k,marks)
    toes=feet(view,k,marks)
    palms=np.stack([np.vstack([arm[3],d.reshape(-1,2)]) for arm,d in zip(marks[1:3],digits)])
    parts,features=articulate(view,k,marks,bones)
    return dict(key=k,body=marks[0],bones=bones,hands=np.concatenate([palms,toes]),
                thumb=np.array(THUMB.get(k,(0,0))),parts=parts,features=features)


def quantise(array,factor=64):
    q=np.rint(np.asarray(array)*factor)
    if not (np.isfinite(q).all() and q.min()>=-32768 and q.max()<=32767):
        raise ValueError('Landmark out of range')
    return q.astype('<i2').tobytes()


def pack(drawings,mats):
    buf=bytearray(b'SPLIT026')
    for n,m in enumerate(mats):
        buf.extend(struct.pack('<H',list(SEARCH).index(action(n))))
        for row in m:
            buf.extend(quantise(row[:2],16384))
            buf.extend(quantise(row[2]))
    for row in drawings:
        buf.extend(struct.pack('<H',row['key']))
        for name in ('body','bones','hands','thumb'):
            buf.extend(quantise(row[name]))
        parts=row['parts']
        buf.extend(struct.pack('<H',len(parts)))
        for role,points in parts:
            buf.extend(struct.pack('<HH',role,len(points)))
            buf.extend(quantise(points))
    checksum=14695981039346656037
    for byte in buf:checksum=((checksum^byte)*1099511628211)&0xffffffffffffffff
    print(f'{len(buf)} bytes, FNV-1a {checksum:016x}, SHA-256 {hashlib.sha256(buf).hexdigest()}')
    return buf


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--packet',type=Path,required=True)
    parser.add_argument('--out',type=Path,required=True)
    args=parser.parse_args()
    dest=args.out.resolve()
    if dest.is_relative_to(Path(__file__).resolve().parents[4]):
        raise ValueError('Keep the drawing book private')
    frames=negative(args.packet)
    mats=registration(frames)
    rows=[collect(readings(frames,mats,k),k) for k in SEARCH]
    data=pack(rows,mats)
    dest.mkdir(exist_ok=True,parents=True)
    with (dest/'split.bin').open('xb') as book:book.write(data)
    exposures=[]
    for n,m in enumerate(mats):
        exposures.append(dict(drawing=FIRST+n,search=action(n),registration=m.round(5).tolist()))
    with (dest/'landmarks.json').open('x') as file:
        json.dump(dict(edition=EDITION,grid=[488,360],exposures=exposures,
                       features={row['key']:row['features'] for row in rows}),file,
                  default=lambda x:np.asarray(x).round(3).tolist(),separators=(',',':'))


# Centred on the skull vault. Two negative apertures, nose, corners
# of the mouth from screen left to right. The returning high pose has
# closed teeth rather than the black opening of the crouch.
def expression(k):
    if k in [0,1,2,3,4,5,6,7,19,60]:return (-10,19,14,18,2,28,-12,38,16,38)
    if k==61:return (-9,17,14,19,2,27,-13,34,13,40)
    if k==62:return (-5,20,20,22,10,31,-12,36,13,45)
    if k==63:return (0,20,22,22,11,30,-13,32,11,45)
    if k in range(64,74):return (4,19,24,22,14,28,-12,29,10,44)
    if k==74:return (0,20,20,18,9,28,-10,32,13,43)
    if k==75:return (-9,21,15,19,1,30,-10,42,12,40)
    if k==76:return (-18,18,5,16,-11,27,-9,42,15,31)
    if k in [77,78,79]:return (-24,21,-6,16,-15,28,-10,43,12,28)
    if k==80:return (-20,21,2,19,-10,29,-10,46,16,31)
    if k in range(81,87):return (-23,21,0,17,-12,30,-13,45,14,31)
    if k in [87,88]:return (-15,22,8,18,-4,29,-15,43,13,36)
    return (-13,20,10,19,-1,29,-14,42,14,41)


def dental(view,k,h):
    p=np.array(expression(k)[6:]).reshape(2,2)+h
    # The arcade is deepest centrally. Fit the dark slit near its
    # centreline, excluding the two outer cheek and chin outlines.
    axis=unit(p[1]-p[0])
    l=length(p[1]-p[0])
    v=normal(axis)
    u=np.arange(-4.,l+4,.2)
    at=p[0]+u[:,None]*axis
    sweep=np.arange(-12,14,.2)
    z=remap(view,at[:,None]+sweep[None,:,None]*v)
    y0=(1.2 if k in (75,87,88,89,90,91) else 2.8)-3.5*((u-.5*l)/(.5*l))**2
    data=z+.043*np.abs(sweep[None,:]-y0[:,None])
    total=data.copy()
    track=np.zeros_like(data,np.int32)
    for q in range(1,len(u)):
        scores=np.stack([np.roll(total[q-1],i)+.027*i*i for i in range(-3,4)])
        idx=scores.argmin(0)
        total[q]+=scores.min(0)
        track[q]=(np.arange(len(sweep))-idx+3)%len(sweep)
    mid=np.empty(len(u),int)
    mid[-1]=total[-1].argmin()
    for j in range(len(u)-1,0,-1):mid[j-1]=track[j,mid[j]]
    spans={}
    for label,s in [('upper',-1),('lower',1)]:
        values=[]
        for j,t in enumerate(mid):
            while 1<=t<len(sweep)-1 and z[j,t+s]<.51:t+=s
            values.append(sweep[t])
        vals=np.array(values)
        # Skip the two rising mouth corners outside the measured span.
        upper=cv.GaussianBlur(np.float32(vals[:,None]),(1,11),1.7).ravel()
        _,tips=extrema(-s*upper,1.08)
        keep=[j for j in tips if -.8<u[j]<l+1.4 and z[j,mid[j]]<.51]
        spans[label]=dict(mark=at+v*upper[:,None],tips=at[keep]+v*upper[keep,None])
    return spans

def ribs(view,k,h,c,r):
    tilt=.4 if 70<=k<=73 else (-.38 if k in (77,78,79) else 0.)
    # A pair of short transects on either side of the breast bone.
    data={}
    for j,d in enumerate([-1,1]):
        top=int(min(c[1]-15,r[1]-26))
        y=np.arange(top,r[1]+2,.2)
        x=np.full_like(y,r[0],float)+(y-r[1]+8)*tilt
        if 70<=k<=73:x-=10
        if 77<=k<=79:x+=15
        if k in (80,81):x+=13
        if 82<=k<=88:x+=3
        xx=np.clip(x+14*d,0,487)
        xy=np.stack([xx,y],1)
        f=remap(view,xy[:,None])[:,0]
        marks=np.flatnonzero(np.diff(np.r_[False,f>.39,False].astype(int))).reshape(-1,2)
        visible=[]
        for a,b in marks:
            n=(a+b)//2
            if b-a<=3 or f[n]<.44:continue
            visible.append(xy[n].tolist())
        data[j]=visible
    return data

def openings(view,h,k):
    """Read each aperture outwards from a separate interior seed.
    One worn bridge can join dark regions in an ordinary threshold.
    Record the sampled arcs and the intervening tooth projections.
    """
    p=np.reshape(np.asarray(expression(k),float),(-1,2))+h
    counts={}
    for j,name in enumerate(('west-socket','east-socket','nose')):
        theta=np.arange(48)*(math.pi/24)
        rays=np.stack([np.cos(theta),np.sin(theta)],1)
        radius=np.arange(.25,20,.25)
        probed=remap(view,p[j]+rays[:,None]*radius[None,:,None])
        stops=probed>.40
        distance=np.where(stops.any(1),np.argmax(stops,axis=1)*.25,20)
        counts[name]=p[j]+rays*distance[:,None]
    counts['dental-candidates']=dental(view,k,h)
    return counts


def facial(view,k,h,c):
    """Measure both jaws and their internal ink on the same chart."""
    scale=5
    f,o,x,y=layer(view,h.astype(int)+(0,12),(46,48),scale)
    y+=12
    region=(abs(x)<39)&(y<c[1]-h[1]+3)
    if k<=60 or k>=89:
        region&=(y<26)|(abs(x)<34)
        region&=(y<33)|(abs(x)<22)
    elif k in range(61,75):
        region&=(y<25)|((x>-32)&(x<33))
        region&=(y<35)|((x>-30)&(x<22))
        region&=(y<43)|(y<55+.62*(x+4))
    else:
        region&=(y<25)|((x>-33)&(x<32))
        region&=(y<35)|((x>-25)&(x<29))
        region&=(y<43)|(y<56-.49*(x-4))
    # Separate the narrow ends before fitting. A return supplies
    # the same cheek against a different piece of moving paper.
    if k==80:
        region&=~((x<-17)&(y<-26+(abs(x)-17)*.73))
    if k==80:region&=(x>=-12)|(y> -21+(abs(x)-16)*.63)
    mask=(f>.435)&region
    _,index,stats,centroids=cv.connectedComponentsWithStats(np.uint8(mask))
    out=np.zeros_like(mask)
    for j,(xx,yy,w,hh,a) in enumerate(stats[1:],1):
        cx,cy=centroids[j]/scale-[46,36]
        if a>1000*scale**2 or (a>102*scale**2 and abs(cx)<19 and cy>19 and cy<c[1]-h[1]):
            out|=index==j
    # Cavities that meet the outer edge on the distant cheek still
    # need a common ink backing behind the two jaw outlines.
    def ellipse(r):
        return cv.getStructuringElement(cv.MORPH_ELLIPSE,(2*r+1,2*r+1))
    closed=cv.morphologyEx(np.uint8(out),cv.MORPH_CLOSE,ellipse(6*scale))
    outlines=[(0,q) for q,inner in curves(closed,o,scale,75) if not inner]
    outlines.extend((1,q) for q,_ in curves(out,o,scale,.54,.18))
    return outlines


def trunk(view,k,marks,bones):
    h,c,r,p=marks[0]
    scale=4
    middle=np.int32((r+p)*.5)
    f,o,x,y=layer(view,middle,(107,105),scale)
    x+=middle[0];y+=middle[1]
    dx=x-r[0];dy=y-r[1]
    u=x-p[0];v=y-p[1]
    side=70<=k<=74 or 76<=k<=80
    # Restrict searches for the narrow ends of the ribs so the light
    # bevel of the stone behind the dancer cannot be read as ivory.
    tilt=0.
    if k in range(70,75):tilt=.38 if k!=74 else .16
    elif k in range(76,82):tilt=-.38 if k not in [76,80,81] else -.22
    elif k>=82 and k<=88:tilt=-.1
    w=dx-(dy+8)*tilt
    cage=(abs(w)<33)&(dy<=3)&(dy>=-68)&(y>c[1]-32)
    if k<=60:cage&=(abs(w)<31)&(dy>=-48)
    if 63<=k<=88:
        cage&=(dy<0)&((dy<-10)|(abs(dx)<26))
    hips=(abs(u)<39)&(v<max(marks[3][0,1],marks[4][0,1])-p[1]+1)&(v>-30)
    if k in range(69,82):hips|=(abs(u)<39)&(v>-41)&(v<17)
    # Small vertebrae between the lumbar column and the pelvis.
    d=unit(p-r)
    cross=(x-r[0])*(-d[1])+(y-r[1])*d[0]
    along=dx*d[0]+dy*d[1]
    waist=(abs(cross)<13)&(along>=-3)&(along<length(p-r)+6)
    if side:
        waist|=(abs(cross)<19)&(along>1)&(along<length(p-r)+4)
    exclude=np.zeros(f.shape,np.uint8)
    if k in [4,5,6,7,60,61,62,63,72,73,78,79]:
        for b in bones[:4]:
            cv.polylines(exclude,[np.int32((b[:,:2]-o)*scale)],False,1,6*scale)
        for arm in marks[1:3]:
            cv.line(exclude,*np.int32((arm[2:4]-o)*scale),1,14*scale)
    face=np.zeros(f.shape,np.uint8)
    for role,curve in facial(view,k,h,c):
        if not role:cv.fillPoly(face,[np.int32((curve-o)*scale)],1)
    excluded=(cv.dilate(face,np.ones((8,8),np.uint8))!=0)|(exclude!=0)
    if k==80:
        cage=(dx> -27)&(dx<47)&(dy<0)&(dy>=-67)&(y>c[1]-24)
    if k<=60 or k in (89,90,91):cage&=(dy< -8)|(abs(dx)<23)
    if k in (0,1,2,3,4,19):cage|=(abs(dx)<22)&(dy<0)&(dy>-15)
    # At the belt both raised forearms are on top of one solid pelvis.
    # Recover the medial saddle from its visible bright interior.
    if k in (4,5,60,61,62):hips|=(abs(u)<27)&(v> -12)&(v<=16)
    if 81<=k<=88:
        cage=(dx>=-30)&(dx<(36 if k!=88 else 43))&(y>c[1]-25)&(dy<=0)
        cage&=(dy< -18)|(dx<27)
    if k in (77,78,79):cage|=(y>131)&(y<180)&(x>243)&(x<276)
    if k==76:cage|=(y>131)&(y<164)&(x>252)&(x<279)
    if k in (70,71,72,73,74):cage&=(dy< -23)|(dx<20)
    # The far bevel is brighter than a rib in the side view.
    # Discontinue the search where the dark rim of the barrel ends.
    if k in (77,78,79):cage&=dx> -24
    # The inner rail lies flush with the border of the narrow plate.
    if k==61 or k==62:cage&=(x>219)|(y<149)
    if k==3:cage&=(x>221)|(y<159)
    chest=(f>.352)&cage&~excluded
    # Two thin arcs run through a worn patch in the turned thorax.
    # Limit the secondary search to that same measured surface.
    if 77<=k<=79:
        low=(f>.178)&cage&~excluded&(x>=208)&(x<249)&(y>138)&(y<170)
        chest|=low
    hip=(f>.57)&(hips|waist)&~excluded&~cage
    paths=[]
    if k in (4,5,60,61,62):hip|=(f>.63)&(abs(u)<24)&(v> -11)&(v<15)
    for role,mask in [(2,chest),(3,hip)]:
        n,idx,stats,cent=cv.connectedComponentsWithStats(np.uint8(mask))
        keep=[]
        for j in range(1,n):
            cx,cy=cent[j]/scale+o
            area=stats[j,4]/scale**2
            if role==2:
                top=cy-r[1]
                horizontal=cx-r[0]-(top+8)*tilt
                if area<4.0:continue
                if k<4 and cx<220 and area<22:continue
                if 70<=k<=89 and area<14:continue
                if k in (76,77,78,79,80) and cx<216 and area<61:continue
                if k in (77,78,79) and cy>178:continue
                if 82<=k<=89 and area<80 and cy>r[1]-28 and abs(cx-r[0])>24:continue
                if k<=60 and area<85 and cy>r[1]-7 and abs(cx-r[0])>18:continue
                if k==91 and area<100 and cx>266 and cy>190:continue
                if k<=60 and abs(horizontal)>26 and area<17:continue
                if k==74 and top< -55:continue
                if k in (70,71,72,73) and abs(horizontal)>25 and area<70:continue
                if k in (77,78,79,80) and cx<r[0]-15 and area<37:continue
                if 82<=k<=86 and cx>r[0]+24 and cy>r[1]-19 and area<120:continue
                if k in (88,89) and cx<223 and area<65:continue
                if k in (70,71,72,73) and cy<c[1] and cx>250:continue
                if abs(horizontal)>26 and area<14:continue
                if top>-9 and abs(horizontal)>20 and area<40:continue
                if top< -43 and abs(horizontal)>24 and area<25:continue
                if k==61 and area<42 and cx<222:continue
                if k==62 and area<55 and cx<221:continue
                if k>=82 and abs(cx-r[0])>23 and top<-50 and area<135:continue
                if 70<=k<=73 and area<80 and cx>254 and cy<c[1]+3:continue
                if k==76 and area<30 and cx<=216:continue
                if k>=63 and abs(horizontal)>20 and top<-34 and area<38:continue
                if np.max(f[idx==j])<.51:continue
            else:
                if area<3:continue
                if k in (70,71,72,73,74) and cy<r[1]-8 and area<120:continue
                if k==7 and area<110 and cx>p[0]+13:continue
                dx0,dy0=cx-p[0],cy-p[1]
                if abs(dx0)>29 and area<86:continue
                if abs(dx0)>24 and dy0>0:continue
                if dy0>9:continue
                if k<69 and abs(dx0)>9 and area<50:continue
                if k>=80 and dx0<-26 and area<100:continue
                if k in (70,71,72,73,74) and dx0>0 and area<160:continue
                if k>=69 and area<52 and abs(dx0)>12 and abs(cy-r[1])>16:continue
                if np.percentile(f[idx==j],75)<.74:continue
            keep.append(j)
        selected=np.isin(idx,keep)
        paths.extend((role,q) for q,_ in curves(selected,o,scale,1.2,.21))
    # Close the thorax at its own outside rim so the paper does not
    # shine through the dark rear of a rib. Include shoulder roots,
    # but keep the projecting collar and vertebrae separate.
    edges=[q for role,q in paths if role==2]
    if edges:
        rim=np.vstack(edges)
        rim=rim[(rim[:,1]>c[1]-16)&(rim[:,1]<r[1]+1)]
        if len(rim)>4:
            shell=cv.convexHull(np.float32(rim))[:,0]
            # Midpoints leave room for a smooth dark return between ribs.
            rim=cv.approxPolyDP(shell,.65,True)[:,0]
            paths.append((4,np.stack([.75*rim+.25*np.roll(rim,-1,axis=0),
                     .25*rim+.75*np.roll(rim,-1,axis=0)],axis=1).reshape(-1,2)))
    return paths


def clasp(view,k):
    """The closed fist and the release each have a particular order of
    overlap. Read visible islands on the two plates and their fingers,
    using the penetrations of the ink to locate the joint creases.
    """
    if k not in (3,62):return []
    scale=6
    centre=(246,253) if k==3 else (246,217)
    v,o,x,y=layer(view,centre,(44,28),scale)
    x+=centre[0]
    y+=centre[1]
    if k==3:
        # The front phalanges wrap down towards the knee on the right.
        region=(y>=240)&(y<268)&(x>216)&(x<276)
        region&=(x>217+(y-248)*.26)&(x<272+(y-240)*.33)
        region&=(y<260)|(x>236)|((x>217)&(x<232)&(y<264))
        field=(v>.56)&region
    else:
        # The belt appears between the wrists. Exclude the centre of
        # the pelvis and the narrow thigh crossing immediately below.
        region=(y>204)&(y<228)&(x>221)&(x<280)
        region&=(y<221)|(abs(x-248)>9)
        field=(v>.57)&region
    count,idx,stats,cent=cv.connectedComponentsWithStats(np.uint8(field))
    keep=[]
    for i in range(1,count):
        cx,cy=cent[i]/scale+o
        area=stats[i,4]/scale**2
        if area<3 or (v[idx==i].max()<.674 and area<19):continue
        if k==3 and (cx<218 or cx>274 or (cx<231 and cy>=262)):continue
        if k==62 and (cx<223 or cx>278):continue
        keep.append(i)
    visible=np.isin(idx,keep)
    disk=cv.getStructuringElement(cv.MORPH_ELLIPSE,(41,41))
    solid=cv.morphologyEx(np.uint8(visible),cv.MORPH_CLOSE,disk)
    locked=[(5,q) for q,inner in curves(solid,o,scale,26) if not inner]
    locked.extend((6,q) for q,_ in curves(visible,o,scale,1.52,.20))
    return locked


def articulate(view,k,marks,bones):
    h,c,r,p=marks[0]
    parts=facial(view,k,h,c)+trunk(view,k,marks,bones)+clasp(view,k)
    readings=openings(view,h,k)
    readings['rib-transects']=ribs(view,k,h,c,r)
    for j,name in enumerate(['west','east']):
        readings[name]=dict(arm=marks[1+j],leg=marks[3+j],
              fan=FANS.get((k,j)),thumb=THUMB.get(k) if j else None)
    readings['torso']=marks[0]
    readings['contours']=parts
    return parts,readings


if __name__=='__main__':
    main()
