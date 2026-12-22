"""Clavicle, individual rib pairs, lower arch, pelvis and vertebral links."""
from profiles import (np, rot, normal, unit, length, blur, sequence,
                      dequantize, subdivide, radius)

def cage_fit(f,m):
    """Use the two banks of dark openings to orient the sternum, not the arms."""
    top=(m[1]+m[5])*.5
    axis=unit(m[9]-top)
    base=np.stack([-normal(axis),axis])
    grid=np.stack(np.meshgrid(np.arange(-31,32),np.arange(-12,55)),axis=-1)
    best=-1e5
    for delta in (-10,-5,0,5,10):
        frame=rot(np.deg2rad(delta))@base
        cell=f.sample(top+grid@frame)
        rolled=(np.cumsum(cell,axis=1))
        for x in range(24,39):
            def band(a,b):
                return (rolled[:,x+b]-rolled[:,x+a-1])/(b-a+1.)
            left=band(-16,-8)
            right=band(8,16)
            mix=.5*(left+right)
            white=band(-2,2)
            heights=np.arange(-6,8)+12
            for spacing in (6.7,7.3,7.9,8.5):
                rows=heights[:,None]+np.arange(9)[None,:]*spacing*.5
                q=np.interp(rows,np.arange(len(mix)),mix)
                core=np.interp(rows,np.arange(len(mix)),white)
                scores=(q[:,::2].mean(1)-q[:,1::2].mean(1)+.22*core.mean(1)
                        -.0025*(heights-12)**2-.002*(x-31)**2-.0007*delta**2)
                j=scores.argmax()
                if scores[j]>best:
                    best=scores[j]
                    centre=top+np.array([x-31,heights[j]-12])@frame
                    selected=(centre,frame,spacing,best)
    return selected


def arch(f,point):
    back=np.array([(-17,35),(-15,32),(-10,29),(-5,28),(1,28),(7,28.3),
                   (12,30),(15,32),(16,35),(16,38),(14,37.5),(10,34),
                   (6,32),(0,31.6),(-6,32.3),(-11,34.5),(-15,38),(-17,39)])
    return f.edge(point(blur(subdivide(back),1)),2.4,False,1.4)

def ribs(f,m,fit):
    centre,frame,spacing,score=fit
    def world(v):
        return centre+np.array(v)*[1,spacing/7.55]@frame
    # The wedge-shaped dark interval under the last rib is part of the cel.
    shell=blur(subdivide([(-16,.8),(-19,3),(-21,9),(-21.5,16),(-21.6,24),
                       (-19,29),(-17,36),(-16,40),(-12,42),(-9,42),(-4,40),
                       (0,39),(5,41),(10,42),(15,40),(17,36),(19,30),(22,24),
                       (21,15),(20,9),(18,4),(14,1),(7,1),(0,0),(-10,1)]),2)
    shell=f.edge(world(shell),2.2,True,1.7)
    # Determine the width of each side of the central bone in the dark
    # intervals. Ribs join without a new pen line along the breastbone.
    stem=[]
    layer=[]
    for side in [-1,1]:
        yy=np.linspace(.8,30.1,41)
        xx=np.arange(2.6,8.6,.25)
        xgrid,ygrid=np.meshgrid(xx,yy)
        val=f.sample(world(np.stack((side*xgrid,ygrid),-1)))
        signal=-np.gradient(val,axis=1)-.015*(xx[None,:]-5.0)**2
        run=sequence(signal,.25,.36)
        side_width=blur(np.clip(xx[run]+.22,3.35,7.7),3,False)
        stem.append(world(np.column_stack((side*side_width,yy))))
        for i in range(1,5):
            # Curved rib from the central plate to its individual return.
            x=np.linspace(2.4,[19.4,20.7,20.3,18.6][i-1],26)
            y=7.55*i+.055*(x-10)
            y+=np.array([.1,-.06,-.04,.95])[i-1]*((x-6)/13.)**2
            search=np.arange(-4.,4.01,.25)
            grid=np.stack((np.broadcast_to(x[:,None]*side,(len(x),len(search))),
                           y[:,None]+search),-1)
            value=f.sample(world(grid))
            filt=.7*value+.15*(np.roll(value,2,axis=1)+np.roll(value,-2,axis=1))
            filt-=.32*(f.sample(world(grid+[0,-3.2]))+f.sample(world(grid+[0,3.2])))
            filt-=.024*search[None,:]**2
            indices=sequence(filt,.25,.8)
            crest=y+blur(.25*dequantize(filt,indices)-4.,3,False)
            pts=[]
            for sign in (-1,1):
                w=np.arange(.54,2.86,.2)
                s=np.stack((np.broadcast_to(x[:,None]*side,(len(x),len(w))),
                            crest[:,None]+sign*w),-1)
                v=f.sample(world(s-[0,sign*.61]))-f.sample(world(s+[0,sign*.61]))
                v-=.33*(w-(1.34 if i<4 else 1.55))**2
                r=blur(w[sequence(v,.2,.8)],2,False)
                r[-2:]*=[.84,.56]
                pts.append(world(np.column_stack([side*x,crest+sign*r])))
            shape=np.vstack([pts[0],pts[1][::-1]])
            layer.append(shape)
    stem=np.vstack([stem[0],stem[1][::-1]])
    ends=np.array([m[1],m[5]])
    collar=[]
    for q in ends:
        t=np.linspace(-.05,1.,23)[:,None]
        p=centre+t*(q-centre)
        shift=np.arange(-3,3.1,.25)
        sample=p[:,None]+frame[1]*shift[None,:,None]
        signal=f.sample(sample)-.45*(f.sample(sample-3*frame[1])+f.sample(sample+3*frame[1]))
        signal-=.046*shift**2
        p+=frame[1]*blur(shift[sequence(signal,.25,.6)],3,False)[:,None]
        width=1.92+.46*(1-t)
        collar.append(np.vstack([p+frame[1]*width,(p-frame[1]*width)[::-1]]))
    return shell,stem,layer,arch(f,world),collar


