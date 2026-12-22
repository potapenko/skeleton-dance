"""Inspect local material and openings on the real 60 Hz print.

This is a supplement to the common editorial cycle. It locates a failing
frame in film coordinates. It cannot certify a drawing or a join.
"""
import argparse
import csv
from pathlib import Path
import struct
import subprocess

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)


def poses(file):
    data=file.read_bytes()
    magic,signature=struct.unpack("<8sQ",data[:16])
    if magic!=b"QUART.02":
        raise ValueError("Wrong drawing book")
    from survey import checksum
    if checksum(data[16:])!=signature:
        raise ValueError("Damaged drawing book")
    return np.frombuffer(data,dtype="<f4",offset=16).reshape(323,4,490)


def samples(table,timeline):
    # Independent evaluation on the packet grid, including the last
    # midpoint requiring look-ahead. Do not seek the movie by seconds.
    with timeline.open() as f:
        owned=[r for r in csv.DictReader(f) if r["ownership"]=="owned"]
    def rate(x,y):
        z=np.zeros_like(x)
        np.divide(2*x*y,x+y,out=z,where=x*y>0.)
        return z
    for k,r in enumerate(owned):
        first,end=int(r["film_start"]),int(r["film_stop"])
        if int(r["source_drawing"])!=3653+k:
            raise ValueError("Unordered packet")
        a,b=table[k:k+2]
        l=rate(a-table[max(k-1,0)],b-a)
        h=rate(b-a,table[min(322,k+2)]-b)
        for n in range(first,end):
            u=(n-first)/(end-first)
            yield n,a+(b-a)*(u*u*(3-2*u))+u*(1-u)*((1-u)*l-u*h),a if u<.5 else b


def projection(movie):
    with subprocess.Popen(["ffmpeg","-nostdin","-v","error","-xerror","-threads","1",
        "-filter_threads","1","-filter_complex_threads","1","-i",movie,
        "-an","-vf","scale=976:720:flags=area,format=bgr24","-fps_mode","passthrough",
        "-threads","1","-f","rawvideo","pipe:1"],stdout=subprocess.PIPE) as proc:
        for _ in range(805):
            data=proc.stdout.read(976*720*3)
            yield np.frombuffer(data,"u1").reshape(720,976,3)
        if proc.stdout.read(1) or proc.wait(timeout=8):
            raise ValueError("Incomplete or long input")


def inspect(timeline,curves,movie):
    record={}
    errors=[]
    def check(name,n,lane,value,minimum):
        if name not in record:
            record[name]=[0,float("inf"),None,None]
        m=record[name]
        m[0]+=1
        if value<m[1]:
            m[1:]=[float(value),n,lane]
        if value<minimum:
            errors.append((name,n,lane,round(float(value),2)))
    samples_seen=0
    for image,(n,sample,keys) in zip(projection(movie),samples(poses(curves),timeline),strict=True):
        if n!=9142+samples_seen:
            raise ValueError("Changed clock")
        samples_seen+=1
        grey=cv.cvtColor(image,cv.COLOR_BGR2GRAY)
        def patch(at,size):
            x,y=np.rint(at*2).astype(int)
            return grey[max(0,y-size):y+size,max(0,x-size):x+size]
        for i,(row,evt) in enumerate(zip(sample,keys)):
            key=int(evt[0])
            if key<3659 or not row[7]:
                continue
            head=row[68:162].reshape(-1,2)
            # Use an interior landmark away from all ink. The low and
            # high positions of the moving shoulder cannot hide the brow.
            crest=.5*(head[5]+head[6])
            middle=.43*crest+.57*row[8:10]
            if 2<middle[0]<486:
                check("crown",n,i,patch(middle,3).mean(),174)
            for j,label in [(21,"left socket"),(29,"right socket")]:
                eye=head[j:j+8].mean(0)
                if 2<eye[0]<486 and key>=3661:
                    check(label,n,i,255-patch(eye,2).min(),180)
            if key>=3757:
                for j,label in ((3,"screen left"),(7,"screen right")):
                    wrist=row[8+2*j:10+2*j]
                    if 3<wrist[0]<485:
                        check(label+" wrist",n,i,patch(wrist,6).max(),153)
                for j,label in [(12,"left heel"),(16,"right heel")]:
                    heel=row[8+2*j:10+2*j]
                    if 3<heel[0]<485:
                        check(label,n,i,patch(heel,6).max(),153)
                cage=row[168:362].reshape(-1,2)
                for k in range(8):
                    gap=cage[21+8*k:29+8*k].mean(0)
                    if 2<gap[0]<486:
                        check("costal opening "+str(k+1),n,i,255-patch(gap,2).min(),174)
    for name,(count,worst,n,lane) in record.items():
        print(name,count,"worst",round(worst,2),"at",n,"lane",lane)
    if errors:
        print("Suspect exposures",len(errors))
        for row in errors[:32]:
            print(*row)
        raise SystemExit(1)


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("timeline",type=Path)
    p.add_argument("curves",type=Path)
    p.add_argument("movie",type=Path)
    args=p.parse_args()
    inspect(args.timeline,args.curves,args.movie)
