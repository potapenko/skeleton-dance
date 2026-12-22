"""A silent side-by-side review on the exact filmed exposure clock."""

import argparse
import csv
import hashlib
from pathlib import Path
import shutil
import subprocess as sp
import tempfile

import cv2 as cv
import numpy as np

cv.setNumThreads(1)
cv.ocl.setUseOpenCL(False)
CPU = ['ffmpeg', '-nostdin', '-n', '-xerror', '-loglevel', 'error',
       '-threads', '1', '-filter_threads', '1', '-filter_complex_threads', '1']
W, H = 488, 360


def decode(movie, out, frames, mono=False, first=0):
    with out.open('xb') as fp:
        seek = ['-ss', f'{first/60.:.9f}'] if first else []
        sp.run(CPU+seek+['-protocol_whitelist', 'file', '-i', movie, '-map', '0:v:0',
                    '-frames:v', str(frames),
                    '-vf', 'scale=488:360:flags=area', '-threads:v', '1',
                    '-pix_fmt', 'gray' if mono else 'bgr24', '-fps_mode', 'passthrough',
                    '-f', 'rawvideo', 'pipe:1'], check=True, stdout=fp, timeout=105)
    if out.stat().st_size != frames*W*H*(1 if mono else 3):
        raise ValueError('Incomplete picture')


def read(stream, k, mono=False):
    size = W*H*(1 if mono else 3)
    stream.seek(k*size)
    img = np.frombuffer(stream.read(size), np.uint8)
    if mono:
        return cv.cvtColor(img.reshape(H, W), cv.COLOR_GRAY2BGR)
    return img.reshape(H, W, 3)


def panel(picture, label):
    top = np.full((34, W, 3), (36, 25, 20), np.uint8)
    cv.putText(top, label, (10, 23), cv.FONT_HERSHEY_SIMPLEX, .52,
               (205, 239, 254), 1, cv.LINE_AA)
    return np.vstack((top, picture))


def compare(packet, before, after, output):
    with (packet/'timeline.csv').open() as ledger:
        clock = [(int(row['clip_drawing']), int(row['source_drawing']), j)
                 for row in csv.DictReader(ledger) if row['ownership']=='owned'
                 for j in range(int(row['film_start']), int(row['film_stop']))]
    if [n for _, _, n in clock] != list(range(9947, 10846)):
        raise ValueError('Incorrect presentation clock')
    if output.exists():
        raise FileExistsError(output)
    with tempfile.TemporaryDirectory(prefix='low-row-three-up-') as tmp:
        root = Path(tmp)
        if shutil.disk_usage(root).free < 3*2**30:
            raise OSError('Less than 3 GiB free')
        decode(packet/'original.mkv', root/'source', 383, True)
        encoder = CPU+['-f', 'rawvideo', '-pix_fmt', 'bgr24', '-s', '1464x394',
                       '-framerate', '60', '-i', 'pipe:0', '-an', '-vf',
                       'scale=out_color_matrix=bt709:out_range=tv,format=yuv420p',
                       '-c:v', 'libx264', '-crf', '13', '-preset', 'veryfast',
                       '-threads:v', '1', '-bf', '0', '-g', '24', '-colorspace', 'bt709',
                       '-color_primaries', 'bt709', '-color_trc', 'bt709', '-color_range', 'tv',
                       '-video_track_timescale', '60000', '-movie_timescale', '60000', '-f', 'h264', 'pipe:1']
        # One bounded section at a time. Decoders and encoder never
        # overlap. The short source clip retains its own exposure clock.
        with (root/'source').open('rb') as source, (root/'parts.h264').open('xb') as movie:
            for first in range(0,len(clock),48):
                batch = clock[first:first+48]
                with tempfile.TemporaryDirectory(dir=root) as small:
                    chunk = Path(small)
                    decode(before,chunk/'before',len(batch),first=first)
                    decode(after,chunk/'after',len(batch),first=first)
                    with ((chunk/'before').open('rb') as old, (chunk/'after').open('rb') as new,
                          sp.Popen(encoder,stdin=sp.PIPE,stdout=movie) as job):
                        for j,(idx,drawing,frame) in enumerate(batch):
                            strip=np.hstack((
                                panel(read(source,idx,True),f'Original   /   drawing {drawing}'),
                                panel(read(old,j),f'Previous colour print   /   {frame}'),
                                panel(read(new,j),f'C++  /  Cairo   /   {frame}')))
                            job.stdin.write(strip.tobytes())
                        job.stdin.close()
                        if job.wait(timeout=45):
                            raise RuntimeError('Incomplete comparison')
        sp.run(CPU+['-f','h264','-framerate','60','-i',root/'parts.h264','-an',
                    '-c:v','copy','-bsf:v','setts=ts=round(N/(60*TB)):duration=round(1/(60*TB))',
                    '-video_track_timescale','60000','-movie_timescale','60000',output],
               check=True,timeout=60)
        sp.run(CPU+['-i', output, '-threads:v', '1', '-f', 'null', '-'], check=True, timeout=60)
    with output.open('rb') as f:
        print(hashlib.file_digest(f,'sha256').hexdigest())


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('packet', 'baseline', 'movie', 'output'):
        cli.add_argument(key, type=Path)
    args = cli.parse_args()
    compare(args.packet, args.baseline, args.movie, args.output)
