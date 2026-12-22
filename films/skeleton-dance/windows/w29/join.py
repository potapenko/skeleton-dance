"""Check the shared hold between the two separately encoded prints."""
import argparse
import csv
from pathlib import Path
import subprocess

import cv2 as cv
import numpy as np

from survey import read_negative

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)


PARTS = {
    'upper-legs': (150, 0, 371, 80),
    'spine': (65, 35, 188, 217),
    'tips': (108, 184, 141, 225),
    'profiles': (50, 221, 111, 328),
    'marker': (0, 187, 49, 332),
    'lip': (35, 327, 266, 338),
    'lid': (107, 278, 290, 303),
    'fence': (236, 65, 482, 187),
}


def decode(movie, incoming):
    # The last key group begins at 864. Select all three frames of
    # 7587 and continue through the next support and first descent.
    args = ['ffmpeg', '-nostdin', '-xerror', '-v', 'error', '-threads', '1',
            '-filter_threads', '1', '-filter_complex_threads', '1']
    if not incoming:
        args += ['-ss', '14.4']
    count = 5 if incoming else 3
    vf = ('trim=start_frame=11,' if not incoming else '') + 'format=bgr24'
    args += ['-i', movie, '-an', '-vf', vf, '-frames:v', str(count),
             '-fps_mode', 'passthrough', '-threads:v', '1', '-f', 'rawvideo', 'pipe:1']
    with subprocess.Popen(args, stdout=subprocess.PIPE) as child:
        for _ in range(count):
            raw = child.stdout.read(2928*2160*3)
            frame = np.frombuffer(raw, np.uint8).reshape(2160, 2928, 3)
            yield cv.resize(frame, (488, 360), interpolation=cv.INTER_AREA)
            del frame, raw
        if child.wait(timeout=35):
            raise RuntimeError('Truncated join')


def measure(a, b):
    for part, (x, y, r, h) in PARTS.items():
        delta = cv.absdiff(a[y:h, x:r], b[y:h, x:r])
        yield part, float(delta.mean()), float((delta.max(axis=2) > 18).mean())


def fields(image, source):
    # At this camera stop dark ink has a well separated core. The
    # portion nearest ivory and the portion enclosed by it overlap.
    # Record each of them independently, without adding the counts.
    light = np.uint8(image > (160 if source else 157))
    ink = np.uint8(image < (54 if source else 35))
    edge = cv.dilate(light, np.ones((3,3),'u1'))
    interior = cv.morphologyEx(light, cv.MORPH_CLOSE,
                                cv.getStructuringElement(cv.MORPH_ELLIPSE,(17,17)))
    return light, ink, ink & edge, ink & interior


def ink_changes(packet, frames, out):
    # The first aperture includes the profile closest to the spine.
    # The lowest remaining cranium is already cut by the lip. The
    # leading one is covered throughout. Fixed boxes show a change
    # of occupancy as the visible heads cross them after the support.
    regions = {'upper-profile': (55,235,106,276),
               'second-profile': (55,276,106,314),
               'third-fragment': (55,314,106,328),
               'folded-tips': PARTS['tips'], 'cage': PARTS['spine'],
               'upper-legs': PARTS['upper-legs']}
    negative, clock = read_negative(packet)
    cuts = range(18986,18994)
    board = []
    with (out/'ink.csv').open('w') as stream:
        rows = csv.writer(stream)
        rows.writerow(['frame','drawing','part','reading','ivory','ink',
                       'ink-along-ivory','ink-in-openings'])
        for n, print_frame in zip(cuts,frames,strict=True):
            d = max(k for k,t in clock.items() if t<=n)
            ref = negative[d]
            picture = cv.cvtColor(print_frame,cv.COLOR_BGR2GRAY)
            row = []
            for kind,image in [('negative',ref),('picture',picture)]:
                layers = fields(image,kind=='negative')
                for key,(x,y,r,b) in regions.items():
                    values = [cv.countNonZero(a[y:b,x:r]) for a in layers]
                    rows.writerow([n,d,key,kind,*values])
                detail = np.dstack((layers[3],layers[0],layers[2]))*255
                row.extend([cv.cvtColor(image[190:334,40:155],cv.COLOR_GRAY2BGR),
                            detail[190:334,40:155]])
            if n>=18988:
                tile = cv.resize(np.hstack(row),None,fx=2,fy=2,interpolation=cv.INTER_NEAREST)
                cv.putText(tile,str(n),(3,18),cv.FONT_HERSHEY_SIMPLEX,.5,(231,200,150),1)
                board.append(tile)
    if not cv.imwrite(str(out/'ink.png'),np.vstack(board)):
        raise IOError('Cannot save the profiles')


def main():
    args = argparse.ArgumentParser(description=__doc__)
    for key in ('picture', 'next', 'packet', 'out'):
        args.add_argument('--'+key, required=True, type=Path)
    opt = args.parse_args()
    opt.out.mkdir(mode=0o700, exist_ok=False)
    frames = [*decode(opt.picture, False), *decode(opt.next, True)]
    ink_changes(opt.packet,frames,opt.out)
    issues = []
    with (opt.out/'parts.csv').open('w') as f:
        record = csv.writer(f)
        record.writerow(['frame', 'reference', 'part', 'mean-absolute-difference',
                         'fraction-over-18'])
        for slot, a in zip(range(18986, 18994), frames, strict=True):
            if slot == 18989:
                continue
            for part, mean, large in measure(a, frames[3]):
                record.writerow([slot, 18989, part, mean, large])
                if slot < 18989 and (mean >= 1.5 or large >= .02):
                    issues.append((slot, part, round(mean, 3), round(large, 4)))
                if slot == 18990 and part == 'profiles' and mean < 10:
                    issues.append((slot, 'descent did not resume'))
    board = np.vstack(frames)
    if not cv.imwrite(str(opt.out/'exposures.png'), board):
        raise IOError('Cannot save the view of the hold')
    print('Hold findings', issues)
    if issues:
        raise SystemExit(1)


if __name__ == '__main__':
    main()
