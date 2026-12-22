"""Survey the four runs from the owner's private shot. Never used by the player."""
from __future__ import annotations

import argparse
from dataclasses import dataclass,replace
import hashlib
from pathlib import Path
import struct
import subprocess
import tempfile

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
PLANE_SHA = "10f2f69b2e0d5a6fdbf752ea0e63f3821f43be069d854be6750a357ffb74a2e4"
NAMES = ("first", "third", "fourth", "second")
ATTITUDES = ("peek", "edge", "free", "splay", "fist", "grip", "hip")
# Index zero is the dome. Then two arms, costal arch, two legs.
FLIP = [0, 5,6,7,8, 1,2,3,4, 9, 14,15,16,17, 10,11,12,13]


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream,"sha256").hexdigest()


def decode(packet, dest):
    if digest(packet/"original.mkv") != "cea970a3258896f54500d03f5230cd20c643dd4283968400147def4eb17424c2":
        raise ValueError("Unmatched quartet source")
    subprocess.run(["ffmpeg","-nostdin","-n","-v","error","-threads","1",
        "-filter_threads","1","-filter_complex_threads","1","-i",packet/"original.mkv",
        "-an","-pix_fmt","gray","-fps_mode","passthrough","-threads","1",
        "-f","rawvideo",dest],check=True,timeout=40)
    if digest(dest)!=PLANE_SHA:
        raise ValueError("Unmatched camera samples")


@dataclass
class Pose:
    key: int
    scale: float
    face: float
    tilt: float
    turn: float
    hand: str
    p: np.ndarray

    def mirror(self):
        p=self.p[FLIP].copy()
        p[:,0]=np.where(p[:,1]==0,0,488-p[:,0])
        return replace(self,p=p,face=-self.face,tilt=-self.tilt,turn=-self.turn)


def seeds(path):
    result={}
    for line in path.read_text().splitlines():
        a=line.partition("#")[0].split()
        if not a:
            continue
        if a[0].startswith(":"):
            n=int(a[0][1:])
            result.setdefault((n,"ribs"),[]).append(np.asarray(a[1:],float).reshape(-1,2))
            continue
        if a[0].startswith("@"):
            n,lane,j=int(a[0][1:]),int(a[1]),int(a[2])
            result[n,lane,"fix"]=(j,np.asarray(a[3:],float).reshape(-1,2))
            continue
        k=int(a[0].strip("i"))
        p=np.asarray(a[2:4]+a[8:],float).reshape(18,2)
        result[k,a[0].startswith("i")]=Pose(k,int(a[1])/100,int(a[4])/100,int(a[5]),
                                              int(a[6])/100,a[7],p)
    return result


def key(n):
    """Expose the held pose until the actual release drawing.

    The advancing quartet reuses cells on different backgrounds. The second
    recovery skips a beat relative to the first. 3975 is look-ahead only.
    """
    if n < 3725:
        for a,b in ((3661,3667),(3677,3683),(3693,3699),(3709,3719)):
            if a<=n<b:
                return a
        return n-(n-3653)%2
    if 3757<=n<3770:
        return 3757
    if 3773<=n<3782:
        return 3773
    if 3785<=n<3846:
        base=3785+(n-3785)%8
        return base-1 if base in (3786,3790) else base
    if 3957<=n<3974:
        return 3902+(n-3958)%8
    if 3910<=n<3957:
        n-=64
    if 3869<=n<=3885:
        return 3853+(n-3853)%16
    return 3892 if n==3893 else n


def match(src,dst,p,guess,side,search,weight):
    """Subpixel local registration of a single pin. Reject noise and distant matches."""
    x,y=np.rint(p).astype(int)
    ox,oy=np.rint(guess).astype(int)
    rx,ry=search
    x0=max(0,-ox,x-side)
    y0=max(0,-oy,y-side)
    x1=min(488,488-ox,x+side)
    y1=min(360,360-oy,y+side)
    if min(x1-x0,y1-y0)<6:
        return guess.copy(),0.
    a,b=max(0,x0+ox-rx),max(0,y0+oy-ry)
    c,d=min(488,x1+ox+rx),min(360,y1+oy+ry)
    ref=src[y0:y1,x0:x1]
    scores=cv.matchTemplate(dst[b:d,a:c],ref,cv.TM_CCOEFF_NORMED)
    yy,xx=np.ogrid[b-y0:b-y0+scores.shape[0],a-x0:a-x0+scores.shape[1]]
    v=scores-weight*(((xx-guess[0])/rx)**2+((yy-guess[1])/ry)**2)
    j,i=np.unravel_index(np.argmax(v),scores.shape)
    def peak(u,k):
        if k==0 or k==len(u)-1:
            return 0
        l,m,r=u[k-1:k+2]
        return .5*(r-l)/max(2*m-l-r,1e-5)
    z=np.array([i+a-x0+peak(v[j,:],i),j+b-y0+peak(v[:,i],j)])
    return z,float(scores[j,i])


