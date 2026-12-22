"""Measure the open eye until the photographed slit replaces it."""
import cv2 as cv
import numpy as np


def ellipse(points):
    centre,width,angle=cv.fitEllipse(np.asarray(points,'f'))
    return np.array(centre),np.array(width)/2,np.radians(angle if angle<=90 else angle-180)


def eye(n, image, comb):
    if not 7120<=n<=7193:return None
    yy,xx=np.nonzero(comb)
    origin=np.array([xx.mean(), yy.mean()])
    aim=origin+([12,33] if n<7160 else [18,28] if n<7177 else [21,23])
    l,t=np.rint(aim-[28,23]).astype(int)
    view=image[t:t+48,l:l+58]
    candidates=[]
    for threshold in (115,105,96,86,76,66,56):
        dark=(view<threshold).astype('u1')
        paths,_=cv.findContours(dark,cv.RETR_LIST,cv.CHAIN_APPROX_NONE)
        for p in paths:
            x,y,w,h=cv.boundingRect(p)
            if w<4 or w>14 or h<9 or h>22 or min(x,y)<=0 or x+w>=view.shape[1] or y+h>=view.shape[0] or len(p)<9:continue
            centre,radius,angle=ellipse(p[:,0]+[l+.5,t+.5])
            radius+=.45
            if not 2.2<=radius[0]<=6 or not 5<=radius[1]<=11 or abs(angle)>.58:continue
            # The near white on screen left separates this pupil from
            # the head. The sliver beyond it has no comparable light.
            u,v=np.rint(centre).astype(int)
            flank=np.percentile(image[v-4:v+4,u-11:u-3],80)
            error=np.linalg.norm(centre-aim)*.60+abs(radius[0]-3.95)*3+abs(radius[1]-8.2)*2+abs(angle)*2+abs(threshold-96)*.19-flank*.038
            candidates.append((error,centre,radius,angle))
    if not candidates:raise ValueError(f"No pupil at {n}")
    _,pupil,axes,turn=min(candidates,key=lambda q:q[0])

    if n == 7139:
        # On this turn both eyes touch in the shoulder of the pen line.
        # Use the low valley on the near side of that junction.
        field = image[84:104,244:255]
        shapes, _ = cv.findContours((field < 60).astype('u1'),cv.RETR_EXTERNAL,cv.CHAIN_APPROX_NONE)
        near = max(shapes,key=cv.contourArea)
        pupil,axes,turn = ellipse(near[:,0]+[244.5,84.5])
        axes += .53

    # Sample perpendicular to the rim. Retain only the outward dark edge
    # of the light oval. The lid in the calling pose is a separate event.
    theta=np.linspace(0,2*np.pi,96,endpoint=False)
    def arcs(origin,axis,angle,scale):
        dx=np.cos(theta)*axis[0]
        dy=np.sin(theta)*axis[1]
        vectors=np.c_[dx*np.cos(angle)-dy*np.sin(angle),dx*np.sin(angle)+dy*np.cos(angle)]
        return origin+scale[None,:,None]*vectors[:,None,:]
    rough=pupil-([1.8,0] if n<7179 else [1.0,-.45])
    r=np.arange(.67,1.52,.02)
    bias=np.array([8.8,12.4] if n<7177 else [9.,11.])
    scan=arcs(rough,bias,turn,r)-.5
    tones=cv.remap(image.astype('f'),scan.astype('f'),None,cv.INTER_LINEAR)
    score=tones[:,:-5]-tones[:,5:]-33*abs(r[None,2:-3]-1)
    where=score.argmax(1)
    usable=score.max(1)>27
    outer=scan[np.arange(len(theta)),where+2][usable]+.5
    if len(outer)<24:raise ValueError(f'No exposed rim {n}')
    centre,size,rotation=ellipse(outer)
    if np.linalg.norm(centre-rough)>3 or abs(rotation)>.85 or abs(size-bias).max()>3:
        raise ValueError(f'Merged edge at {n} {centre} {size} {rotation}')
    return centre,size,rotation,pupil,axes,turn
