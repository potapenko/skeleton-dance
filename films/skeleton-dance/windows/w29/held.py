"""Recover the last pose from the repeated cel on the packet's right handle.

Use the agreed contour construction of the continuing shot at e4f21fe.
The source coordinates are camera measurements. Only w29's own negative
and the two readings of this pose are needed to rebuild the private book.
"""
import cv2 as cv
import numpy as np

from construction import Outline


def edges(a, box, *, level, sample, minimum, epsilon, area):
    x,y,r,b=box
    region=a[y:b,x:r]
    # Preserve the little holes of each parent. A bright centre on the
    # negative is needed to distinguish a slim shaft from the background.
    enlarged=cv.resize(region,None,fx=4,fy=4,interpolation=cv.INTER_CUBIC)
    count,labels=cv.connectedComponents(np.uint8(enlarged>level),connectivity=8)
    accept=np.zeros(count,np.uint8)
    accept[np.unique(labels[2::4,2::4][region>=sample])]=1
    accept[0]=0
    paths,tree=cv.findContours(accept[labels],cv.RETR_CCOMP,cv.CHAIN_APPROX_SIMPLE)
    for k,loop in enumerate(paths):
        if tree[0,k,3]>=0 or cv.contourArea(loop)<minimum*16:
            continue
        while k>=0:
            inside=tree[0,k,3]>=0
            if cv.contourArea(paths[k])>=.45*16:
                q=cv.approxPolyDP(paths[k],epsilon*4,True).reshape(-1,2)
                if len(q)>=3 and cv.contourArea(q)>=area*16:
                    yield Outline((q+.5)/4+[x,y],inside)
            k=tree[0,k,0 if inside else 2]


def shared_cel(frame):
    # Inverted profiles meet the front of the grave, behind the near lip.
    box=(55,220,105,328)
    head=np.zeros_like(frame)
    head[220:328,55:105]=frame[220:328,55:105]
    for y,b,l,r in ((278,292,102,105),(299,302,55,63),(302,310,55,69),
                    (298,313,97,105),(221,238,65,72)):
        head[y:b,l:r]=0
    faces=list(edges(head,box,level=151,sample=193,minimum=1.15,epsilon=.34,area=3.))
    # Limit the sweep to the receding spine. The slab and reflected
    # lights are entirely separate from this foreground construction.
    bounds=[(0,146,375),(34,119,344),(38,118,249),(94,78,222),(104,78,155),
            (120,71,144),(142,60,154),(165,58,144),(200,53,131),(230,54,124),
            (235,48,108),(275,48,108),(282,49,103),(300,52,103),(307,54,102),(327,54,101)]
    h,left,right=np.asarray(bounds).T
    rows=np.arange(328)
    torso=np.zeros_like(frame)
    for y,x,r in zip(rows,np.interp(rows,h,left),np.interp(rows,h,right)):
        torso[y,int(x):int(r)]=frame[y,int(x):int(r)]
    kernel=np.ones((9,9),np.uint8)
    torso[cv.dilate(frame,kernel)<204]=0
    torso[(cv.erode(frame,kernel)>102)&(frame<192)]=0
    torso[110:145,:79]=0
    torso[220:,:105]=0
    torso[224:237,123:]=0
    body=[]
    for curve in edges(torso,(25,0,377,338),level=144,sample=175,minimum=.82,epsilon=.33,area=2.4):
        x,y=curve.knots.mean(0)
        if not (105<x<112 and 229<y<234):
            body.append(curve)
    return faces,body