def contrast(img):
    return cv.subtract(img,cv.GaussianBlur(img,(15,15),2.5),dtype=cv.CV_32F)


def register(a,b,pose,guess,early):
    """Neighbouring dancers share the action but have independent offsets and proportions."""
    p=pose.p
    if pose.key==3653:
        return replace(pose,p=np.where(p[:,1:]>0,p+guess,p)),1.
    search=(23,8) if early else (8,6)
    root,confidence=match(a,b,p[0]+[0,4],guess,int(25*pose.scale),search,.08)
    if confidence<.30:
        root=guess
    joints=np.zeros_like(p)
    for j,z in enumerate(p):
        if z[1]:
            prior=root if early else (.45*root+.55*guess)
            r=int(21*pose.scale if j in (0,9) else max(8,14*pose.scale))
            delta,q=match(a,b,z,prior,r,(8,8) if early else (6,6),.16)
            joints[j]=z+prior+(delta-prior)*np.clip((q-.32)*2.6,0,1)
    return replace(pose,p=joints),confidence


def survey(raw,seeds):
    for n in range(3653,3976):
        k=key(n)
        for lane in range(4):
            inner=lane in (1,2)
            if inner and n<3685:
                continue
            first=k-32 if inner and k<3709 else k
            pose=seeds[first,inner and 3709<=k<=3756]
            early=k<3757
            flip=lane>1 and (early or 3770<=k<=3784)
            if flip:
                pose=pose.mirror()
            if early:
                dx=-16 if flip else 0
            elif flip:
                dx=-14 if lane==2 else 104
            else:
                dx=(-119,0,127,245)[lane]
            if n==first and dx==0:
                yield n,lane,pose,1.
                continue
            ref=raw[first-3641]
            dst=raw[n-3641]
            if flip:
                ref=ref[:,::-1]
            measured,q=register(contrast(ref),contrast(dst),pose,np.array([dx,0.]),early)
            if (k,lane,"fix") in seeds:
                j,points=seeds[k,lane,"fix"]
                measured.p[j:j+len(points)]=points
            yield n,lane,measured,q
def norm(v):
    return np.sqrt((v*v).sum(-1))


def unit(v):
    return v/np.maximum(norm(v)[...,None],1.e-6)


def normal(v):
    return np.stack([-v[...,1],v[...,0]],-1)


def project(img,xy):
    return cv.remap(img,(xy-.5).astype("f"),None,cv.INTER_LINEAR,
                    borderMode=cv.BORDER_REPLICATE).astype(float)


def outline(img,p,reach=2.8,dark=False,closed=True,slack=1.4):
    """Fit an editable outline to the normal light-to-ink transition.

    'p' is a clockwise chain of named landmarks. There is a separate
    normal on either side of the jaw, each socket, and each rib space.
    A prior keeps a neighbouring contour from stealing a pin at contact.
    """
    q=np.asarray(p,float)
    tang=np.roll(q,-1,0)-np.roll(q,1,0)
    if not closed:
        tang[0],tang[-1]=q[1]-q[0],q[-1]-q[-2]
    directions=-normal(unit(tang))
    t=np.arange(-reach-1,reach+1.01,.25)
    cross=q[:,None,:]+directions[:,None,:]*t[None,:,None]
    luma=project(img,cross)
    score=(luma[:,:-8]-luma[:,8:])*(-1 if dark else 1)
    score-=np.square(t[None,4:-4]/slack)*18
    score*=.047
    score=np.exp(score-score.max(axis=1,keepdims=True))
    score/=score.sum(axis=1,keepdims=True)
    change=score@t[4:-4]
    change=.78*change+.11*(np.roll(change,-1)+np.roll(change,1))
    return q+directions*change[:,None]


