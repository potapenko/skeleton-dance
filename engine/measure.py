"""Small, spatially registered measurements for the editorial desk.

All coordinates stay on the reference camera. No shifting, resizing of an
isolated actor or search for a better neighbouring instant is permitted.
"""
import os

for key in ("OMP_NUM_THREADS","MKL_NUM_THREADS","OPENBLAS_NUM_THREADS","VECLIB_MAXIMUM_THREADS"):
    os.environ[key]="1"
os.environ["OPENCV_FOR_THREADS_NUM"]="0"
import cv2 as cv
import numpy as np
from units import require

cv.setNumThreads(0)
cv.ocl.setUseOpenCL(False)


def roi(a, box):
    l,t,r,b=box
    require(all(type(i) is int for i in box) and 0<=l<r<=a.shape[1] and 0<=t<b<=a.shape[0],
            "Camera crop outside drawing")
    return a[t:b,l:r]


def mono(a):
    return cv.cvtColor(a,cv.COLOR_BGR2GRAY) if a.ndim==3 else a


def mask(a, mode, threshold):
    require(mode in ("dark","light","linework") and 0<threshold<255, "Bad material selection")
    y=mono(a)
    if mode=="linework":
        # Inside a light sky the bone and the atmosphere share a grey level.
        # Use the local ink boundaries and retain holes in articulated shapes.
        edges=cv.Canny(cv.GaussianBlur(y,(3,3),.6),threshold*.5,threshold,L2gradient=True)
        return cv.dilate(edges,np.ones((3,3),np.uint8))>0
    return y<threshold if mode=="dark" else y>threshold


def largest(m):
    count,index,stats,_=cv.connectedComponentsWithStats(m.astype(np.uint8),connectivity=8)
    if count<2:
        return np.zeros_like(m)
    return index==(1+int(np.argmax(stats[1:,cv.CC_STAT_AREA])))


def bands(row, minimum=2):
    ends=np.diff(np.r_[0,row.astype(np.int8),0])
    return [(int(l),int(r)) for l,r in zip(np.where(ends==1)[0],np.where(ends==-1)[0])
            if r-l>=minimum]


def mismatch(a,b):
    require(a.shape==b.shape and a.dtype==b.dtype==bool,"Unmatched material grids")
    d=np.full((*a.shape,3),(49,29,23),np.uint8)
    d[a&b]=(184,178,174)
    d[a&~b]=(47,158,253)
    d[~a&b]=(231,222,25)
    return d


def overlap(a,b):
    # The absence of a requested object must never be mistaken for a perfect match.
    return float(np.count_nonzero(a&b))/max(1,int(np.count_nonzero(a|b)))


def outline_distances(a,b):
    """Symmetric edge distances, in camera pixels, including interior holes."""
    if not a.any() or not b.any():
        return float(max(a.shape))
    kernel=np.ones((3,3),np.uint8)
    def edge(v):
        x=v.astype(np.uint8)
        return (x-cv.erode(x,kernel)).astype(bool)
    def to(v,sites):
        return cv.distanceTransform(np.uint8(~v),cv.DIST_L2,5)[sites]
    p,q=edge(a),edge(b)
    if not p.any() or not q.any():
        return float(max(a.shape))
    return float(np.percentile(np.r_[to(p,q),to(q,p)],95))


def distance(a,b):
    return float(np.linalg.norm(np.array(a)-np.array(b)))


def centroid(mask):
    y,x=np.nonzero(mask)
    return [float(x.mean()),float(y.mean())] if len(x) else None


def tip(m, side):
    require(side in ("left","right","top","bottom"),"Unknown tip direction")
    if not m.any():
        return None
    y,x=np.nonzero(m)
    if side in ("left","right"):
        u=int(x.max() if side=="right" else x.min())
        return [u,float(np.median(y[abs(x-u)<=1]))]
    v=int(y.max() if side=="bottom" else y.min())
    return [float(np.median(x[abs(y-v)<=1])),v]


