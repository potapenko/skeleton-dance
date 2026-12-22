"""Project unlit poses, each player's visible pieces and the independent set."""
import csv
from pathlib import Path
import subprocess
import sys

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)


def samples(packet):
    with (packet/'timeline.csv').open() as stream:
        for row in csv.DictReader(stream):
            if row['ownership']!='owned':
                continue
            a,b=int(row['film_start']),int(row['film_stop'])
            for step in range(b-a):
                yield a+step,int(row['source_drawing']),step,b-a


def inspect(executable,packet,out):
    out.mkdir(exist_ok=False)
    cues=list(samples(packet))
    if len(cues)!=878 or cues[0][0]!=18111 or cues[-1][0]!=18988:
        raise ValueError('Check the assignment')
    # The solo layers describe the visible areas at the selected pose.
    # They leave the unassignable fragments in the common pile.
    actors=[0,45,50,55,60,110,180,190,262,307,350,383,400,488,500,650,825,860,875]
    detail=[0,50,110,187,190,272,285,307,335,340,425,850,875]
    sets=[0,640,648,649,650,651,660,721,845,846,847,848,870,875,877]
    findings=[]
    for layer,frames in [('flat',detail),('roll',sets),('set',sets),
                         *((f'solo{i}',actors) for i in range(1,5))]:
        selector=''.join('%d %d %d %d\n'%cues[n] for n in frames)
        with subprocess.Popen([executable,'720',layer],stdin=subprocess.PIPE,stdout=subprocess.PIPE) as child:
            child.stdin.write(selector.encode())
            child.stdin.close()
            for n in frames:
                data=child.stdout.read(720*976*4)
                frame=np.frombuffer(data,np.uint8).reshape(720,976,4)
                picture=cv.resize(frame[:,:,:3],(488,360),interpolation=cv.INTER_AREA)
                name='line' if layer=='flat' else layer
                if not cv.imwrite(str(out/f'{name}-{n}.png'),picture):
                    raise RuntimeError('Cannot save inspection')
                if layer.startswith('solo') and n in (488,500,650,825,860,875):
                    area=int((picture[:,:,0]>169).sum())
                    hidden=n==875 and layer=='solo4'
                    if (hidden and area) or (not hidden and area<=100):
                        findings.append((layer,n,area))
            if child.stdout.read(1) or child.wait(timeout=20):
                raise RuntimeError('Unexpected output from measure')
    if findings:
        raise RuntimeError(f'Check the isolated skulls {findings}')


if __name__=='__main__':
    inspect(*(Path(v) for v in sys.argv[1:]))
