"""Local measurements of the point of support and the free end of each limb."""
from profiles import (np, blur, radius, unit, length,
                      normal, sequence)


def toe(f,heel,tip,guide):
    """Measure both sides of a curved toe around the arc of its contact."""
    bend,clefts,hind=guide if guide is not None else (0.,None,7.)
    n=unit(tip-heel)
    across=normal(n)
    span=length(tip-heel)
    t=np.linspace(0,1,31)
    u=np.clip((t-.2)*1.25,0,1)
    p=heel+t[:,None]*(tip-heel)+np.outer(4*u*(1-u)*bend,across)
    axis=unit(np.gradient(p,axis=0))
    cross=normal(axis)
    delta=np.arange(-10.,10.1,.25)
    samples=f.sample(p[:,None]+cross[:,None]*delta[None,:,None])
    offsets=np.arange(-16,17)
    scores=[]
    # The two boundaries carry reliable information even when the toe
    # is itself split into two or three narrow phalanges.
    for radius0 in np.arange(2.5,6.,.5):
        h=round(radius0*4)
        hi=samples[:,40+offsets+h-4]-samples[:,40+offsets+h+2]
        lo=samples[:,40+offsets-h+4]-samples[:,40+offsets-h-2]
        target=4.6 if clefts==2 else 3.25
        value=.52*(hi+lo)+.21*np.minimum(hi,lo)-.012*(radius0-target)**2
        value+=.09*samples[:,40+offsets]
        value-=.0012*offsets**2
        scores.append(value)
    quality=np.max(scores,axis=0)
    col=sequence(quality,.25,.52)
    shift=blur(offsets[col]*.25,3,False)
    p=p+cross*shift[:,None]
    # Find the end cap, without extending to a neighbouring foot.
    dist=np.arange(-5,6,.25)
    probe=tip+n*dist[:,None,None]+across*np.arange(-1.5,1.6,.5)[None,:,None]
    trail=f.sample(probe).mean(1)
    cap=(np.roll(trail,3)-np.roll(trail,-3)-dist**2*.014)[4:-4].argmax()+4
    p+=np.outer(t**3*dist[cap],n)
    p=blur(p,3,False)
    axis=unit(np.gradient(p,axis=0))
    cross=normal(axis)
    w=np.arange(1.8,6.6,.25)
    sides=[]
    preferred=4.45 if clefts==2 else 3.16
    for s in (-1,1):
        g=p[:,None]+s*cross[:,None]*w[None,:,None]
        move=s*.75*cross[:,None]
        cost=f.sample(g-move)-f.sample(g+move)
        cost-=.065*(w-preferred)**2
        height=w[sequence(cost,.25,.4)]
        height=blur(height,4,False)
        height[0:4]=np.maximum(height[0:4],[3.5,3.65,3.95,3.75])
        height[-3:]*=[.94,.81,.55]
        sides.append(p+s*cross*height[:,None])
    low,high=sides
    tail=p[0]-axis[0]*hind
    # Include the two sides of the rotating heel in the same surface.
    rear=np.array([tail+cross[0]*3.25,tail-1.55*axis[0],tail-cross[0]*3.25])
    outline=blur(np.vstack([low,p[-1]+1.01*axis[-1],high[::-1],rear]))
    breaks=[]
    for centre in (0.,7.8):
        d=np.arange(-3.4,3.6,.25)
        probe=p[0]+axis[0]*(centre+d[:,None,None])+cross[0]*np.linspace(-2.,2.,7)[None,:,None]
        tone=f.sample(probe).mean(1)
        best=np.argmin(tone+.008*d**2)
        step=float(centre+d[best])
        if tone[best]<.77 and np.max(tone)-tone[best]>.13:
            centre_pt=p[0]+axis[0]*step
            if step>0:
                ix=min(30,round(step*30/span))
                a,b=low[ix],high[ix]
            else:
                a,b=centre_pt-cross[0]*3.45,centre_pt+cross[0]*3.45
            tilt=axis[0]*.54
            breaks.append(np.array([a-tilt,a+tilt,b+tilt,b-tilt]))
    middle=np.linspace(.25,.75,9)
    tone=f.sample(low[8:28,None]+(high-low)[8:28,None]*middle[:,None])
    if clefts is None:
        clefts=int(np.mean(tone.min(axis=1))<.63 and np.median(np.ptp(tone,axis=1))>.16)
    seams=[]
    for j in range(int(clefts)):
        start=(j+1)/(clefts+1.)
        ix=np.arange(8,30)
        r=start+np.arange(-.15,.16,.03)
        g=low[ix,None]+(high-low)[ix,None]*r[:,None]
        e=-f.sample(g)-7.*(r-start)**2
        idx=sequence(e,.2,.53)
        rel=blur(r[idx],3,False)
        mark=low[ix]+rel[:,None]*(high-low)[ix]
        w=.44*cross[ix]
        seams.append(np.vstack([mark-w,(mark+w)[::-1]]))
    return outline,breaks,seams


