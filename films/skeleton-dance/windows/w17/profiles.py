"""Measure edges on the camera plane. Return control polygons, never images."""
import numpy as np
import cv2 as cv

def length(v):
    return np.sqrt(np.sum(v*v, axis=-1))

def unit(v):
    return v / np.maximum(.001, length(v))[...,None]

def normal(v):
    return np.stack([-v[...,1], v[...,0]],axis=-1)

def rot(a):
    s, c = np.sin(a), np.cos(a)
    return np.array([[c,s],[-s,c]])

def subdivide(p,n=3):
    p=np.asarray(p)
    t=np.arange(n)[None,:,None]/n
    return (p[:,None]*(1-t)+np.roll(p,-1,axis=0)[:,None]*t).reshape(-1,2)

def radius(d,n=24):
    a=(np.arange(n)*2*np.pi/n)
    return np.column_stack([np.cos(a),np.sin(a)])*d

def blur(p,steps=1,closed=True):
    for _ in range(steps):
        q = (np.roll(p,-1,axis=0)+2*p+np.roll(p,1,axis=0))*.25
        if not closed:
            q[0]=p[0]
            q[-1]=p[-1]
        p=q
    return p

def outward(p):
    tangents = unit(np.roll(p,-1,axis=0)-np.roll(p,1,axis=0))
    out = -normal(tangents)
    if np.sum((p-p.mean(axis=0))*out)<0:
        out *= -1
    return out

def interpolate(a, pos):
    """Point samples in the source camera, whose first centre is (.5, .5)."""
    return cv.remap(a,(pos.reshape(pos.shape[0],-1,2)-.5).astype(np.float32),None,
                    cv.INTER_CUBIC,borderMode=cv.BORDER_REPLICATE).reshape(pos.shape[:-1])

def narrow(score,coord,stiffness):
    """Smooth the measured displacement along a contour, preserving its corners."""
    w=(score-score.max(axis=1,keepdims=True))
    v=np.exp(w*stiffness)
    return (v*coord).sum(axis=1)/v.sum(axis=1)

class Field:
    def __init__(self,a,origin,eyes):
        y=max(0,round(eyes[1]-8))
        x=round(eyes[0])
        tone=a[y:y+37,x-18:x+18]
        low,high=np.percentile(tone,[4,90])
        self.tones=(low,high)
        self.origin=np.asarray(origin)
        self.ref=a
        self.v=(a.astype(np.float32)-low)/max(high-low,45.)
        self.v=np.clip(self.v,-.15,1.25)
    def sample(self,xy):
        return interpolate(self.v,xy+self.origin)
    def edge(self,guess,limit=2.,dark=False,stiff=1.,repeat=2):
        p=np.array(guess,dtype=float)
        n=outward(p)
        offset=np.arange(-limit,limit+.01,.25)[None,:]
        for i in range(repeat):
            a=p[:,None]+n[:,None]*offset[...,None]
            inside=self.sample(a-n[:,None]*.85)
            outside=self.sample(a+n[:,None]*.85)
            if dark:inside,outside=1-inside,1-outside
            merit=(inside-outside)-.26*abs((outside+inside)-1.02)
            merit-=stiff*.28*(offset/limit)**2
            d=narrow(merit,offset,10.)
            d=blur(d,2)
            step=d[:,None]*n
            p+=step
            limit*=.68
            offset=np.arange(-limit,limit+.01,.25)[None,:]
        return p

# Both models are in face coordinates. Keep the breaks under the cheekbones.
_FRONT=np.array([
 (0,0),(6,.9),(11,3.6),(14.8,8),(16.2,13),(16.4,18.5),(16,23),(16,26),
 (13,27),(10,27.8),(9.6,30.7),(9.5,36),(8,39.6),(5,42),(0,42.8),
 (-5,42),(-8.2,39.7),(-9.6,36),(-9.7,31),(-10.2,27.6),(-13.6,26.8),
 (-16.3,26),(-16.4,23),(-16.6,18),(-16.3,13),(-14.7,8),(-11,3.8),(-6,1)])
