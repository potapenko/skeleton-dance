"""Check the two faults reported on the first native w18 print."""
import argparse
from pathlib import Path
import subprocess

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)


def luma(path, index):
    # Local 649 is halfway to the next owner's pose. Read the encoded
    # in-between itself. Substituting either original exposure is invalid.
    pixels = subprocess.check_output([
        'ffmpeg','-v','error','-nostdin','-xerror','-threads','1','-filter_threads','1',
        '-filter_complex_threads','1','-ss',f'{index/60:.9f}','-protocol_whitelist','file',
        '-i',path,'-map','0:v:0','-an','-frames:v','1','-vf',
        'scale=488:360:flags=area,format=bgr24','-threads:v','1','-f','rawvideo','-'
    ], timeout=30)
    return cv.cvtColor(np.frombuffer(pixels,np.uint8).reshape(360,488,3),cv.COLOR_BGR2GRAY)


def inspect(path):
    foot = luma(path,20)
    tip = np.count_nonzero(foot[128:134,89:94]>126)
    fleck = np.count_nonzero(foot[134:137,96:99]>126)
    hand = luma(path,649)
    # There is real black pen around the moving fingers. Count the
    # unsupported ink separately from the outline immediately beside them.
    pen = cv.getStructuringElement(cv.MORPH_ELLIPSE,(5,5))
    support = cv.dilate((hand>120).astype(np.uint8),pen)
    dark = np.count_nonzero(((hand<38)&(support==0))[81:87,151:165])
    fingers = np.count_nonzero(hand[81:87,151:165]>120)
    print(path, 'tip',tip,'fleck',fleck,'unsupported ink',dark,'ivory',fingers)
    return 6<=tip<=20, fleck==0, dark<=8, fingers>=5


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('first',type=Path)
    cli.add_argument('revision',type=Path)
    args=cli.parse_args()
    old=inspect(args.first)
    now=inspect(args.revision)
    if any(old) or not all(now):
        raise SystemExit('Check both repairs at 10866 and 11495')