def edge_profile(view,side,level,material):
    """Subpixel foreground entry from each scan line on one named flank."""
    require(side in ("left","right") and material in ("dark","light"),"Choose a flank")
    a=mono(view)[:,::1 if side=="left" else -1].astype(np.float32)
    if material=="light":
        a,level=255.-a,255.-level
    idx=np.argmax(a<level,axis=1)
    if (idx==0).any():return None  # clipped subject or a row without the subject
    j=np.arange(len(idx))
    l,r=a[j,idx-1],a[j,idx]
    return idx-1+(l-level)/np.maximum(1.,l-r)


def notches(profile,step=1.55,spacing=5):
    """Locate the inward return behind a tip, relative to the wider arc."""
    local=profile[2:]-profile[:-2]
    padded=np.pad(profile,(4,4),mode="edge")
    arc=(padded[10:]-padded[:-10])*.1343
    strength=local-arc
    peaks=[]
    for k in np.argsort(-strength):
        if strength[k]<step:break
        if all(abs(p-k)>=spacing for p in peaks):peaks.append(int(k))
    return sorted(peaks)


def relief(a,b,rule):
    """Count positions and reject an equally serrated but shifted contour."""
    profiles=[edge_profile(v,rule["side"],level,rule["material"])
              for v,level in zip((a,b),rule["levels"])]
    if any(p is None for p in profiles):
        return {"profile_missing":True},False
    actual,printed=[[k+rule["box"][1] for k in notches(p,rule["step"],rule["spacing"])]
                    for p in profiles]
    pairs=[]
    available=set(printed)
    for a in actual:
        if not available:break
        best=min(available,key=lambda v:(abs(a-v),v))
        if abs(a-best)<=rule["radius"]:
            pairs.append((a,best))
            available.remove(best)
    miss=len(actual)-len(pairs)
    extra=len(printed)-len(pairs)
    distance=float(np.percentile(np.abs(profiles[0]-profiles[1]),95))
    ok=miss<=rule["miss"] and extra<=rule["extra"] and distance<=rule["max_distance"]
    if "count" in rule:
        ok=ok and len(printed)==len(actual)==rule["count"]
    return {"source_returns":actual,"print_returns":printed,"matched":len(pairs),
            "missing":miss,"extra":extra,"p95_edge_px":round(distance,3)},ok


