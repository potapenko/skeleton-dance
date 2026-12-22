"""Read the checked optical record. Nothing in this file runs in the projector."""
import argparse
import csv
import gzip
import hashlib
import json
import tempfile
import struct
import subprocess
from pathlib import Path

import cv2 as cv
import numpy as np

cv.setNumThreads(0)
cv.ocl.setUseOpenCL(False)
BEGIN, STOP = 4594, 4874
DIGEST = "ab026c3b15c0281f20edbeceb3e199faea3c7f20b6798a8965588bf2c7f63586"
NEGATIVE = "2322facd4acae89edd977e3f6a937cbab7231724016c475d040a1a82d1c45f4b"


def pictures(folder):
    movie = folder / "original.mkv"
    with movie.open("rb") as f:
        if hashlib.file_digest(f, "sha256").hexdigest() != NEGATIVE:
            raise ValueError("Check the edition and the assignment")
    with (folder / "timeline.csv").open() as stream:
        rows = list(csv.DictReader(stream))
    if len(rows) != 304 or int(rows[12]["film_start"]) != 11496 or int(rows[-13]["film_stop"]) != 12197:
        raise ValueError("Changed handles")
    cmd = ["ffmpeg", "-nostdin", "-xerror", "-v", "error", "-threads", "1",
           "-filter_threads", "1", "-filter_complex_threads", "1",
           "-protocol_whitelist", "file", "-i", movie, "-map", "0:v:0", "-an",
           "-vf", "format=gray", "-fps_mode", "passthrough", "-threads:v", "1",
           "-f", "rawvideo", "pipe:1"]
    # Keep the decoder out of the contour fitter's memory budget. The
    # unnamed file holds only this assignment, including its short handles.
    # Its lifetime ends as soon as this pass over the samples finishes.
    with tempfile.TemporaryFile() as spool:
        subprocess.run(cmd, stdout=spool, check=True, timeout=25)
        spool.seek(0)
        if hashlib.file_digest(spool, "sha256").hexdigest()!=DIGEST:
            raise ValueError("Changed camera samples")
        spool.seek(12*488*360)
        for n, row in enumerate(rows[12:-11], BEGIN):
            data=spool.read(488*360)
            if len(data)!=488*360 or int(row["source_drawing"])!=n:
                raise ValueError("Bad drawing order")
            yield n,np.frombuffer(data,np.uint8).reshape(360,488)


def normalize(a):
    """Use the negative's local black point and bone whites for reading only."""
    lo, hi = np.percentile(a, [.2, 99.7])
    return (a.astype("f")-float(lo))*float(205/(hi-lo))+14


def still(folder):
    # The camera holds through 4873. A reference plate distinguishes moving
    # bone from a fixed glint. The plate remains in memory for measurement.
    picks = [np.uint8(normalize(a).clip(0,255)) for n,a in pictures(folder)
             if n % 7 == 0 and 4599 < n < STOP]
    return np.median(np.stack(picks),axis=0).astype("f")


def parts(n,x,y):
    # In entry screen order. The outer pair retire through opposite edges.
    z=np.where(x<239,1,2)
    if n<=4608:
        xl=[149,132,111,103,95,88,75,64,57,48,41,38,24,10,8][n-4594]
        if n==4594:xl=np.interp(y,[0,93,106,117,127,150,207,220,242,269],[134,134,129,149,158,141,142,151,127,148])
        if n==4595:xl=np.interp(y,[0,96,112,139,193,239],[138,138,119,127,125,129])
        z=np.where(x<xl,0,z)
    if n<=4609:
        xr=[340,348,363,375,387,393,404,415,423,427,429,431,439,440,444,444][n-4594]
        if n==4594:xr=np.interp(y,[0,91,109,130,145,156,196,245],[342,342,355,339,334,339,350,348])
        z=np.where(x>xr,3,z)
    if n>=4610 and n<4843:
        edge=216 if n<4733 else 266
        z=np.where(x<edge,1,2)
    if 4843<=n<=4857:
        mid=230 if n<4853 else 240
        z=np.where(x<mid,1,2)
        if n>=4851:
            ylimit={4851:76,4852:78,4853:100,4854:114,4855:138,4856:153,4857:184}[n]
            z=np.where((x>100)&(y<ylimit),2,z)
    if 4858<=n<=4867:
        z=np.where(x<248,1,2)
    if n>=4868:
        # Forearm through the centre, toes braced on both shoulders.
        z=np.where((x<224)|(y>248),1,2)
        limit=[128,121,121,111,96,84,65][n-4868]
        # Shared hand zone. Feet and free shins are still the lower dancer's.
        z=np.where((y<limit-18)&(x<256),1,z)
        z=np.where((abs(y-limit)<20)&(x>146)&(x<225),4,z)
    return z


def trace_shafts(score,u,b,n):
    """Trace faint lines between the two sides of a break.

    A row of a long bowed bone can be darker than the grass under it.
    Candidate ends must face one another. A continuing pale ridge or
    the two banks of its ink must support the proposed line.
    """
    light=np.uint8(score>0)
    count,labels,stats,_=cv.connectedComponentsWithStats(light)
    # Remove weak secondary islands without a new positive crest. These
    # come from the grass immediately outside a stroke of black paint.
    high=cv.dilate(b,np.ones((3,3),'u1'))
    delta=u-high
    diff=u-cv.GaussianBlur(u,(5,5),.93)
    def peak(v):
        r=np.zeros(count,'f')
        np.maximum.at(r,labels[light>0],v[light>0])
        return r
    size=stats[:,4]
    noise=((peak(delta)<25)&(peak(diff)<25)&(size<32)) | ((size<12)&(peak(delta)<36)&(peak(diff)<35))
    # The narrowest teeth and the tips of the extended hand have
    # low contrast even against their own ink, but return on adjacent poses.
    if 4853<=n<=4856:
        noise[:]=False
    noise[0]=False
    score[noise[labels]]=-48
    # The horizontal crest between the legs is the top edge of the stone.
    if n<4874:
        zone=np.s_[108:118,275:337]
        local=score[zone]
        above=cv.dilate(np.uint8(light[100:108,275:337]),np.ones((5,9),'u1')).max(0)
        below=cv.dilate(np.uint8(light[118:126,275:337]),np.ones((5,9),'u1')).max(0)
        fixed=(high[zone]>118)&(u[zone]<180)&(delta[zone]<15)&((above|below)==0)
        local[fixed]=-65
    thin=np.uint8(score>0)

    # Follow a specific line in the extended half only. No straightening
    # of the compressed dancer's crooked legs or the splayed fingers.
    if n>4853 or 4606<=n<=4615 or 4846<=n<=4853:
        return score
    start,stop=(212,455) if n<4734 else (14,270)
    if not 4640<=n<=4826:
        start,stop=0,488
    tall=np.zeros_like(thin)
    tall[20:328,start:stop]=thin[20:328,start:stop]
    head=328 if n<4734 else 144
    tall[:94,head-25:head+25]=0
    if start==0:
        tall[:135]=0
    if 4596<=n<=4601:
        tall[159:210,140:196]=0
    # Past a handoff, a passing leg can continue beyond a wrist.
    # The same material on different sides of a stroke must not bridge it.
    # End candidates have material in one direction in the surrounding
    # ring and a narrow cross section normal to that line.
    yy,xx=np.mgrid[-6:7,-6:7].astype('f')
    radius=np.hypot(xx,yy)
    ring=np.float32((radius>=3)&(radius<6))
    def avg(k):return cv.filter2D(tall,cv.CV_32F,k)
    m=avg(ring)
    dx=-avg(ring*xx);dy=-avg(ring*yy)
    strength=np.hypot(dx,dy)/np.maximum(1.,m)
    cand=(tall>0)&(strength>3.08)&(m>=3)&(m<40)
    y,x=np.where(cand)
    if not len(x):return score
    pts=np.column_stack([x,y]).astype('f')
    direction=np.column_stack([dx[y,x],dy[y,x]])
    direction/=np.maximum(.01,np.linalg.norm(direction,axis=1,keepdims=True))
    # Test the end directions only for nearby candidates.
    options=[]
    for i in range(len(x)):
        d=pts-pts[i]
        dist=np.hypot(d[:,0],d[:,1])
        near=np.flatnonzero((dist>=3)&(dist<48)&(np.arange(len(x))>i))
        if not len(near):continue
        unit=d[near]/dist[near,None]
        ahead=unit@direction[i]
        behind=-(unit*direction[near]).sum(1)
        for a in np.flatnonzero((ahead>.76)&(behind>.76)):
            j=near[a]; length=dist[j]
            options.append((float(length+(2-ahead[a]-behind[a])*20),i,j,length))
    occupied=np.zeros(len(pts),bool)
    for _,i,j,length in sorted(options):
        if occupied[i] or occupied[j]:continue
        u0=direction[i];u1=direction[j]
        # Fit the missing centre to the photographic ridge. The two cubic
        # handles constrain the search and never replace an exposed curve.
        t=np.linspace(0.,1.,int(length*2)+2,dtype='f')[:,None]; v=1-t
        p,q=pts[i],pts[j]
        centre=(v**3)*p+(t**3)*q+3*v*v*t*(p+length*u0/3)+3*v*t*t*(q+length*u1/3)
        tangent=np.gradient(centre,axis=0)
        norm=np.column_stack([tangent[:,1],-tangent[:,0]])
        norm/=np.maximum(.01,np.linalg.norm(norm,axis=1,keepdims=True))
        span=np.linspace(-5,5,21,dtype='f')
        xy=centre[:,None,:]+span[None,:,None]*norm[:,None,:]
        under=cv.remap(u,xy,None,cv.INTER_LINEAR)
        change=cv.remap(u-b,xy,None,cv.INTER_LINEAR)
        intersections=cv.remap(thin,xy[:,10:11],None,cv.INTER_NEAREST).ravel()>0
        if intersections[4:-4].any() and length<15:continue
        if length>15 and intersections[4:-4].mean()>.3:continue
        core=under[:,5:-5]
        left=np.minimum(under[:,:-10],under[:,2:-8])
        right=np.minimum(under[:,10:],under[:,8:-2])
        support=core-.5*(left+right)
        penalty=(span[5:-5]**2)*4
        idx=np.argmax(support-penalty,axis=1)
        signal=support[np.arange(len(idx)),idx]
        residual=np.max(np.abs(change),axis=1)
        if np.median(signal)<10 or np.mean(signal>6)<.5 or np.median(residual)<20:continue
        if not 4638<=n<=4827 and length>12:continue
        if length>22 and np.mean(signal>10)<.74:continue
        shifts=cv.GaussianBlur(span[5:-5][idx,None],(1,11),2)
        knots=centre+norm*shifts*np.minimum(1,6*t*v)
        # Limit additions to the width of the exposed neighbouring shaft.
        path=np.rint(knots*16).astype("i")
        stroke=np.zeros_like(light)
        cv.polylines(stroke,[path],False,255,1,cv.LINE_AA,4)
        strong=stroke>48
        # Keep any pre-existing crossing ahead of the new glint.
        if length>15 and intersections[4:-4].any():
            strong&=(cv.dilate(thin,np.ones((3,3),'u1'))==0)|(score>0)
        score[strong]=np.maximum(score[strong],stroke[strong].astype('f')*.4-22)
        occupied[np.minimum(np.linalg.norm(pts-p,axis=1),np.linalg.norm(pts-q,axis=1))<4]=True
    return score


