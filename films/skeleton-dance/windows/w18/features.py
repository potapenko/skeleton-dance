"""Repeatable camera readings of the quartet, including both sides of each role.

Each line names a physical landmark, scan endpoints and ordered intersections.
Runs crossing another surface are evidence for inspection, not inferred anatomy.
"""
import argparse
import csv
from pathlib import Path

import cv2 as cv
import numpy as np

from survey import FIRST, STOP, pose, quarter, read_picks, read_source, register


def cuts(cast):
    # The head and the cage frequently lead the pelvis in opposite directions.
    # Read teeth across the jaw and ribs across the changing chest plane.
    head, chest, hip = cast[:3]
    for side in (-1, 1):
        face = head + [7*side, 5]
        yield 'socket', side, face- [7,0], face+[7,0], 'dark', 58
        jaw = head + [6*side,17]
        yield 'teeth', side, jaw-[6,0], jaw+[6,0], 'dark', 80
        down = hip-chest
        down /= max(1,np.linalg.norm(down))
        lateral = np.array([down[1],-down[0]])
        flank = chest+lateral*side*12
        yield 'ribs', side, flank-down*22, flank+down*23, 'light', 102
        elbow, grip = cast[(3 if side<0 else 5):(5 if side<0 else 7)]
        knee, ankle, toe = cast[7:10] if side<0 else cast[10:13]
        for name, start, end, at, half in [
                ('fingers', elbow, grip, 1., 13),
                ('knee', hip, knee, .97, 9),
                ('shin', knee, ankle, .64, 9),
                ('toe', ankle, toe, .67, 8)]:
            u = end-start
            cross = np.array([-u[1],u[0]])*(half/max(1.,np.linalg.norm(u)))
            point = start+at*u
            yield name, side, point-cross, point+cross, 'light', 125


def runs(image, a, b, direction, threshold):
    n = round(np.linalg.norm(b-a))+1
    xy = np.linspace(a,b,n)
    x,y = np.floor(xy).astype(int).T
    visible = (x>=0)&(x<488)&(y>=0)&(y<360)
    if not visible.any():
        return 'off', []
    level = image[y.clip(0,359), x.clip(0,487)]
    m = level<threshold if direction=='dark' else level>threshold
    edges = np.flatnonzero(np.diff(np.r_[False,m & visible,False])).reshape(-1,2)
    return 'full' if visible.all() else 'clipped', [(int(l),int(r)) for l,r in edges]


def record(packet, folder, out):
    picks = read_picks(folder/'joints.txt')
    gaze = {int(line.split()[0]):line.split()[1] for line in (folder/'faces.txt').read_text().splitlines()
            if line and not line.startswith('#')}
    with (packet/'timeline.csv').open() as f:
        slots = {int(r['source_drawing']):int(r['film_start']) for r in csv.DictReader(f)}
    with read_source(packet) as source, out.open('x') as f:
        writer = csv.writer(f)
        writer.writerow(['frame','drawing','pose','identity','socket-reading','part','side',
                         'from-x','from-y','through-x','through-y','coverage','material',
                         'level','runs','ordered-intervals'])
        for key, cast in picks.items():
            if key==STOP:
                continue
            _, transforms = register(source, key)
            for n, matrix in transforms.items():
                plate = source[n]
                for i,p in enumerate(cast):
                    role = (i-quarter(n))%4
                    pts = p@matrix[:,:2].T+matrix[:,2]
                    for name,side,a,b,polarity,level in cuts(pts):
                        coverage, marks = runs(plate,a,b,polarity,level)
                        writer.writerow([slots[n],n,key,role+1,gaze[key][i],name,side,
                                         *a.round(2),*b.round(2),coverage,polarity,level,len(marks),
                                         ' '.join(f'{l}-{r}' for l,r in marks)])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('packet','folder','out'):
        parser.add_argument(name,type=Path)
    options = parser.parse_args()
    record(options.packet,options.folder,options.out)