def measure(reference,print_frame,rule):
    """Return measured facts. A part fails even when a larger silhouette passes."""
    name=rule["kind"]
    box=rule["box"]
    ref,art=[roi(a,box) for a in (reference,print_frame)]
    if name=="relief":
        return relief(ref,art,rule)
    if name=="seam":
        # The chin can darken naturally. Test the change of warmth across
        # the seam. Each side pools interior points, excluding the ink.
        def colours(pair):
            require(box[1]<=pair[0]<pair[1]<=box[3],"Seam outside crop")
            lines=art[pair[0]-box[1]:pair[1]-box[1]].astype(np.int16)
            return (lines[:,:,2]-lines[:,:,0])[lines.min(axis=2)>=rule["floor"]]
        top,low=map(colours,rule["rows"])
        if min(top.size,low.size)<rule["minimum"]:
            return {"samples":[top.size,low.size]},False
        delta=float(np.median(low)-np.median(top))
        return {"warmth_shift":delta,"samples":[top.size,low.size]},abs(delta)<=rule["max_shift"]
    if name=="material":
        # Compare interior samples of the same articulated surface. Measure
        # colour in the print and keep the monochrome values as context.
        def read_samples(img):
            values=[]
            for x,y in rule["points"]:
                require(box[0]<=x<box[2] and box[1]<=y<box[3],"Sample outside material")
                values.append(np.atleast_1d(img[y-box[1],x-box[0]]).astype(int))
            require(len(values)>=2,"Select both sides of the join")
            return np.stack(values)
        a,b=read_samples(ref),read_samples(art)
        gap=int(np.ptp(b,axis=0).max())
        return {"source_span":int(np.ptp(a,axis=0).max()),"max_channel_span":gap,
                "lowest_channel":int(b.min())},gap<=rule["max_span"] and b.min()>=rule["floor"]
    if name=="quiet":
        values=[float(np.ptp(mono(a))) for a in (ref,art)]
        return {"source_span":values[0],"print_span":values[1]},values[1]<=rule["max_span"]
    a,b=[mask(v,rule["material"],n) for v,n in zip((ref,art),rule["levels"])]
    if name=="axis":
        # A pupil can sit at the correct point and still face the wrong
        # way. Measure the component itself on both sides of the blink.
        sx,sy=rule["seed"]
        require(box[0]<=sx<box[2] and box[1]<=sy<box[3],"Seed outside box")
        def axis(m):
            _,labels=cv.connectedComponents(np.uint8(m),connectivity=8)
            label=labels[sy-box[1],sx-box[0]]
            if not label:return None
            y,x=np.nonzero(labels==label)
            if len(x)<6 or not x.min() or not y.min() or x.max()==m.shape[1]-1 or y.max()==m.shape[0]-1:
                return None
            variance,axes=np.linalg.eigh(np.cov([x,y],bias=True))
            orientation=np.degrees(np.arctan2(axes[0,1],axes[1,1]))%180
            return [float(x.mean()+box[0]),float(y.mean()+box[1]),float(orientation),
                    *[float(v) for v in 2*np.sqrt(variance)]]
        p,q=axis(a),axis(b)
        if p is None or q is None:return {"source_covered":bool(p),"print_covered":bool(q)},False
        delta=distance(p[:2],q[:2])
        angle=abs((p[2]-q[2]+90)%180-90)
        scale=max(abs(p[i]-q[i])for i in (3,4))
        return {"source":[round(v,3) for v in p],"print":[round(v,3) for v in q],
                "offset_px":round(delta,3),"rotation_deg":round(angle,2),"radius_px":round(scale,3)},(
                delta<=rule["max_distance"] and angle<=rule["max_angle"] and scale<=rule["max_radius"])
    if name=="brow":
        def edge(m):
            valid=np.flatnonzero(m.any(0))
            if len(valid)<4:return None
            values=np.argmax(m[:,valid],0)
            return valid,values,float(np.degrees(np.arctan(np.polyfit(valid,values,1)[0])))
        p,q=edge(a),edge(b)
        if p is None or q is None:return {"source_covered":bool(p),"print_covered":bool(q)},False
        shared,ix,iy=np.intersect1d(p[0],q[0],return_indices=True)
        angle=abs(p[2]-q[2])
        shift=float(np.percentile(np.abs(p[1][ix]-q[1][iy]),95)) if len(shared) else float(a.shape[0])
        return {"source_angle":round(p[2],2),"print_angle":round(q[2],2),
                "p95_edge_px":round(shift,2)},(len(shared)>=.8*a.shape[1]
                and angle<=rule["max_angle"] and shift<=rule["max_edge"])
    if rule.get("largest"):
        a,b=largest(a),largest(b)
    if name=="visibility":
        # A feature can go missing for a single in-between while the two
        # neighbouring camera anchors both pass.
        sa,sb=int(a.sum()),int(b.sum())
        lo,hi=rule["area"]
        return {"source_pixels":sa,"print_pixels":sb},lo<=sb<=hi
    if name=="shape":
        iou=overlap(a,b)
        error=outline_distances(a,b)
        return {"intersection_over_union":round(iou,4),"p95_edge_px":round(error,3)},(
            iou>=rule["min_iou"] and error<=rule["max_edge"])
    if name in ("centre","tip","extent"):
        feature=centroid if name=="centre" else lambda m:tip(m,rule["side"])
        p,q=feature(a),feature(b)
        if p is None or q is None:
            return {"visible_source":p is not None,"visible_print":q is not None},False
        offset=distance(p,q)
        if name=="extent":
            # Several fingers reach the same height. Measure the approach
            # normal to the stone even when the leading digit changes.
            axis=0 if rule["side"] in ("left","right") else 1
            offset=abs(p[axis]-q[axis])
        def position(pt):
            return [round(v+k,3) for v,k in zip(pt,box[:2])]
        result={"source":position(p),"print":position(q),"distance_px":round(offset,3)}
        ok=offset<=rule["max_distance"]
        if name=="centre":
            result["area_ratio"]=round(float(b.sum())/float(a.sum()),4)
            lo,hi=rule["area_ratio"]
            ok=ok and lo<=result["area_ratio"]<=hi
        return result,ok
    if name=="bands":
        require(a.shape[0]==1,"Choose one scan line")
        p,q=[[(l+box[0],r+box[0]) for l,r in bands(m[0],rule["min_width"])] for m in (a,b)]
        ok=len(p)==len(q)==rule["count"]
        error=max([abs(x-y) for s,t in zip(p,q) for x,y in zip(s,t)],default=None) if ok else None
        return {"source":p,"print":q,"worst_endpoint_px":error},(
            ok and error is not None and error<=rule["max_distance"])
    if name=="connected":
        def joined(m):
            _,labels=cv.connectedComponents(m.astype(np.uint8),connectivity=8)
            ids=set()
            for x,y in rule["points"]:
                require(box[0]<=x<box[2] and box[1]<=y<box[3],"Point outside crop")
                ids.add(int(labels[y-box[1],x-box[0]]))
            return len(ids)==1 and 0 not in ids
        p,q=joined(a),joined(b)
        return {"source_connected":p,"print_connected":q},p and q
    raise ValueError(f"Unsupported check {name}")


