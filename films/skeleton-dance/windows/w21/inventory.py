"""Record visible runs, including their intervening spaces, on the camera grid."""
import numpy as np


def cuts(column):
    breaks = np.diff(np.r_[0,column,0].astype('int16'))
    start,end = np.argwhere(breaks==1).ravel(),np.argwhere(breaks==-1).ravel()
    return [[int(a),int(b)] for a,b in zip(start,end) if b-a>=2]


def line(mask,a,b,radius):
    # Location, order and width along each side of a joint or facial plane.
    d = b-a
    d = d/max(.01,np.linalg.norm(d))
    axis = np.asarray([-d[1],d[0]])
    c = (a+b)*.5
    distances = np.arange(-3*radius,3*radius+1,dtype=np.float32)
    idx = np.int32(np.floor(c*3+distances[:,None]*axis))
    idx = np.clip(idx,0,np.asarray(mask.shape[::-1])-1)
    runs = cuts(mask[idx[:,1],idx[:,0]])
    return np.round(c,2).tolist(),np.round(axis,4).tolist(),radius,len(runs),runs


def calipers(mask, marks):
    result = {}
    for name,rig in zip(("partner","carrier"),marks):
        p = {}
        for feature,start,stop,r in [
                ("ribs",0,2,39),("neck",0,1,22),("spine",1,2,18),
                ("near-fingers",4,5,18),("far-fingers",10,11,18),
                ("near-toes",7,8,12),("far-toes",13,14,12),
                ("near-shank",6,7,13),("far-shank",12,13,13),
                ("near-wrist",3,4,10),("far-wrist",9,10,10)]:
            a,b = rig[start],rig[stop]
            if feature=="ribs":
                v = rig[2]-rig[0]
                h = np.array([-v[1],v[0]])*.5
                a,b = rig[1]+h,rig[1]-h
            p[feature] = [line(mask,a+(b-a)*t,a+(b-a)*(t+.02),r)
                          for t in (.26,.45,.62,.78)]
        x,y = np.rint(rig[0]*3).astype(int)
        p["face"] = {"origin":[int(x-90),int(y-90)],
                     "rows":[cuts(mask[j,max(0,x-90):x+90]) if j>=0 else []
                             for j in range(y-90,min(y+90,len(mask)),3)]}
        result[name] = p
    return result
