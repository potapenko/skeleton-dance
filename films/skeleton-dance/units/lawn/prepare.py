"""Extract the registered pan and scenery curves from two private studies."""
import argparse
import hashlib
import os
from pathlib import Path
import struct


def register_landing(book):
    # Shared landmarks in the two pans constrain the change of origin.
    # No camera correction is applied to the dancer.
    targets = [(0, 0), (140, .50), (300, -.07), (650, -.18),
               (805, -1.4), (950, -2.14), (1117, -2.83)]

    def correction(x):
        for (l,a),(r,b) in zip(targets,targets[1:]):
            if x<=r:
                q=max(0.,(x-l)/(r-l))
                return a+(b-a)*q*q*(3-2*q)
        return targets[-1][1]

    data=book.read_text().splitlines()
    if data[0]=="camera-v1":
        rows=[(n,0,x,y,0,0) for n,x,y in (map(int,s.split()) for s in data[1:])]
    elif data[0].startswith("w11-v2 "):
        rows=[list(map(int,s.split())) for s in data[-205:]]
    else:raise ValueError("Wrong landing study")
    if [row[0] for row in rows]!=list(range(2554,2759)):
        raise ValueError("Check the incoming camera and its handle")
    _,_,x0,y0,_,_=rows[-2]
    for _,_,x,y,_,_ in rows[:-1]:
        u=(x-x0)/1024.
        yield (u*.99685,(y-y0)/1024.+correction(u))


def register_stride(book):
    data=book.read_bytes()
    if data[:8]!=b'STRIDE01':raise ValueError("Wrong stride study")
    pos=12
    for _ in range(struct.unpack_from("<i",data,8)[0]):
        pos+=4+17*8
        for _ in range(3):
            groups=struct.unpack_from("<i",data,pos)[0]
            pos+=4
            for _ in range(groups):
                pos+=4+struct.unpack_from("<i",data,pos)[0]*4
    pan=[]
    for expected in range(2758,3013):
        n,_,_,_,x,y=struct.unpack_from("<iiffff",data,pos)
        if n!=expected:raise ValueError("Gap in the outgoing camera")
        pos+=24
        pan.append((x,y))
    return pan,data[pos:]


def build(landing,stride):
    anchors=list(register_landing(landing))
    second,roll=register_stride(stride)
    assert len(anchors)==204 and len(second)==255
    data=b'LAWN0001'+b''.join(struct.pack('<ff',*p) for p in anchors+second)+roll
    if hashlib.sha256(data).hexdigest()!=EXPECTED:
        raise ValueError("Camera or background differs from the registered solo")
    return data


EXPECTED="645e2bc05d7da2d297a677f1a3633414a8903f2314a39eec4a920159af61a5a9"

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for key in ("landing","stride","out"):
        parser.add_argument("--"+key,type=Path,required=True)
    args=parser.parse_args()
    os.umask(0o077)
    payload=build(args.landing,args.stride)
    with args.out.open("xb")as f:f.write(payload)
