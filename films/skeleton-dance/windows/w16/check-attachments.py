"""Check all 60 Hz samples of one dancer at a time against the observed occlusions."""
import argparse
import csv
from pathlib import Path
import subprocess

import cv2 as cv
import numpy as np

cv.ocl.setUseOpenCL(False)
cv.setNumThreads(1)


def inspect(exe,timeline):
    with timeline.open() as src:
        rows=[tuple(int(row[k]) for k in ("source_drawing","film_start","film_stop"))
              for row in csv.DictReader(src) if row["ownership"]=="owned"]
    if not rows or rows[0]!=(3653,9142,9144) or rows[-1]!=(3974,9945,9947):
        raise ValueError("Use the quartet packet")
    stream="".join("%d %d %d\n"%row for row in rows).encode()
    failures=[]
    for i,actor in enumerate(("first","third","fourth","second")):
        with subprocess.Popen([exe,str(i)],stdin=subprocess.PIPE,stdout=subprocess.PIPE) as show:
            show.stdin.write(stream)
            show.stdin.close()
            initial=9142 if i in (0,3) else 9222
            for n in range(9142,9947):
                frame=np.frombuffer(show.stdout.read(976*720),np.uint8).reshape(720,976)
                if not frame.any():
                    if n>=initial:
                        failures.append((actor,n,"missing"))
                    continue
                if n<initial:
                    failures.append((actor,n,"early"))
                if n<initial+40:
                    # The slab is still between the visible upper and lower parts.
                    continue
                m=cv.morphologyEx(np.uint8(frame>8),cv.MORPH_CLOSE,np.ones((2,2),np.uint8))
                _,_,rects,_=cv.connectedComponentsWithStats(m)
                pieces=sorted(rects[1:],key=lambda r:-r[4])
                for x,y,w,h,area in pieces[1:]:
                    if x<=2 or x+w>=974:
                        # A bent knee or elbow can fall outside the original camera.
                        continue
                    if area>12:
                        failures.append((actor,n,(int(x//2),int(y//2),int(w//2),int(h//2))))
            if show.wait(timeout=5):
                raise RuntimeError("Incomplete coverage")
            print(actor,9947-initial,"visible samples")
    for row in failures[:30]:
        print(*row)
    if failures:
        raise SystemExit(f"{len(failures)} exposed pieces need inspection")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable",type=Path)
    parser.add_argument("timeline",type=Path)
    args=parser.parse_args()
    inspect(args.executable.resolve(),args.timeline)
