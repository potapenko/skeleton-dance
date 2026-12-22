"""Measure the returning cemetery in camera units. The projection reads only positions."""
import argparse
import hashlib
import os
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory

import cv2 as cv
import numpy as np

cv.setNumThreads(0)
cv.ocl.setUseOpenCL(False)

SOURCE="3800e7ff02f28aac8f9f093fd413ac76bca7350e7929cbd167e99d9188f3f00b"
PLANES="cb7f92defebdf64fcc0bbe54d0f40adffb03208a220378b439c69edbce373d68"
LAWN="645e2bc05d7da2d297a677f1a3633414a8903f2314a39eec4a920159af61a5a9"
MEASURED="2e4f09677f3d5f12fbdb94c2da9b8bb81b8540acf59a4bf0fa51cd01c6742b8a"
PERIOD=1973
FIRST=2554
STOP=7807
RANGES=((3653,5389),(5893,6277),(6277,6517),(6517,6697),(7237,7807))
# On each of these intervals multiple stationary markers identify a held
# view, even while the dancers or the negative move. Ends are exclusive.
HOLDS=((3653,3846),(3892,3910),(3956,4045),(4077,4103),(4148,4166),
       (4212,4302),(4333,4874),(4930,4934),(5102,5134),(5356,5389),
       (5893,6277),(6277,6517),(6575,6697),(7237,7497),(7587,7807))


def digest(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f,"sha256").hexdigest()


def landforms(frame,survey):
    # Use the established camera of the solo to sample each landmark from
    # several screen positions. A robust estimate excludes moving bones.
    # This small search image exists only during offline calibration.
    pan=np.frombuffer(survey.read_bytes(),dtype="<f4",offset=8,count=918).reshape(459,2)
    origin=(1350-pan[:,0])%PERIOD
    sheet=np.empty((204,PERIOD),np.uint8)
    for start in range(0,PERIOD,32):
        width=min(32,PERIOD-start)
        at=(start-origin)%PERIOD
        valid=np.where((at>=2)&(at+width<486))[0]
        samples=[]
        for target in np.linspace(15,440,17):
            i=valid[np.argmin(np.abs(at[valid]-target))]
            if i not in samples:
                samples.append(i)
        cells=[]
        for i in samples:
            mapping=np.float32([[1,0,at[i]],[0,1,pan[i,1]]])
            cells.append(cv.warpAffine(frame(FIRST+int(i)),mapping,(width,204),
                         flags=cv.INTER_LINEAR|cv.WARP_INVERSE_MAP,borderMode=cv.BORDER_REPLICATE))
        sheet[:,start:start+width]=np.median(np.stack(cells),axis=0).astype(np.uint8)
    return sheet


def texture(a):
    sharp=cv.GaussianBlur(a,(5,5),.9)
    return cv.addWeighted(sharp,.78,cv.GaussianBlur(a,(0,0),6),-.6,100)


def locate(world,exposure):
    # The upper branches and grave caps survive most torso crossings.
    patch=texture(exposure[:180,:])[24:128,12:476]
    scores=cv.matchTemplate(world[:175],patch,cv.TM_CCOEFF_NORMED)
    _,peak,_,(x,y)=cv.minMaxLoc(scores)
    def refine(values,k):
        if k==0 or k+1==len(values):
            return 0.
        a,m,b=map(float,values[k-1:k+2])
        return .5*(b-a)/(2*m-a-b) if 2*m>a+b else 0.
    return x-12+refine(scores[y],x),24-y-refine(scores[:,x],y),peak


def measure(frame,survey):
    sheet=landforms(frame,survey)
    world=texture(np.hstack((sheet,sheet[:,:500])))
    result={}
    for first,end in RANGES:
        rows=np.array([locate(world,frame(i)) for i in range(first,end)])
        # The expanding skull and closing iris can hide every landmark.
        # Recover the fixed origin only from the visible views on that hold.
        for a,b in HOLDS:
            if first<=a and b<=end:
                cluster=rows[a-first:b-first]
                reliable=cluster[cluster[:,2]>.40]
                if len(reliable)<2:
                    raise ValueError(f"Insufficient landmarks on hold {a}")
                cluster[:]=np.median(reliable,axis=0)
        if rows[:,2].min()<.145:
            raise ValueError("Review a moving landmark before rebuilding the clock")
        # Unwrap the paper before interpolation, including the two very
        # fast passages. The actor keeps the independently measured pose.
        rows[:,0]=np.unwrap(rows[:,0],period=float(PERIOD))
        if np.abs(np.diff(rows[:,0])).max()>70:
            raise ValueError("Camera left the measured roll")
        for i,(x,y,_) in enumerate(rows):
            # Suppress isolated vertical weave and retain the slow lift
            # in the split and the travelling horizon in the balance.
            near=rows[max(0,i-2):i+3,1]
            v=float(np.median(near))
            result[first+i]=(round(x*16),round(v*16))
    return result


def build(frame,survey):
    if digest(survey)!=LAWN:
        raise ValueError("Wrong lawn registration")
    positions=measure(frame,survey)
    return b'PANROLL1'+b''.join(struct.pack('<iih',n,x,y) for n,(x,y) in positions.items())


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source",type=Path,required=True)
    cli.add_argument("--survey",type=Path,required=True)
    cli.add_argument("--out",type=Path,required=True)
    args=cli.parse_args()
    os.umask(0o077)
    if args.out.exists() or args.out.resolve().is_relative_to(Path(__file__).resolve().parents[4]):
        raise ValueError("Select a new private path outside the checkout")
    if digest(args.source)!=SOURCE:
        raise ValueError("Recheck the source edition")
    with TemporaryDirectory(prefix="cemetery-roll-") as tmp:
        path=Path(tmp)/"sample.y"
        subprocess.run(["ffmpeg","-v","error","-nostdin","-n","-xerror","-threads","1",
            "-filter_threads","1","-filter_complex_threads","1","-protocol_whitelist","file",
            "-i",args.source,"-map","0:v:0","-an","-vf",f"trim=start_frame={FIRST}:end_frame={STOP},format=gray",
            "-threads:v","1","-fps_mode","passthrough","-f","rawvideo",path],timeout=100,check=True)
        if digest(path)!=PLANES:
            raise ValueError("Different camera samples")
        with path.open("rb") as src:
            def frame(index):
                data=os.pread(src.fileno(),488*360,(index-FIRST)*488*360)
                return np.frombuffer(data,np.uint8).reshape(360,488)
            book=build(frame,args.survey)
        if hashlib.sha256(book).hexdigest()!=MEASURED:
            raise ValueError("Review a changed camera measurement")
        print("Camera",MEASURED)
        with args.out.open("xb") as out:
            out.write(book)


if __name__=="__main__":
    main()
