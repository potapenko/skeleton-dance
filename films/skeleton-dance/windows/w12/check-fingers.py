"""Read the two open-hand accents on the delivered print, without any alignment."""
import argparse
import subprocess
from pathlib import Path
import tempfile

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)


def tips(image):
    # At row 159 the four hanging fingers no longer share the palm.
    # Their curved thumb stops higher and to the right.
    light = cv.cvtColor(image, cv.COLOR_BGR2GRAY) > 140
    line = light[159, 172:201]
    diff = np.diff(np.r_[0, line.astype(int), 0])
    runs = [(172+int(a), 172+int(b)) for a, b in
            zip(np.where(diff == 1)[0], np.where(diff == -1)[0])]
    thumb = int(light[151:157, 202:209].sum())
    return runs, thumb


def check(image):
    runs, thumb = tips(image)
    # Measured corridors around the unequal downward runs on both returns.
    spans = [(172, 178), (179, 185), (185, 192), (193, 200)]
    return (len(runs) == 4 and 3 <= thumb <= 24 and
            all(x <= a < b <= y for (x, y), (a, b) in zip(spans, runs)))


def evaluate(image, slot):
    print(slot, tips(image))
    assert check(image), f'Lost a digit or filled an opening at {slot}'
    # Each deliberate deletion acts on a fresh copy, never on the print.
    for l, r in [(172,178), (179,185), (185,192), (193,200), (202,209)]:
        missing = image.copy()
        missing[151:173, l:r] = 29
        assert not check(missing), f'Missed deletion of digit at x={l}'
    missing = image.copy()
    missing[153:173, 182:193] = 29
    assert not check(missing), 'Missed the W4 negative probe'
    runs, _ = tips(image)
    for (_, l), (r, _) in zip(runs, runs[1:]):
        fused = image.copy()
        fused[158:161, l:r] = 220
        assert not check(fused), f'Missed fusion at x={l}'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('picture', type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='open-hand-') as temp:
        path = Path(temp) / 'pair.bgr'
        subprocess.run(['ffmpeg','-nostdin','-xerror','-v','error','-threads','1',
                        '-filter_threads','1','-filter_complex_threads','1',
                        '-protocol_whitelist','file','-i',args.picture,'-an',
                        '-vf','select=eq(n\\,188)+eq(n\\,250),scale=488:360:flags=area,format=bgr24',
                        '-fps_mode','passthrough','-threads','1','-f','rawvideo',path],
                       check=True, timeout=80)
        for image, slot in zip(np.fromfile(path, 'uint8').reshape(2,360,488,3), (7090,7152)):
            evaluate(image, slot)


if __name__ == '__main__':
    main()
