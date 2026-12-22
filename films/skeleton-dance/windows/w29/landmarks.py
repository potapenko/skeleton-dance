"""Locate the visible controls. Keep a shared layer during the actual collision."""
import cv2 as cv
import numpy as np
from survey import F, D


def lane(n):
    # Coarse blocking only. Resolve actual centres separately on both sides.
    keys = [(7237,83,178,150,134),(7261,83,178,130,118),(7305,83,178,130,118),
            (7309,81,178,149,136),(7342,81,178,148,136),
            (7350,66,158,149,131),(7370,29,118,155,125),
            (7389,24,115,161,130),(7391,38,123,135,115),
            (7394,96,146,137,123),(7398,131,166,136,125),
            (7400,165,193,136,124),(7405,220,230,136,122)]
    return [np.interp(n,*np.array(keys)[:,[0,i]].T) for i in range(1,5)]


def locate(heat,x,y,rx,ry):
    l,t = max(0,int(x-rx)),max(0,int(y-ry))
    patch = heat[t:int(y+ry+1),l:int(x+rx+1)]
    yy,xx = np.indices(patch.shape)
    score = patch - .1*(((xx+l-x)/rx)**2+((yy+t-y)/ry)**2)
    _,quality,_,(u,v) = cv.minMaxLoc(score)
    heights = np.maximum(0,score-quality+.042)
    norm = heights.sum()
    return (l+.5+(xx*heights).sum()/norm,t+.5+(yy*heights).sum()/norm)


def crowns(n,bone):
    # The outer and inner couples change scale in opposite directions.
    # The landmarks stay in screen space as the ground travels.
    if n < 7404:
        near,far,low,high = lane(n)
        if 7309 <= n <= 7316 or 7373 <= n <= 7380:
            phase = n-(7309 if n<=7316 else 7373)
            near += [39,39,19,-19,-40,-40,-18,19][phase]
            far += [27,27,14,-11,-21,-21,-9,14][phase]
        if n>=7373 and n<=7380:
            near = 48-near
            far = 230-far
        if n in (7348,7349,7357,7365,7392):
            near += 24
        if n in (7353,7361,7369,7371,7372,7390):
            near -= 23
        sites = [(near,low),(far,high),(470-far,high),(470-near,low)]
        out = []
        for i,(x,y) in enumerate(sites):
            size=(28,18) if i in (0,3) else (19,14)
            heat = cv.blur(F(bone>0),size,borderType=cv.BORDER_CONSTANT)
            out.append(locate(heat,x,y,32 if i in (0,3) else 24,25))
        return F(out)
    if n < 7432:
        return F([])
    if n < 7437:
        # Lower two settle by the rib cage before the leading face turns.
        seeds = [[(104,204),(108,132),(229,81),(274,38)],
                 [(101,194),(93,155),(201,66),(236,20)],
                 [(99,193),(97,156),(165,66),(190,18)],
                 [(99,194),(93,156),(129,83),(141,32)],
                 [(99,191),(93,155),(102,98),(102,56)]][n-7432]
    elif n < 7566:
        ink = D(bone>0)
        runs = np.flatnonzero(cv.blur(F(ink),(25,17))[:204,50:137].max(1)>.72)
        h = runs[0]+8
        seeds = [(83+7*i,h+i*(42 if n<7495 else 44)) for i in (3,2,1,0)]
    else:
        # These search boxes follow the arc. The last two profiles are
        # recorded only as long as the upper edge can still be seen.
        arc = {
            7566:[(105,172),(96,135),(84,98),(78,57)],
            7567:[(106,154),(90,122),(76,86),(66,47)],
            7568:[(106,139),(85,111),(64,80),(49,44)],
            7569:[(111,121),(84,103),(61,78),(33,45)],
            7570:[(119,104),(86,92),(56,74),(27,47)],
            7571:[(122,94),(86,86),(54,74),(16,64)],
            7572:[(126,83),(88,82),(48,82),(7,94)],
            7573:[(134,64),(96,71),(58,93),(26,112)],
            7575:[(104,60),(69,77),(41,109),(26,146)],
            7577:[(77,72),(54,104),(38,143),(27,180)],
            7579:[(67,98),(51,133),(38,176),(32,215)],
            7581:[(62,130),(50,169),(44,212),(46,252)],
            7583:[(64,169),(56,206),(52,249),(55,288)],
            7585:[(66,208),(61,247),(62,292),(62,321)],
            7587:[(74,252),(74,291),(74,324)]
        }
        seeds=arc[n]
    heat = cv.blur(F(bone>0),(24,19),borderType=cv.BORDER_CONSTANT)
    return F([locate(heat,x,y,13,12) for x,y in seeds])


def pelvises(n,bone):
    if n>=7404:
        return F([])
    near,far,_,_ = lane(n)
    if n<7342:
        near,far=81,178
    if 7393<=n<=7397:
        near-=17
        far-=9
    dy = np.interp(n,[7342,7373,7389,7395],[0,17,17,0])
    out=[]
    for i,x in enumerate((near,far,470-far,470-near)):
        front = i in (0,3)
        y = 236+dy if front else 199-dy*.6
        heat = cv.blur(F(bone>0),(21,13) if front else (15,11))
        out.append(locate(heat,x,y,27,34 if front else 24))
    return F(out)


def owner(n, heads, hips, xy):
    if n < 7404:
        # The back couple has already crossed the line of the shoulders
        # before the near pair turns its back. Use its own depth band.
        x,y = xy
        v = np.clip((y-heads[:,1])/np.maximum(hips[:,1]-heads[:,1],30),0,1)
        track = (1-v)*heads[:,0]+v*hips[:,0]
        distance = np.abs(x-track)
        distance[[1,2]] /= .84
        distance[[1,2]] += np.maximum(0,y-hips[[1,2],1]-78)
        return int(1+distance.argmin())
    if n<7432:
        return 0
    d = np.linalg.norm(heads-xy,axis=1)
    return int(1+d.argmin()) if min(d)<34 else 0
