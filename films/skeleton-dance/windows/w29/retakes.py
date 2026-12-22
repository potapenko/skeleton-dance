"""Local failure examples on the unlit drawing, at camera scale."""
from pathlib import Path
import cv2 as cv
import numpy as np
import sys
cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)


def audit(path):
    defects=[]
    def frame(n):
        mono=cv.imread(str(path/f'line-{n}.png'),cv.IMREAD_GRAYSCALE)
        if mono is None or mono.shape!=(360,488):
            raise ValueError('Need camera-size unlit pictures')
        return mono
    def protect(rule,n,value,ok):
        if not ok:
            defects.append((rule,n,value))
    face=frame(0)
    for name,(l,t,r,b) in zip(('left-near','right-near','left-far','right-far','third-left','third-right','fourth-left','fourth-right'),[
        (30,222,58,248),(110,231,138,256),(135,190,164,211),(199,188,227,210),
        (244,190,269,209),(309,191,334,213),(330,231,358,256),(412,222,445,248)]):
        patch=face[t:b,l:r]>151
        tip=int(patch[-7:].sum())
        count=int(patch.sum())
        protect('hand-'+name,0,(tip,count),tip>3 and count>=31)
    for name,(l,t,r,b) in zip(('first-out','first-in','second-out','second-in','third-in','third-out','fourth-in','fourth-out'),[
        (28,321,61,335),(107,321,137,335),(130,274,155,288),(196,274,220,290),
        (248,274,275,290),(313,273,339,291),(331,320,362,336),(412,321,443,336)]):
        shoulder=face[t:b,l:r]>147
        columns=int(shoulder.any(0).sum())
        protect('toe-'+name,0,columns,columns>=r-l-7)
    # The first version of the dust repair took a bite out of the
    # right dome. The darker spot is smaller than its intact surround.
    crown=int((face[141:148,379:389]>156).sum())
    protect('fourth-dome',0,crown,crown>=60)
    # The far pair stands through the call. Its ankles pass right
    # beside the grass that was leaking into the initial measurement.
    listening=frame(110)
    for j,(l,r) in enumerate([(157,172),(185,201),(270,285),(299,314)]):
        intact=int((listening[251:276,l:r]>147).any(1).sum())
        protect(f'planted-shin-{j+1}',110,intact,intact==25)
    for n in (0,190,307):
        empty=int((frame(n)[103:117,76:101]>170).sum())
        protect('open-rail',n,empty,empty==0)
    for n,x,y,r,b in [(50,134,130,144,142),(285,5,124,20,141),(335,5,125,15,135)]:
        plate=int((frame(n)[y:b,x:r]>154).sum())
        protect('stationary-rail',n,plate,plate==0)
    # Three long tips are individually visible over the black marker.
    fingers=int((frame(190)[181:194,267:285]>142).sum())
    protect('dark-hand',190,fingers,fingers>=24)
    knee=frame(187)
    outside=int((knee[245:254,142:148]>151).sum())
    inside=int((knee[245:254,148:160]>151).any(1).sum())
    protect('single-knee',187,(outside,inside),outside==0 and inside==9)
    long_toes=int((frame(272)[293:308,9:36]>147).any(0).sum())
    protect('turning-heel',272,long_toes,long_toes>=24)
    empty=int((frame(335)[247:273,222:266]>160).sum())
    protect('grass-between-pairs',335,empty,empty==0)
    # At the outer turn, the rear shin crosses the light shoulder of
    # the grass. Keep both attached ends and every intervening row.
    shin=frame(340)[228:252,126:154]>151
    occupied=int(shin.any(1).sum())
    protect('retreating-shin',340,occupied,occupied==24)
    right=int((frame(190)[195:234,458:480]>147).sum())
    protect('last-wrist',190,right,right>64)
    dark=frame(425)[131:172,337:379]<49
    largest=int(np.max(dark[:,-6:].sum(0)))
    protect('trunk-edge',425,largest,largest<8)
    tip=int((frame(850)[194:244,435:488]>150).sum())
    protect('rear-toe',850,tip,tip>=315)
    above=int((frame(875)[258:292,322:459]<49).sum())
    protect('above-slab',875,above,above==0)
    return defects


if __name__=='__main__':
    for folder in sys.argv[1:]:
        failed=audit(Path(folder))
        print(Path(folder).name,'findings',failed)
    if failed:
        raise SystemExit('Recheck the marked details')
