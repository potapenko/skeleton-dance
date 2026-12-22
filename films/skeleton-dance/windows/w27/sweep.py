"""Check individual moving sticks through all w27 slots."""
import argparse
from pathlib import Path
import subprocess
import cv2 as cv
import numpy as np
from measurements import check_survey, guides, load, FIRST, STOP


def decoded(movie):
    cmd=['ffmpeg','-nostdin','-v','error','-threads','1','-filter_threads','1',
         '-filter_complex_threads','1','-i', movie,'-map','0:v:0','-vf',
         'scale=488:360:flags=area,format=bgr24','-fps_mode','passthrough',
         '-threads:v','1','-f','rawvideo','pipe:1']
    with subprocess.Popen(cmd, stdout=subprocess.PIPE) as p:
        for _ in range(571):
            raw=p.stdout.read(488*360*3)
            yield np.frombuffer(raw,np.uint8).reshape(360,488,3)
        if p.stdout.read(1) or p.wait(timeout=40):
            raise ValueError('Unexpected movie length or incomplete decode')


def sweep(frames,ticks,controls):
    active=iter(frames)
    tips=[[],[],[],[]]
    misses=[]
    for n in range(FIRST,STOP):
        a,b=ticks[n],ticks[n+1]
        for t in range(a,b):
            f=next(active)
            y=cv.cvtColor(f,cv.COLOR_BGR2GRAY)
            phase=(t-a)/(b-a)
            pt=controls[n]*(1-phase)+controls[n+1]*phase
            # This is a real layer change on the original, not a two-slot
            # translation through the left edge of the frame.
            if n in (6713,6714,6761,6762):
                pt[5:]=controls[n][5:]
            for i,j in enumerate([3,4,6,7]):
                x,v=map(int, np.rint(pt[j]))
                if not x:
                    continue
                patch=y[max(0,v-13):v+14, x-13:x+14]
                area=int((patch>163).sum())
                tips[i].append((area,t))
                if area<64:
                    misses.append((t, j, area))
    if next(active,None) is not None:
        raise ValueError('Unexpected tail')
    print('Near grip, tip, far grip, tip. Smallest area and global frame', *map(min,tips))
    print('Samples', *map(len,tips))
    if misses:
        print('Missing bone',len(misses),misses[:16])
        return False
    return True


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('packet', type=Path)
    parser.add_argument('study', type=Path)
    parser.add_argument('movie', type=Path)
    args=parser.parse_args()
    check_survey(args.study)
    _,ticks=load(args.packet)
    controls=guides(args.study/'gestures.txt')
    if not sweep(decoded(args.movie),ticks,controls):
        raise SystemExit(1)


if __name__=='__main__':
    main()