def recover(score,u,box,vertical=True):
    """Read a bowed shaft in a calibrated corridor.

    Start and stop on intact bone. Find the smoothest continuous crest
    in the negative across a missing stretch of a narrow joint. Preserve
    any ink in front of the shaft instead of connecting through a hand.
    """
    x,y,r,b=box
    a=u[y:b,x:r]
    ribbon=score[y:b,x:r]
    if not vertical:
        a,ribbon=a.T,ribbon.T
    h,w=a.shape
    # Differences of neighbouring samples reward a pale stripe flanked
    # by dark ink. The image itself is never remapped.
    peak=np.full_like(a,-99)
    for width in (1,2,3,4):
        left=np.roll(a,width,axis=1)
        right=np.roll(a,-width,axis=1)
        flanks=np.maximum(left,right)
        value=np.minimum(a-.5*(left+right),a-flanks+12)
        value[:, :width]=-99
        value[:, w-width:]=-99
        peak=np.maximum(peak,value)
    v=np.clip(peak,-25,50)+np.clip(ribbon*.33,-10,18)
    v+=(ribbon>0)*11
    prior=v[0].copy()
    trace=[]
    for line in v[1:]:
        choices=np.vstack((np.r_[-1e4,-1e4,prior[:-2]-23],
                           np.r_[-1e4,prior[:-1]-4],prior,
                           np.r_[prior[1:]-4,-1e4],np.r_[prior[2:]-23,-1e4,-1e4]))
        back=choices.argmax(0)-2
        prior=line+choices.max(0)
        trace.append(back)
    pos=[prior.argmax()]
    for back in trace[::-1]:
        pos.append(pos[-1]+back[pos[-1]])
    line=np.array(pos[::-1],dtype='i')
    at=np.arange(h)
    if np.median(peak[at,line])<8:return
    missing=ribbon[at,line]<=0
    if not missing.any():return
    d=np.uint8(ribbon>0)
    intact=np.flatnonzero(d[at,line])
    if len(intact)<2:return
    selected=(d[at,line]==0)&(a[at,line]>54)&(at>intact[0])&(at<intact[-1])
    centres=cv.GaussianBlur(line.astype('f')[:,None],(1,11),1.85)[:,0]
    # A narrow weak crest should occupy the centre of the pen, with a
    # small taper at the two places where the measured flanks rejoin.
    for k in np.flatnonzero(selected):
        c=centres[k]
        p=int(np.floor(c))
        for j in (p,p+1):
            if 0<=j<w:
                ribbon[k,j]=max(ribbon[k,j],(1-abs(c-j))*52-5)


def tip_reading(u,score,box):
    # A toe tapers towards the end, while the lower edge lies flat on
    # the ground. Measure both sides of the dim silhouette independently.
    x,y,r,b=box
    target=score[y:b,x:r]
    field=u[y:b,x:r]
    h,w=field.shape
    if not (target>0).any():raise ValueError("Missing heel")
    # Find two opposing dark pen lines round the enamel. Use a narrow
    # inner interval to protect the split down the centre.
    shade=cv.GaussianBlur(field,(3,3),.55)
    bright=field+.42*(field-cv.GaussianBlur(field,(5,5),.87))
    peak=bright[1:-1].max(0)
    median=np.median(peak)
    start=0
    end=w
    for j in range(start,end):
        k=1+bright[1:-1,j].argmax()
        if k<1 or k>=h-1:continue
        top=np.argmin(shade[:k,j])
        low=np.argmin(shade[k+1:,j])+k+1
        if low-top<2:continue
        contrast=peak[j]-max(shade[top,j],shade[low,j])
        if contrast<12 or peak[j]<median-48:continue
        threshold=.57*peak[j]+.43*max(shade[top,j],shade[low,j])
        target[top+1:low,j]=np.maximum(target[top+1:low,j],bright[top+1:low,j]-threshold)


def examine_face(fitted,u,n):
    # Photographing a one-unit strip between two large areas of ink can
    # produce a smaller response than a pale limb against open grass.
    # Test both flanks for a dark opening at the brow, nose, jaw and ribs.
    if 4654<=n<=4717 or 4750<=n<=4813:
        cx=328 if n<4733 else 144
        zone=np.s_[0:74,cx-24:cx+24]
        block=fitted[zone]
        grey=u[zone]
        plate=grey+.54*(grey-cv.GaussianBlur(grey,(5,5),.86))
        y,x=np.ogrid[:74,-24:24]
        # Both upper sockets stop at their own aperture. Read the warmer
        # gap over the nose and each fine pale line between the teeth.
        shaft=np.full_like(grey,-255)
        for dx,dy in ((1,0),(0,1),(1,1),(1,-1),(2,0),(0,2),(1,2),(-1,2),
                      (2,1),(-2,1),(2,2),(2,-2),(0,3),(3,0),(1,3),(-1,3)):
            a=np.roll(grey,(dy,dx),(0,1))
            b=np.roll(grey,(-dy,-dx),(0,1))
            pair=np.maximum(a,b)
            shaft=np.maximum(shaft,np.minimum(59-pair,grey-pair-12))
        # The two patches below the last rib show the set. Their
        # lower contrast must not turn into two extra enamel spots.
        # Measure the upper stripe height from the bright shoulder.
        centre=np.flatnonzero((grey[:,0:4].max(1)>142)&(y[:,0]<54))
        shoulder=int(centre[0]) if len(centre) else 27
        protected=(y>shoulder+1)&(y<shoulder+24)&(abs(x)>7)&(abs(x)<21)
        lo=cv.erode(grey,np.ones((5,1),'u1'),anchor=(0,4))
        hi=cv.erode(grey,np.ones((5,1),'u1'),anchor=(0,0))
        edge=np.maximum(lo,hi)
        candidate=np.minimum.reduce([plate-88,(grey-edge-23)*1.35,(49-edge)*2])
        # The bowed scale changes between returns. Re-read the signal
        # even if the foreground and background initially coincide.
        if n<4733:
            block[protected]=np.maximum(block[protected],candidate[protected])
            # Protect the teeth from dark compression in the jaw.
            jaw=(abs(x)<8)&(y>shoulder-1)&(y<shoulder+19)
            gain=np.minimum(plate-91,shaft*2.3)
            block[jaw]=np.maximum(block[jaw],gain[jaw])
    if n<=4607:
        # Both inner heads are seen through a change of scale. Retain
        # the short slit at the mouth, even as the cheek turns past it.
        windows=[(180,78,305,78),(175,86,306,84),(174,94,307,93),(172,102,309,100),
                 (172,112,311,112),(171,100,314,100),(165,89,314,90),(158,78,317,82),
                 (157,68,323,74),(153,75,327,83),(145,88,325,92),(146,100,332,103),
                 (143,114,327,113),(142,119,328,120)]
        x,y,r,t=windows[n-4594]
        for cx,cy in [(x,y),(r,t)]:
            box=np.s_[cy+8:cy+27,cx-9:cx+9]
            g=u[box]
            residual=g-cv.GaussianBlur(g,(5,5),1.0)
            # White feature within two dark openings.
            lower=np.maximum(cv.erode(g,np.ones((3,1),'u1'),anchor=(0,2)),
                             cv.erode(g,np.ones((3,1),'u1'),anchor=(0,0)))
            value=np.minimum.reduce([g+residual-99, (g-lower-15)*3, (68-lower)*2])
            fitted[box]=np.maximum(fitted[box],value)
    return fitted





