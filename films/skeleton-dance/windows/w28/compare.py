"""Make a silent 60 Hz comparison on the verified camera schedule."""
import argparse
from contextlib import contextmanager
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import cv2 as cv
import numpy as np

from packet import ExposureSheet, FFMPEG, START, STOP


@contextmanager
def decode(movie):
    """Single-thread camera reduction. Finish each decode before starting another."""
    with TemporaryDirectory(prefix='w28-screen-') as scratch:
        data = Path(scratch)/'view.bgr'
        subprocess.run([*FFMPEG, '-i', movie, '-an', '-map', '0:v:0',
                        '-vf', 'scale=488:360:flags=area,format=bgr24', '-fps_mode',
                        'passthrough', '-threads:v', '1', '-f', 'rawvideo', data],
                       check=True, timeout=120)
        if data.stat().st_size != (STOP-START)*488*360*3:
            raise ValueError('Incomplete w28 comparison input')
        with data.open('rb') as reader:
            yield reader


def frame(reader):
    return np.frombuffer(reader.read(488*360*3), 'u1').reshape(360,488,3)


def panel(item, label):
    top = np.full((26,488,3), (28,19,16), 'u1')
    cv.putText(top,label,(9,18),cv.FONT_HERSHEY_DUPLEX,.5,(213,228,240),1,cv.LINE_AA)
    return np.vstack((top,item))


def screening(packet, earlier, picture, out):
    destination = out.resolve()
    if destination.is_relative_to(Path(__file__).resolve().parents[4]) or destination.exists():
        raise ValueError('Supply a new, private comparison movie')
    options = [*FFMPEG, '-f', 'rawvideo', '-pix_fmt', 'bgr24', '-s', '976x772',
               '-r', '60', '-i', 'pipe:0', '-an', '-vf',
               'scale=out_color_matrix=bt709:out_range=tv,format=yuv420p,setsar=1',
               '-c:v', 'libx264', '-preset', 'veryfast', '-tune', 'animation,zerolatency',
               '-threads:v', '1', '-x264-params', 'bframes=0:rc-lookahead=0:ref=1',
               '-crf', '13', '-color_range', 'tv', '-colorspace', 'bt709', '-color_trc',
               'bt709', '-color_primaries', 'bt709', '-video_track_timescale', '60000',
               destination]
    with ExposureSheet(packet) as source, decode(earlier) as a, decode(picture) as b:
        with subprocess.Popen(options, stdin=subprocess.PIPE) as ff:
            for slot in range(START, STOP):
                n = source.drawing[slot]
                original = cv.cvtColor(source[n], cv.COLOR_GRAY2BGR)
                first, now = frame(a), frame(b)
                overlay = cv.addWeighted(original,.5,now,.5,0)
                top = np.hstack((panel(original,f'Original   /   {n}'),panel(first,'Earlier colour')))
                bottom = np.hstack((panel(now,f'C++   /   {slot}'),panel(overlay,'Registered   /   50%')))
                ff.stdin.write(top)
                ff.stdin.write(bottom)
            ff.stdin.close()
            if ff.wait(timeout=30):
                raise RuntimeError('Could not encode comparison')
    subprocess.run([*FFMPEG, '-i', destination, '-threads:v', '1', '-f', 'null', '-'],
                   check=True, timeout=80)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('packet', 'earlier', 'picture', 'out'):
        parser.add_argument(name, type=Path)
    screening(**vars(parser.parse_args()))
