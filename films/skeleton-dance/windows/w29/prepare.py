"""Survey the visible bones and save a private book of editable curve knots."""
import argparse
import csv
import hashlib
import io
from pathlib import Path
import struct

import numpy as np

from construction import outlines, inventory
from effects import stars, listening, FLIGHT
from held import shared_cel
from turns import wrist_centres
from landmarks import crowns, pelvises, owner
from survey import read_negative, stationary, align, signals, groupings, upper_offset, pose, START, END


def checksum(data):
    h = 14695981039346656037
    for byte in data:
        h = ((h ^ byte)*1099511628211) & 0xffffffffffffffff
    return h


def put_points(book, points):
    book.write(struct.pack('<H',len(points)))
    book.write(np.rint(np.array(points)*64).astype('<i2').tobytes())


def put_loops(book, loops):
    book.write(struct.pack('<H',len(loops)))
    for curve in loops:
        book.write(bytes((curve.owner,int(curve.inside))))
        put_points(book,curve.knots)


def survey(packet, out):
    pictures,times = read_negative(packet)
    plate = stationary(pictures)
    poses = groupings()
    out.mkdir(mode=0o700,exist_ok=False)
    book = io.BytesIO()
    book.write(b'RUNHOME4')
    book.write(struct.pack('<HHH', START,END,len(poses)))
    offsets={}
    with (out/'contours.csv').open('w') as log, (out/'roles.csv').open('w') as actors:
        writer = csv.writer(log)
        writer.writerow(['pose','role','material','shape','side','left','top','width','height',
                         'knots','convex','concave','x/y/signed-turn-deg'])
        landmarks = csv.writer(actors)
        landmarks.writerow(['pose','role','head-x','head-y','hip-x','hip-y'])
        for n,group in poses.items():
            im,shifts = align(pictures,group,n)
            offsets.update(shifts)
            ivory,ink = signals(im,plate(n) if n<7497 else None,n)
            heads = crowns(n,ivory)
            hips = pelvises(n,ivory)
            book.write(struct.pack('<H',n))
            put_points(book,heads)
            put_points(book,hips)
            put_points(book,wrist_centres(n))
            for j,(x,y) in enumerate(heads):
                landmarks.writerow([n,j+1,round(x,2),round(y,2),
                                    *(np.round(hips[j],2) if j<len(hips) else ['',''])])
            if n==7587:
                # On the last held cel, use the same stable reading and
                # line construction on both sides of the cut. The pose
                # above still locates the three visible crowns for the arc.
                profiles,body=shared_cel(pictures[7588])
                parent=0
                for curve in profiles:
                    if not curve.inside:
                        parent=owner(n,heads,hips,curve.knots.mean(axis=0))
                    curve.owner=parent
                inventory(writer,n,'profile',profiles)
                inventory(writer,n,'bone',body)
                put_loops(book,[])
                put_loops(book,body)
                put_loops(book,[])
                continue
            for material,field in [('ink',ink),('bone',ivory)]:
                curves = list(outlines(field))
                parent = 0
                for curve in curves:
                    if not curve.inside:
                        parent = owner(n,heads,hips,curve.knots.mean(axis=0))
                    curve.owner = parent
                inventory(writer,n,material,curves)
                put_loops(book,curves)
            burst = list(stars(pictures,n)) if n in FLIGHT else []
            inventory(writer,n,'star',burst)
            put_loops(book,burst)
        for i,marks in enumerate(listening(pictures)):
            inventory(writer,7265+2*i,'calls',marks)
            put_loops(book,marks)
        put_loops(book,profiles)
    with (out/'exposures.csv').open('w') as log:
        writer = csv.writer(log)
        writer.writerow(['exposure','first','pose','offset-x','offset-y','top-x','top-y','call'])
        for n in range(START,END+1):
            j = pose(n)
            # The first two long poses are held as drawings. Film weave
            # in the negative is not an action. After take-off keep both
            # pictures on twos, even while the camera continues.
            first = n-1 if n>START and pose(n-1)==j else n
            x,y = offsets[first] if (7309<=n<7390 or 7437<=n<7566) else (0.,0.)
            tick = 1+(n-7265)//2%2 if 7265<=n<7293 else 0
            dx,dy=upper_offset(pictures,n,j,x,y)
            writer.writerow([n,times[n],j,x,y,dx,dy,tick])
            book.write(struct.pack('<HhhhhB',j,round(x*64),round(y*64),
                                   round(dx*64),round(dy*64),tick))
    data = book.getvalue()
    (out/'run.curves').write_bytes(data)
    print(len(poses),'distinct groups,',len(data),'bytes,',hex(checksum(data)))
    print('SHA-256',hashlib.sha256(data).hexdigest())


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--packet',required=True,type=Path)
    parser.add_argument('--out',required=True,type=Path)
    args=parser.parse_args()
    survey(args.packet,args.out)
