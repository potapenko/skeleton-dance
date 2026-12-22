"""Fit boundaries of the individual surfaces, preserving their internal apertures."""
import cv2 as cv
import numpy as np


def contours(image):
    paths, tree = cv.findContours(np.uint8(image),cv.RETR_CCOMP,cv.CHAIN_APPROX_NONE)
    if tree is None:
        return
    for i,(nxt,prev,child,parent) in enumerate(tree[0]):
        if parent>=0 or len(paths[i])<4:
            continue
        loops = [paths[i].reshape(-1,2)]
        while child>=0:
            if len(paths[child])>=4:
                loops.append(paths[child].reshape(-1,2))
            child = tree[0,child,0]
        yield loops


def controls(loop, field, slope):
    # Move the samples from cell centres to the observed subpixel crossings.
    # In the interior of a level set the normal points inwards, including
    # on the holes. Smooth along each boundary separately, never across it.
    uv = loop.astype(np.float32)
    if field is not None:
        x,y = loop.T
        grad = np.column_stack([v[y,x] for v in slope])
        mag = np.sum(grad*grad,axis=1)
        offset = field[y,x,None]*grad/np.maximum(1.,mag[:,None])
        uv -= np.clip(offset,-1.,1.)
    # The digit separations and teeth are often less than two units wide.
    # Suppress sampling stair steps but retain rapid changes of direction.
    pts = (uv+.5)/3
    if len(pts)>7:
        pad = np.vstack([pts[-5:],pts,pts[:5]])
        pts = cv.GaussianBlur(pad,(1,11),sigmaX=1.38,sigmaY=1.38)[5:-5]
    reduced = cv.approxPolyDP(pts,.135,True).reshape(-1,2)
    return reduced if len(reduced)>=3 else pts


def territories(marks):
    # Make a Voronoi partition using the shafts as well as the joints.
    # It serves attribution and isolated inspection, not reconstruction.
    distances = []
    for actor in marks:
        key = np.ones((360,488),np.uint8)
        for a,b in [(0,1),(1,2),(1,3),(3,4),(4,5),(2,6),(6,7),(7,8),
                    (1,9),(9,10),(10,11),(2,12),(12,13),(13,14)]:
            cv.line(key,np.int32(actor[a]),np.int32(actor[b]),0,2)
        for p,r in zip(actor,[14,14,11]):
            cv.circle(key,np.int32(p),r,0,-1)
        distances.append(cv.distanceTransform(key,cv.DIST_L2,5))
    return distances[0]-distances[1]


def cavities(k,a,light,marks):
    # A socket and the near-black spaces between ribs are ink, even if
    # open on one side. Preserve actual lawn through the extended limbs.
    distance = cv.distanceTransform(np.uint8(~light),cv.DIST_L2,3)/3
    permit = np.zeros_like(a,np.uint8)
    for actor in marks:
        cv.line(permit,np.int32(actor[0]),np.int32(actor[1]),1,44)
        cv.circle(permit,np.int32(actor[1]),27,1,-1)
    values = cv.resize(a,light.shape[::-1],interpolation=cv.INTER_CUBIC)
    dark = (values<73)&(cv.resize(permit,light.shape[::-1],interpolation=cv.INTER_NEAREST)>0)
    # Limit deep ink to spaces between drawn edges, never a broad patch
    # of dark bark skimming the back of the head.
    kernel = cv.getStructuringElement(cv.MORPH_ELLIPSE,(41,41))
    bridge = cv.morphologyEx(np.uint8(light),cv.MORPH_CLOSE,kernel)
    patches = (bridge>0)&(distance>.7)&dark
    # A soft centre inside a dark rib passage still belongs to that
    # passage. Its pen boundary is established by the surrounding ribs.
    for actor in marks:
        x,y=np.int32(actor[1])
        sub = np.s_[max(0,(y-20)*3):(y+20)*3,max(0,(x-21)*3):(x+21)*3]
        patches[sub] |= ((bridge[sub]>0)&(distance[sub]>.6)&(values[sub]<105))
    if k==5314:
        # Inside the rib cage the dark cell remains opaque on the turn.
        patches[119*3:141*3,232*3:246*3]=True
    if k==5350:
        # The flared lowest rib projects above the spine. Its ink
        # continues past the narrow region found by closing the gaps.
        inside=np.zeros_like(patches,np.uint8)
        end=[(137,274),(175,266),(178,279),(171,288),(161,295),
             (151,295),(141,288),(137,282)]
        cv.fillPoly(inside,[np.int32(end)*3],1)
        patches |= (inside>0)&(values<109)
    if k in (5360,5361):
        # The end of the rib cage is seen nearly along its axis.
        # Its ink is open towards the spine, so closing alone misses it.
        x,y,rx,ry=(306,265,12,19) if k==5360 else (304,242,14,19)
        yy,xx=np.ogrid[:values.shape[0],:values.shape[1]]
        end=((xx-3*x)/(3*rx))**2+((yy-3*y)/(3*ry))**2<1
        patches |= end & (values<78)
    return cv.dilate(np.uint8(patches),np.ones((5,5),np.uint8))


def identify(k,mark,partition,x,y):
    # The front fingers wrap over the rear ankle. A nearest-shaft
    # partition alone can give three of the fingers to the wrong actor.
    centre=np.asarray([x.mean(),y.mean()])
    if k<5311:
        grip=(mark[0,4]+mark[0,5])*.5
        if abs(centre[0]-grip[0])<17 and abs(centre[1]-grip[1])<11:
            return 0
        if centre[1]<grip[1]-12 and centre[0]>mark[0,0,0]+20:
            return 1
    elif k<=5354:
        for index in (0,1):
            if np.linalg.norm(centre-mark[index,4])<12 and max(np.ptp(x),np.ptp(y))<30:
                return index
    elif k>=5373 and centre[1]>260:
        if k==5387 and centre[0]<285 and centre[1]<289:
            return 1
        return int(centre[0]<256)
    return int(np.median(partition[y,x])>0)


def surfaces(k,a,mark,light,field):
    territories_map = territories(mark)
    for ink,image in [(True,cavities(k,a,light,mark)),(False,light)]:
        normals = None if ink else [cv.Sobel(field,cv.CV_32F,x,1-x,scale=.125) for x in (1,0)]
        for loops in contours(image):
            if ink and cv.contourArea(loops[0])<32:
                continue
            x,y = (loops[0]//3).T
            owner = identify(k,mark,territories_map,x,y)
            paths = [controls(path,None if ink else field,normals) for path in loops]
            yield owner,ink,paths
