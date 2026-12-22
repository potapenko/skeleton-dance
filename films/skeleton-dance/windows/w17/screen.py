"""Replay the local landmarks on two actual prints, in display order."""
from argparse import ArgumentParser
from pathlib import Path
import subprocess
import numpy as np

TAGS = ('crown', 'left-socket', 'right-socket', 'nose', 'jaw', 'sternum',
        'pelvis', 'left-elbow', 'left-wrist', 'right-elbow', 'right-wrist',
        'left-knee', 'left-heel', 'right-knee', 'right-heel')


def levels(path, points):
    # One common two-sample observation grid, even for the earlier print.
    frame = (720, 976, 3)
    cmd = ['ffmpeg', '-nostdin', '-v', 'error', '-xerror', '-threads', '1',
           '-filter_threads', '1', '-filter_complex_threads', '1',
           '-protocol_whitelist', 'file', '-i', path, '-map', '0:v:0', '-an',
           '-vf', 'scale=976:720:flags=area', '-fps_mode', 'passthrough',
           '-threads:v', '1', '-pix_fmt', 'rgb24', '-f', 'rawvideo', 'pipe:1']
    samples = np.empty(points.shape[:2]+(3,), np.float32)
    # The eye and nasal openings are dark. A wrist or ankle centre may
    # lie on a separator. Measure its near edge as well as its middle.
    u, v = np.meshgrid(np.arange(-6, 7), np.arange(-6, 7))
    radius = np.hypot(u, v)
    with subprocess.Popen(cmd, stdout=subprocess.PIPE) as job:
        for slot in range(899):
            raw = job.stdout.read(int(np.prod(frame)))
            rgb = np.frombuffer(raw, np.uint8).reshape(frame)
            ix = slice(4*slot, 4*slot+4)
            x, y = np.rint(points[ix]*2.-.5).astype(int).transpose(2,0,1)
            near = rgb[np.clip(y[:,:,None,None]+v, 0, 719),
                       np.clip(x[:,:,None,None]+u, 0, 975)]
            samples[ix,:4] = np.median(near[:,:4,radius<1.6], axis=2)
            samples[ix,4] = np.percentile(near[:,4,radius<3.], 72, axis=1)
            samples[ix,5:] = np.percentile(near[:,5:,radius<=6.], 90, axis=2)
        if job.stdout.read(1) or job.wait():
            raise RuntimeError('Expected 899 complete pictures')
    return samples


def check(book, before, after):
    table = np.loadtxt(book)
    if (table.shape != (3596, 33) or
            not np.array_equal(table[:,0], np.repeat(np.arange(9947,10846),4)) or
            not np.array_equal(table[:,2], np.tile(np.arange(4),899))):
        raise ValueError('Need every frame for every performer')
    points = table[:,3:].reshape(-1,len(TAGS),2)
    failures = 0
    for movie in (before, after):
        print(movie.name,flush=True)
        rgb = levels(movie,points)
        luma = rgb @ np.array([.2126,.7152,.0722])
        for k,name in enumerate(TAGS):
            value = luma[:,k]
            in_view = (points[:,k,0]>=0)&(points[:,k,0]<488)
            misses = (value>73. if k in (1,2,3) else value<125.) & in_view
            slots = table[misses,:3].astype(int)
            limits = np.round(np.percentile(value[in_view],[0,50,100])).astype(int)
            print(name, 'observed',int(in_view.sum()), 'luma',*limits,
                  'flags',len(slots), 'first',slots[:3].tolist())
            if movie==after and k<5:
                failures+=len(slots)
        # Dark occluding ink on a joint requires inspection, not an
        # automatic instruction to repaint the material.
        print('Jaw and forehead warmth delta, p95',
              round(float(np.percentile(abs((rgb[:,0,0]-rgb[:,0,2])-
                                           (rgb[:,4,0]-rgb[:,4,2])),95)),2),flush=True)
    if failures:
        raise ValueError(f'{failures} missing light or aperture samples on the new faces')


if __name__ == '__main__':
    parser = ArgumentParser(description=__doc__)
    for key in ('points','baseline','picture'):
        parser.add_argument(key,type=Path)
    args = parser.parse_args()
    check(args.points,args.baseline,args.picture)