def oriented(origin,axis,x,y):
    return origin+np.asarray(x)[...,None]*axis+np.asarray(y)[...,None]*normal(axis)


def find_bones(img,pose):
    """Shaft widths, bend and joint corrections sampled on each limb."""
    scale=pose.scale
    p=pose.p.copy()
    # Turn the support point, never the wrist or toe, into the parent of both shafts.
    measure=[]
    moves=np.zeros_like(p)
    weights=np.zeros_like(p[:,0])
    for j in (1,2,5,6,10,11,14,15):
        a,b=p[j:j+2]
        d=b-a
        length=norm(d)
        arm=j<10
        radius=(1.95 if arm else 2.15)*scale
        radius=max(.9,radius)
        if not a[1] or not b[1] or length<10*scale:
            measure.append([0.,radius,radius])
            continue
        v=normal(unit(d))
        ts=np.linspace(.16,.84,13)
        pos=a+ts[:,None]*d
        offs=np.arange(-6.,6.01,.25)
        vals=project(img,pos[:,None,:]+offs[None,:,None]*v)
        # Both dark edges must support the section. Check the inner
        # strip, so a single film scratch cannot replace a light bone.
        best=np.full((len(ts),),-1000.)
        dx=np.zeros_like(best)
        rr=np.zeros_like(best)
        for r in range(max(3,round(4*radius)-3),round(4*radius)+4):
            stop=24-r-3
            ids=np.arange(-stop,stop+1)
            view=vals[:,24+ids]
            ink=(vals[:,24+ids-r-3]+vals[:,24+ids+r+3])*.5
            crown=(vals[:,24+ids-r+2]+vals[:,24+ids+r-2])*.5
            quality=.42*view+.58*crown-ink-.34*ids**2-3.3*(r-4*radius)**2
            take=quality.argmax(axis=1)
            val=quality[np.arange(len(ts)),take]
            win=val>best
            dx[win]=ids[take[win]]*.25
            rr[win]=.25*r
            best[win]=val[win]
        wt=np.clip(best/90,0,1)
        basis=np.stack([1-ts,ts,4*ts*(1-ts)],axis=1)
        result=np.linalg.solve(basis.T@(wt[:,None]*basis)+np.diag([.55,.55,1.3]),
                               basis.T@(wt*dx))
        for endpoint in (0,1):
            moves[j+endpoint]+=v*result[endpoint]
            weights[j+endpoint]+=np.abs(v[0])**2+np.abs(v[1])**2
        widths=[]
        for h in (np.s_[:7],np.s_[6:]):
            widths.append((radius*2+np.dot(rr[h],wt[h]))/(2+wt[h].sum()))
        measure.append([result[2],*widths])
    p+=moves/np.maximum(weights,1)[:,None]
    return replace(pose,p=p),np.asarray(measure)


