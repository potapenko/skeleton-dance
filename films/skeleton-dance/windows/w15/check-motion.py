"""Check registration, alternating mouths and the first moving slot after a hold."""
import argparse
import csv
from pathlib import Path
import subprocess as sp

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)

# Coordinates on the 488 x 360 camera, measured independently for all four
# jaw fields. A dark inter-tooth line does not count as an open mouth.
mouths = ((118,170,140,179), (332,170,352,179),
          (77,286,103,299), (366,286,392,299))
solos = ((3578,120,132,23,26,1), (3530,351,133,24,26,-1),
         (3546,81,251,29,18,1), (3562,390,252,32,18,-1))


def clock(packet):
    with (packet/'timeline.csv').open() as stream:
        rows = [r for r in csv.DictReader(stream) if r['ownership']=='owned']
    cues = {}
    for row in rows:
        a,b = int(row['film_start']),int(row['film_stop'])
        for n in range(a,b):
            cues[n] = int(row['source_drawing']),(n-a)/(b-a)
    if list(cues)!=list(range(8501,9142)) or len(rows)!=256:
        raise ValueError("Use the checked w15 packet with both handles")
    return cues


def phase(d,u,solo):
    if solo<=d<solo+14:
        return min(3,d+u-solo,solo+13-d-u)
    if d==3640:
        return 3-u
    if d==3641:
        return 2
    if 3594<=d<3645:
        return min(3,d+u-3594,3644.-d-u)
    return -1


def eye_pair(y,x,t,side):
    # This box moves with the head on release. A fixed box would report
    # all eight openings gone at 9111, though they are clearly in view.
    crop = y[t-12:t+26,x-32:x+32]
    if side<0:
        crop = crop[:,::-1]
    count,_,boxes,centres = cv.connectedComponentsWithStats(np.uint8(crop<92))
    holes = [(centres[j,0]-32,centres[j,1]-12) for j in range(1,count)
             if boxes[j,4]>=65 and boxes[j,2]<33 and boxes[j,3]<=27]
    return (any(x<-2 and y>-3 for x,y in holes) and
            any(x>5 and y<9 for x,y in holes))


def read_print(path,cues):
    command = ['ffmpeg','-v','error','-nostdin','-xerror','-threads','1',
               '-filter_threads','1','-filter_complex_threads','1','-i',path,
               '-an','-vf','scale=488:360:flags=area,format=bgr24',
               '-fps_mode','passthrough','-threads:v','1','-f','rawvideo','-']
    failures = dict(rest=[],flight=[],eye_pair=[],jaw=[])
    switches = [[] for _ in mouths]
    previous = [False]*4
    tests = 0
    with sp.Popen(command,stdout=sp.PIPE) as movie:
        for n,(d,u) in cues.items():
            data = movie.stdout.read(488*360*3)
            if len(data)!=488*360*3:
                raise ValueError(f'Short decode at {n}')
            y = cv.cvtColor(np.frombuffer(data,'u1').reshape(360,488,3),cv.COLOR_BGR2GRAY)
            if n in (8501,8821):
                ground = y.copy()
            changed = np.count_nonzero(cv.absdiff(y,ground)>30)
            if any(l<=d<r for l,r in ((3397,3401),(3481,3485),(3518,3530),
                    (3544,3546),(3560,3562),(3576,3578),(3592,3594),(3645,3653))):
                if changed>5:
                    failures['rest'].append(n)
            if 3401<=d<3480 and changed<150:
                failures['flight'].append(n)
            if 3597<=d<3640:
                for j,(l,t,r,b) in enumerate(mouths):
                    opening = np.count_nonzero(y[t:b,l:r]<95)>104
                    if opening!=previous[j]:
                        switches[j].append(n)
                    previous[j] = opening
                    if opening!=(3599<=d<3629 and (d-3599)%4<2):
                        failures['jaw'].append((n,j))
            for j,(solo,x,y0,sx,sy,side) in enumerate(solos):
                q = phase(d,u,solo)
                if q<2:
                    continue
                f = (3-q)**2*(q-1)
                tests += 1
                if not eye_pair(y,round(x+sx*side*f),round(y0+sy*f),side):
                    failures['eye_pair'].append((n,j))
        if movie.stdout.read(1) or movie.wait(timeout=15):
            raise ValueError("Unexpected duration or decoder failure")
    print(path.name, tests,'paired looks', [len(s) for s in switches],'switches')
    print('Upper left onsets and closures',switches[0])
    for rule,misses in failures.items():
        print(rule,len(misses),misses[:4])
    return failures


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for arg in ('packet','baseline','movie'):
        cli.add_argument(arg,type=Path)
    args = cli.parse_args()
    exposures = clock(args.packet)
    old = read_print(args.baseline,exposures)
    new = read_print(args.movie,exposures)
    if not old['jaw'] or not old['rest']:
        raise SystemExit('Expected the pinned early switch and unstable empty view')
    if any(new.values()):
        raise SystemExit('Recheck the marked performances')