_TURN=np.array([
 (0,0),(7,.6),(13,2.3),(18,5.7),(21,10.2),(21.3,15),(19.3,20.3),(15.7,23),
 (8,25),(2.1,25.4),(1.6,29.5),(1.9,35),(.9,38.3),(-2,40),(-8.4,40.7),
 (-14,40),(-17.9,38),(-19.1,34.3),(-19.5,29.5),(-19.4,26.6),(-20.2,26),
 (-20,24.7),(-19.7,22.1),(-20,17),(-19,12),(-16.8,7),(-13,3),(-7.6,1)])

def face_models(yaw):
    def blend(a,b):
        return np.asarray(a)*(1-yaw)+np.asarray(b)*yaw
    outline=blur(subdivide(blend(_FRONT,_TURN)),1)
    far=blend([(-14,19),(-11,17.7),(-6,17.6),(-2,18.7),(-1.6,21.5),(-4,25),
               (-6,27),(-10,26),(-13,24.4),(-14.3,22)],
              [(-20.4,18),(-19.5,16.4),(-17.4,15.6),(-14.3,16.8),(-13.5,19.5),
               (-14.6,22.6),(-16,24.5),(-18.9,24),(-20.4,22.2),(-21,20)])
    near=blend([(1.8,19),(5,17.6),(9,17.3),(13,18.7),(14.4,21.5),
                (13,24.6),(10,26.3),(6,27),(3,25.3),(1.4,22.4)],
               [(-11.7,17),(-8.6,15.6),(-3.9,15.5),(0,16.5),(1.9,19.7),
                (1.2,22.1),(-2,25),(-6,26.5),(-9,24.8),(-11.5,21)])
    nose=blend([(-4.2,29),(-2.5,25.5),(0,22.9),(2.7,25.7),(4,29),(2,29.4),(0,29.2),(-2,29.6)],
               [(-16.3,28),(-15,24.2),(-13,22),(-10.9,25),(-9,28),(-10.7,28.4),(-13,28),(-15,28.5)])
    return [outline]+[blur(subdivide(a),1) for a in (far,near,nose)]

def facing(k):
    if 4103<=k<=4108:
        return [(0,7),(.15,10),(.36,13),(.48,15),(.61,17),(.8,17)][k-4103]
    if 4109<=k<=4124:
        return (1,18)
    if 4142<=k<=4147:
        return [(1,14),(.88,10),(.66,7),(.49,5),(.21,1),(0,0)][k-4142]
    if 4166<=k<=4172:
        return [(.10,3),(.20,6),(.43,12),(.54,12),(.66,14),(.75,15),(.85,18)][k-4166]
    return (0,0)

def align(field,centre,models,angles,fine=False):
    """Search rigid parameters before locating the individual edges."""
    probes=[]
    signs=[]
    for i,p in enumerate(models):
        n=outward(p)
        for d in (-1.15,.85):
            probes.append(p+n*d)
            signs.extend([1 if (d<0)==(i==0) else -1]*len(n))
    v=np.vstack(probes)
    sig=np.asarray(signs)
    x,y=np.meshgrid(np.arange(-12,13,2),np.arange(-8,9,2))
    if fine:x,y=np.meshgrid(np.arange(-2,2.01,.5),np.arange(-2,2.01,.5))
    shifts=np.stack((x,y),-1).reshape(-1,2)
    best=-1e8
    for deg in angles:
        R=rot(np.deg2rad(deg))
        probe=(v-[0,19])@R+centre+[0,19]
        levels=field.sample(probe+shifts[:,None])
        merits=np.mean(levels*sig,axis=1)-np.sum(shifts**2,axis=1)*.00025
        idx=np.argmax(merits)
        if merits[idx]>best:
            best=merits[idx]
            chosen=deg,shifts[idx]
    return chosen