def skull(img,pose):
    """Two independent apertures and a jaw in the frame of the cranium."""
    yaw=pose.face
    turn=abs(yaw)
    angle=np.deg2rad(pose.tilt)
    s=max(.57,pose.scale)
    axis=np.array([np.cos(angle),np.sin(angle)])*s
    def place(pts):
        x,y=np.asarray(pts).T
        return oriented(pose.p[0],axis,x,y)
    # The side with the cheek point changes width before the nose swings.
    w=16.8+3.8*turn
    h=16.2-1.4*turn
    bridge=12.5*yaw
    chin=10.4*yaw
    width=10.4-.55*turn
    edge=max(chin+width,w-1.)
    left=min(chin-width,1.-w)
    dome=place([(left,9),(-w,4),(-w,-1),(-.87*w,-.53*h),(-.55*w,-.86*h),
            (-.16*w,-h),(.22*w,-h),(.61*w,-.82*h),(.9*w,-.46*h),(w,-.06*h),
            (w,5),(edge,9.3),(chin+width,12.5),(chin+width-.2,17.5),
            (chin+width-1.,23),(chin+6,26),(chin,27),(chin-6,26),
            (chin-width+1,23),(chin-width,18),(chin-width,12)])
    shell=outline(img,dome,3.75,slack=2.25)
    eyes=[]
    for side in (-1,1):
        # The distant aperture narrows next to the turning nose. Its
        # inner corner and outside brow are still separate landmarks.
        far=max(0,side*yaw)
        x=bridge+side*(7.2-2.6*far)
        y=3.75+.52*turn
        rx=6.25-2.55*far
        ry=5.05-.48*far
        coords=np.array([[-1,-.4],[-.62,-.84],[.37,-1],[.92,-.68],
                         [1,.05],[.7,.68],[.18,1],[-.46,.65]])
        coords[:,0]=x+side*rx*coords[:,0]
        coords[:,1]=y+ry*coords[:,1]
        if side<0:
            coords=coords[::-1]
        eyes.append(outline(img,place(coords),2.5,True,slack=1.55))
    nx=bridge+.65*yaw
    nose=outline(img,place([(nx-.25,4.3),(nx+2.6,7),(nx+5.1-turn,11.7),
        (nx+3,13.55),(nx,13.1),(nx-3,13.55),(nx-5.1+turn,11.9),(nx-2.6,7)]),
        1.75,True,slack=1.0)
    # At three-quarter view the little far socket and the nasal wedge
    # project onto one another unless their shared rim is protected.
    if turn>.37:
        for rim in eyes:
            for j,tip in enumerate(nose):
                if cv.pointPolygonTest(rim.astype('f'),tuple(tip),True)>-.7*s:
                    mid=nose.mean(axis=0)
                    for q in np.linspace(.1,.92,12):
                        z=tip+(mid-tip)*q
                        if cv.pointPolygonTest(rim.astype('f'),tuple(z),True)<=-.7*s:
                            nose[j]=z
                            break
    # Measure dark separators along the bite. Keep their fitted positions,
    # not an evenly ruled comb. Grain alone cannot create a vertical mark.
    x=np.arange(-10.,10.1,.25)
    y=np.arange(10.,25.01,.5)
    X,Y=np.meshgrid(x+chin,y)
    f=project(img,oriented(pose.p[0],axis,X,Y))
    mid=f[:,10:-10]
    # A nose sitting low can be darker than the actual tooth line. The
    # bite is a horizontal trough with light enamel above AND below it.
    trough=(mid[:-12]+mid[12:])*.5-mid[6:-6]
    valley=np.argmax(trough.mean(1)+.25*mid[6:-6].std(1)-1.85*np.square(y[6:-6]-16.8))
    contact=y[valley+6]
    profile=f[abs(y-contact)<2.65].mean(0)
    ids=np.where((profile[1:-1]<profile[2:])&(profile[1:-1]<=profile[:-2]))[0]+1
    candidates=[]
    for i in ids:
        strength=min(profile[max(i-11,0):i+1].max(),profile[i:i+12].max())-profile[i]
        if strength>max(6.,11*s) and abs(x[i])<8.85:
            candidates.append((strength,i))
    picks=[]
    for strength,i in sorted(candidates,reverse=True):
        if len(picks)<5 and all(abs(i-q)>=10 for q in picks):
            picks.append(i)
    marks=[x[j] for j in sorted(picks)]
    bite=place([(chin-width+1.55,contact-.23),(chin+width-1.55,contact-.23)])
    return np.vstack([shell,*eyes,nose,bite]),marks
