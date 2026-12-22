"""Compare the registered w27 and w28 enamel on each side of slot 17330.

A common background can hide a material change in a whole-frame difference.
Take medians inside the exposed bone in fixed camera windows. Also check the
immediate splice, independently of the surrounding four-slot medians.
"""
import argparse
from pathlib import Path
import subprocess
import cv2 as cv
import numpy as np

from packet import FFMPEG

# Regions never follow a highlight or shift a picture to improve the result.
PATCHES = {
    "partner forehead": (430,262,461,278),
    "partner jaw": (433,302,475,326),
    "rear legs": (235,232,277,309),
    "partner feet": (235,311,305,337),
    "exposed bars": (330,258,413,309),
    "player forehead": (174,63,226,90),
    "player jaw": (175,121,221,147),
    "player ribs": (128,111,189,173),
    "player pelvis": (122,187,195,229),
    "player shins": (66,258,231,296),
    "player toes": (74,293,222,312)
}


def sample(image):
    """Erode just inside the enamel on the original 488 by 360 camera grid."""
    rgb = cv.cvtColor(image,cv.COLOR_BGR2RGB)
    pen = ((rgb[:,:,0] >= 176) & (rgb[:,:,1] >= 147) &
           (rgb[:,:,2] >= 117) & (rgb[:,:,0] > rgb[:,:,2]))
    core = cv.erode(pen.astype('u1'), np.ones((3,3),'u1')) > 0
    result = {}
    for name, (x,y,r,b) in PATCHES.items():
        window = np.s_[y:b,x:r]
        pixels = rgb[window][core[window]]
        if len(pixels) < 24:
            raise ValueError(f'No readable bone in {name}')
        result[name] = np.median(pixels,axis=0)
    return result


def read(movie, incoming):
    # The last seven samples of w27 and first seven of w28. Slot 564
    # is exactly 9.4 s into the 571-frame w27.
    seek = [] if incoming else ['-ss','9.4']
    cmd = [*FFMPEG,*seek,'-i',movie,'-map','0:v:0','-an','-vf',
           'scale=488:360:flags=area,format=bgr24','-frames:v','7','-fps_mode',
           'passthrough','-threads:v','1','-f','rawvideo','pipe:1']
    raw = subprocess.check_output(cmd, timeout=25)
    return [sample(image) for image in np.frombuffer(raw,'u1').reshape(7,360,488,3)]


def compare(left, right):
    failures = []
    def triplet(rgb):
        return '/'.join(str(round(x))for x in rgb)
    for name in PATCHES:
        before = np.stack([f[name] for f in left])
        after = np.stack([f[name] for f in right])
        change = np.max(np.abs(after[0]-before[-1]))
        neighbourhood = np.max(np.abs(np.median(after[:4],axis=0)-np.median(before[-4:],axis=0)))
        print(name,triplet(before[-1]),triplet(after[0]),
              'splice',change,'surround',neighbourhood)
        if change>9 or neighbourhood>9:
            failures.append(name)
    return failures


if __name__ == '__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('w27',type=Path)
    cli.add_argument('earlier_w28',type=Path)
    cli.add_argument('w28',type=Path)
    args=cli.parse_args()
    left=read(args.w27,False)
    print('Earlier w28')
    rejected=compare(left,read(args.earlier_w28,True))
    if not {'partner forehead','rear legs'} <= set(rejected):
        raise SystemExit('The first print should expose both opposing light changes')
    print('Current w28')
    failures=compare(left,read(args.w28,True))
    if failures:
        raise SystemExit('Revisit '+', '.join(failures))
