"""Build a private book of curves and a separate human-readable inventory."""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import numpy as np

from action import guides, exchanged, pose_number
from curves import surfaces
from inventory import calipers
from survey import books, domains


def record(packet, target):
    count = len(set(map(pose_number,range(5134,5389))))
    readings = {"units":"thirds of a camera unit, left and top inclusive",
                "lines":"centre (camera), unit axis, radius (camera), count, ordered half-open runs",
                "faces":"origin in thirds and runs on successive camera rows",
                "drawings":{}, "poses":{}}
    rows = {}
    book = bytearray(b"LANDING1")
    def emit(fmt,*items):
        book.extend(struct.pack("<"+fmt,*items))
    emit("H",count)
    for k,times,(sample,placements) in books(packet):
        marks = guides(k)
        light, field = domains(k,sample)
        measurements = calipers(light,marks)
        components = list(surfaces(k,sample,marks,light,field))
        emit("HH",k,len(components))
        for owner,ink,loops in components:
            emit("BBH",owner,ink,len(loops))
            for loop in loops:
                emit("H",len(loop))
                book.extend(np.rint(loop*64).astype("<i2").tobytes())
        del light,field
        measurements["boundaries"] = len(components)
        readings["poses"][k] = measurements
        for n,(dx,dy,confidence) in placements.items():
            rows[n] = (k, dx if n<5373 else 0, dy if n<5373 else 0)
            readings["drawings"][n] = {"pose":k, "slot":times[n],"registration":[dx,dy],
                                        "match":confidence,"exchange":exchanged(n)}
    for n in range(5134,5389):
        k,x,y = rows[n]
        emit("HHhhB",k,times[n],int(x*64),int(y*64),exchanged(n))
        book.extend(np.rint(guides(n)*64).astype("<i2").tobytes())
    target.mkdir(mode=0o700,exist_ok=False)
    (target/"poses.bin").write_bytes(book)
    (target/"inventory.json").write_text(json.dumps(readings,sort_keys=True,indent=None)+"\n")
    print(count,"poses,",len(rows),"anchors,",len(book),"bytes,",hashlib.sha256(book).hexdigest())


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--packet",type=Path,required=True)
    cli.add_argument("--out",type=Path,required=True)
    args = cli.parse_args()
    record(args.packet,args.out)
