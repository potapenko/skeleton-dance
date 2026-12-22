"""Inspect actual coded luminance, recurring contact and stationary ink in w30."""
import argparse
import json
from pathlib import Path
import subprocess as sp

import cv2 as cv
import numpy as np

from survey import CPU, runs


def samples(movie):
    info=json.loads(sp.check_output(["ffprobe","-v","error","-threads","1",
                                    "-show_streams","-of","json",movie],timeout=20))
    stream,=info["streams"]
    width,height=stream["width"],stream["height"]
    if (width,height) not in [(976,720),(2928,2160)] or stream["r_frame_rate"]!="60/1":
        raise ValueError("Use a registered comparison or the native w30 print")
    with sp.Popen(CPU+["-i",movie,"-an","-fps_mode","passthrough","-threads","1",
                       "-pix_fmt","yuv420p","-f","rawvideo","-"],stdout=sp.PIPE) as process:
        for frame in range(18989,19861):
            y=np.frombuffer(process.stdout.read(width*height),np.uint8).reshape(height,width)
            uv=np.frombuffer(process.stdout.read(width*height//2),np.uint8).reshape(2,height//2,width//2)
            yield frame,y,uv
        if process.stdout.read(1) or process.wait(timeout=40):
            raise ValueError("Unexpected print length")


def audit(movie):
    failures={}
    peaks={}
    def test(frame,label,ok):
        if not ok:
            failures.setdefault(label,[]).append(frame)

    def high(frame,label,value,ceiling):
        if label not in peaks or value>peaks[label][0]:
            peaks[label]=(round(float(value),3),frame)
        test(frame,label,value<=ceiling)

    def wash(frame,label,field,minimum):
        # Interior, clear of both pen boundaries. A horizontal sample sees
        # the entire change of the light vertically across the solid plane.
        profile=field.mean(axis=1)
        high(frame,label+" steps",np.max(np.abs(profile[4:]-profile[:-4])),4.8)
        test(frame,label+" contrast",np.ptp(profile)>=minimum)
        high(frame,label+" grain",np.std(field.astype(float)-profile[:,None]),3.8)

    previous=None
    title=None
    prior=None
    for f,y,uv in samples(movie):
        n=f-18989
        s=y.shape[0]//360
        small=cv.resize(y,(488,360),interpolation=cv.INTER_AREA)
        def patch(x,t,r,b):
            return y[t*s:b*s,x*s:r*s]

        if n==0:
            test(f,"both sockets ink",max(patch(90,247,95,251).mean(),
                                           patch(91,283,96,288).mean())<52)
        if n in (43,44,45):
            test(f,"top of arch",patch(156,151,181,160).mean()>170)
            for side,l,r in (("left",129,149),("right",154,173)):
                tips=runs(patch(l,200,r,202).mean(axis=0)>143)
                test(f,side+" tips on the arch",len(tips)==3 and
                     np.min(tips[:,1]-tips[:,0])>=.85*s)
        if 73<=n<=180 or 463<=n<=470:
            wash(f,"closed stone",patch(119,288,205,311),5.)
        if 183<=n<=233:
            support=small[319:337,300:364]
            contact=np.flatnonzero((support>146).any(axis=1))
            test(f,"support",len(contact)>0 and 329<=319+int(contact[-1])<=334)
            if n in (183,193,203,213,223,233):
                test(f,"knock",np.count_nonzero(patch(283,311,299,324)>141)>43*s*s)
            if n in (188,198,208,218,228):
                test(f,"release",np.count_nonzero(patch(283,311,299,324)>141)<6*s*s)
        if 323<=n<=415:
            # Five bone ends, four open valleys. Columns run from the
            # short high digit to the low one, before the grasp closes.
            section=patch(332,244,334,283).mean(axis=1)
            bands=runs(section>121)
            test(f,"five fingers",len(bands)==5 and
                 np.min(bands[:,1]-bands[:,0])>=s*.67 and
                 np.min(bands[1:,0]-bands[:-1,1])>=s*.55)
            if n==323: prior=patch(283,247,349,279).astype(np.int16)
            high(f,"waiting wrist drift",np.mean(np.abs(patch(283,247,349,279)-prior)),3.0)
        if 450<=n<=452:
            # Inspect the tips above the lip, not the adjacent headstone.
            test(f,"last tips",np.count_nonzero(patch(216,309,246,326)>137)>42*s*s)
        if n in (453,454):
            test(f,"cleared opening",patch(216,309,246,326).max()<99)
        if 470<=n<=534:
            area=int((small>55).sum())
            test(f,"closing direction",area>0 and (previous is None or area<=previous+50))
            previous=area
        if 535<=n<548 or n>=868:
            test(f,"black luma",np.max(y)<=19)
            test(f,"neutral blacks",np.max(np.abs(uv[:,::8,::8].astype(np.int16)-128))<=2)
        if 548<=n<868:
            ink=patch(170,157,324,216)
            area=np.count_nonzero(ink>127)/(s*s)
            if n==548:
                title=small.astype(np.int16)
                first=area
            if n<846:
                test(f,"lettering hold",abs(area-first)<first*.02)
                high(f,"steady card",np.abs(small-title).mean(),1.7)
                test(f,"D counter",patch(303,185,307,195).mean()<85)
                # Locate the staff in the openings, independently from
                # each stem. The bottom bowls have two sides per clef.
                for x,t in ((91,71),(87,99),(101,96),(219,76),(213,106),(228,102),
                            (298,83),(348,80),(131,290),(266,286),(302,289),(322,289)):
                    test(f,f"counter at {x},{t}",patch(x-1,t-1,x+1,t+1).mean()<126)
                # Both independent note-shaped tails still descend below
                # the staff. Their connected components must not merge.
                for label,x,t in (("left",87,110),("right",216,115)):
                    test(f,label+" note",np.count_nonzero(patch(x,t,x+12,t+16)>129)>22*s*s)
                if n in (548,549,552,599,600,719,720,843,844,845):
                    wash(f,"paper",patch(153,231,178,278),1.)
            level=np.percentile(ink[::s,::s],93)
            if n>=846:
                test(f,"fade",level<=last+1)
                if n in (866,867):test(f,"ghost before final black",level>=21)
            last=level
    print(movie.name, "872 decoded samples")
    for name,(peak,slot) in peaks.items():
        print(f"{name}: worst {peak} on {slot}")
    for name,frames in failures.items():
        print(f"{name}: {len(frames)} outside limits, first {frames[0]}, last {frames[-1]}")
    return not failures


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("movie",type=Path)
    args=parser.parse_args()
    if not audit(args.movie):
        raise SystemExit(1)