def chest(img,pose):
    p,s=pose.p,pose.scale
    # During the very first side exposure only one shoulder clears
    # the slab. No hidden forearm or ribs are drawn on the slab itself.
    if pose.key==3667:
        a=p[0]+[-np.sign(pose.face)*13,-1]
    else:
        a=(p[1]+p[5])*.5
    b=p[9]
    # During a shrug the clavicles rise above the rib cage.
    a=a+unit(b-a)*max(0.,norm(b-a)-46*s)
    # In the side lean the shoulder is foreshortened under the jaw,
    # whereas the sternum stays over the pelvis. Preserve that overlap.
    if pose.key in (3772,3773,3782):
        a[0]-=pose.turn*7
    d=b-a
    across=-normal(unit(d))*s
    turn=pose.turn
    # Top ring through arch. The near sternum swings ahead of the spine.
    def place(z):
        x,y=np.array(z).T
        return a+x[:,None]*across+y[:,None]*d
    outside=[(-13,0),(-7,.04),(0,.045),(8,.025),(14,-.015),
             (17,.04),(19,.21),(21,.43),(21,.6),(18,.72),(15,.81),
             (13,.96),(7,1),(0,.97),(-8,1),(-14,.96),(-16,.8),
             (-19,.68),(-21,.53),(-20,.32),(-18,.13)]
    body=.52*outline(img,place(outside),2.5,slack=1.55)+.48*place(outside)
    voids=[]
    for side in (-1,1):
        for j,(y,r,dh) in enumerate(((.102,16.9,.061),(.276,19.1,.063),
                                      (.458,20.1,.065),(.633,18.4,.066))):
            x0=5.1*side+turn*(11.6-j*.54)
            ran=side*r-x0
            drift=(.019*(j-1.7))+.073*turn*side
            rx=dh*min(1.,max(.51,abs(ran)/7))
            ring=[(x0,y-.8*rx),(x0+.34*ran,y-rx),
                  (x0+.85*ran,y-rx+.7*drift),(side*r,y+.05*rx+drift),
                  (x0+.87*ran,y+.9*rx+.8*drift),(x0+.34*ran,y+1.05*rx),
                  (x0,y+.8*rx),(x0-.04*ran,y)]
            if side<0:
                ring=ring[::-1]
            pins=place(ring)
            observed=outline(img,pins,1.75,True,slack=1.25)
            # An adjacent ink edge must never consume the ivory strut.
            # Limit each fitted displacement along the cage axis.
            delta=observed-pins
            h=delta@unit(d)
            vertical=np.clip(.60*h,-.013*norm(d),.013*norm(d))
            voids.append(pins+delta*.77+(vertical-.77*h)[:,None]*unit(d))
    u=5*turn
    hollow=place([(u-13,.94),(u-11,.86),(u-8,.79),(u-3,.73),
        (u+2,.72),(u+8,.78),(u+12,.86),(u+13,.95),(u+9,1),
        (u+3,.97),(u-3,.97),(u-9,1)])
    return np.vstack([body,*voids,outline(img,hollow,2.,True,slack=1.5)])


def pelvis(img,pose):
    p,s=pose.p,pose.scale
    a,b=p[10],p[14]
    parent=.5*(a+b)
    axis=unit(b-a)*s
    # The top lobes can fold towards the rib cage. Fit all four
    # projections and the notch of each side independently.
    width=np.clip(norm(b-a)/s*.51,14,19.5)
    h=np.clip(np.dot(parent-p[9],normal(axis))/s**2-8,17,27.5)
    x,y=np.array([(-.9,-.02),(-1.15,-.13),(-1.15,-.32),(-.87,-.49),
        (-.92,-.61),(-1.11,-.82),(-1.06,-1.),(-.76,-1.07),(-.35,-.90),
        (0,-.84),(.33,-.89),(.78,-1.08),(1.07,-1.),(1.09,-.84),
        (.87,-.57),(.86,-.46),(1.14,-.29),(1.12,-.09),(.9,.01),
        (.53,-.03),(0,-.22),(-.51,-.04)]).T
    shape=oriented(parent,axis,x*width,y*h)
    if pose.hand=="hip":
        # The tips sit on the tops of the lobes, even when a bent
        # femur projects above them. Do not rotate the entire pelvis
        # through the wrist. Fit the two exposed crests independently.
        left,right=p[4],p[8]
        notch=.5*(left+right)+[0.,6.8*s]
        for peak,tip,sign in ((7,left,-1),(11,right,1)):
            crown=tip+[0.,-1.7*s]
            delta=np.array([sign,0.])*s
            shape[peak]=crown
            shape[peak+sign]=tip+delta*4.4+[0.,1.8*s]
            shape[peak+2*sign]=tip+delta*4.1+[0.,6.3*s]
            shape[peak+3*sign]=.44*shape[peak+2*sign]+.56*shape[peak+4*sign]
            shape[peak-sign]=.53*crown+.47*notch+[0.,-1.8*s]
        shape[9]=notch
    return outline(img,shape,3.,slack=2.1)


