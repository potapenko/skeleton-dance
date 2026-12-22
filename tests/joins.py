"""Inspect the fourteen continuing actions in the encoded film or a contiguous excerpt."""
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
from measure import cv, np, mono, roi, labelled, save
from units import Plan, INPUT, outside, within, require, read
from windows import select_windows


def adjacent(movie, first, boundary, target):
    # Seek to the previous whole second and count the remaining frames.
    sec, skip = divmod(boundary - lead(boundary) - first, 60)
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


def check_stones(images, n):
    # Follow the exposed front of each stone. Its lid and rim can darken
    # under a paw or a finger. A stationary face survives all three joins.
    faults=[]
    for name,box in (("left",(101,237,156,282)),("middle",(218,236,259,283)),
                     ("right",(325,236,375,282))):
        if mono(roi(images[0],box)).std()<3.:
            faults.append(f"{n} no detail on {name} stone")
        peak,frame=max((delta(a,b,box),j)
                       for j,(a,b) in enumerate(zip(images,images[1:]),n-1))
        print(f"{n}   {name} stone   peak {peak:.3f} at {frame}")
        if peak>1.:faults.append(f"{frame} {name} stone changed")
    return faults


def check_pale_coat(images):
    """The right cat's raised back crosses a gold disc on a true hold."""
    require(len(images)==8,"Include the entrance and release of the pale coats")
    faults=[]
    for n,image in enumerate(images[:4],5759):
        # Sample inside the back, away from the moving empty sleeve.
        # Darkness can hide a missing cat. Gold is bright but loses blue.
        patch=roi(image,(382,99,394,109))
        blue,green,red=np.median(patch,axis=(0,1))
        print(f"{n}   right shoulder   RGB {red:.0f} {green:.0f} {blue:.0f}")
        if red<210 or green<185 or blue<170 or red-blue>70:
            faults.append(f"{n} check the pale cat against the moon")
    return faults


def check_pan(images,held,step):
    # Frame 6899 is the held camera. Predict each later view from the
    # measured roll, without fitting a new offset or moving the performer.
    faults=[]
    def foot(image):
        y,x=np.where(mono(image)[304:325,155:280]>146)
        if len(x)<70:return None
        return np.array((x.min()+155,y.max()+304),dtype=float)
    a,b=foot(held),foot(step)
    require(a is not None and b is not None,"Unresolved camera anchors for the planted toe")
    movement=((0.,0.),(6.08,.79/3),(12.16,.79*2/3),(18.24,.79),(18.45331,.70596))
    for j,(dx,dy) in enumerate(movement):
        n=6899+j
        if j<=3:
            expected=a+(b-a)*j/3
            actual=foot(images[j])
            if actual is None or np.any(np.abs(actual-expected)>[3.,2.]):
                faults.append(f"{n} lost the planted toe")
        if j==0:continue
        ref=cv.warpAffine(images[0],np.float32([[1,0,dx],[0,1,dy]]),(488,360))
        x,y=round(232+dx),round(98+dy)
        # The glint is less than twenty camera pixels wide. Its resampled
        # edges have a larger compression and interpolation residual.
        measurements=[]
        for part,box,limit in (("tree",(23,8,86,118),3.),
                               ("skyline",(302,7,418,89),3.),
                               ("stone",(410,114,472,197),4.),
                               ("rail",(x-9,y-7,x+9,y+7),9.)):
            if mono(roi(ref,box)).std()<8.:
                faults.append(f"{n} no detail on {part}")
            error=delta(ref,images[j],box)
            measurements.append(f"{part} {error:.3f}")
            if error>limit:faults.append(f"{n} {part} left the common pan")
        print(n,"  ".join(measurements))
    return faults


# Centres of the nasal bridges on the photographed frontal lift. These
# stay in camera space. The shoulders tilt while both sockets remain open.
FACE_POINTS=(
    ((54,146),(173,147),(300,146),(418,147)),
    ((53,144),(173,146),(299,144),(417,144)),
    ((53,141),(173,141),(299,140),(417,140)),
    ((57,133),(176,135),(302,133),(420,135)),
)


def quartet_face(image,centres,threshold):
    y=mono(image)
    values=[]
    for x,row in centres:
        left=y[row-3:row+3,x-11:x-4]
        right=y[row-3:row+3,x+4:x+11]
        bridge=y[row-4:row+1,x-3:x+4]
        crown=y[row-12:row-6,x-7:x+8]
        values.append((np.count_nonzero(left<threshold),np.count_nonzero(right<threshold),
                       float(bridge.mean(axis=0).max()),float(crown.mean())))
    return values


def bridge_slots():
    result=[]
    for j,length in enumerate([2,3,2]):
        for phase in range(length):
            result.append(tuple((round(x+(a-x)*phase/length),round(y+(b-y)*phase/length))
                                for (x,y),(a,b) in zip(FACE_POINTS[j],FACE_POINTS[j+1])))
    return result+[FACE_POINTS[-1]]


