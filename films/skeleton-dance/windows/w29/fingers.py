"""Inspect the visible runs under the turning wrists on the film clock."""
import argparse
import csv
from pathlib import Path
import numpy as np

from sockets import sample,gray

# Each region ends on the outside of its own visible fingers.
# Camera scale only. No translation or dilation of the decoded image.
BACK = {
    'second-left':(100,164,116,181),
    'second-right':(153,164,168,181),
    'third-left':(303,164,319,181),
    'third-right':(359,164,376,181)
}
BOW = {
    'first-left':(0,207,23,234),
    'first-right':(93,205,124,229),
    'second-left':(123,178,144,202),
    'second-right':(192,177,210,197),
    'third-left':(266,178,283,197),
    'third-right':(330,178,349,202),
    'fourth-left':(348,205,377,229),
    'fourth-right':(452,209,480,235)
}
ANCHORS = [190,192,210,212,230,232,250,252]
SHINS = [340,342,360,362,380]
# A lost piece of either brow leaves a dark rectangular notch in the
# middle of the paper, even if the remainder of the bust still agrees.
DOMES = {315:(43,130,51,134),332:(462,151,466,155)}
RAIL = {383:[(7,137,21,141),(87,112,95,116)],
        385:[(93,124,102,128)],387:[(66,126,81,130)],
        395:[(87,111,91,118)],398:[(134,136,142,142)],
        400:[(138,142,145,149)]}


def inspect(frame,n):
    if n in RAIL:
        for x,y,r,b in RAIL[n]:
            glints=int((frame[y:b,x:r]>198).sum())
            yield 'post-'+str(x),glints,0,glints==0
        return
    if n==410:
        # The band of shade at the crossing still contains a continuous
        # arch. The far eye immediately to its right stays dark.
        arch=frame[133:143,268:276]
        height=int((arch>112).any(1).sum())
        aperture=int((frame[141:145,277:283]<50).sum())
        yield 'shaded-arch',height,0,height==10
        yield 'shaded-socket',aperture,0,aperture>=13
        return
    if n in SHINS:
        run=frame[228:252,126:154]>151
        height=int(run.any(1).sum())
        yield 'retreating-shin',height,0,height==24
        return
    if n in DOMES:
        x,y,r,b=DOMES[n]
        area=int((frame[y:b,x:r]>157).sum())
        yield 'crown',area,0,area>=(r-x)*(b-y)*.9
        return
    if n==307:
        # The open sky to the left of the temple is darker than the
        # bone. Two pale spots on the earlier take move with the head.
        for x,y in [(22,139),(17,146)]:
            count=int((frame[y:y+3,x:x+3]>155).sum())
            yield 'rail-'+str(x),count,0,count==0
    for key,(x,y,r,b) in (BACK if n==307 else BOW).items():
        ivory=(frame[y:b,x:r]>151).astype('i')
        bands=np.diff(np.pad(ivory,((0,0),(1,1))),axis=1)
        height=int(ivory.any(axis=1).sum())
        separated=int(((bands==1).sum(axis=1)>=3).sum())
        yield key,height,separated,height>=b-y-6 and separated>=4


def examine(movie,destination):
    rows=[]
    missed=[]
    for n,frame in enumerate(sample(movie)):
        if n not in (307,410) and n not in ANCHORS and n not in DOMES and n not in SHINS and n not in RAIL:
            continue
        for item,h,r,ok in inspect(gray(frame),n):
            rows.append((18111+n,item,h,r,int(ok)))
            if not ok:
                missed.append(rows[-1][:-1])
    with destination.open('x') as stream:
        log=csv.writer(stream)
        log.writerow(['frame','feature','height-or-area','split-rows','pass'])
        log.writerows(rows)
    print(movie.name,len(rows),'readings, findings',len(missed),missed[:12])
    return missed


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--picture',type=Path,required=True)
    p.add_argument('--out',type=Path,required=True)
    args=p.parse_args()
    if examine(args.picture,args.out):
        raise SystemExit(1)