def read_joint(value,plate,start,stop,score):
    # Measure in sections normal to the limb, so a neighbouring plane
    # of stone cannot be read as the outer edge of the arm.
    start=np.array(start,dtype="f")
    stop=np.array(stop,dtype="f")
    axis=stop-start
    length=np.linalg.norm(axis)
    normal=np.array([-axis[1],axis[0]])/length
    steps=np.linspace(0,1,int(length)+1,dtype="f")
    offsets=np.arange(-12,13,dtype="f")
    xy=start+steps[:,None,None]*axis+offsets[None,:,None]*normal
    line=cv.remap(value,xy,None,cv.INTER_LINEAR)
    paper=cv.remap(plate,xy,None,cv.INTER_LINEAR)
    above=np.minimum.accumulate(line,axis=1)
    below=np.minimum.accumulate(line[:,::-1],axis=1)[:,::-1]
    bright=line-np.maximum(above,below)
    cue=line+.55*np.minimum(bright,78)+.4*np.clip(line-paper,-60,55)-np.abs(offsets)[None,:]*5
    weight=cue[0].copy()
    reverse=[]
    for row in cue[1:]:
        choices=np.vstack((np.r_[-1e5,weight[:-1]-11],weight,np.r_[weight[1:]-11,-1e5]))
        reverse.append(choices.argmax(0)-1)
        weight=row+choices.max(0)
    points=[weight.argmax()]
    for back in reverse[::-1]:points.append(points[-1]+back[points[-1]])
    positions=np.array(points[::-1])
    shift=cv.GaussianBlur(offsets[positions,None],(1,7),1.12)[:,0]
    y,x=np.ogrid[:360,:488]
    u=(x-start[0])*(axis[0]/length)+(y-start[1])*(axis[1]/length)
    strip=(x-start[0])*normal[0]+(y-start[1])*normal[1]
    pos=np.clip(np.rint(u).astype('i'),0,len(shift)-1)
    d=abs(strip-shift[pos])
    torso=(u>0)&(u<length)
    # The dark return on the marble belongs to the set.
    remove=torso&(d>4.0)&(d<10)&(u>3)&(u<length-3)&(plate>135)&(value-plate<22)
    score[remove]=-47
    near=torso&(d<3.4)
    peaks=line[np.arange(len(points)),positions]
    gate=np.maximum(93,np.minimum(154,peaks*.7))
    profile=value[near]-gate[pos[near]]
    score[near]=np.maximum(score[near],np.minimum(profile,(3.4-d[near])*49))