def sole(img,pose,j):
    p=pose.p
    a,b=p[j],p[j+1]
    u=unit(b-a)
    t=np.clip(pose.scale,.45,1)
    # Read the bowed sole and the longitudinal split separately.
    x=np.linspace(.17,.91,17)
    if not a[1] or not b[1]:
        return np.zeros(6)
    y=np.linspace(-12*t,12*t,73)
    f=project(img,oriented(a,u,x[:,None]*norm(b-a),y[None,:]))
    mid=(f[:,11:-11]*.45+.275*(f[:,7:-15]+f[:,15:-7]))
    ratio=mid-(f[:,:-22]+f[:,22:])*.5
    offsets=y[11:-11]
    # Fit one smooth bow between ankle and tip, including rolling heels.
    bends=np.arange(-7.,7.1,.25)
    forecast=4*(x*(1-x))[None,:]*bends[:,None]
    indices=np.clip(np.rint(forecast*3/t).astype(int)+25,0,len(offsets)-1)
    best=(ratio[np.arange(len(x)),indices]).mean(1)-.5*bends*bends
    bend=bends[best.argmax()]
    if pose.key==3974 and j==12 and bend>=0:
        # The free toe curves under the ankle as the shin rises. A
        # second ridge in the grass is on the opposite side of the sole.
        bend=bends[np.argmax(np.where(bends<0,best,-np.inf))]
    center=indices[np.argmin(abs(bends-bend))]+11
    j=np.arange(len(x))
    contrast=.5*(f[j,center-5]+f[j,center+5])-f[j,center]
    groove=float(np.mean(contrast[7:]>20))
    # The enlarged proximal end is segmented, unlike the free edge.
    dx=np.arange(-5.,14.1,.25)
    trace=project(img,oriented(a,u,dx[None,:]*t,
            t*np.arange(-.75,2.5,.25)[:,None]+np.sign(u[0])*t*1.45+
            np.maximum(0.,dx[None,:])*.073*bend))
    bars=notches(trace.mean(0),dx,18)[:3]
    return np.array([bend,groove,*pad(bars,3)])


def inspect_pose(img,pose):
    """Camera units only. Never write samples, coverage grids or paths to source images."""
    pose,bones=find_bones(img,pose)
    head,teeth=skull(img,pose)
    ribs=chest(img,pose) if pose.key>=3667 else np.zeros((97,2))
    hips=pelvis(img,pose) if pose.key>=3669 else np.zeros((22,2))
    feet=np.stack([sole(img,pose,j) for j in (12,16)])
    return dict(p=pose.p,bones=bones,head=head,teeth=teeth,ribs=ribs,hips=hips,feet=feet)
def notches(values,where,contrast):
    found=[]
    for i in np.argsort(values):
        if i<3 or i>len(values)-4 or any(abs(where[j]-where[i])<1.55 for j in found):
            continue
        if (values[i]<values[i-1] and values[i]<=values[i+1] and
            min(values[max(0,i-7):i].max(),values[i+1:i+8].max())-values[i]>contrast):
            found.append(i)
    return [float(where[i]) for i in sorted(found)]


