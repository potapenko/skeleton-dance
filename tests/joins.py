"""Inspect the actual encoded neighbours of the owl handoffs, including in-betweens."""
import argparse
from dataclasses import replace
from pathlib import Path
import os
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"engine"))
from assembly import select_range, transitions
from editorial import check_movie, decode
from media import CPU, LOCAL, compute, media_slot, sha, streams, uncached
from measure import cv, np, roi, labelled, save
from units import Plan, INPUT, outside, within, require, read
from windows import select_windows


def adjacent(movie, first, boundary, target):
    # Seek to the previous whole second and count the remaining frames.
    sec, skip = divmod(boundary - 2 - first, 60)
    path = target/"scene.bgr"
    with uncached(path.open("xb")) as f:
        compute(CPU+["-ss",str(sec),*LOCAL,movie,"-map","0:v:0","-an",
                     "-vf",f"trim=start_frame={skip},scale=488:360:flags=area,format=bgr24",
                     "-fps_mode","passthrough","-frames:v","8","-threads:v","1",
                     "-f","rawvideo","pipe:1"],90,stdout=f,small=True)
    require(path.stat().st_size == 8*488*360*3,"Short join")
    return np.fromfile(path,np.uint8).reshape(8,360,488,3)


def delta(a, b, box):
    return float(cv.absdiff(roi(a,box),roi(b,box)).mean())


def check_release(images):
    # At 1604 the head holds. It must then turn while the twig keeps moving.
    # The raw renderer test is stricter. Allow a small compression residual
    # on the otherwise stationary creases when reading the actual H.264.
    faults=[]
    for n in range(1604,1608):
        a,b=images[n-1603:n-1601]
        contact=delta(a,b,(210,293,287,325))
        face=delta(a,b,(217,153,280,202))
        wind=delta(a,b,(123,0,414,69))
        print(f"{n}   support {contact:.3f}   face {face:.3f}   wind {wind:.3f}")
        if contact>.30:faults.append(f"{n} support changed")
        if wind<=.05:faults.append(f"{n} twig stopped")
        if n==1604 and face>.50:faults.append("1604 lost the head hold")
        if n>1604 and face<=2.:faults.append(f"{n} delayed turn")
    return faults


def compare(plan, movie, first, n, out):
    with TemporaryDirectory(prefix="owl-join-") as tmp:
        work=Path(tmp)
        imgs=adjacent(movie,first,n,work)
        ids=[plan.drawing(i) for i in range(n-2,n+6)]
        count=ids[-1]-ids[0]+1
        decode(plan.source,work/"camera",488,360,count,ids[0])
        refs=np.fromfile(work/"camera",np.uint8).reshape(count,360,488,3)
        def tile(im):
            return cv.resize(im,(366,270),interpolation=cv.INTER_AREA)
        cells=[]
        for i,(drawing,frame) in enumerate(zip(ids,imgs)):
            top=tile(refs[drawing-ids[0]])
            cells.append(np.vstack([labelled(top,f"Drawing {drawing}  /  Frame {n-2+i}"),tile(frame)]))
        save(out/f"join-{n}.png",np.vstack((np.hstack(cells[:4]),np.hstack(cells[4:]))))
        if n==1604:return check_release(imgs)
        print(f"{n}   inspect moving hand, neck, twig and light in the contact sheet and movie")
        return []


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source",type=Path,default=INPUT)
    parser.add_argument("--out",type=Path,required=True)
    choices=parser.add_mutually_exclusive_group(required=True)
    choices.add_argument("--assembly",type=Path)
    choices.add_argument("--trial",type=Path,help="Silent workprint beginning at --first")
    parser.add_argument("--first",type=int)
    args=parser.parse_args()
    os.umask(0o077)
    with media_slot():
        plan=select_windows(Plan(source=args.source))
        if args.assembly:
            require(args.first is None,"Screenings supply their own clock")
            folder=outside(args.assembly)
            info=read(within(folder,"screen.json"))
            movie=within(folder,"review.mp4")
            units=select_range(plan,info["bounds"])
            first,end=info["slots"]
            require((units[0].start,units[-1].end)==(first,end) and sha(movie)==info["movie"],
                    "Changed screening")
        else:
            movie=outside(args.trial)
            first=args.first
            require(first is not None and first>=0,"Specify the global start of the trial")
            end=first+int(streams(movie)[0]["nb_frames"])
        require(end<=plan.data["frames"],"Invalid screening clock")
        check_movie(movie,plan,replace(plan.get("w02"),start=first,end=end),True)
        joins=[j for j,kind in transitions(plan) if kind=="join" and
               j in (1604,2165) and first<=j-2 and j+6<=end]
        require(joins,"Include the neighbouring frames of at least one owl join")
        out=outside(args.out)
        out.mkdir(mode=0o700)
        faults=[]
        for n in joins:faults.extend(compare(plan,movie,first,n,out))
        require(not faults,"Repair before screening: "+", ".join(faults))
        print("View the complete movement before recording acceptance.")


if __name__=="__main__":
    try:main()
    except (ValueError,FileExistsError,RuntimeError,MemoryError) as exc:raise SystemExit(str(exc)) from exc