def check_quartet(images,anchors):
    faults=[]
    # The two openings can touch the nose on a worn print. Component
    # counts alone then lose a socket. Check the two dark troughs, the
    # bridge between them and the light forehead at the same time.
    for i,(image,points) in enumerate(zip(anchors,FACE_POINTS)):
        for left,right,bridge,crown in quartet_face(image,points,85):
            require(min(left,right)>=25 and bridge>=105 and crown>=140,
                    f"Unexpected reference face at drawing {3974+i}")
    require(len(images)==8 and len(anchors)==4,"Include the full first lift")
    for frame,(image,points) in enumerate(zip(images,bridge_slots()),9945):
        # Allow for the moving edge at fractional times. At every
        # photographed pose require a majority in each 7 by 6 opening.
        minimum=25 if frame in (9945,9947,9950,9952) else 14
        for actor,values in enumerate(quartet_face(image,points,90),1):
            left,right,bridge,crown=values
            if min(left,right)<minimum or bridge<105 or crown<140:
                faults.append(f"{frame} inspect both sockets on dancer {actor} from the left")
    return faults


def check_row_ink(images,anchors):
    """Track each dancer's ink through the last crouch and start of the lift."""
    require(len(images)==8 and len(anchors)==4,"Include the full rise from the low row")
    # The right side of this negative is darker. Compare changes over
    # time within each column, never raw totals across dancers or prints.
    # The lower strip includes the feet and hands but excludes the stones.
    edges=(0,117,243,364,488)

    def ink(image,threshold):
        strip=mono(image)[218:353]
        columns=(strip[:,left:right] for left,right in zip(edges,edges[1:]))
        return [np.count_nonzero(area<threshold) if area.size and area.max()>165 else 0
                for area in columns]

    original=np.array([ink(frame,52) for frame in anchors[:3]]).T
    colour=np.array([ink(frame,36) for frame in images[:4]]).T
    faults=[]
    for dancer,((a,b,c),areas) in enumerate(zip(original,colour),1):
        require(min(a,b,c)>0,"Missing light or ink on an original dancer")
        # 10844 and 10845 approach the low pose. 10846 is exposure 4334.
        # At 10847 the hands are already lifting towards exposure 4335.
        early,before,after,lift=areas
        if min(areas)==0:
            faults.extend(f"{n} missing light or ink on dancer {dancer} from the left"
                          for n,value in enumerate(areas,10844) if not value)
            continue
        if abs(before/early-1)>.25:
            faults.append(f"10845 changed ink on dancer {dancer} from the left")
        for frame,value,expected in ((10846,after,b),(10847,lift,(b+c)/2)):
            change=value/before-expected/a
            print(f"{frame}   dancer {dancer}   ink {before} to {value}   excess {change:+.3f}")
            if abs(change)>.25:
                faults.append(f"{frame} changed ink on dancer {dancer} from the left")
    return faults


# Inspect only visible, actor-free portions of the registered set.
# The exposed flower stays put even when a stick crosses the trunk.
YARD=(("flower",(14,179,69,232)),("cap",(9,94,65,154)))
FIXED={
    9947:(("left bough",(15,4,157,54)),("tree",(333,13,402,76))),
    10846:(("upper forks",(60,8,123,100)),("bevel",(130,93,225,157))),
    11496:(("forks",(65,4,111,49)),("right bough",(436,0,485,44))),
    14069:YARD,17330:YARD,
    18989:(("rail",(288,84,471,154)),("root",(314,187,375,245)))
}
# Displacements are from the last photographed pose to the first two
# incoming anchors, measured in camera units, before any re-projection.
TRAVEL={
    12197:(((0,8.1875,0.),(3,21.,0.)),
           (("left tree",(39,18,153,98)),("right stone",(406,98,473,153)))),
    # The rail and post end before x=94 on both anchors. Beyond them
    # the warp of 5133 carries a rib cage over newly exposed foliage.
    12848:(((0,-22.5625,.6875),(2,-40.875,.875)),
           (("rail",(8,94,94,151)),("trunk",(298,8,409,134))))
}


BONE_FIELDS={
    "forehead":(430,262,461,278),
    "jaw":(433,302,475,326),
    "rear legs":(235,232,277,309),
    "feet":(235,311,305,337),
}

# The earlier stroke shares the stage, but the lower performer is still
# standing. Check the two heads, planted hands and feet at their own
# registered positions. W23 uses the same marks in its entrance review.
STRIKE_FIELDS={
    "lower forehead":(414,202,456,229),
    "lower jaw":(419,249,464,276),
    "rear legs":(227,256,300,299),
    "rear feet":(221,300,327,333),
    "planted hands":(397,300,485,332),
    "upper forehead":(182,84,234,111),
}


def bone_tone(image,box):
    patch=roi(image,box)
    b,g,r=cv.split(patch)
    inside=(r>=176)&(g>=147)&(b>=117)&(r>b)
    core=cv.erode(inside.astype(np.uint8),np.ones((3,3),np.uint8)).astype(bool)
    if np.count_nonzero(core)<16:return None
    return np.median(patch[core],axis=0)[::-1]


