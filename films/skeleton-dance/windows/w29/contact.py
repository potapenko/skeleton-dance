"""Check the 7401 overlap at the delivery scale and through the next step."""
from pathlib import Path
import argparse
import csv
import subprocess

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)


def checks(arch,touch):
    # Native crop starts at x247, y110 in camera coordinates.
    first=cv.cvtColor(arch,cv.COLOR_BGR2GRAY)
    second=cv.cvtColor(touch,cv.COLOR_BGR2GRAY)
    band=first[166:179,130:145]
    clean=first[135:151,169:186]
    gap=second[158:168,205:309]
    # On touching there must be one separating pen stroke. Two
    # parallel edges reveal a punched opening or a duplicated brow.
    dark=gap<90
    # The socket enters the crop from the left. A padded white
    # column would count its interior as an extra contour. Count
    # transitions in the measured rows, then inspect that socket too.
    counts=(np.diff(dark.astype('i'),axis=1)==1).sum(axis=1)
    corner=int(dark[:,0].sum())
    return {
        'brow-shade':(float(band.mean()),110<band.mean()<206),
        'edge-above':(float(clean.mean()),clean.mean()>220),
        'one-edge':(int((counts==1).sum()),bool((counts==1).all())),
        'socket-at-edge':(corner,4<=corner<=8),
        'dark-orbit':(int(first[190:200,190:200].max()),first[190:200,190:200].max()<60)
    }


def pair(movie):
    args=['ffmpeg','-nostdin','-v','error','-xerror','-threads','1',
          '-filter_threads','1','-filter_complex_threads','1','-ss','6.4',
          '-i',movie,'-an','-vf',
          'trim=start_frame=25:end_frame=30,crop=408:396:1482:660,format=bgr24',
          '-fps_mode','passthrough','-threads:v','1','-f','rawvideo','pipe:1']
    raw=subprocess.check_output(args,timeout=40)
    return np.frombuffer(raw,np.uint8).reshape(5,396,408,3)


def audit(before,after,out):
    out.mkdir(exist_ok=False)
    plates=[]
    rejected=[]
    with (out/'arches.csv').open('w') as f:
        writer=csv.writer(f)
        writer.writerow(['take','test','reading','pass'])
        for tag,movie in [('before',before),('after',after)]:
            frames=pair(movie)
            plates.append(np.vstack(frames))
            bad=[]
            for name,(value,ok) in checks(*frames[1:3]).items():
                writer.writerow([tag,name,value,int(ok)])
                if not ok:
                    bad.append(name)
            rejected.append(bad)
    if not cv.imwrite(str(out/'arches.png'),np.hstack(plates)):
        raise IOError('Cannot save the contact study')
    print('Before and after',rejected)
    if 'one-edge' not in rejected[0] or 'brow-shade' not in rejected[0] or rejected[1]:
        raise ValueError('Inspect the touching heads again')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for name in ['before','after','out']:
        cli.add_argument('--'+name,type=Path,required=True)
    args=cli.parse_args()
    audit(args.before,args.after,args.out)
