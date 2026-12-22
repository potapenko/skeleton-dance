"""Check registered motion and exposures in a silent window, including broken earlier takes."""
import argparse
import subprocess
from pathlib import Path

import cv2 as cv
import numpy as np

cv.setNumThreads(0)
cv.ocl.setUseOpenCL(False)
CPU = ["ffmpeg", "-nostdin", "-xerror", "-v", "error", "-threads", "1",
       "-filter_threads", "1", "-filter_complex_threads", "1"]

def camera(path):
    cmd=CPU+["-protocol_whitelist","file","-i",path,"-map","0:v:0","-an","-vf",
             "scale=488:360:flags=area,format=bgr24","-fps_mode","passthrough",
             "-threads:v","1","-f","rawvideo","pipe:1"]
    with subprocess.Popen(cmd,stdout=subprocess.PIPE) as reader:
        for n in range(701):
            data=reader.stdout.read(488*360*3)
            if len(data)!=488*360*3:
                raise ValueError(f"Short take at {11496+n}")
            yield n,np.frombuffer(data,np.uint8).reshape(360,488,3)
        if reader.stdout.read(1) or reader.wait():
            raise ValueError("Unexpected frame after the assigned end")

def scan(path):
    errors=[]
    supports=[]
    motion=[]
    previous=None
    seen=[]
    for n,image in camera(path):
        grey=cv.cvtColor(image,cv.COLOR_BGR2GRAY)
        bone=(grey>154)&(image[:,:,2].astype("i")>image[:,:,0].astype("i")+7)
        def expect(found,feature):
            if not found:
                errors.append((n+11496,feature))
        def amount(x,y,r,t):
            return int(bone[y:t,x:r].sum())
        if previous is not None:
            motion.append((n,float(cv.absdiff(previous,grey).mean())))
        previous=grey
        seen.append(amount(0,0,488,360))
        if 43<=n<=51:
            expect(amount(98,240,118,270)>=102,"left-fingers")
            expect(amount(350,238,373,272)>=92,"right-fingers")
            expect(amount(129,116,157,133)>=150,"socket-rim")
        if n==652:
            # At the first moving sample after impact, the dark gap below
            # the forearm separates its shaft from the stone. A broad
            # region would count the stone even if the shaft broke.
            expect(14<=amount(187,107,197,110)<=30,"bent-forearm")
            expect(bool(bone[101:111,180:202].any(axis=0).all()),"unbroken-reach")
        if 671<=n<=691:
            ys=np.where(bone[301:345,176:234])[0]
            low=301+int(ys.max()) if len(ys) else -1
            supports.append(low)
            expect(328<=low<=335,"crown")
        if 689<=n<=700:
            expect(421<=amount(158,55,236,153)<=2170,"grip")
        if 691<=n<=700:
            expect(610<=amount(172,243,236,339)<=2320,"lower-face")
        if n==699:
            expect(20<=amount(238,20,253,34)<=135,"toe")
            expect(amount(182,46,193,66)>=34,"far-ankle")
            expect(amount(196,46,208,66)>=34,"near-ankle")
        if 601<=n<612:
            expect(232<=amount(121,81,166,122)<=1130,"left-returning-forehead")
            expect(232<=amount(305,81,350,122)<=1130,"right-returning-forehead")
        if n in (606,607):
            expect(135<=amount(316,98,342,112)<=364,"weak-crown")
        if n==604:
            expect(amount(430,70,485,160)<10,"damaged-edge")
            expect(amount(390,255,425,285)>28,"returning-foot")
        if n==273:
            expect(amount(426,254,477,350)<10,"paper-at-right")
    moving=[(n+11496,d) for n,d in motion if not 44<=n<=51]
    print(path.name,"areas",min(seen),max(seen),"crown",supports,
          "fastest",max(moving,key=lambda x:x[1]),"slowest",min(moving,key=lambda x:x[1]))
    return errors

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--earlier",type=Path,required=True)
    parser.add_argument("--picture",type=Path,required=True)
    args=parser.parse_args()
    before=scan(args.earlier)
    after=scan(args.picture)
    print("Earlier",before)
    print("Candidate",after)
    if (12195,"toe") not in before or after:
        raise ValueError("Recheck toe regression, contacts and hands")
if __name__=="__main__":
    main()