def check_rib_light(images,frame=17330):
    # The lower partner holds contact while the sticks move above it.
    # Screen the last two samples and the first four on the other side.
    # Compare each surface to itself. The toes are in a different light
    # from the crown. Keep the high-contrast ink out of the colour sample.
    require(frame in (14069,17330) and len(images)==8,"Check the full rib transition")
    fields=STRIKE_FIELDS if frame==14069 else BONE_FIELDS
    faults=[]
    for name,box in fields.items():
        samples=[bone_tone(picture,box) for picture in images[:6]]
        if any(v is None for v in samples):
            faults.append(f"{frame} missing lit {name}")
            continue
        peak=float(np.max(np.ptp(samples,axis=0)))
        print(f"{frame}   {name} colour range {peak:.1f}")
        if peak>8.:faults.append(f"{frame} changed light on {name}")
    return faults


def check_set(images,n):
    faults=[]
    if n in FIXED:
        for name,box in FIXED[n]:
            baseline=roi(images[0],box)
            if mono(baseline).std()<3.:
                faults.append(f"{n} missing {name}")
            peak,frame=max((delta(images[0],img,box),i+n-lead(n))
                           for i,img in enumerate(images[1:],1))
            print(f"{n}   held {name}   peak {peak:.3f} at {frame}")
            if peak>1.5:faults.append(f"{frame} moved the held {name}")
    else:
        shifts,regions=TRAVEL[n]
        for offset,dx,dy in shifts:
            expected=cv.warpAffine(images[0],np.float32([[1,0,dx],[0,1,dy]]),(488,360))
            observed=images[lead(n)+offset]
            for name,box in regions:
                error=delta(expected,observed,box)
                if mono(roi(expected,box)).std()<5.:
                    faults.append(f"{n+offset} missing travelling {name}")
                print(f"{n+offset}   travelling {name}   error {error:.3f}")
                if error>4.:faults.append(f"{n+offset} lost the travelling {name}")
    return faults


def screening(folder):
    folder=folder.resolve()
    subset=within(folder,"screen.json")
    full=within(folder,"joins.json")
    require(subset.is_file()!=full.is_file(),"Need one screening or whole-film record")
    info=read(subset if subset.is_file() else full)
    require(("bounds" in info) and (info["bounds"] is None)==full.is_file(),
            "Wrong scope for this screening")
    return info


def lead(n):
    return 3 if n in (6902,12848) else 2


def compare(plan, movie, first, n, out):
    with TemporaryDirectory(prefix="picture-join-") as tmp:
        work=Path(tmp)
        imgs=adjacent(movie,first,n,work)
        begin=n-lead(n)
        ids=[plan.drawing(i) for i in range(begin,begin+8)]
        count=ids[-1]-ids[0]+1
        decode(plan.source,work/"camera",488,360,count,ids[0])
        refs=np.fromfile(work/"camera",np.uint8).reshape(count,360,488,3)
        def tile(im):
            return cv.resize(im,(366,270),interpolation=cv.INTER_AREA)
        cells=[]
        for i,(drawing,frame) in enumerate(zip(ids,imgs)):
            top=tile(refs[drawing-ids[0]])
            cells.append(np.vstack([labelled(top,f"Drawing {drawing}  /  Frame {begin+i}"),tile(frame)]))
        save(out/f"join-{n}.png",np.vstack((np.hstack(cells[:4]),np.hstack(cells[4:]))))
        if n==1604:return check_release(imgs)
        if n in (4630,5280):return check_stones(imgs,n)
        if n==5761:return check_stones(imgs,n)+check_pale_coat(imgs)
        if n==6902:
            require(ids[0]==2757 and ids[3]==2758,"Wrong camera phase at the step")
            return check_pan(imgs,refs[0],refs[1])
        if n==9947:
            require(ids==[3974,3974,3975,3975,3975,3976,3976,3977],"Changed first lift")
            return check_set(imgs,n)+check_quartet(imgs,refs)
        if n==10846:
            require(ids==[4333,4333,4334,4334,4335,4335,4335,4336],"Changed low row")
            return check_set(imgs,n)+check_row_ink(imgs,refs)
        if n in (14069,17330):return check_set(imgs,n)+check_rib_light(imgs,n)
        if n in FIXED or n in TRAVEL:return check_set(imgs,n)
        require(n==2165,"A new continuation needs a review procedure")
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
            info=screening(folder)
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
               first<=j-lead(j) and j-lead(j)+8<=end]
        require(joins,"Include the neighbouring frames of at least one continuing action")
        out=outside(args.out)
        out.mkdir(mode=0o700)
        faults=[]
        for n in joins:faults.extend(compare(plan,movie,first,n,out))
        require(not faults,"Repair before screening: "+", ".join(faults))
        print("View the complete movement before recording acceptance.")


if __name__=="__main__":
    try:main()
    except (ValueError,FileExistsError,RuntimeError,MemoryError) as exc:raise SystemExit(str(exc)) from exc