def skull(field,k,guide):
    yaw,angle=facing(k)
    models=face_models(yaw)
    degree,step=align(field,guide,models,angle+np.arange(-12,13,4))
    degree,delta=align(field,guide+step,models,degree+np.arange(-4,5,2),True)
    step=step+delta
    matrix=rot(np.deg2rad(degree))
    centre=guide+step+[0,19]
    def world(p):
        return (p-[0,19])@matrix+centre
    def local(p):
        return (p-centre)@matrix.T+[0,19]
    head=field.edge(world(models[0]),3.)
    crown=list(range(63,84))+list(range(0,21))
    head[crown]=blur(head[crown],4,False)
    sockets=[field.edge(world(p),2.1,True,.8) for p in models[1:3]]
    sockets=[blur(v,1) for v in sockets]
    nose=field.edge(world(models[3]),1.5,True,1.1)
    # Search the bite in the jaw's own coordinates, separately from the nose.
    jaw=local(head)
    ymin=jaw[:,1].max()
    lower=jaw[jaw[:,1]>ymin-7]
    left=lower[:,0].min()+.7
    right=lower[:,0].max()-.7
    levels=np.arange(30.3-1.7*yaw,36.5-1.7*yaw,.25)
    if k==4108:
        # The bottom of the nose sits on the old search border during
        # the swivel. The bite tracks the lower jaw below this notch.
        levels=np.arange(ymin-10.8,ymin-6.3,.25)
    x=np.linspace(left,right,63)
    profile=field.sample(world(np.stack(np.meshgrid(x,levels),axis=-1)))
    tooth=levels[np.argmin(profile.mean(axis=1)+.017*(levels-(33-1.5*yaw))**2)]
    return [head,*sockets,nose],degree,(centre,matrix,left,right,tooth)

def sequence(scores,step=.5,rise=.35,cycle=False):
    """Maximum evidence path penalising lateral jumps between adjacent sections."""
    count,width=scores.shape
    sites=np.arange(width)
    cost=rise*((sites[:,None]-sites[None,:])*step)**2
    quality=scores[0].copy()
    paths=[]
    it=list(range(1,count))
    if cycle:
        it+=list(range(count))
    for i in it:
        v=quality[:,None]-cost
        best=v.argmax(axis=0)
        paths.append(best)
        quality=scores[i]+v[best,sites]
    j=quality.argmax()
    line=[]
    for i in range(count):
        line.append(j)
        if i+1<count:
            j=paths[-1-i][j]
    idx=np.array(line[::-1])
    return idx

def dequantize(merit,index):
    n=np.arange(len(index))
    mid=merit[n,index]
    left=merit[n,np.maximum(0,index-1)]
    right=merit[n,np.minimum(merit.shape[1]-1,index+1)]
    return index+.5*np.clip((right-left)/np.maximum(.05,2*mid-left-right),-1,1)


def centreline(field,a,b,r,extent=7.,samples=27,along=None):
    """Follow the light between two separate ink boundaries, including bowed shafts."""
    t=np.linspace(0,1,samples)[:,None]
    p=a*(1-t)+b*t if along is None else along
    v=unit(np.gradient(p,axis=0))
    cross=normal(v)
    normal_offset=np.arange(-extent,extent+.01,.5)
    g=p[:,None]+cross[:,None]*normal_offset[None,:,None]
    delta=cross[:,None]
    middle=field.sample(g)
    edge=np.stack([field.sample(g+delta*s*(r+.65)) for s in (-1,1)])
    shoulder=np.stack([field.sample(g+delta*s*r*.55) for s in (-1,1)])
    quality=middle*.52+.48*shoulder.mean(axis=0)-.78*edge.mean(axis=0)
    quality+=.25*(shoulder-edge).min(axis=0)
    quality-=.23*(normal_offset/extent)**2+.04*np.abs(normal_offset)/extent
    quality-=.05*(t-.5)**4*normal_offset**2
    idx=sequence(quality,.5,.48)
    offset=blur(dequantize(quality,idx)*.5-extent,3,False)
    return p+cross*offset[:,None],quality[np.arange(len(idx)),idx]


def handle(field,seed,r=4.5):
    """Locate a flared joint. Short flanges are wider than the attached shaft."""
    x,y=np.meshgrid(np.arange(-4.,4.1,.5),np.arange(-4.,4.1,.5))
    shifts=np.stack([x,y],axis=-1).reshape(-1,2)
    centre=seed+shifts
    out=radius(r+.8)
    inner=field.sample(centre[:,None]+out*.57)
    outer=field.sample(centre[:,None]+out)
    merit=.48*inner.mean(axis=1)+.62*(inner-outer).mean(axis=1)
    merit+=field.sample(centre)*.15-.011*length(shifts)**2
    return centre[merit.argmax()]


