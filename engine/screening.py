"""Find local defects even when the rest of the shot dominates a score."""
import re
from units import require


def spans(spec, plan, unit):
    """Local frame intervals. Include both sides of every section and assignment."""
    result={}
    for index in unit.sections:
        a,b=plan.shot_slots[index-1:index+1]
        result[f"section-{index:02}"]=[max(0,a-unit.start),min(unit.length,b-unit.start)-1]
    return result


def validate_tracks(spec,plan,unit):
    w,h=plan.data["source_grid"]
    seen=set()
    covered=set()
    for track in spec["tracks"]:
        name=track["id"]
        a,b=track["slots"]
        x,y,r,t=track["box"]
        require(re.fullmatch(r"[a-z][a-z0-9-]{1,35}",name) and name not in seen,
                "Duplicate or invalid subject")
        seen.add(name)
        require(all(type(v) is int for v in (a,b,x,y,r,t)) and 0<=a<b<=unit.length and
                0<=x<r<=w and 0<=y<t<=h and min(r-x,t-y)>=10,"Invalid subject window")
        require(track["material"] in ("light","dark","linework") and len(track["levels"])==2 and
                all(0<value<255 for value in track["levels"]),"Invalid subject matte")
        require(plan.drawing(unit.start+a)!=plan.drawing(unit.start+a-1) if a else True,
                "A subject must start on an exposure")
        require(any(c["id"]==track["case"] and a<=c["frame"]<b and
                    c["box"][0]<r and c["box"][2]>x and c["box"][1]<t and c["box"][3]>y
                    for c in spec["cases"]),
                f"Missing detail check on {name}")
        covered.update(range(a,b))
    require(len(covered)==unit.length,"An interval is missing from the subject review")
    # A locked cast is declared before projection. Dropping a second actor
    # must fail even if another actor covers the very same time span.
    assigned=plan.data.get("subjects",{}).get(unit.name,{})
    require(assigned and set(assigned)==seen,"Missing or unexpected subject")
    for item in spec["tracks"]:
        limit=assigned[item["id"]]
        require(limit is None or item["slots"]==limit,"Changed subject interval")


def local_error(a,b):
    """Locate concentrated missing/extra material, ignoring a one-pixel fringe."""
    from measure import cv,np
    kernel=np.ones((3,3),np.uint8)
    def lost(first,second):
        return first & ~cv.dilate(second.astype(np.uint8),kernel).astype(bool)
    m=lost(a,b)|lost(b,a)
    patch=cv.boxFilter(m.astype(np.uint8),cv.CV_16U,(11,11),normalize=False,
                       borderType=cv.BORDER_CONSTANT)
    _,peak,_,(x,y)=cv.minMaxLoc(patch)
    return int(peak),[x,y]


def nominations(rows,limit=3):
    # High local error and a poor complete outline are separate failure modes.
    # Spread displayed samples over time instead of repeating one bad hold.
    choices=[]
    for row in sorted(rows,key=lambda v:(-v["peak"],v["overlap"],v["frame"])):
        if all(abs(old["frame"]-row["frame"])>=5 for old in choices):
            choices.append(row)
        if len(choices)>=limit:break
    worst=min(rows,key=lambda v:v["overlap"])
    if worst not in choices:choices.append(worst)
    return sorted(choices,key=lambda v:v["frame"])


def subject_sheet(rows,track,picture):
    from measure import cv,np,mask,mismatch,labelled,zoom,roi
    l,t,r,b=track["box"]
    w=min(338,round(292*(r-l)/(b-t)))
    h=round(w*(b-t)/(r-l))
    frames=[]
    for row in rows:
        n=row["frame"]
        a,both,c=[roi(picture(j,n),track["box"]) for j in range(3)]
        shapes=[mask(img,track["material"],cutoff) for img,cutoff in zip((a,c),track["levels"])]
        diff=mismatch(*shapes)
        if row["peak"]>0:
            x,y=row["location"]
            cv.rectangle(diff,(x-l-6,y-t-6),(x-l+6,y-t+6),(224,239,252),1)
        labels=(f"Source   /   {n}","Earlier","Revision","50:50","Local difference")
        images=(a,both,c,cv.addWeighted(a,.5,c,.5,0),diff)
        frames.append(np.hstack([labelled(zoom(im,w,h),label)for im,label in zip(images,labels)]))
    return np.vstack(frames)


def screen(spec,plan,unit,picture,folder):
    from measure import cv,np,mask,mono,overlap,roi,save,whole_sheet
    output={}
    for name,ends in spans(spec,plan,unit).items():
        views=[whole_sheet([picture(i,n) for i in range(3)],n,unit) for n in ends]
        save(folder/f"{name}-ends.png",np.vstack(views))
    for item in spec["tracks"]:
        name=item["id"]
        a,b=item["slots"]
        x0,y0=item["box"][:2]
        rows=[]
        changes=[]
        previous=None
        for n in range(a,b):
            view=roi(picture(2,n),item["box"])
            small=cv.resize(mono(view),(96,72),interpolation=cv.INTER_AREA)
            if previous is not None:
                changes.append([round(cv.mean(cv.absdiff(previous,small))[0],3),n])
            previous=small
            drawing=plan.drawing(unit.start+n)
            if plan.anchors[drawing]!=unit.start+n:continue
            ref=roi(picture(0,n),item["box"])
            source,actual=[mask(image,item["material"],level)
                           for image,level in zip((ref,view),item["levels"])]
            loss,p=local_error(source,actual)
            row={"frame":n,"drawing":drawing,"peak":loss,
                 "location":[x0+p[0],y0+p[1]],"overlap":round(overlap(source,actual),4),
                 "missing":bool(int(source.sum())>=40 and not actual.any())}
            rows.append(row)
        require(rows,f"No exposures in {name}")
        picks=nominations(rows)
        jump=max(changes,default=[0,a])[1]
        record=max((row for row in rows if row["frame"]<=jump),key=lambda row:row["frame"])
        if record not in picks:picks.append(record)
        save(folder/f"cast-{name}.png",subject_sheet(picks,item,picture))
        output[name]={"anchors":rows,"slots":b-a,"inspect":[row["frame"] for row in picks],
                      "motion_peaks":sorted(changes,reverse=True)[:5]}
    return output


def check_coverage(tracks,spec,plan,unit):
    require(set(tracks)=={v["id"] for v in spec["tracks"]},"Unreviewed subject")
    for track in spec["tracks"]:
        a,b=track["slots"]
        rows=tracks[track["id"]]
        expected=[(k-unit.start,i) for i,k in enumerate(plan.anchors)
                  if a<=k-unit.start<b]
        require(rows["slots"]==b-a and rows["inspect"] and
                [(r["frame"],r["drawing"])for r in rows["anchors"]]==expected and
                not any(r["missing"] for r in rows["anchors"]),
                f'Omitted exposure or vanished material in {track["id"]}')
