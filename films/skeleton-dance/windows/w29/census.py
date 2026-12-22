"""Inventory oriented cross-sections and individual returns for private review."""
import csv
from pathlib import Path
import numpy as np
from survey import read_negative,groupings,stationary,align,signals
from landmarks import crowns,pelvises


def runs(row):
    change=np.diff(np.r_[0,row,0])
    return np.column_stack((np.flatnonzero(change==1),np.flatnonzero(change==-1)))


def record(writer,n,role,feature,light,dark,bounds,axis,side):
    x,y,r,b=np.rint(bounds).astype(int)
    x,y,r,b=max(0,x),max(0,y),min(488,r),min(360,b)
    if r<=x or b<=y:
        return
    for kind,field in [('bone',light),('opening',dark)]:
        section=field[y:b,x:r]>0
        if axis=='y':
            section=section.T
        # Every line is retained, including a blank one on the hidden
        # side. The split points identify both edges of every opening.
        base=x if axis=='x' else y
        start=y if axis=='x' else x
        rows=[]
        widest=0
        for j,row in enumerate(section):
            bands=runs(row)+base
            intervals=' '.join(f'{l}-{r}' for l,r in bands)
            rows.append(f'{start+j}:{intervals}')
            widest=max(widest,len(bands))
        writer.writerow([n,role,feature,side,kind,axis,x,y,r,b,widest,'|'.join(rows)])


def census(packet,out):
    images,_=read_negative(packet)
    ground=stationary(images)
    with out.open('x') as stream:
        write=csv.writer(stream)
        write.writerow(['pose','role','region','side','material','across','left','top','right','bottom',
                        'most-runs','ordered-crossings'])
        for n,group in groupings().items():
            im,_=align(images,group,n)
            ivory,ink=signals(im,ground(n) if n<7497 else None,n)
            heads=crowns(n,ivory)
            hips=pelvises(n,ivory)
            for side,sgn in [('left',-1),('right',1)]:
                for i,(x,y) in enumerate(heads):
                    scale=.78 if n<7404 and i in (1,2) else 1.
                    l,r=sorted([x,x+sgn*28*scale])
                    for name,top,bottom,axis in [('socket',-9,15,'x'),('jaw',7,37,'y')]:
                        record(write,n,i+1,name,ivory,ink,(l,y+top*scale,r,y+bottom*scale),axis,side)
                    if i>=len(hips):
                        continue
                    hx,hy=hips[i]
                    cx,cy=(hx+x)/2,(hy+y)/2
                    l,r=sorted([cx,cx+sgn*24*scale])
                    record(write,n,i+1,'rib-edges',ivory,ink,(l,cy-24*scale,r,cy+23*scale),'y',side)
                    l,r=sorted([cx+sgn*25*scale,cx+sgn*80*scale])
                    record(write,n,i+1,'hand-and-arm',ivory,ink,(l,y-38*scale,r,hy+17*scale),'x',side)
                    l,r=sorted([hx,hx+sgn*65*scale])
                    record(write,n,i+1,'foot-and-knee',ivory,ink,(l,hy+12*scale,r,hy+116*scale),'y',side)
                if 7404<=n<7432:
                    l,r=(0,235) if side=='left' else (235,488)
                    record(write,n,0,'overlapping-pieces',ivory,ink,(l,0,r,360),'x',side)
                if n>=7432:
                    l,r=(0,257) if side=='left' else (257,488)
                    record(write,n,0,'visible-limb-rows',ivory,ink,(l,0,r,360),'x',side)
if __name__=='__main__':
    import sys
    census(Path(sys.argv[1]),Path(sys.argv[2]))