def shaft(field,a,b,r,extent=7.,samples=25):
    t=np.linspace(0,1,samples)[:,None]
    centres,score=centreline(field,a,b,r,extent,samples)
    # The flares at each end contribute to the joint. Ignore a crossing
    # that would otherwise drag the shaft out of its articulation.
    w=np.clip(np.minimum(t,1-t)*length(b-a)/7.,0,1)
    w*=np.clip((score[:,None]-.04)*3,0,1)
    offset=centres-(a+t*(b-a))
    offset=blur(offset*w,6,False)
    p=a+t*(b-a)+offset
    normal_line=normal(unit(np.gradient(p,axis=0)))
    sections=[]
    for side in (-1,1):
        wide=r+np.array([1.,.65,.32,.10]+[0.]*(samples-8)+[.1,.3,.67,.89])
        delta=np.arange(-1.3,1.51,.2)
        pos=p[:,None]+side*normal_line[:,None]*(wide[:,None]+delta)[:,:,None]
        v=side*normal_line[:,None]*.68
        q=field.sample(pos-v)-field.sample(pos+v)-.2*delta**2
        opt=sequence(q,.2,.54)
        dist=wide+.2*dequantize(q,opt)-1.3
        sections.append(p+side*normal_line*blur(dist,2,False)[:,None])
    return np.vstack([sections[0],sections[1][::-1]])

def bite(field,coords,k):
    """Find separate incisures in the upper and lower edges of the bite."""
    centre,mat,left,right,y=coords
    def world(x,y):
        return (np.stack(np.broadcast_arrays(x,y),-1)-[0,19])@mat+centre
    x=np.linspace(left-.34,right+.34,61)
    row=np.arange(-2.4,2.6,.2)
    val=field.sample(world(x[:,None],y+row))
    weights=np.square(np.clip(.78-val,0,1))*np.exp(-.52*row**2)
    line=y+(weights@row)/np.maximum(.1,weights.sum(axis=1))
    line=blur(line,12,False)
    dy=np.arange(-5.,5.11,.25)
    vals=field.sample(world(x[:,None],line[:,None]+dy))
    strength=np.clip(.84-vals,0,.84)
    width=np.clip(strength[:,np.abs(dy)<2.45].sum(axis=1)*.29,.7,3.9)
    # The lateral entry and exit of the line are independent of interruptions.
    half=.5*np.clip(np.percentile(width,23),.82,3.5)
    join=np.vstack([world(x[::4],line[::4]-half),world(x[::-4],line[::-4]+half)])
    sample=(abs(dy)>half+.28)&(abs(dy)<3.1)
    vertical=(strength[:,sample]@np.exp(-.15*(abs(dy[sample])-half-1)**2))
    vertical=blur(vertical,3,False)
    maxima=[j for j in range(2,len(x)-2) if vertical[j]>vertical[j-1] and
            vertical[j]>=vertical[j+1] and vertical[j]>1.68]
    chosen=[]
    for j in sorted(maxima,key=lambda i:-vertical[i]):
        if all(abs(x[j]-x[i])>2.65 for i in chosen):
            chosen.append(j)
    if k in (3975,3982,4108,4143,4169,4171):
        # The outer separators break into the cheek contour and cease to
        # be local maxima. Probe the ends separately on these turns.
        for group in (np.arange(2,11),np.arange(50,59)):
            mark=group[vertical[group].argmax()]
            if vertical[mark]>1.53 and all(abs(x[mark]-x[j])>3.2 for j in chosen):
                chosen.append(mark)
    if k==4143:
        # A dark continuation at the jaw corner is not another tooth.
        chosen=[j for j in chosen if x[j]<right-1.0]
    slots=[]
    for j in sorted(chosen):
        cross=vals[j-1:j+2].mean(0)
        def extent(line):
            steps=np.flatnonzero(line>.58)
            return np.clip(steps[0]*.25 if steps.size else 3.,1.,3.05)
        hi=max(30.1-.35*(left<-12)-line[j],-extent(cross[20::-1]))
        lo=extent(cross[20:])
        radius=np.clip(.25*np.count_nonzero(vertical[max(0,j-4):j+5]>.68*vertical[j])*.5,.59,1.08)
        slots.append(world(x[j]+np.array([0,radius*.77,radius,radius*.82,0,-radius*.7,-radius,-radius]),
                           line[j]+np.array([hi-.38,hi,0,lo,lo+.41,lo,0,hi])))
    return join,slots
