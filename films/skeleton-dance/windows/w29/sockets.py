"""Check every skull and the moving support on the actual print, including in-betweens."""
import argparse
import csv
from pathlib import Path
import subprocess

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)


def gray(frame):
    return cv.cvtColor(frame,cv.COLOR_BGR2GRAY)


def sample(picture):
    # Stream output at camera size. No clips on disk, no repositioning.
    cmd=['ffmpeg','-nostdin','-v','error','-xerror','-threads','1',
         '-filter_threads','1','-filter_complex_threads','1','-i',str(picture),
         '-an','-vf','scale=488:360:flags=area,format=bgr24',
         '-threads:v','1','-fps_mode','passthrough','-f','rawvideo','pipe:1']
    with subprocess.Popen(cmd,stdout=subprocess.PIPE) as child:
        for i in range(878):
            yield np.frombuffer(child.stdout.read(488*360*3),np.uint8).reshape(360,488,3)
        if child.stdout.read(1) or child.wait(timeout=10):
            raise RuntimeError('Different film interval')


def read_anchors(score):
    with (score/'roles.csv').open() as f:
        roles={}
        for row in csv.DictReader(f):
            key=int(row['pose'])
            roles.setdefault(key,[]).append([float(row['head-x']),float(row['head-y'])])
    with (score/'exposures.csv').open() as f:
        cues=list(csv.DictReader(f))
    centers={}
    for left,right in zip(cues,cues[1:]):
        a=int(left['first'])-18111
        b=int(right['first'])-18111
        if not 500<=a<821:
            continue
        def heads(row):
            p=np.array(roles[int(row['pose'])])
            if p.shape!=(4,2):
                raise ValueError(f'Expected four separate heads at {a}')
            t=np.clip((222-p[:,1:2])/78.,0,1)
            top=np.array([float(row['top-x']),float(row['top-y'])])
            return p+[float(row['offset-x']),float(row['offset-y'])]+top*t*t*(3-2*t)
        x,y=heads(left),heads(right)
        for n in range(a,b):
            centers[n]=x+(y-x)*(n-a)/(b-a)
    return centers


def socket_test(y,x0,y0):
    # The pale centroid sits behind the socket. Search in the limited
    # projected orbit only. The cap above must also be present.
    x,y1=round(x0),round(y0)
    cap=y[y1-10:y1+2,x-7:x+5]
    frame=y[y1-5:y1+16,x-27:x-5]
    dense=cv.erode(np.uint8(frame<55),cv.getStructuringElement(cv.MORPH_ELLIPSE,(5,5)))
    _,_,stats,ct=cv.connectedComponentsWithStats(dense)
    sockets=[]
    for (px,py),(_,_,_,_,count) in zip(ct[1:],stats[1:]):
        if 3<=px<=17 and 5<=py<=16:
            sockets.append((int(count),round(px+x-27,1),round(py+y1-5,1)))
    return int((cap>157).sum()),max(sockets,default=(0,None,None))


def audit(movie,centers,out):
    failures=[]
    minima=np.full((4,2),100000)
    holds,edges,eye=[],[],[]
    previous=None
    for n,frame in enumerate(sample(movie)):
        y=gray(frame)
        if n in centers and n<821:
            for i,(cx,cy) in enumerate(centers[n]):
                cap,(area,x,y1)=socket_test(y,cx,cy)
                eye.append([n+18111,i+1,cap,area,x,y1])
                minima[i]=np.minimum(minima[i],[cap,area])
                if cap<105 or area<4:
                    failures.append([n+18111,i+1,cap,area])
        if previous is not None:
            # Held actor intervals exclude the punctuation and the
            # last partial approach to the next action.
            if 0<n<=42 or 60<n<=170:
                holds.append((round(float(cv.absdiff(y[170:341],previous[170:341]).mean()),3),n))
            edges.append((round(float(cv.absdiff(y,previous).mean()),3),n))
        previous=y
        if n in (0,110,190,307,425,468,488,510,650,700,835,848,875,876,877):
            cv.imwrite(str(out/f'anchor-{n}.png'),frame)
    with (out/'eyes.csv').open('w') as f:
        c=csv.writer(f)
        c.writerow(['frame','role','crown-area','socket-core','socket-x','socket-y'])
        c.writerows(eye)
    print(movie.name,len(eye),'individual crown and socket samples, minimum',minima.tolist())
    print('Largest held step',max(holds),'largest whole changes',sorted(edges,reverse=True)[:6])
    print('Eye findings',len(failures),failures[:18])
    return failures


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for key in ('score','baseline','picture','out'):
        parser.add_argument('--'+key,type=Path,required=True)
    args=parser.parse_args()
    centers=read_anchors(args.score)
    for name,movie in [('before',args.baseline),('after',args.picture)]:
        folder=args.out/name
        folder.mkdir(parents=True,exist_ok=False)
        errors=audit(movie,centers,folder)
    if errors:
        raise SystemExit('Inspect the listed crowns and sockets.')