def hand(img,pose,side):
    first=3+4*side
    wrist,end=pose.p[first:first+2]
    s=pose.scale
    path=np.zeros((4,4,2))
    marks=[]
    if not wrist[1] or not end[1]:
        return path,marks
    reach=norm(end-wrist)
    v=unit(end-wrist)
    width=max(2.,s*5.5)
    if pose.hand in ("fist","hip"):
        # An opaque closed fist may have no divisions at all.
        across=np.arange(-width,width+.1,.25)
        line=project(img,oriented(wrist,v,np.linspace(.31,.79,6)[:,None]*reach,across[None,:]))
        marks=notches(line.mean(0),across,13.)[:3]
        return path,marks
    if pose.hand=="peek":
        return path,marks
    if pose.hand=="edge" and pose.key==3757:
        fingers=[(-3.6,-5.6,-2.3,1.02),(.15,2.,-2.,.75),(3.5,6.,.8,.63)]
    elif pose.hand=="splay" and pose.key>=3895:
        fingers=[(-4.8,-11.,-12.5,.65),(-2.1,-5.,-3.9,.97),
                 (1.6,2.8,5.2,1.03),(4.2,11.5,11.5,.85)]
    elif pose.key<3721:
        fingers=[(-2.5,-5.4,-6.9,.83),(-.65,-1.8,-2.4,1.01),
                 (1.1,2.1,2.3,.93),(2.,5.1,6.9,.68)]
        if pose.key in (3659,3661,3667,3687,3689,3691,3701,3703,3705,3719):
            fingers=fingers[:3]
    else:
        fingers=[(-4.2,-8.8,-9.4,.72),(-2.3,-3.7,-3.6,.98),
                 (1.3,.7,2.6,1.02),(3.7,5.7,6.5,.88)]
    for j,(root,mid,tip,length) in enumerate(fingers):
        f=1 if side==0 else -1
        curve=np.array([root,.43*root+.57*mid,mid,tip])
        if pose.hand=="splay" and pose.key>=3895:
            curve[1:3]+=np.sign(root)*np.array([2.65,3.15])
        points=oriented(wrist,v,np.array([.09,.32,.68,1])*length*reach,curve*s*f)
        # Measure the two margins of each digit. Avoid crossing the
        # adjacent finger even when there is just a hairline gap.
        axis=normal(unit(points[-1]-points[0]))
        along=np.linspace(0,3,13)
        p=np.stack([np.interp(along,np.arange(4),u) for u in points.T],axis=1)
        sweep=np.arange(-3.,3.1,.25)
        g=project(img,p[:,None,:]+axis*sweep[None,:,None])
        r=max(3,int(s*5))
        ridge=g[:,r:-r]-(g[:,2*r:]+g[:,:-2*r])*.5
        x=sweep[r:-r]
        merit=ridge-14*x*x
        peak=np.argmax(merit,axis=1)
        delta=x[peak]*np.clip(merit.max(1)/45,0,1)
        for k in range(1,4):
            points[k]+=axis*np.mean(delta[4*k-3:4*k+3])
        path[j]=points
    return path,marks


def census(img,pose):
    data=inspect_pose(img,pose)
    hands=[hand(img,pose,side) for side in range(2)]
    data["fingers"]=np.stack([x[0] for x in hands])
    data["folds"]=[x[1] for x in hands]
    return data
def pad(seq,n):
    return [len(seq),*seq,*([0.]*(n-len(seq)))]


def pack(poses):
    # Align a returning cell to its own camera reading. Never pool
    # measurements from different dancers or across different gestures.
    result={}
    for rows in poses.values():
        measures=[data for _,_,_,data in rows]
        def typical(name):
            return np.median(np.stack([m[name] for m in measures]),axis=0)
        def marks(reading):
            variants=[reading(d) for d in measures]
            count=max((len(v) for v in variants),key=lambda j:
                      (sum(len(v)==j for v in variants),j))
            return np.median(np.array([v for v in variants if len(v)==count]),axis=0)
        entry=rows[0][2]
        teeth=marks(lambda d:d["teeth"]) if entry.key>=3655 else []
        folds=[marks(lambda d:d["folds"][side]) for side in range(2)]
        arrays=[typical(k) for k in ("p","bones","head","ribs","hips","feet","fingers")]
        a,b,c,d,e,f,g=[x.ravel() for x in arrays]
        # A recurrent pose need not have identical registration. Follow
        # each return of the head without allowing the film weave to move
        # a planted heel or to animate an actually held drawing.
        centre=typical("p")[0]
        for n,lane,pose,_ in rows:
            head=c
            joints=a
            if 3785<=pose.key<=3792 or pose.key==3909:
                nearby=[r["p"][0] for m,_,_,r in rows if abs(n-m)<2]
                offset=np.median(nearby,axis=0)-centre
                head=(c.reshape(-1,2)+offset).ravel()
                joints=a.copy()
                joints[:2]+=offset
            record=np.array([pose.key,pose.scale,pose.face,pose.tilt,pose.turn,
                ATTITUDES.index(pose.hand),int(lane>=2),1,
                *joints,*b,*head,*pad(teeth,5),*d,*e,*f.reshape(2,6)[:,:2].ravel(),
                *g,*pad(folds[0],3),*pad(folds[1],3),*f.reshape(2,6)[:,2:].ravel()])
            assert record.shape==(490,) and np.isfinite(record).all()
            result[n,lane]=np.round(record*256)/256
    return result