def hands(path):
    out={}
    for line in path.read_text().splitlines():
        if not line.strip() or line.startswith('#'):continue
        key, pair=line.split(maxsplit=1)
        for j,side in enumerate(pair.split('|')):
            if side.strip()=='F':continue
            out[int(key),j]=np.array([[float(x) for x in atom.split(',')]
                                     for atom in side.split()])
    return out


def fist(f,wrist,target,k,side,fix):
    grip=4109<=k<=4124
    guide=(target+wrist)*.5 if fix is None else fix
    size=8.15 if grip else 9.55
    if k in (4064,4065,4066,4067,4071,4072,4073,4074,4075,4076,4077): size=8.5
    x,y=np.meshgrid(np.arange(-10,11),np.arange(-10,11))
    steps=np.stack([x,y],-1).reshape(-1,2)
    if fix is not None:steps=steps[length(steps)<=3.]
    c=guide+steps
    ring=unit(radius(1,36))
    high=-1e5
    for radius0 in [size-1.25,size,size+1.25]:
        outer=f.sample(c[:,None]+ring*(radius0+.86))
        inside=f.sample(c[:,None]+ring*(radius0-1.33))
        core=f.sample(c[:,None]+ring*(radius0*.46))
        edge=inside-outer
        merit=(.24*inside.mean(axis=1)+.22*core.mean(axis=1)+
               .74*edge.mean(axis=1)+.11*np.mean(edge>.3,axis=1))
        merit-=.0023*length(steps)**2+.01*(radius0-size)**2
        peak=merit.argmax()
        if merit[peak]>high:
            high=merit[peak]
            reach=radius0
            seed=c[peak]
    hull=blur(f.edge(seed+ring*reach,2.3,False,1.2),1)
    # The fist folds onto a hip in profile. This leaves a different angle
    # for the little cuts than on the mill-like turn through the crouch.
    theta=np.arange(-np.pi*.5,np.pi*.5,.065)
    if grip:theta=np.deg2rad(np.arange(-53,-6,3) if side else np.arange(40,88,3))
    vectors=np.stack([np.cos(theta),np.sin(theta)],-1)
    x,y=np.meshgrid(np.linspace(-reach*.59,reach*.59,17),np.linspace(-reach*.73,reach*.73,33))
    region=seed+x[None,:,:,None]*vectors[:,None,None]+y[None,:,:,None]*normal(vectors)[:,None,None]
    samples=f.sample(region)
    values=samples.mean(axis=2)
    scores=np.std(np.gradient(values,axis=1),axis=1)-.06*np.std(samples,axis=2).mean(axis=1)
    winner=scores.argmax()
    valley=values[winner]
    row=region[winner]
    u=normal(vectors[winner])
    sg=1.46*reach/32
    valleys=[]
    for i in range(1,len(valley)-1):
        if valley[i]<valley[i-1] and valley[i]<=valley[i+1]:
            contrast=min(np.max(valley[max(0,i-6):i]),np.max(valley[i+1:i+7]))-valley[i]
            if contrast>.045:
                valleys.append((contrast,i))
    chosen=[]
    for depth,i in sorted(valleys,reverse=True):
        if all(abs(i-j)*sg>2.55 for j in chosen):
            chosen.append(i)
    details=[]
    for i in sorted(chosen):
        dist=np.arange(-.96,1.,.24)
        profile=f.sample(row[i,:,None]+u*dist[:,None])
        cut=blur(dist[sequence(-profile-.16*dist**2,.24,.65)],3,False)
        middle=row[i]+u*cut[:,None]
        expand=middle[-1]-middle[0]
        middle=np.vstack([middle[0]-.13*expand,middle,middle[-1]+.13*expand])
        details.append(np.vstack([middle-u*.53,(middle+u*.53)[::-1]]))
    return hull,details,seed