def labelled(view,title):
    bar=np.full((34,view.shape[1],3),(32,19,14),np.uint8)
    scale=min(.54,(view.shape[1]-18)/max(1,cv.getTextSize(title,cv.FONT_HERSHEY_DUPLEX,1,1)[0][0]))
    cv.putText(bar,title,(9,23),cv.FONT_HERSHEY_DUPLEX,scale,(208,233,246),1,cv.LINE_AA)
    return np.vstack((bar,view))


def zoom(a,w,h):
    return cv.resize(a,(w,h),interpolation=cv.INTER_CUBIC if w>a.shape[1] else cv.INTER_AREA)


def save(path,data):
    require(not path.exists() and cv.imwrite(str(path),data),f"Cannot write new image {path.name}")


def parts_sheet(images, item, drawing):
    """Rows show actual pictures then the prior and revised differences."""
    a,b,c=[roi(img,item["box"]) for img in images]
    h,w=a.shape[:2]
    factor=min(8,536/w,485/h)
    size=round(w*factor),round(h*factor)
    def cell(v,title):
        return labelled(zoom(v,*size),title)
    def difference(v):
        left=mask(a,item["material"],item["levels"][0])
        right=mask(v,item["material"],item["levels"][1])
        return cv.resize(mismatch(left,right),size,interpolation=cv.INTER_NEAREST)
    row=np.hstack([cell(a,f"Source drawing {drawing}"),cell(b,"First pass"),cell(c,"Revision")])
    other=np.hstack([cell(cv.addWeighted(a,.5,c,.5,0),"Source + revision   /   50:50"),
                     labelled(difference(b),"First pass   /   difference"),
                     labelled(difference(c),"Revision   /   difference")])
    key=labelled(row[:0],"Orange = source only      Cyan = print only      Grey = shared      |      Camera registration fixed")
    return np.vstack([row,other,key])


def whole_sheet(images, n, unit):
    return np.hstack([labelled(zoom(frame,488,360),text) for frame,text in zip(images,(
        f"Source   /   film frame {unit.start+n}",f"First pass   /   {n}",f"Revision   /   {n}"))])


def sequence_sheet(samples,box):
    width=386
    x,y,r,b=box
    height=round(width*(b-y)/(r-x))
    result=[]
    for n,drawing,ref,art in samples:
        blend=cv.addWeighted(ref,.5,art,.5,0)
        row=[labelled(zoom(roi(a,box),width,height),t) for a,t in (
            (ref,f"Source   /   {drawing}"),(art,f"Revision   /   frame {n}"),(blend,"50:50"))]
        result.append(np.hstack(row))
    return np.vstack(result)