def checksum(blob):
    value=14695981039346656037
    for x in blob:
        value=((value^x)*1099511628211)&0xffffffffffffffff
    return value


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("packet",type=Path)
    parser.add_argument("pins",type=Path)
    parser.add_argument("destination",type=Path)
    args=parser.parse_args()
    args.destination.mkdir()
    private=args.destination
    markers=seeds(args.pins)
    with tempfile.TemporaryDirectory() as tmp:
        plane=Path(tmp)/"film.y"
        decode(args.packet,plane)
        raw=np.memmap(plane,"u1","r",shape=(346,360,488))
        poses={}
        for n,lane,pose,q in survey(raw,markers):
            img=raw[n-3641]
            data=census(img,pose)
            if (pose.key,"ribs") in markers:
                # At the outward turn the shoulder blades overlap the
                # far ribs. Re-read the individual arcs on each side.
                shapes=markers[pose.key,"ribs"]
                offsets=pose.p[9]-markers[pose.key,False].p[9]
                rings=[]
                for j,curve in enumerate(shapes):
                    points=curve+offsets
                    if pose.turn>0:
                        points=points.copy()
                        points[:,0]=2*pose.p[9,0]-curve[:,0]-offsets[0]
                    fitted=outline(img,points,1.25,(j>0)!=(pose.turn>0),slack=.89)
                    rings.append(.52*points+.48*fitted)
                for j in range(1,5):
                    rings[j]=np.roll(rings[j],-4,axis=0)
                if pose.turn>0:
                    # Maintain contour winding and anatomical correspondence
                    # on the in-betweens leading into and out of the lean.
                    rings=[np.roll(rings[0][::-1],5,axis=0),
                           *(v[::-1] for v in rings[5:9]),
                           *(v[::-1] for v in rings[1:5]),
                           np.roll(rings[-1][::-1],8,axis=0)]
                data["ribs"]=np.vstack(rings)
            poses.setdefault((key(n),lane),[]).append((n,lane,pose,data))
        result=pack(poses)
        write_inventory(private,poses,result)
        del raw
    table=np.zeros((323,4,490),dtype="<f4")
    for (n,lane),r in result.items():
        table[n-3653,lane]=r
    body=table.tobytes()
    signature=checksum(body)
    target=private/"quartet.curves"
    with target.open("xb") as out:
        out.write(struct.pack("<8sQ",b"QUART.02",signature))
        out.write(body)
    print("Curves",digest(target),f"0x{signature:016x}")
def write_inventory(folder,groups,packed):
    import json
    def xy(v):
        return np.round(v,2).tolist()
    with (folder/"inventory.jsonl").open("x") as out:
        for (_,lane),poses in groups.items():
            for n,_,pose,data in poses:
                k=pose.key
                p=pose.p
                head=data["head"]
                fingers=data["fingers"]
                # Counts describe resolved marks. Store the angles, spacing and
                # order in the private camera frame, never in the repository.
                row=dict(drawing=n,actor=NAMES[lane],hand=pose.hand,
                         recurrence=[m for m,_,_,_ in poses],pin=xy(p),
                         pelvic_lobes=xy(data["hips"]),shafts=xy(data["bones"]),
                         clipped_by_marker=k<=3667,clipped_by_camera=bool(
                             np.any((p[:,1]!=0)&((p[:,0]<0)|(p[:,0]>488)))))
                if k>=3655:
                    row.update(dome_and_jaw=xy(head[:21]),orbital_rims=xy(head[21:37].reshape(2,8,2)),
                        nasal_opening=xy(head[37:45]),bite=xy(head[45:]),
                        observed_dark_divisions=xy(data["teeth"]),
                        retained_divisions=xy(packed[n,lane][163:163+int(packed[n,lane][162])]),
                        separated_pupils=0,separated_lids=0,glints=0)
                if k>=3667:
                    row.update(chest=xy(data["ribs"][:21]),
                        intercostal_outlines=xy(data["ribs"][21:85].reshape(2,4,8,2)),
                        arch=xy(data["ribs"][85:]))
                row["sides"]=[]
                for j in range(2):
                    item={}
                    if p[3+4*j,1]:
                        item["folds"]=xy(data["folds"][j])
                        item["rays"]=[xy(path) for path in fingers[j] if path[0,1]]
                    if p[12+4*j,1]:
                        item["ankle_to_end"]=xy(p[12+4*j:14+4*j])
                        item["sole_bend_and_split_evidence"]=xy(data["feet"][j])
                    row["sides"].append(item)
                print(json.dumps(row,separators=(",",":")),file=out)


if __name__=="__main__":
    main()