def pelvis(f,m):
    anchor=m[9].copy()
    # Direction follows the waist on the side step. A knee crossing
    # the breast must not rotate the pelvis with the shin.
    heel=m[14]-m[10]
    tilt=np.arctan2(heel[1],max(10.,heel[0]))
    tilt=np.clip(tilt,-.54,.54)
    if min(m[10,1],m[14,1])<anchor[1]-1: tilt*=.3
    matrix=rot(tilt)
    compression=np.clip((328.-anchor[1])/22.,.45,1.)
    guide=np.array([(0,-8),(-5,-10),(-13,-14),(-18,-14.8),(-21,-12),(-20,-8),
          (-15,-2),(-14,2),(-17,6),(-20,9),(-19,14),(-15,15),(-9,13),(-3,9),
          (2,9),(8,13),(14,16),(18,15),(20,12),(18,7),(14,3),(14,-1),(20,-8),
          (21,-12),(18,-15),(13,-15),(6,-11)])
    seed=blur(subdivide(guide),2)*[1,compression]@matrix+anchor
    return f.edge(seed,3.,False,1.1)


def vertebrae(f,start,stop,maximum):
    tang=unit(stop-start)
    long=length(stop-start)
    cross=normal(tang)
    if long<2.:
        return []
    ys=np.arange(0,long,.25)
    vals=f.sample(start+tang*ys[:,None,None]+cross*np.arange(-2,3)[None,:,None])
    profile=blur(vals.mean(1),3,False)
    troughs=[i for i in range(2,len(ys)-2) if profile[i]<=profile[i+1] and
             profile[i]<profile[i-1] and profile[i]<.69 and 1.5<ys[i]<long-1.5]
    chosen=[]
    for i in sorted(troughs,key=lambda k:profile[k]):
        if len(chosen)>=maximum-1:break
        if all(abs(ys[i]-x)>3.1 for x in chosen):chosen.append(ys[i])
    cuts=[0.,*sorted(chosen),long]
    out=[]
    for a,b in zip(cuts,cuts[1:]):
        u=np.array([[-3.1,.02],[-1.4,0],[2.9,0],[3.8,.3],[5.7,.46],
                   [6.1,.73],[3.4,1.],[-3.4,1.],[-5.9,.69],[-5.1,.53],[-3.4,.37]])
        p=start+tang*(a+u[:,1:2]*(b-a))+cross*u[:,:1]
        out.append(f.edge(blur(subdivide(p,2)),1.45,False,1.8))
    return out
