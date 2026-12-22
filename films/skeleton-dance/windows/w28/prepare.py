"""Build the private curve book and supporting feature ledger for w28."""
import argparse
import json
import os
import sys
from pathlib import Path
import struct

import cv2 as cv
import numpy as np

from packet import CUT, FIRST, END, ExposureSheet, digest
import acting
import motion
from gaze import eye
import readings

MATERIALS = ('player', 'sockets', 'partner', 'hollows',
             'body', 'comb', 'face', 'feet', 'shaft', 'accent', 'hedge')


def write_array(stream, points):
    # Q5 camera coordinates. Fixed point keeps cold starts identical.
    stream.write(struct.pack('<H', len(points)))
    stream.write(np.rint(np.asarray(points)*32).astype('<i2').tobytes())


def set_hedge(camera):
    # The first drawing exposes the ridge in full. Keep the plant tips
    # right of the posts separate from the wood, even during the landing.
    from contours import boundaries
    sky = np.median(np.stack([camera[n] for n in (7117,7118,7119)]),0).astype('f')
    y,x = np.indices(sky.shape)
    level = 98 - sky
    dark = (level > 0) & (y > 130) & (y < 263+.134*x)
    dark &= ~((x > 309) & (x < 436) & (y > 231))
    count, ids, stats, _ = cv.connectedComponentsWithStats(dark.astype('u1'))
    keep = stats[:,4] > 7
    keep[0] = False
    return boundaries(keep[ids], level)


def second_actor(n):
    hip, chest, head, toes, hand = acting.fall(n)
    # Elbows and heels lag behind the contact on the back.
    return [(*hip,24), (*chest,32), (*head,32), (*toes,25), (*hand,26)]


def build(camera, book, output):
    printed = set()
    with output.open('xb') as stream:
        stream.write(b'W28C03')
        for n in range(FIRST, END):
            k = acting.representative(n)
            stream.write(struct.pack('<H',k))
            if k in printed:
                continue
            printed.add(k)
            pose = json.loads((book / f'{k}.json').read_text())
            if pose['drawing'] != k or pose['slots'] != [camera.at[k], camera.at[k+1]]:
                raise ValueError('Changed clock')
            # The contact drawing is local. Preserve the earlier leg
            # and wrist motion channels even when two toe tips separate.
            fields = readings.surfaces(k, camera[k])
            if k == 7106:
                # The freeze starts earlier for the player than for the
                # collapsing partner. The third narrow finger is clearest
                # on 7104. The overlapping ribs are clearer two frames later.
                hold = json.loads((book / "7104.json").read_text())
                if hold["pose"] != k:
                    raise ValueError("Raise and scatter must be the same held pose")
                for key in ("player", "sockets"):
                    pose["rings"][key] = hold["rings"][key]
                fields["player"] = readings.surfaces(7104, camera[7104])["player"]
            if k < CUT:
                write_array(stream, motion.player(k, fields['player'][0]))
                write_array(stream, second_actor(k))
            else:
                write_array(stream, motion.bird(k, {name:sel for name,(sel,_) in fields.items()}))
                write_array(stream, [])
            # The exposed, turning pupil and the arc of a closed lid are
            # different drawing events. Only measure ellipses in the former.
            lens = []
            if 7120 <= k <= 7193:
                opening, extent, tilt, centre, radius, spin = eye(k, camera[k], fields['comb'][0])
                lens = [(*opening, tilt), (*extent, 0), (*centre, spin), (*radius,0)]
            write_array(stream, lens)
            for name in MATERIALS:
                curves = [np.asarray(item['knots'])/32 for item in pose['rings'].get(name, [])]
                if name == 'hedge' and n == CUT:
                    curves = set_hedge(camera)
                stream.write(struct.pack('<H',len(curves)))
                for points in curves:
                    write_array(stream,points)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('packet', type=Path)
    cli.add_argument('destination', type=Path)
    limits = [*range(FIRST,END,48), END]
    cli.add_argument('--start', type=int, choices=limits,
                     default=FIRST, help=argparse.SUPPRESS)
    args = cli.parse_args()
    target = args.destination.resolve()
    if target.is_relative_to(Path(__file__).resolve().parents[4]):
        raise ValueError('Private measurements must stay outside the source checkout')
    if args.start == FIRST:
        target.mkdir(mode=0o700, exist_ok=False)
    file = target / 'w28.curves'
    next_stage = dict(zip(limits,limits[1:]))
    with ExposureSheet(args.packet) as camera:
        if args.start == END:
            build(camera, target/'inventory', file)
        else:
            stop = next_stage[args.start]
            readings.measure(camera, target/'inventory', args.start, stop)
    if args.start != END:
        # Replace this process between batches. This keeps the same CPU
        # reservation and releases the measurement allocator's high water.
        os.execv(sys.executable,[sys.executable, '-B', __file__, str(args.packet),
                                 str(target), '--start', str(stop)])
    print(file, digest(file))


if __name__ == '__main__':
    main()
