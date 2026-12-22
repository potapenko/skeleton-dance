"""Local release, boundary, gradient and motion checks on a decoded w14 print."""
import argparse
from pathlib import Path
import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)


def pictures(path):
    reader = cv.VideoCapture(str(path),cv.CAP_FFMPEG,[cv.CAP_PROP_N_THREADS,1])
    if not reader.isOpened() or reader.get(cv.CAP_PROP_FPS)!=60:
        raise ValueError('Expected the 60 fps comparison or candidate')
    count=0
    while True:
        ok, picture = reader.read()
        if not ok:
            break
        count+=1
        yield cv.resize(picture,(488,360),interpolation=cv.INTER_AREA)
    reader.release()
    if count!=340:
        raise ValueError('Wrong window length')


def test(frames):
    prior=None
    errors=[]
    reports={}
    def require(name,value,lo,hi):
        reports.setdefault(name,[]).append((float(value),i))
        if not lo<=value<=hi:
            errors.append((name,8161+i,round(value,3)))
    for i,picture in enumerate(frames):
        y=cv.cvtColor(picture,cv.COLOR_BGR2GRAY)
        if i<177:
            # Fixed camera to the right of all moving bones until the swing.
            area=y[15:129,386:465]
            if i<167 and i>0:
                require('sky stability',cv.absdiff(area,prior[15:129,386:465]).mean(),0,1.25)
        if 40<=i<80:
            # The actor holds, but the crown strokes alternate on twos.
            a=np.count_nonzero(y[0:13,164:171]<54)
            b=np.count_nonzero(y[2:17,150:158]<54)
            if i%10<5:
                require('first crown ray',a,7,54)
                require('second ray absent',b,0,4)
            else:
                require('second crown ray',b,7,54)
                require('first ray absent',a,0,4)
        if i in (175,176):
            require('airborne crown',np.count_nonzero(y[:38,407:]>157),245,1610)
        if 177<=i<180:
            require('open wrist',np.count_nonzero(y[:51,382:451]>157),280,1040)
            require('empty field',np.count_nonzero(y[50:98,407:]>157),0,0)
        if 180<=i<198:
            require('far eye',np.count_nonzero(y[139:165,220:235]>150),28,185)
        if 220<=i<240:
            require('complete eclipse',int(y.max()),0,6)
        if i==240:
            require('first gap',np.count_nonzero(y[176:250,208:273]>110),8,112)
        if i==265:
            for label,x,h in [('left fleck',154,158),('right fleck',312,220)]:
                require(label,np.count_nonzero(y[h-5:h+6,x-6:x+7]<109),6,140)
        if 275<=i<=300 or 310<=i<340:
            # Narrow strip of the moon independent of the eyes and the rays.
            strip=picture[145:253,295:326].astype(float)
            profile=strip.mean(axis=1)
            step=np.abs(profile[4:]-profile[:-4]).max()
            require('moon ramp',step,0,5.5)
            if i not in (275,310):
                require('perch stability',cv.absdiff(y[264:317,211:270],
                    prior[264:317,211:270]).mean(),0,1.4)
        if 310<=i<340:
            require('lowered pupil surround',np.count_nonzero(y[155:168,184:198]>146),65,182)
        prior=y
    for name,values in reports.items():
        lo,hi=min(values),max(values)
        print(f'{name}: {lo[0]:.3f} at {lo[1]+8161} to {hi[0]:.3f} at {hi[1]+8161}')
    if errors:
        raise ValueError(f'{len(errors)} missed controls, first events {errors[:10]}')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('movie',type=Path)
    test(pictures(parser.parse_args().movie))
