"""Build the private hinge, contour and aperture book for the low row."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import struct
import tempfile

import numpy as np
from observe import Source, checked, decode, subject, relief, locate
from profiles import Field, skull, bite, unit, rot, radius, blur, subdivide, handle, shaft
from trunk import cage_fit, ribs, pelvis, vertebrae
from extremities import toe, fist, extend, hands, hooks, folded

LANDMARKS = 'effa8dc076d0327f069d55b48dbbc0d0be49eea66a7bade1f251c3b752550cc6'


def measure(s,k,j):
    d,offset,affinity,m=s.record(k,j)
    if k==3981:
        m[5]+=[0,9]
    if k==4153:
        m[11]+=[3.,.5]
        m[15]-=[2.,.0]
        m[1]+=[.5,.5]
    if k==4150:
        m[11]+=[2.,-2.]
    initial=m.copy()
    contacts={}
    for side,a in enumerate((12,16)):
        args=s.support.get((k,side))
        if args is not None:
            m[a:a+2]=args[:4].reshape(-1,2)+(m[a:a+2]-s.marks[k][a:a+2])
            contacts[a]=args[4:]
    f=Field(s.image(d),offset,m[0]+offset+[0,18])
    head,roll,coords=skull(f,k,m[0])
    seam,incisures=bite(f,coords,k)
    p={0:head[0],1:head[1],2:head[2],3:head[3],4:seam}
    if k==3975:
        # On the lift the nasal opening meets the inside of the left
        # aperture. Preserve the irregular dark contact where the camera
        # shows it, including the worn bridge across the second dancer.
        a=head[1].mean(0)
        b=head[3].mean(0)
        across=unit(np.array([a[1]-b[1],b[0]-a[0]]))
        t=np.linspace(0.,1.,19)
        path=(1.-t[:,None])*a+t[:,None]*b
        depth=np.linspace(0.,4.8,25)
        sides=[]
        for side in (-1.,1.):
            section=path[:,None]+side*across*depth[:,None]
            levels=f.sample(section)
            # The register furthest from the socket is on the upper
            # cheek. Respect any light notch that survives on that side.
            light=levels>.45
            width=np.where(light.any(axis=1),depth[light.argmax(axis=1)],4.8)
            width=np.maximum(0.,width-.16)
            sides.append(path+side*across*width[:,None])
        if (f.sample(path)<.45).all():
            p[13]=np.vstack([sides[0],sides[1][::-1]])
    for i,v in enumerate(incisures):
        p[5+i]=v
    if k in (4121,4122,4123,4124,4142):
        # A short cheek crease is visible below the near aperture in
        # the held turn. Locate it separately from the upper tooth row.
        q=head[2]
        x=q[:,0].mean()
        y=q[:,1].max()+2.15
        a=np.linspace(-3.5,4.,12)
        row=np.stack([x+a,y+.27*a-a*a*.045],-1)
        v=np.arange(-1.55,1.61,.2)
        values=f.sample(row[:,None]+np.stack((v*0,v),-1))
        strength=.5*(values[:,0]+values[:,-1])-values.min(axis=1)
        if strength.mean()>.115:
            row[:,1]+=.65*v[np.argmin(values,axis=1)]
            p[12]=np.vstack([row-[0,.49],(row+[0,.49])[::-1]])
    fit=cage_fit(f,m)
    origin,basis,height,contrast=fit
    shell,stem,bars,arch,collar=ribs(f,m,fit)
    p.update({20:shell,21:stem,22:arch,23:collar[0],24:collar[1]})
    for i,bar in enumerate(bars):
        p[25+i]=bar
    for sign,index in [(-1,33),(1,34)]:
        target=origin+np.array([sign*11.,36.6*height/7.55])@basis
        seed=target+radius([4.5,1.97])@rot(sign*.46)@basis
        patch=f.edge(seed,1.58,False,1.1)
        tone=f.sample(.56*patch+.44*patch.mean(axis=0)).mean()
        if tone>.18 and tone<.73:p[index]=patch
    if k in s.lift:
        # On the high kick one wing flattens into a short horizontal
        # projection under the thigh. The two sides no longer mirror.
        contour=s.lift[k]+m[9]-s.marks[k][9]
        p[50]=f.edge(blur(subdivide(contour),2),1.9,False,1.3)
    else:
        p[50]=pelvis(f,m)
    start=origin+basis[1]*height*4.98
    stop=m[9]-basis[1]*6.
    chin=head[0][42]
    if (stop-start)@basis[1]>0.:
        for i,link in enumerate(vertebrae(f,start,stop,5)):
            p[35+i]=link
    if (origin-chin)@basis[1]>0.:
        for i,link in enumerate(vertebrae(f,chin,origin,4)):
            p[40+i]=link
    for a,r in [(1,4.2),(2,4.),(3,4.4),(5,4.2),(6,4.),(7,4.4),
                (10,4.6),(11,5.),(12,4.5),(14,4.6),(15,5.),(16,4.5)]:
        m[a]=handle(f,m[a],r)
    for index,a in ((100,1),(150,5)):
        side=index==150
        if (k,side) not in s.hands:
            fix=s.grips.get((k,side))
            if fix is not None:
                # Follow the hand. For the first figure the centre can lie
                # closer to its neighbour's forearm than to its own elbow.
                fix=fix+initial[a+2]-s.marks[k][a+2]
            hand,details,centre=fist(f,*initial[a+2:a+4],k,side,fix)
            if k==4069 and side and j==0:details=[]
            p[index+20]=hand
            for i,v in enumerate(details):p[index+21+i]=v
            root=centre+unit(m[a+1]-centre)*6.6
            m[a+2]=root
            m[a+3]=centre+unit(centre-root)*7.
    for index,a in [(100,1),(150,5),(200,10),(250,14)]:
        arm=index<200
        side=index%100>0
        w=1.95 if arm else 2.31
        for b in range(2):
            p[index+b]=shaft(f,m[a+b],m[a+b+1],w)
        for b,r in enumerate((4.4,4.2,4.3) if arm else (4.5,5.2,4.3)):
            knob=radius([r,r*.92],28)
            knob*=1.+.09*np.cos(np.arange(len(knob))*np.pi/3.5)[:,None]
            if b==1 and 3974<=k<=3978:
                # Each end swells before the joint narrows again. Follow
                # both lobes, in the axis of the entering shaft. On the
                # lifted knee use the axis across the acute bend.
                angle=np.arctan2(*(m[a+1]-m[a])[::-1])
                if not arm and not side:
                    angle-=np.pi*.5
                u=np.arange(28)*np.pi/14
                x=(r+1.5)*np.cos(u)
                y=r*np.sin(u)*(.74+.41*np.sin(2*u)**2)
                knob=np.stack([x,y],-1)@rot(angle)
            p[index+2+b]=f.edge(knob+m[a+b],1.55,False,1.52)
        root,end=m[a+2:a+4]
        if arm:
            if (k,side) in s.hands:
                fingers=extend(f,root,initial[a+2:a+4],s.hands[k,side])
                for i,v in enumerate(fingers):
                    p[index+10+i]=v
        else:
            folded_key=4046 if k==4047 else k
            if (folded_key,side) in s.folds:
                stations,cuts,lines=s.folds[folded_key,side]
                guide=stations.copy()
                guide[:,:2]+=initial[a+2]-s.marks[k][a+2]
                outline,breaks,cleft=folded(f,guide,cuts,lines)
            else:
                outline,breaks,cleft=toe(f,root,end,contacts.get(a+2))
            p[index+10]=outline
            for i,v in enumerate(breaks):
                p[index+11+i]=v
            for i,cut in enumerate(cleft):p[index+15+i]=cut
    return m,p,dict(drawing=d,source_score=round(affinity,3),roll=int(roll),chest=round(contrast,3))


def encode(points):
    v=np.rint(points*32.)
    if not np.isfinite(v).all() or len(v)<1 or np.abs(v).max()>=32767:
        raise ValueError('Invalid measurement')
    return v.astype('<i2').tobytes()


def inventory(curves):
    def count(a,b):
        return sum(k in curves for k in range(a,b))
    return dict(sockets=count(1,3),nasal=count(3,4),nasal_contact=count(13,14),bite_marks=count(5,12),crease=count(12,13),
                upper_links=count(40,45),lower_links=count(35,40),
                rib_fields=[count(25,29),count(29,33)],under_arch=count(33,35),
                fingers=[count(i+10,i+15) for i in (100,150)],
                fists=[count(i+20,i+21) for i in (100,150)],
                knuckle_lines=[count(i+21,i+30) for i in (100,150)],
                toe_lines=[count(i+15,i+17) for i in (200,250)],
                toe_joints=[count(i+11,i+14) for i in (200,250)])


def export(source,rows,out):
    out.mkdir(mode=0o700,parents=True,exist_ok=False)
    catalog={}
    records=[]
    with (out/'quartet.bin').open('xb') as stream:
        stream.write(b'LOWROW01')
        stream.write(struct.pack('<H',len(source.group)))
        for index,((k,j),members) in enumerate(source.group.items()):
            marks,parts,note=measure(source,k,j)
            stream.write(struct.pack('<hH',k,len(parts)))
            stream.write(encode(marks))
            for part,v in sorted(parts.items()):
                stream.write(struct.pack('<HH',part,len(v)))
                stream.write(encode(v))
            rec=dict(pose=k,performer=j+1,appearances=members,**note,**inventory(parts))
            records.append(rec)
            catalog[k,j]=index
        stream.write(bytes(int(r['film_stop'])-int(r['film_start']) for r in rows[11:372]))
        timeline=[]
        for d in range(3974,4335):
            row=rows[d-3963]
            for j in range(4):
                k=subject(d,j)
                idx=catalog[k,j]
                pos,score=source.positions[d,j]
                base=records[idx]['drawing']
                if base!=d:
                    origin=source.positions[base,j][0]
                    low=200 if 4062<=abs(k)<=4089 or k>=4326 else 74
                    diff,matching=locate(relief(source.image(base)),relief(source.image(d)),
                                         np.array([174,(344+low)//2])+origin,pos-origin,
                                         (48,(344-low)//2),4)
                    if matching>.6:pos=origin+diff
                stream.write(struct.pack('<H',idx))
                stream.write(encode(pos))
                timeline.append([d,j+1,int(row['film_start']),idx,*np.round(pos,3),round(score,3)])
    report={'source':records,'timeline':timeline}
    (out/'features.json').write_text(json.dumps(report,separators=(',',':'))+'\n')
    data=(out/'quartet.bin').read_bytes()
    digest=14695981039346656037
    for b in data:digest=(digest^b)*1099511628211&0xffffffffffffffff
    print('Poses',len(records),'FNV-1a',hex(digest),'SHA256',hashlib.sha256(data).hexdigest())
    for name in ('fingers','knuckle_lines','bite_marks','toe_lines'):
        print(name,Counter(str(r[name])for r in records))


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('packet',type=Path)
    cli.add_argument('landmarks',type=Path)
    cli.add_argument('output',type=Path)
    args=cli.parse_args()
    checked(args.landmarks,LANDMARKS)
    with tempfile.TemporaryDirectory(prefix='quartet-') as tmp:
        raw=Path(tmp)/'luma'
        timeline=decode(args.packet,raw)
        source=Source(raw,args.landmarks)
        finger_table=args.landmarks.with_name('hands.txt')
        checked(finger_table,'3888a79a9d9136c0d2b6c2b33a94e3eab6376ebabcc175be2e3fdcce4356416c')
        source.hands=hands(finger_table)
        feet=args.landmarks.with_name('support.txt')
        checked(feet,'decce290cc0e5706aec675d403af52be9c9484b04951413f20f61e5ec8aa4315')
        tips=args.landmarks.with_name('folds.txt')
        checked(tips,'bac9cb1094ca448e76bc306bcc5f9a80ac02b1154f2f5da294ea8b77c1eda18c')
        source.folds=hooks(tips)
        source.support={(int(r[0]),int(r[1])):r[2:] for r in np.loadtxt(feet)}
        grips=args.landmarks.with_name('grips.txt')
        checked(grips,'8d1ceaa47a203b028c81e290f5fec4f55a448639dc7c77b30b19ad3d2244196b')
        source.grips={(int(r[0]),int(r[1])):r[2:] for r in np.loadtxt(grips)}
        lift=args.landmarks.with_name('lift.txt')
        checked(lift,'a3a6f308089755e6971d45b6ed4a1c5f676fcdfdb5907da96236f81fe776ca56')
        source.lift={int(r[0]):r[1:].reshape(27,2) for r in np.loadtxt(lift)}
        export(source,timeline,args.output)
