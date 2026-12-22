"""Measure the two tooth lines on the front of each independently turning skull."""
import numpy as np
import cv2 as cv


def fit_lower(a,x,y):
    # Search only the visible projection of this mandible. Its lower
    # lip ends ahead of the corner. The cranium on the next neck has
    # a much broader bright area, so require a dark pen return below.
    panel = a[y+15:y+40,x-32:x+2]
    height,width = panel.shape
    X = np.arange(-17,-7,dtype='f')[None,:]
    yy,step=np.meshgrid(np.arange(4,20),np.arange(-.35,.26,.05))
    Y=yy.ravel()[:,None]+(X+12)*step.ravel()[:,None]
    T=np.broadcast_to(X+32,Y.shape).astype('f')
    def row(h):
        return cv.remap(panel,T,(Y+h).astype('f'),cv.INTER_LINEAR)
    bar=(row(0)+.5*(row(1)+row(-1)))/2
    quality=np.minimum(bar-row(-3),bar-row(3))
    score=(quality*.6+bar*.4).mean(1)-.006*abs(yy.ravel()-13)
    j=score.argmax()
    return (yy.ravel()[j]+15,round(float(step.ravel()[j]),3),round(float(score[j]),3))


def recover(im,ivory,black,heads):
    for xx,yy in heads:
        x,y=round(xx),round(yy)
        baseline,slope,signal=fit_lower(im,x,y)
        if signal<.25:
            raise ValueError("Check the position of the jaw")
        view=np.s_[y+7:y+38,x-30:x+2]
        paper=im[view]
        edge=ivory[view]
        row,col=np.ogrid[7:38,-30:2]
        v=row-baseline-(col+12)*slope
        # A glint on the fence can run across the mouth. The gap in
        # front of the upright is open until one of the two tooth rows.
        air=(col< -13)&(col>=-27)&(row>16)&(v<-4.2)
        edge[air]=-.28
        # Follow each bright part of the lower return continuously
        # around the heel of the jaw. Keep the varying top of the teeth
        # as read, including changes of count at a new exposure.
        line=(col>=-24)&(col<-5)&(np.abs(v)<=2.7)
        local_high = cv.dilate(paper,np.ones((3,1),'u1'))
        local_low = cv.erode(paper,np.ones((7,1),'u1'))
        signal = paper-.38+.2*(paper-local_high)
        selected = line & (local_high-local_low>.29)
        edge[selected] = np.maximum(edge[selected],signal[selected])
        # Isolate the teeth from worn grass in the left-facing profiles.
        corner=(row>10)&(row<17)&(col>=-23)&(col< -5)
        hinge=(row>=12)&(col>=-11)&(col<=-4)&(v<.8)
        sharp=paper+.45*(paper-cv.GaussianBlur(paper,(0,0),.90))
        crest=np.maximum(sharp-.46,-.19)
        valid=(corner|hinge)&(local_high-local_low>.34)
        edge[valid]=np.maximum(edge[valid],crest[valid])
        # The compressed edge of the light can leave a spurious bead
        # between the cap and neighbouring background. The contour must
        # still close and the orbit must remain distinct from the mouth.
        x1=x+14
        cut=ivory[y-14:y+11,x1:x1+14]
        _,labels,stats,_=cv.connectedComponentsWithStats(np.uint8(cut>0))
        for i,(l,_,w,h,area) in enumerate(stats[1:],1):
            if l>0 and area<39:
                cut[labels==i]=-.31