def follow_through(a,score,n,plate):
    """Re-examine the withdrawing hand and the opposite shoulder.

    Use the trough on both sides to distinguish white bone from white
    stone. On the first pass over the bevel the background classifier
    sometimes lost the forearm, a finger or the outer shoulder.
    """
    if not 4595<=n<=4605:
        return score
    # Observation windows for the two arms. The elbow goes out and
    # back while the fingers move across the bright lip into shadow.
    level=a.astype('f')
    value=level+.71*(level-cv.GaussianBlur(level,(5,5),1.05))
    if n==4595:
        box=np.s_[111:119,146:167]
        lower=cv.erode(level,np.ones((5,1),'u1'),anchor=(0,0))
        above=cv.erode(level,np.ones((5,1),'u1'),anchor=(0,4))
        gain=np.minimum(value-140,(value-np.maximum(above,lower)-34)*2.)
        score[box]=np.maximum(score[box],gain[box])
    if n==4596:
        # The fist crosses its own ribs and turns away at the knuckles.
        # The palm remains attached at the wrist, then the distal runs
        # turn down as they approach the hip.
        box=np.s_[140:165,126:160]
        sub=value[box]
        x=np.arange(126,160)[None,:]
        y=np.arange(140,165)[:,None]
        inward=(x>129)&(x<155)&(y>=140+.62*(x-131))&(y<154+.62*(x-131))
        patch=score[box]
        patch[inward]=(sub[inward]-120.)*1.3
        recover(score,level,(125,132,157,164),False)
    # The apparent gap above the right fist travels with the bevel.
    # Register each limb inside a tapered observation corridor. A bright
    # plateau on the stone has no new ink on its exposed side.
    top,elbow,wrist=[
        ((191,110),(218,131),(204,155)),
        ((189,118),(215,141),(198,163)),
        ((188,128),(216,155),(202,175)),
        ((188,143),(210,164),(197,192)),
        ((192,126),(215,150),(199,174)),
        ((184,116),(212,136),(194,166)),
        ((181,106),(208,128),(197,155)),
        ((177,96),(206,113),(185,150)),
        ((173,105),(201,131),(181,158)),
        ((161,117),(183,152),(173,180)),
        ((162,129),(182,161),(178,195)),
    ][n-4595]
    for start,stop in ((top,elbow),(elbow,wrist)):
        read_joint(value,plate,start,stop,score)
    if n==4596:
        # The knuckles meet the palm where the fingers change direction.
        for y in range(145,161):
            l=max(133,133+(y-153)//3)
            r=min(158,147+(y-145))
            score[y,l:r]=(value[y,l:r]-116.)*1.3
        score[143:148,146:156]=-57
        zone=np.s_[145:152,131:146]
        score[zone]=np.maximum(score[zone],(value[zone]-105.)*1.2)
        score[115:121,196:203]=-65
    if 4598<=n<=4601:
        recover(score,level,(184,elbow[1]-2,elbow[0]+6,wrist[1]+5))
    if n==4596:
        score[139:146,146:155]=-62
        score[122:126,188:194]=-58
    if n==4598:
        # Preserve the crown as it crosses the glint. Both sides of
        # the bright bevel are behind the brow.
        zone=np.s_[103:120,158:185]
        score[zone]=np.maximum(score[zone],(level[zone]-149.)*1.7)
        score[156:164,209:214]=-62
        score[183:199,157:164]=-59
        score[181:194,178:184]=-59
    if n==4599:
        score[166:181,157:164]=-58
        score[165:179,178:186]=-58
        score[146:157,193:207]=-58
    if n==4600:
        score[135:147,192:205]=-55
        recover(score,level,(201,141,214,157))
        # The two dark edges of the forearm are visible even where
        # its pale centre is close to the tone of the marker.
        y,x=np.ogrid[:360,:488]
        mid=212.-(y-141)*.56
        arc=(y>140)&(y<158)&(abs(x-mid)<2.1)
        score[arc]=np.maximum(score[arc],value[arc]-104.)
    if n==4601:
        score[135:145,191:200]=-56
    if n==4602:
        # The marker can be seen between the arm and the ribs. Follow
        # the sternum all the way through the line of light.
        zone=np.s_[102:127,141:178]
        score[zone]=np.maximum(score[zone],(level[zone]-129.)*1.3)
    if n==4603:
        score[119:130,183:190]=-54
    # The bridge between the eye openings, and the distinct cheek
    # under the outer socket, are protected at the jaw turn.
    cx,cy=[(175,86),(174,94),(172,102),(172,112),(171,100),
           (165,89),(158,78),(157,68),(153,75),(145,88),(146,100)][n-4595]
    if 4596<=n<=4601:
        sub=np.s_[cy+3:cy+24,cx-11:cx+12]
        patch=value[sub]
        score[sub]=np.maximum(score[sub],patch-94.)
        # Keep the bridge on the dark chin side. The outer black
        # return of the eye still borders the cheek.
        if n in (4596,4597,4599):
            sub=np.s_[cy+10:cy+21,cx-9:cx+10]
            score[sub]=np.maximum(score[sub],level[sub]-83.)
        # Re-read socket and chin lines inside the skull, independently
        # of the bevel. Do not close a true dark aperture.
        within=np.s_[cy+7:cy+24,cx-8:cx+9]
        ink=level[within]<58
        score[within][ink]=-66
    # The paper at the elbow is visible between fingers and the turning
    # torso. Discard only isolated pieces not supported by a bright ridge.
    zone=np.s_[106:182,127:222]
    region=score[zone]
    _,labels,stats,_=cv.connectedComponentsWithStats(np.uint8(region>0))
    reject=(stats[:,4]<7)
    reject[0]=False
    region[reject[labels]]=-35
    return score

def release(a, score, n):
    """Inspect the two handoffs independently of the long-step plate."""
    if n==4594:
        # The shoulder-side glint is on the front side of the bevel.
        # Stop at the intervening elbow, with a clear occlusion line.
        zone=np.s_[104:118,143:164]
        patch=a[zone].astype('f')
        x,y=np.meshgrid(np.arange(143,164),np.arange(104,118))
        shaft=(y>=109)&(x>=145)&(x<158)&(x+y*.96<268)
        score[zone][shaft]=(patch[shaft]-139.)*1.65
        zone=np.s_[97:111,133:141]
        score[zone]=np.maximum(score[zone],a[zone].astype('f')-106.)
        # Read the dark stripes separating the ribs and the inscription-free
        # pale edge of the sloping stone that had appeared beside them.
        zone=np.s_[108:136,182:196]
        score[zone]=np.maximum(score[zone],a[zone].astype('f')-112.)
        for y in range(120,146):
            first=197 if y<=134 else 195
            end=207 if y<=137 else 205 if y<=141 else 203
            score[y,first:end]=-82
        # Preserve both light returns between the three darker troughs of
        # the tooth line. The darkest samples sit at different heights.
        zone=np.s_[94:104,93:107]
        tooth=a[zone].astype('f')
        score[zone]=(tooth-119.)*1.9
        # Read the two low returns in the tooth line independently.
        # Their absolute peaks are only 90 and 89 on the darkest rows.
        for y,base in ((97,126),(98,81),(99,81),(100,124)):
            score[y,94:107]=(a[y,94:107].astype("f")-base)*3.4
        # The ridge below the sockets is narrow. Its dark sides belong
        # to the individual sockets, then the tiny triangular nose.
        zone=np.s_[86:94,91:107]
        score[zone]=np.maximum(score[zone],(a[zone].astype('f')-93.)*1.7)
        # Three crests turn past the upper edge of the upright stone.
        zone=np.s_[115:131,418:434]
        tips=a[zone].astype('f')
        score[zone]=(tips-115.)*1.8
        score[115:125,418:420]=-52
        score[121:126,430:433]=np.maximum(score[121:126,430:433],
                                        (a[121:126,430:433].astype('f')-85.)*2.)
    elif n==4595:
        # Now the narrowest crest has moved to the middle. Follow the
        # actual oblique runs rather than projecting evenly spaced digits.
        zone=np.s_[132:150,425:440]
        tips=a[zone].astype('f')
        score[zone]=(tips-85.)*2.5
        score[132:135,425:427]=-57
        # The shorter back edge on the next drawing enters shadow
        # halfway down the palm, beside the three main crests.
        for y in range(136,148):
            centre=int(round(427.-.38*(y-136)))
            seam=np.s_[y,centre-1:centre+2]
            score[seam]=np.maximum(score[seam],(a[seam].astype("f")-67.)*2.)
        score[135:141,425:429]=np.minimum(score[135:141,425:429],
                                         (a[135:141,425:429].astype('f')-79.)*2)
    return score


def foreground(a,b,n):
    u=normalize(a)
    if n>=4874:
        b=cv.warpAffine(b,np.float32([[1,0,8.1875],[0,1,0]]),(488,360),borderMode=cv.BORDER_REPLICATE)
    delta=u-b
    low=cv.erode(b,np.ones((3,3),'u1'))
    high=cv.dilate(b,np.ones((3,3),'u1'))
    us=cv.GaussianBlur(u,(5,5),.9)
    val=u+.63*(u-us)
    # Positive light has adjacent ink on both sides. Require a changed
    # trough to separate it from the static stone, especially on the
    # first arm above the stone and both hands over the light grass.
    bank=np.maximum(61-u,np.minimum(118-u,low-u-22))
    ridge=np.full_like(u,-255)
    for x,y in ((1,0),(0,1),(1,1),(1,-1),(2,0),(0,2),(1,2),(2,1),(-1,2),(-2,1),
                (2,2),(2,-2),(3,0),(0,3),(3,1),(1,3),(3,-1),(-1,3),
                (3,2),(3,-2),(2,3),(-2,3),(4,0),(0,4),(4,2),(4,-2),(2,4),(-2,4)):
        near=np.roll(bank,(y,x),(0,1))
        far=np.roll(bank,(-y,-x),(0,1))
        paired=np.minimum(near,far)
        ridge=np.maximum(ridge,paired)
    thin=np.minimum.reduce([val-102,ridge*2.5,(u-us-3)*7])
    broad=np.minimum(val-121,np.maximum((u-high-24)*2,(delta-51)*2))
    score=np.maximum(broad,thin)
    evidence=np.maximum(u-high,low-u)
    support=cv.dilate(evidence,np.ones((5,5),'u1'))
    score=np.minimum(score,(support-39)*3)
    # The top lip of the central tombstone and the upper bevel of the
    # sloping marker give false pairs of ink troughs. On the held scenery
    # check a neighbourhood, not the isolated bright centre of the line.
    edge=cv.dilate(np.uint8((val>134)&(u-high>43)),np.ones((3,3),'u1'))
    score=np.maximum(score,np.minimum.reduce([val-128,delta*2-29,(edge.astype('f')-.5)*112]))
    cost=np.full_like(u,255)
    for x in (-1,0,1):
        for y in (-1,0,1):
            cost=np.minimum(cost,cv.blur(np.abs(u-np.roll(b,(y,x),(0,1))),(5,5)))
    score=np.minimum(score,(cost-17)*4)
    # A toe over grass shows a ridge even where its centre falls below
    # the paper. The contact line is separate from the raised end.
    pale=(val>105)&(u-us>9)&(ridge>0)&(cost>18)
    score[pale]=np.maximum(score[pale],val[pale]-100)
    enclosed=cv.morphologyEx(np.uint8(score>0),cv.MORPH_CLOSE,np.ones((7,7),'u1'))
    score=np.maximum(score,np.minimum.reduce([val-177,(enclosed.astype('f')-.5)*100,(cost-13)*5]))
    # A large white surface can hide the edge of the block behind it.
    # Recover only pixels lying between two flanks of that same surface.
    envelope=cv.morphologyEx(np.uint8((val>162)&(score>4)),cv.MORPH_CLOSE,
                             cv.getStructuringElement(cv.MORPH_ELLIPSE,(13,13)))
    score=np.maximum(score,np.minimum(val-161,(envelope.astype('f')-.5)*96))
    if n>=4610:
        score[:,466:]=-90
    if 4831<=n<=4853:
        score[:,438:]=-90
        score[:,:63]=-90
    if n<4854:
        score[343:]=-90
    del broad,thin,evidence,support,edge,enclosed,envelope,paired,near,far,bank,pale
    C,L,S,_=cv.connectedComponentsWithStats(np.uint8(score>0),8)
    def peak(v):
        r=np.zeros(C,'f')
        np.maximum.at(r,L[score>0],v[score>0])
        return r
    size=S[:,4]
    genuine=(peak(u-high)>42)|(peak(ridge)>10)&(peak(u-us)>17)&(peak(u)>115)
    valid=(size>=2)&(peak(score)>7)&genuine
    valid[0]=True
    score[~valid[L]]=-41
    # Reject isolated paper marks. Keep a limb leaving at the screen edge.
    _,lab,props,_=cv.connectedComponentsWithStats(cv.dilate(np.uint8(score>0),np.ones((7,7),'u1')))
    isolated=(props[:,4]<330)&(props[:,0]>8)&(props[:,0]+props[:,2]<480)
    score[isolated[lab]]=-47
    del L,lab,peak,low,ridge
    # Small static highlights on the headstone disappear under the wrist.
    if n<=4873:
        y,x=np.ogrid[:360,:488]
        marker=(y>=108)&(y<118)&(x>275)&(x<336)
        fixed=marker&(high>127)&(u<184)&(u-high<24)
        score[fixed]=np.minimum(score[fixed],(cost[fixed]-36)*2)
    # The long shin becomes a narrow glint as it bends round the ankle.
    # Re-examine faint streaks along the axis that bisects dark pen lines.
    # In the unlit drawing these are visible right through the grass.
    inkbank=np.minimum(111-u,np.maximum(61-u,b-u-21))
    sweep=np.full_like(u,-255)
    for x,y in ((2,0),(0,2),(1,1),(1,-1),(2,1),(2,-1),(1,2),(-1,2),
                (2,2),(2,-2),(3,0),(0,3),(3,1),(3,-1),(1,3),(1,-3)):
        t=np.minimum(np.roll(inkbank,(y,x),(0,1)),np.roll(inkbank,(-y,-x),(0,1)))
        m=np.maximum(np.roll(u,(y,x),(0,1)),np.roll(u,(-y,-x),(0,1)))
        sweep=np.maximum(sweep,np.minimum(t,u-m-20))
    p=np.minimum.reduce([sweep*2.4,val-86,(u-us-9)*3.6,(cost-11)*4])
    reconnect=cv.dilate(np.uint8(score>5),np.ones((11,11),'u1'))
    # On the drawn-out limb a one-unit shaft can be as dark as its
    # surrounding paper. Use the aligned pair of troughs on either side.
    # The shadow line running through the stone is a separate observation.
    extended=(n in range(4636,4734) or n in range(4735,4832))
    if extended:
        yy,xx=np.ogrid[:360,:488]
        side=xx>215 if n<4734 else xx<263
        strip=side&(yy>=21)&(yy<329)
        weak=np.full_like(u,-255)
        for dx,dy in ((1,0),(0,1),(1,-1),(1,1),(2,0),(0,2),(2,-1),(2,1),(-1,2),(1,2)):
            aa=np.roll(u,(dy,dx),(0,1))
            bb=np.roll(u,(-dy,-dx),(0,1))
            contrast=u-np.maximum(aa,bb)
            near=np.minimum(np.roll(b-u,(dy,dx),(0,1)),np.roll(b-u,(-dy,-dx),(0,1)))
            dark=np.maximum(87-np.maximum(aa,bb),near-22)
            weak=np.maximum(weak,np.minimum.reduce([contrast-8, dark+8,u-(aa+bb)*.5-13]))
        aligned=np.minimum.reduce([weak*3.1,(val-79)*2,(u-us-4)*4,(cost-8)*4])
        map_edge=(yy>106)&(yy<118)&(xx>272)&(xx<337)
        aligned[map_edge]=np.minimum(aligned[map_edge],(cost[map_edge]-21)*4)
        centre=328 if n<4734 else 144
        strip&=~((abs(xx-centre)<27)&(yy<99))
        strip&=~((yy>107)&(yy<119)&(xx>274)&(xx<337))
        p[strip]=np.maximum(p[strip],aligned[strip])
        del weak,aligned,aa,bb,contrast,near,dark,map_edge,strip,side
    # Reconstruct only attached light ridges, never an isolated bright spot.
    for _ in range(8):
        fixed=(reconnect>0)&(p>0)
        score[fixed]=np.maximum(score[fixed],p[fixed])
        reconnect=cv.dilate(np.uint8(score>6),np.ones((9,9),'u1'))
    # Do not reproduce the bright bevel of the stone through an ankle.
    # Its edges lie outside both the new light stroke and the ink behind it.
    y,x=np.ogrid[:360,:488]
    bevel=(x>81)&(x<218)&(y>97)&(y<180)&(high>147)
    through=bevel&(delta<17)&(u-us<22)&(u<200)
    score[through]=np.minimum(score[through],(delta[through]-7)*1.8)
    # Recover a face from the original eye surrounds rather than the
    # contrast of the scenery immediately outside its line.
    if n in range(4611,4615) or n in range(4846,4854):
        z=(x-144)**2+(y-(121 if n<4800 else 124))**2
        inside=(z<17.9**2)&(u>157)
        score[inside]=np.maximum(score[inside],val[inside]-143)
    # The cup of the chin stays separated by the seam of the teeth.
    if 4611<=n<=4614:
        patch=(x>=133)&(x<154)&(y>=133)&(y<=147)
        score[patch]=((a[patch].astype("f")-139.)*1.2)
    if 4868<=n<=4874:
        # The light canopy of the sloping marker is occluded by both fists.
        # Its grey is sometimes higher than that of the fingers themselves.
        cx,cy=[(201,123),(200,127),(187,124),(191,112),(196,95),(198,83),(203,66)][n-4868]
        palm=(abs(x-cx)<17)&(abs(y-cy)<11)
        score[palm]=np.maximum(score[palm],val[palm]-153)
    score=cv.GaussianBlur(score,(3,3),.49)
    del inkbank,sweep,t,m,p,reconnect
    # Disconnected spikes of the paper are not bones. Preserve a tip
    # truncated by a camera edge and genuine narrow interphalangeal strokes.
    _,reg,r,_=cv.connectedComponentsWithStats(np.uint8(score>0))
    areas=r[:,4]
    compact=np.maximum(r[:,2],r[:,3])
    cut=(areas<4)&(compact<=3)
    cut[0]=False
    score[cut[reg]]=-28
    fitted=trace_shafts(score,u,b,n)
    return corrections(fitted,u,b,n,a,val)


def clearances(score,a,n):
    """Keep each hand behind the bent knee and clear of the pelvis."""
    step=n if 4625<=n<=4633 else n-208
    if not 4625<=step<=4633 or step==4628:
        return
    g=a.astype("f")
    ridge=g+.57*(g-cv.GaussianBlur(g,(5,5),.9))

    def free(x,y,r,b,level):
        # An isolated grass ridge can run between two separated limbs.
        # Confirm the absence of a bone on the negative before removal.
        area=np.s_[y:b,x:r]
        view=score[area]
        view[g[area]<level]=-55

    def stripe(x,y,r,b,level):
        # Look across the narrow axis. An outer rim has a dark bank
        # towards the foreground as well as one on the palm side.
        area=np.s_[y:b,x:r]
        line=g[area]
        left=np.minimum(g[y:b,x-1:r-1],g[y:b,x-2:r-2])
        right=np.minimum(g[y:b,x+1:r+1],g[y:b,x+2:r+2])
        edge=np.maximum(left,right)
        read=np.minimum.reduce([(ridge[area]-level)*1.65,
                                (line-edge-6)*3.,(111-edge)*2.])
        view=score[area]
        # Reject isolated responses that end before the stripe can
        # continue into an adjacent scan, away from the touched hand.
        _,label,stats,_=cv.connectedComponentsWithStats(np.uint8(read>0))
        attached=(stats[label,4]>=4)&(stats[label,3]>=3)
        view[attached]=np.maximum(view[attached],read[attached])

    if step==4625:
        stripe(361,200,374,211,116)
        stripe(362,216,370,227,103)
        # At the first appearance a second tip emerges just behind the
        # thigh. The darker strip on each side stops at the same bend.
        if n==4625:
            zone=np.s_[218:224,366:369]
            score[zone]=np.maximum(score[zone],(ridge[zone]-101)*2.)
        # On the rising foot the upper rim is barely brighter than
        # its background. The dark middle crease separates the tips.
        if n==4625:
            tip_reading(g,score,(276,319,304,334))
    if step==4626:
        stripe(368,194,383,207,112)
        stripe(367,211,377,220,102)
        if n==4626:
            zone=np.s_[212:219,369:374]
            score[zone]=np.maximum(score[zone],(ridge[zone]-104)*1.9)
        if n==4834:
            tip_reading(g,score,(277,321,303,334))
    if step==4627:
        # Only the visible ends of the three shafts continue below the
        # edge of the knee, which covers the middle of the fingers.
        stripe(372,204,384,215,106)
        stripe(377,224,383,232,106)
        for area in (np.s_[205:214,372:383],np.s_[224:231,376:383]):
            score[area]=np.maximum(score[area],(ridge[area]-119)*1.8)
    if step==4629:
        free(302,169,310,181,128)
        stripe(369,215,381,235,100)
        if n==4837:stripe(270,215,281,241,117)
        # The inner finger remains a thin pale streak down to the knee.
        # Do not stop on a midtone with darker ink on either side.
        for start,stop,l,r in ((218,241,371,375),(218,236,375,379)):
            area=np.s_[start:stop,l:r]
            cut=(ridge[area]-109)*1.7
            score[area]=np.maximum(score[area],cut)
            recover(score,g,(l,start,r,stop))
        # The free foot pivots down at a different angle from 4628.
        # Read the two converging rims as the shot turns.
        y,x=np.ogrid[289:308,300:321]
        centre=np.interp(y,[289,295,301,307],[316,312,308,305])
        z=np.s_[289:308,300:321]
        inside=(abs(x-centre)<4.4)
        q=score[z]
        q[inside]=np.maximum(q[inside],(ridge[z][inside]-94)*1.86)
    if step==4630:
        # The bright line alongside the hand is stationary grass.
        # A bent leg passes underneath. Keep its top edge unbroken.
        free(349,205,358,222,162)
        free(352,220,359,227,185)
        stripe(359,226,370,246,114)
    if step==4631:
        free(343,165,355,179,137)
        free(348,208,355,225,160)
        stripe(357,217,369,245,114)
    if step==4632:
        stripe(359,214,369,236,112)
        # The small pale streak beside this wrist belongs to the grass.
        # It remains outside both profiles of the sloping finger group.
        score[217:231,349:355]=-62
        free(349,231,355,242,175)
    if step==4633:
        stripe(359,207,374,230,112)


def weak_step(score,a,n):
    """Check the repeat on the dim side of the set, one mark at a time."""
    if n not in (4628,4836):
        return
    # A narrow vertical streak has a bright centre even when the lawn
    # has a higher mean value. Follow the short inner strokes independently
    # to the dark valleys beside them. The outside stroke ends at the knee.
    g=a.astype('f')
    sharpen=g+.52*(g-cv.GaussianBlur(g,(5,5),.83))
    for y0,y1,left,right,minimum in (
            (211,224,374,376,100), (208,233,376,379,97)):
        core=g[y0:y1,left:right]
        y=np.arange(y0,y1)
        trace=core.argmax(1)+left
        crest=g[y,trace]
        banks=np.maximum(np.minimum(g[y,trace-1],g[y,trace-2]),
                         np.minimum(g[y,trace+1],g[y,trace+2]))
        confirmed=(crest>minimum-12)&(crest-banks>7)
        centres=cv.GaussianBlur(trace.astype('f')[:,None],(1,7),1.06)[:,0]
        for row,anchor,ok in zip(y,centres,confirmed):
            if not ok:continue
            j=int(round(float(anchor)))
            score[row,j]=max(score[row,j],54.)
            for k in (j-1,j+1):
                if abs(k-anchor)<1.46:
                    score[row,k]=max(score[row,k],(sharpen[row,k]-minimum-12.)*1.55)
    # A fourth crest resolves between the two long fingers for only
    # a short interval. Its last visible row changes on the return.
    end=223 if n==4628 else 217
    for y in range(209,end):
        j=379+g[y,379:381].argmax()
        left=min(g[y,j-1],g[y,j-2])
        right=min(g[y,j+1],g[y,j+2])
        if min(g[y,j]-left,g[y,j]-right)>8:
            score[y,j]=max(score[y,j],50.)
            if y>=213:
                score[y,j-1]=min(score[y,j-1],-36.)
                score[y,j+1]=min(score[y,j+1],-36.)
    # At both appearances the third rib reaches the breastbone through
    # a narrow crest on row 151. Follow the centre through its troughs.
    seam=np.s_[149:154,329:340]
    score[seam]=np.maximum(score[seam],(sharpen[seam]-88)*2.)
    recover(score,g,(326,149,344,156),False)
    if n==4628:
        zone=np.s_[306:320,296:308]
        y,x=np.ogrid[306:320,296:308]
        edge=(x+.58*(y-304)>302.3)
        score[zone][edge]=np.maximum(score[zone][edge],(sharpen[zone][edge]-94)*1.8)
        return
    # Re-establish the separate shoulders around the jaw in the
    # lower range of the damaged picture. A darker return to the
    # left of the chin is the cheek, above the seam at the collar.
    for l,t,r,b,cut in [(313,115,322,122,88),(299,127,318,135,95),
                        (337,126,357,133,94),(313,134,321,138,96),
                        (336,135,343,139,95),(311,140,346,157,94)]:
        zone=np.s_[t:b,l:r]
        score[zone]=np.maximum(score[zone],(sharpen[zone]-cut)*1.7)
    # The two dark notches on either side of the lower jaw are deeper
    # than the light seam through the teeth. Preserve the short ends.
    score[127:134,317:321]=(sharpen[127:134,317:321]-112)*1.7
    score[127:134,335:340]=(sharpen[127:134,335:340]-104)*1.7
    score[123:127,338:344]=-64
    # The right rib returns to the breastbone just above the widest
    # dark band. Follow the entire arc into the dim right section.
    zone=np.s_[155:161,321:341]
    score[zone]=np.maximum(score[zone],(sharpen[zone]-84)*1.9)
    # The trailing foot turns down diagonally. Stay within the two
    # outside pen lines. The dark interval through its middle survives.
    y,x=np.ogrid[302:324,294:314]
    q=score[302:324,294:314]
    run=(x+.58*(y-304))
    edge=(run>302.5)&(run<313.8)&(y<323)
    value=(sharpen[302:324,294:314]-103)*1.85
    q[edge]=value[edge]
    recover(score,g,(295,305,306,321))


def corrections(fitted,u,b,n,a,val):
    """Resolve the recorded occlusions, returns and local exposure damage."""
    # A line across the top of the marker is stone except where a
    # crossing enters from the rows immediately above or below it.
    if 4638<=n<=4728:
        line=fitted[109:117,274:337]
        for row in range(8):
            l=np.flatnonzero(fitted[108,274:337]>0)
            r=np.flatnonzero(fitted[117,274:337]>0)
            active=np.zeros(63,bool)
            for j in l:
                if len(r) and min(abs(r-j))<=14:
                    dest=r[np.argmin(abs(r-j))]
                    centre=j+(dest-j)*(row+1)/9
                    active|=np.abs(np.arange(63)-centre)<=2.75
                else:active|=np.abs(np.arange(63)-j)<=3
            for j in r:
                if not len(l) or min(abs(l-j))>14:
                    active|=np.abs(np.arange(63)-j)<=3
            line[row,~active]=-70
    # The weak exposure 4703 has block artifacts at the bottom right.
    # The rightmost arm and foot are clear of the compressed corner.
    if n==4703:
        fitted[160:,416:]=-90
    # Four long steps recur with the roles reversed. Re-read the
    # narrowest section separately at each return and around the bevel.
    if 4654<=n<=4717 or 4750<=n<=4813:
        shift=0 if n<4750 else -184
        step=(n-4654)%16
        paths={
            1:[(360,85,404,160,True)],
            3:[(351,32,378,77,True),(292,104,324,151,True)],
            8:[(357,164,402,223,True),(331,320,381,336,False)],
            9:[(352,66,397,151,True)],
            10:[(238,215,272,259,False)],
            11:[(220,178,269,205,False),(274,54,307,139,True)],
            13:[(345,220,379,272,True)],
            14:[(324,95,361,149,True),(351,41,382,115,True)],
        }
        for l,t,r,bottom,vertical in paths.get(step,[]):
            recover(fitted,u,(l+shift,t,r+shift,bottom),vertical)
    if n in (4834,4835):
        # Bottom corner of the print loses contrast just before the
        # inversion. Keep the curled ends on the raised and planted feet.
        if n==4834:recover(fitted,u,(91,309,131,339),False)
        if n==4835:
            patch=fitted[265:281,380:427]
            # The foot below the damaged blocks points to the right.
            # The two little crest lines belong together. Discard the
            # much dimmer tufts immediately above and below them.
            foot=val[265:281,380:427]-139
            _,marks,stats,_=cv.connectedComponentsWithStats(np.uint8(foot>0))
            foot[stats[marks,4]<11]=-50
            patch[:]=foot
    if n in (4775,4791,4807):
        recover(fitted,u,(182,81,212,155))
    if n in (4634,4842):
        tip_reading(u,fitted,(165,320,202,335))
    if n in (4806,4774):
        tip_reading(u,fitted,(345,321,377,337))
    if n==4836:
        recover(fitted,u,(93,119,130,163))
    if n==4685:
        recover(fitted,u,(342,240,368,275))
    if n==4648:
        recover(fitted,u,(346,191,370,244))
    if n==4844:
        recover(fitted,u,(357,194,386,234))
    if n in (4860,4861,4862):
        # The thumb projects horizontally. The other fingers curl down
        # against the shadow side, with extremely little light between.
        box=np.s_[172:204,399:440]
        local=u[box]
        narrow=cv.GaussianBlur(local,(5,5),1.2)
        restored=np.minimum((local-narrow-7)*3,local-70)
        back=cv.dilate(np.uint8(fitted[box]>0),np.ones((11,11),'u1'))
        fitted[box]=np.maximum(fitted[box],np.minimum(restored,back.astype('f')*80-40))
    # The little partner has pale, narrowly drawn fingers on a grey lawn.
    # Read the three fine runs from the wrist down, on both sides.
    if 4740<=n<4834:
        palms=[]
        phase=(n-4750)%16
        if 4750<=n<=4814:
            if phase in (1,2,13,14):palms.append((356,255,384,305))
            if phase in (8,9,10,11):palms.append((264,247,291,302))
        if n==4820:palms.append((274,246,300,298))
        if n==4825:palms.append((343,220,374,280))
        for l,t,r,bot in palms:
            zone=np.s_[t:bot,l:r]
            sub=u[zone]
            crest=sub-cv.GaussianBlur(sub,(5,5),1.16)
            dark=np.minimum(109-sub,b[zone]-sub-13)
            evidence=np.minimum(cv.dilate(dark,np.ones((3,5),'u1')),(crest-9)*2)
            active=(evidence>0)&(sub>95)
            # A streak outside the wrist has no opposing pen line.
            left=np.minimum.reduce([np.roll(sub,j,1) for j in (1,2,3)])
            right=np.minimum.reduce([np.roll(sub,-j,1) for j in (1,2,3)])
            active&=(sub-np.maximum(left,right)>12)
            result=fitted[zone]
            result[active]=np.maximum(result[active],np.minimum(55,evidence[active]*2.2+5))
            recover(fitted,u,(l,t,r,bot))
    if n==4854:
        # Follow the original narrow lids and the opening between jaws.
        y,x=np.ogrid[:360,:488]
        face=(x>=137)&(x<161)&(y>=125)&(y<151)
        fitted[face]=(a[face].astype('f')-140)*1.25
    if 4638<=n<=4733:
        # Free material on a held portion of the top lip.
        band=fitted[110:116,276:337]
        local=cv.dilate(np.uint8((fitted>0)),np.ones((1,5),'u1'))
        flank=(local[108,276:337]>0)|(local[117,276:337]>0)
        band[:,~flank]=-50
    if 4638<=n<=4727:
        # In this high step the foreground cannot touch the far corner.
        fitted[179:,453:]=-62
    if 4834<=n<=4836:
        fitted[:,427:]=-68
    contacts(fitted,u,b,n)
    weak_step(fitted,a,n)
    clearances(fitted,a,n)
    return follow_through(a,release(a,fitted,n),n,b)


PAPER={4761:(285,246,291,251),4795:(379,273,384,278),4799:(362,265,367,269)}


def contacts(fitted,u,b,n):
    """Check the outgoing contacts and small features beside the supports."""
    # Each weak toe is read inside its own low contact band. The
    # negative has a dark crease through the middle of the two tips.
    ground={
        4630:(353,323,382,335),4790:(343,326,376,335),
        4835:(382,267,419,278),4838:(352,324,383,334),
        4840:(350,325,383,335),4841:(352,324,381,335),
    }
    if n in ground:
        tip_reading(u,fitted,ground[n])
        recover(fitted,u,ground[n],False)
    if n==4819:
        patch=fitted[268:289,287:296]
        local=u[268:289,287:296]
        patch[:]=np.maximum(patch,local-109)
    # Keep the paper visible above the shoulders. The narrow cap of the
    # centre stone returns without moving on the middle step.
    if n==4734:
        fitted[109:116,304:323]=-68
    # Exclude glints verified against the set-only projection.
    flicker={4618:(340,142,347,149),4686:(330,156,335,163),
             4790:(288,250,294,258),4812:(112,54,117,61)}
    if n in flicker:
        l,t,r,bot=flicker[n]
        fitted[t:bot,l:r]=-60
    if n in (4783,4803,4809,4815):
        fitted[18:45,100:106]=-60
    if n==4855:
        recover(fitted,u,(175,111,222,145),False)
    # Match the weak trailing split at the exchange of scale. Only the
    # forearm crosses this sliver of the bevel on the ninth lift.
    if n in (4759,4775,4791,4807):
        recover(fitted,u,(190,99,211,148))
    if n==4632:
        recover(fitted,u,(355,202,378,234))
    if n in (4790,4793):
        recover(fitted,u,(360,258,390,298))
    if n in (4634,4842):
        recover(fitted,u,(157,321,203,334),False)
    if n==4774:
        recover(fitted,u,(336,321,379,336),False)
    # Preserve the free background across the hanging wrist.
    if 4611<=n<=4614:
        fitted[225:238,113:121]=-68
        fitted[225:237,350:355]=-68
    if 4846<=n<=4853:
        fitted[227:238,113:119]=-67
    # Traces of the sloping marker stay on the scenery when the hip rises.
    if 4872<=n<=4874:
        l=211 if n<4874 else 214
        mark=np.s_[139:165,l:l+6]
        patch=fitted[mark]
        patch[(u[mark]-b[mark]<21)&(u[mark]<181)]=-48
    # At the enlarged scale some troughs on the paper continue for
    # several samples after the moving line has turned away. Recheck
    # those small regions against the unobstructed paper.
    fixed_marks={
        4630:(336,198,342,204),4704:(304,265,311,274),
        4718:(346,183,350,190),4792:(198,123,203,129),
        4797:(111,75,115,81),4825:(358,219,363,225),
        4836:(312,115,319,120),
    }
    if n in fixed_marks:
        l,t,r,bot=fixed_marks[n]
        fitted[t:bot,l:r]=-66
    if n==4775:
        # The right arm crosses the bevel. A near-vertical crest
        # continues inside a 6-unit corridor through its widest point.
        recover(fitted,u,(192,103,209,143))
    if n in (4632,4752,4779,4790,4793,4829):
        # Check both banks of the descending fingers against the
        # original. The hand may be tilted away from the forearm.
        digits={4632:(357,204,375,234),4752:(280,274,300,296),
                4779:(366,266,389,299),4790:(364,267,383,298),
                4793:(367,263,389,298),4829:(319,290,348,325)}
        l,t,r,bot=digits[n]
        box=np.s_[t:bot,l:r]
        local=u[box]
        banks=np.minimum(115-local,b[box]-local-13)
        paired=np.full_like(local,-200)
        for step in [1,2,3,4]:
            L=np.roll(banks,step,axis=1)
            R=np.roll(banks,-step,axis=1)
            same=np.minimum(L,R)
            same[:,:step]=-30
            same[:,-step:]=-30
            paired=np.maximum(paired,same)
        inside=cv.dilate(np.uint8(fitted[box]>0),np.ones((7,7),'u1'))
        restored=np.minimum.reduce([(local-96)*1.6,paired*2,(inside.astype('f')-.5)*88])
        fitted[box]=np.maximum(fitted[box],restored)
    if n in (4736,4829,4842):
        box={4736:(307,323,330,335),4829:(328,304,352,323),4842:(354,322,386,337)}[n]
        tip_reading(u,fitted,box)
    # These highlights fall outside the wrist on the registered
    # returns. Inspect the adjoining tips again after excluding them.
    if n in PAPER:
        l,t,r,bottom=PAPER[n]
        fitted[t:bottom,l:r]=-70
    if n==4873:
        fitted[111:116,321:326]=-63
        fitted[148:164,212:218]=-63
    if n==4836:
        # The damage continues on the right in the next exposure. Use
        # this skull's own black sockets and forehead to estimate its
        # local range. The left head has already recovered. Do not
        # transfer the shape or position of the preceding drawing.
        patch=u[92:137,305:353]
        low,high=np.percentile(patch,[2,98])
        local=(patch-float(low))*float(205/(high-low))+14.
        tone=local+.55*(local-cv.GaussianBlur(local,(5,5),.92))
        sy,sx=np.ogrid[92:137,305:353]
        bounds=(sx>=311)&(sx<=346)&(sy<137)
        crown=fitted[92:137,305:353]
        top=(sy<=116)&bounds
        chin=(sy>=114)&(sy<137)&(sx>=317)&(sx<342)
        crest=tone-129
        # Only the crest that returns to the brow on the two outside
        # edges is the forehead. The pale patch beyond it belongs to sky.
        _,islands,stats,_=cv.connectedComponentsWithStats(np.uint8((crest>0)&top))
        broad=islands[11,24]
        if not broad or stats[broad,4]<200:
            raise ValueError("Missing right brow")
        crest[top&(islands!=broad)&(sy<107)]=-52
        crown[top]=crest[top]
        crown[chin]=np.maximum(crown[chin],tone[chin]-114.)
        crown[chin&(tone<81)]=-56
        # Preserve the underside of the jaw above the collar.
        bottom=np.s_[130:137,319:338]
        fitted[bottom]=tone[38:45,14:33]-116.
    return examine_face(fitted,u,n)


def selected(folder):
    # At 4835 the supplied copy loses the texture of both dancers and
    # the lawn. The corresponding clear step at 4627 provides evidence
    # of the same two poses. Restore only streaks supported at 4835.
    clear=None
    for n, a in pictures(folder):
        if n==4627:
            clear=a
        if n==4835:
            if clear is None: raise ValueError("No earlier step")
            fused=normalize(a)
            prior=normalize(clear)
            evidence=cv.blur(np.abs(fused-prior),(5,5))
            confidence=np.maximum(.75,np.clip((evidence-15)*.055,0.,.91))
            # Keep the shape of both skulls, the new jaw alignment
            # and the boundaries of the lifted feet on the actual plate.
            a=np.uint8(np.clip(fused+(prior-fused)*confidence,0.,255.))
        yield n,a


def runs(x):
    bounds = np.where(np.diff(np.r_[0,x,0]))[0].reshape(-1,2)
    return [[int(k),int(m)] for k,m in bounds]


def census(n, a, score):
    """Record the count and order of resolved marks on both sides.

    Orthogonal scans distinguish a split hand from the same hand turned
    edge on. Opaque overlaps terminate runs. Do not infer hidden digits.
    """
    xx = np.arange(488)[None,:]
    yy = np.arange(360)[:,None]
    own = np.broadcast_to(parts(n,xx,yy),a.shape)
    full = {}
    for k,name in enumerate(("first","second","third","fourth","grip")):
        focus = (own==k)&(score>0)
        if not focus.any():
            continue
        rows = np.nonzero(focus.any(1))[0]
        cols = np.nonzero(focus.any(0))[0]
        def span(f,coords):
            result=[]
            for j in coords:
                segments = runs(f[j])
                result.append([int(j),len(segments),*segments])
            return result
        # Count each separately readable stroke, then the returns between
        # strokes. Start/stop coordinates retain their widths and spacings.
        full[name] = dict(rows=span(focus,rows), columns=span(focus.T,cols))
    return dict(drawing=n, profiles=full)


def repeat(n):
    if n==4609: return 4608
    if 4612<=n<=4614: return 4611
    if 4670<=n<=4717: return 4654+(n-4654)%16
    if 4766<=n<=4813: return 4750+(n-4750)%16
    if 4831<=n<=4842: return n-208
    return n


def inspect(folder,target):
    plate=still(folder)
    summary=[]
    with target.open("xb") as raw, gzip.GzipFile(filename="",mode="wb",fileobj=raw,mtime=0) as history:
        for n,a in selected(folder):
            s=foreground(a,plate,n)
            record=census(n,a,s)
            record["compare_with"]=repeat(n)
            history.write((json.dumps(record,separators=(",",":"))+"\n").encode())
            summary.append((n,[(name,len(p["rows"])) for name,p in record["profiles"].items()]))
    print("Optical inventory",len(summary),summary[0],summary[-1],flush=True)


def reduce_loop(path):
    # Refine the high-resolution ring at the mid-width of the sampling cell.
    p=path[:,0,:].astype('f')
    if len(p)<7:return
    cloud=(p*6+(np.roll(p,1,axis=0)+np.roll(p,-1,axis=0))*4+np.roll(p,2,axis=0)+np.roll(p,-2,axis=0))/16.
    v=np.roll(cloud,-1,axis=0)-np.roll(cloud,1,axis=0)
    outer=np.column_stack((-v[:,1],v[:,0]))
    cloud+=.5*outer/np.maximum(.1,np.sqrt((outer**2).sum(1,keepdims=True)))
    cloud=cv.approxPolyDP(cloud,.57,True)[:,0,:]
    if len(cloud)<3:return
    return (cloud+.5)*.25


def isolate(score,n):
    keep=np.uint8(cv.resize(score,None,fx=4,fy=4,interpolation=cv.INTER_CUBIC)>0)
    cs,H=cv.findContours(keep,cv.RETR_TREE,cv.CHAIN_APPROX_NONE)
    paths=[]
    owners={}
    for i,c in enumerate(cs):
        if cv.contourArea(c)<22:continue
        p=reduce_loop(c)
        if p is None:continue
        # All the openings of a region go with the region in an isolation.
        parent=H[0,i,3]
        x,y=p.mean(0)
        owner=owners.get(parent,int(parts(n,x,y)))
        owners[i]=owner
        paths.append((owner,p))
    return paths


def flow(a,b):
    """Estimate material movement from both sides of a turn.

    Do not send optical samples to the renderer. Only the measured
    displacement of each control point survives the notebook.
    """
    return cv.calcOpticalFlowFarneback(a,b,None,.55,5,23,5,7,1.5,0)


def study_field(score):
    pale = np.clip(score*4.+124.,0.,248.).astype("u1")
    pale[score < -12] = 0
    return cv.GaussianBlur(pale,(5,5),1.05)


def overhead_reach(n, velocity, sign):
    # The high wrist moves farther in one exposure than a local displacement
    # estimate can follow. Interpolate the arm around the shoulder instead.
    # These are broad joint measurements, not a substitute for the fingers.
    rise = [
        (4846,297,60,320,102,308,151),
        (4847,322,71,292,110,305,149),
        (4848,301,88,266,109,304,146),
        (4849,281,58,267,102,303,144),
        (4850,258,46,256,102,301,139),
        (4851,209,39,247,99,292,138),
        (4852,161,52,225,102,280,136),
        (4853,139,80,215,104,271,137),
        (4854,143,106,219,111,270,136),
        (4855,182,116,230,139,278,143),
        (4856,209,134,253,145,292,141),
        (4857,237,164,267,141,306,138),
    ]
    if min(n,n+sign)<rise[0][0] or max(n,n+sign)>rise[-1][0]:
        return
    source=np.array(rise[n-4846][1:],dtype='f').reshape(3,2)
    target=np.array(rise[n+sign-4846][1:],dtype='f').reshape(3,2)
    y,x=np.arange(360,dtype="f")[:,None],np.arange(488,dtype="f")[None,:]
    closest=np.full((360,488),1e4,dtype='f')
    # A hard selection through the wrist gives neighbouring knots
    # incompatible velocities. Blend the reach into the measured
    # movement before projecting either side of a contour.
    limit=105. if n<4854 else 129.
    span=22. if n<4854 else 31.
    above=np.clip((limit-y)/span,0.,1.)
    beside=np.clip((x-168.)/57.,0.,1.)
    free=np.maximum(above,beside)
    correction=np.zeros_like(velocity)
    for k in range(2):
        start,end=source[k:k+2]
        dx,dy=end-start
        t=np.clip(((x-start[0])*dx+(y-start[1])*dy)/(dx*dx+dy*dy),0.,1.)
        d=np.hypot(x-start[0]-t*dx,y-start[1]-t*dy)
        active=(d<closest)&(d<44)&(free>0)
        closest[active]=d[active]
        alpha=np.clip((44.-d[active])/24.,0.,1.)*free[active]
        if k==1:alpha*=np.clip((.96-t[active])*1.7,0,1)
        phase=t[active]
        if k==0:
            phase=np.clip((phase-.19)/.81,0.,1.)
        for axis in range(2):
            delta=target[:,axis]-source[:,axis]
            aimed=delta[k]*(1-phase)+delta[k+1]*phase
            correction[:,:,axis][active]=(aimed-velocity[:,:,axis][active])*alpha
    velocity+=cv.GaussianBlur(correction,(29,29),5.1)


def bend(n, own, other, sign):
    vector=flow(own,other)
    # Suppress small inconsistencies between opposite edges of a shaft.
    velocity=cv.GaussianBlur(vector,(13,13),3.1)
    np.clip(velocity,-55,55,out=velocity)
    velocity[np.abs(velocity)<.15]=0.
    if (n==4608 and sign>0) or (n==4609 and sign<0):
        velocity[:,:421]=0
    if 4611<=n<=4614 and 4611<=n+sign<=4614:
        velocity[:]=0
    if 4846<=n<=4853 and 4846<=n+sign<=4853:
        velocity[109:,:193]=0
    # The blow on the crown starts a new orientation, then the crown
    # compresses against the floor before the rebound. Lock only the
    # sole contact, never the moving mouth above it.
    if 4862<=n<=4870 and 4862<=n+sign<=4870:
        velocity[321:339,166:231,1]*=np.linspace(1.,0.,18,dtype='f')[:,None]
    overhead_reach(n,velocity,sign)
    return velocity


def sample(p,vec):
    return cv.remap(vec,(p[:,None,:]-.5).astype('f'),None,cv.INTER_LINEAR,
                    borderMode=cv.BORDER_REPLICATE)[:,0,:]


def keep_order(path, speed, travel):
    """Stop neighbouring knots folding over each other during a swing.

    The edge can shorten or rotate but its two knots must keep their
    order along the photographed tangent. Apply equal and opposite
    corrections along that tangent only. The original pose and the
    mean travel of this contour stay exactly where they were.
    """
    if travel<=0:
        return
    edge=np.roll(path,-1,axis=0)-path
    length2=np.maximum(np.sum(edge*edge,axis=1),.0001)
    for _ in range(200):
        change=np.roll(speed,-1,axis=0)-speed
        along=np.sum(edge*change,axis=1)*travel/length2
        bad=np.nonzero(along<-.80)[0]
        if len(bad)==0:
            return
        difference=((along[bad]+.60)*(.46/travel))[:,None]*edge[bad]
        speed[bad]+=difference
        speed[(bad+1)%len(speed)]-=difference
    raise ValueError("Check the order of wrist and contour knots")


def guide(layer,paths,n,back,front,times):
    records=[]
    for tag,path in paths:
        v,w=sample(path,back),sample(path,front)
        # No internal wobble of a fingertip, tooth or pupil relative
        # to the parent material when the rest of the shape is rigid.
        if np.ptp(path,axis=0).max()<12:
            v[:]=v.mean(0);w[:]=w.mean(0)
        else:
            keep_order(path,v,times.get((n,-1),0.))
            keep_order(path,w,times.get((n,1),0.))
        data=np.column_stack([path,v,w])
        records.append(struct.pack('<BBH',layer,tag,len(path))+
                       np.rint(data*64).astype('<i2').tobytes())
    return records


def interior(score,a,plate,n):
    light=np.uint8(score>0)
    u=normalize(a)
    # Underpaint only the surviving dark spaces, not a hull spanning two actors.
    # Fat black areas under the last ribs need a wider search than tooth gaps.
    closed=cv.morphologyEx(light,cv.MORPH_CLOSE,cv.getStructuringElement(cv.MORPH_ELLIPSE,(23,23)))
    near=cv.GaussianBlur(light.astype("f"),(39,39),7)
    ink=np.minimum(63-u,(closed.astype('f')-.5)*130)
    ink=np.minimum(ink,(near-.135)*430)
    near_bone=cv.dilate(light,np.ones((5,5),'u1'))
    faint=np.minimum(85-u,(near_bone.astype('f')-.5)*96)
    ink=np.maximum(ink,np.minimum(faint,(near-.105)*430))
    # A continuous pen follows the outer contour. Keep the substantial
    # black pockets, including the dark base below the lowest ribs.
    ink=np.minimum(ink,2.5-score)
    if n<4874:
        ink=np.minimum(ink,np.maximum(plate-u-8,31-u)*2.5)
    ink=cv.GaussianBlur(ink,(3,3),.66)
    # Pen outlines belong to the enamel itself. Keep only substantial
    # cavities here, for the chest, sockets and teeth.
    count,label,stats,_=cv.connectedComponentsWithStats(np.uint8(ink>0))
    # Dark openings fully enclosed by pale material keep their own ink.
    good=stats[:,4]>=19
    _,bodies,bb,_=cv.connectedComponentsWithStats(np.uint8(score<=0))
    holes=(bb[:,4]<198)&(bb[:,4]>1)
    holes[0]=False
    good[0]=True
    ink[~good[label]]=-36
    ink[holes[bodies]]=48
    # The lower dark line is visible on the side of the foot where
    # the exposed bone narrows to a glint. Keep the crease intact.
    pen={4632:(356,201,375,231),4634:(164,319,205,335),4736:(304,319,330,338),
         4752:(278,269,300,296),4775:(189,103,207,147),
         4779:(366,266,389,299),4790:(360,267,384,300),
         4793:(366,260,388,301),4829:(319,290,351,326),
         4842:(345,320,389,337),4852:(352,166,380,208)}
    if n in pen:
        x,y,r,t=pen[n]
        zone=np.s_[y:t,x:r]
        envelope=cv.morphologyEx(light,cv.MORPH_CLOSE,
                                  cv.getStructuringElement(cv.MORPH_ELLIPSE,(9,11)))
        support=np.minimum(115-u[zone],(envelope[zone].astype('f')-.5)*128)
        ink[zone]=np.maximum(ink[zone],support)
    # These two separate dark pieces are lawn visible beyond the
    # contour. They do not attach to the pelvis or shin.
    if n==4594:
        ink[121:139,197:206]=-77
        ink[138:143,196:203]=-77
    if n in (4596,4597,4598,4599,4600,4601,4602):
        # The wrist passes from the front edge to the darker side of
        # the stone. The original dark bank continues under the fist.
        top=115 if n>=4598 else 136
        region=np.s_[top:185,128:222]
        close=cv.morphologyEx(light,cv.MORPH_CLOSE,cv.getStructuringElement(cv.MORPH_ELLIPSE,(7,7)))
        ink[region]=np.maximum(ink[region],np.minimum(107-u[region],(close[region].astype('f')-.5)*98))
    if n==4836:
        # Only the original dark pockets inside the face take ink.
        # Find their support on the full camera so no edge can coincide
        # with the border of a local measurement.
        section=np.s_[103:135,311:346]
        envelope=cv.morphologyEx(light,cv.MORPH_CLOSE,
                                  cv.getStructuringElement(cv.MORPH_ELLIPSE,(13,13)))
        cavities=np.minimum(-score[section],(envelope[section].astype("f")-.5)*125)
        ink[section]=np.maximum(ink[section],np.minimum(cavities,(104-u[section])*3))
    if n==4630:
        ink[197:204,335:343]=-60
    if n==4720:
        ink[150:164,311:314]=-60
    if n in PAPER:
        l,t,r,bottom=PAPER[n]
        ink[t:bottom,l:r]=-70
    return cv.GaussianBlur(ink,(3,3),.58)


def measure(folder):
    plate = still(folder)
    fixed = {}
    for n, a in selected(folder):
        if n in (4615,4854): fixed.clear()
        scores = foreground(a,plate,n)
        shadow = interior(scores,a,plate,n)
        # Only the exposed foot at the right changes under the first
        # two-frame hold. The second, longer hold belongs to both dancers.
        if n==4608:fixed[4608] = scores.copy(),shadow.copy()
        if n==4609:
            for surface,hold in zip((scores,shadow),fixed.pop(4608)):
                surface[:,:425] = hold[:,:425]
        if n==4611:fixed[n] = scores,shadow
        if 4612<=n<=4614: scores,shadow = fixed[4611]
        if n==4846:fixed[n] = scores.copy(),shadow.copy()
        if 4847<=n<=4853:
            for surface,hold in zip((scores,shadow),fixed[4846]):
                surface[103:,:203] = hold[103:,:203]
        yield n, scores, shadow, study_field(scores)


def make(folder,path):
    times={}
    with (folder / "timeline.csv").open() as table:
        for row in csv.DictReader(table):
            if row["ownership"]!="owned":continue
            j=int(row["source_drawing"])
            duration=int(row["film_stop"])-int(row["film_start"])
            for step in range(1,duration):
                u=step/duration
                if u>.5 and j not in (4853,4867):
                    times[j+1,-1]=1-u
                else:
                    times[j,1]=u
    stream=iter(measure(folder))
    source=next(stream)
    back=np.zeros((360,488,2),'f')
    offsets=[0]
    with path.open('xb') as out:
        out.write(b'ARCLIFT1')
        out.write(bytes(4*(STOP-BEGIN+2)))
        first=out.tell()
        while source is not None:
            n,scores,shadow,study=source
            following=next(stream,None)
            if following:
                front=bend(n,study,following[3],1)
            else:
                front=np.zeros_like(back)
            regions=guide(0,isolate(shadow,n),n,back,front,times)
            regions+=guide(1,isolate(scores,n),n,back,front,times)
            out.write(struct.pack('<IH',n,len(regions)))
            out.write(b''.join(regions))
            offsets.append(out.tell()-first)
            del front,source,shadow,scores
            if following:
                back=bend(n+1,following[3],study,-1)
            if (n-BEGIN)%50==0:print(n,len(regions),offsets[-1],flush=True)
            source=following
        out.seek(8)
        out.write(np.array(offsets,dtype='<u4').tobytes())
    print(path.name,path.stat().st_size,flush=True)
    with path.open('rb') as f:
        print(hashlib.file_digest(f,'sha256').hexdigest())
    check=14695981039346656037
    with path.open('rb') as f:
        for buf in iter(lambda:f.read(65536),b''):
            for byte in buf:
                check=((check^byte)*1099511628211)&0xffffffffffffffff
    print(hex(check))

if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--packet",type=Path,required=True)
    parser.add_argument("--out",type=Path,required=True)
    parser.add_argument("--inventory",action="store_true")
    args=parser.parse_args()
    if args.inventory:
        inspect(args.packet,args.out)
    else:
        make(args.packet,args.out)