def extend(f,wrist,ref,guide):
    # Fit in local wrist coordinates. Keep the order constraint in
    # transverse sections, even if a foreground thigh occludes a tip.
    direction=unit(ref[1]-ref[0])
    across=-normal(direction)
    u=np.linspace(0.,1.,20)
    ranges=np.arange(-2.5,2.51,.25)
    trajectories=[]
    for middle,tip,span in guide:
        start=middle*.41
        y=u*span
        q=2*middle-(start+tip)*.5
        axis=ref[0]+direction*y[:,None]+np.outer((1-u)**2*start+2*u*(1-u)*q+u**2*tip,across)
        axis+=(wrist-ref[0])*(1-u[:,None])**4
        section=axis[:,None]+across*ranges[:,None]
        near=f.sample(section)
        sides=np.stack([f.sample(section+across*x) for x in (-1.72,1.72)])
        signal=near-.58*sides.mean(axis=0)-.15*sides.max(axis=0)
        signal-=.07*ranges**2
        run=sequence(signal,.25,.48)
        shift=blur(ranges[run],4,False)
        shift*=np.clip(u*5,0,1)
        centre=axis+shift[:,None]*across
        # Bend at the knuckles. Very short isolated spikes between two
        # dark strokes in this scan are not additional fingers.
        coeff=np.polyfit(u,(centre-wrist)@across,3)
        curve=np.polyval(coeff,u)
        curve[0]=np.clip(curve[0],-3.7,3.7)
        if trajectories:
            prev,travel,_=trajectories[-1]
            pair=np.interp(y,travel,prev)
            floor=pair+np.clip(u*14,1.8,2.95)
            curve=np.where(y<=travel[-1],np.maximum(floor,curve),curve)
            curve=blur(curve,3,False)
        trajectories.append((curve,y,span))
    paths=[]
    for x,y,span in trajectories:
        line=wrist+np.outer(x,across)+np.outer(y,direction)
        v=normal(unit(np.gradient(line,axis=0)))
        thickness=np.arange(.61,1.83,.15)
        sides=[]
        for s in (-1.,1.):
            grid=line[:,None]+s*v[:,None]*thickness[None,:,None]
            shift=s*v[:,None]*.55
            cost=f.sample(grid-shift)-f.sample(grid+shift)-.65*(thickness-1.14)**2
            radius1=blur(thickness[sequence(cost,.15,.45)],4,False)
            radius1[:4]*=[1.48,1.35,1.22,1.08]
            radius1[-2:]*=[.92,.68]
            sides.append(line+s*v*radius1[:,None])
        path=np.vstack([sides[0],line[-1]+.33*direction,sides[1][::-1]])
        paths.append(path)
    return paths
def hooks(path):
    """Extreme folds annotated in the plane of the second performer."""
    found={}
    for text in path.read_text().splitlines():
        if not text or text.startswith('#'):
            continue
        cells=text.split('|')
        k,s=map(int,cells[0].split())
        found[k,s]=(np.array([float(x) for x in cells[1].split()]).reshape(-1,3),
                    [float(u) for u in cells[2].split()],int(cells[3]))
    return found


def folded(f,anchors,breaks,lines):
    """Measurements along the rotating arch, followed by new edge fits in each lane."""
    # Interpolate position and half-width in arc length, preserving the
    # abrupt turn at the heel. The same point order serves a straight toe.
    q=anchors[:,:2]
    dist=np.r_[0,np.cumsum(length(np.diff(q,axis=0)))]
    prior=np.linspace(0.,dist[-1],31)
    curve=np.column_stack([np.interp(prior,dist,v) for v in anchors.T])
    p=blur(curve[:,:2],1,False)
    u=unit(np.gradient(p,axis=0))
    w=normal(u)
    expected=curve[:,2]
    sides=[]
    for sign in (-1,1):
        out=w*sign
        steps=np.arange(-1.5,1.6,.25)
        g=p[:,None]+out[:,None]*(expected[:,None]+steps)[:,:,None]
        shift=out[:,None]*.66
        merit=f.sample(g-shift)-f.sample(g+shift)-.23*steps**2
        deviation=steps[sequence(merit,.25,.65)]
        radius1=np.maximum(.86,expected+blur(deviation,3,False))
        sides.append(p+out*radius1[:,None])
    low,high=sides
    cap=p[-1]+u[-1]*.9
    rear=[p[0]+w[0],p[0]-.73*u[0],p[0]-w[0]]
    shape=blur(np.vstack([low,cap,high[::-1],rear]))
    cuts=[]
    for distance in breaks:
        i=min(29,max(1,int(np.round(distance/prior[-1]*30))))
        step=.54*u[i]
        cuts.append(np.array([low[i]-step,low[i]+step,high[i]+step,high[i]-step]))
    start=breaks[-1] if breaks else 10.
    t=np.linspace(start+.15,prior[-2],22)
    seams=[]
    for j in range(lines):
        rel=(j+1.)/(lines+1.)
        middle=low+rel*(high-low)
        pos=np.column_stack([np.interp(t,prior,v)for v in middle.T])
        uv=normal(unit(np.gradient(pos,axis=0)))
        offsets=np.arange(-.68,.75,.14)
        probe=pos[:,None]+uv[:,None]*offsets[None,:,None]
        score=-f.sample(probe)-.36*offsets**2
        delta=blur(offsets[sequence(score,.14,.8)],2,False)
        pos=pos+delta[:,None]*uv
        seams.append(np.vstack([pos-.47*uv,(pos+.47*uv)[::-1]]))
    return shape,cuts,seams
