"""Small actions on separate exposure clocks."""
import cv2 as cv
import numpy as np

from survey import D, F, HEIGHT, WIDTH, relative, translate, correct, islands
from construction import outlines


def listening(pictures):
    # Compare the same held pose with and without its punctuation. Discard
    # the persistent tree and the blemishes present only on one return.
    def field(indices):
        out = []
        for n in indices:
            x, y, _ = relative(pictures[7281], pictures[n], (7,90,475,300))
            out.append(translate(correct(pictures[n]), -x, -y)[:180].copy())
        return np.median(np.stack(out), axis=0)
    quiet = field([*range(7261,7265), *range(7293,7306)])
    for phase in (0, 2):
        on = field([i for i in range(7265,7293) if (i-7265)//2%2==phase//2])
        change = np.minimum(quiet-on-.09,.365-on)
        change[:64] = -.2
        change[161:] = -.2
        valid = islands(change>0,change>.063,4)
        yield list(outlines(np.minimum(change,valid-.5),minimum=1.55))


# Follow the five struck stars up to and across the frame line. A small
# search window identifies each spoke cluster independently against the
# trunk, bushes or grass. The trailing streaks leave on different frames.
FLIGHT = {
    7406: [(157,112,14),(233,66,14),(325,158,14),(130,225,16),(317,266,14)],
    7407: [(149,98,15),(238,44,14),(357,150,17),(105,232,18),(351,275,16)],
    7408: [(127,84,18),(237,18,20),(392,142,17),(81,245,20),(383,285,22)],
    7409: [(104,64,22),(240,-6,21),(426,132,21),(48,261,23),(422,302,22)],
    7410: [(67,46,24),None,(463,129,24),(12,284,26),(451,319,25)],
    7411: [(33,31,21),None,(498,122,24),None,(483,350,27)],
    7412: [(3,15,23),None,None,None,None],
}


def stars(pictures,n):
    v = F(pictures[n])
    for k,co in enumerate(FLIGHT[n]):
        if co is None:
            continue
        x,y,r = co
        l,t = max(x-r,0),max(y-r,0)
        a,b = min(x+r,WIDTH),min(y+r,HEIGHT)
        crop = v[t:b,l:a]
        lo,hi = np.percentile(crop,[6,83])
        # A star is black on grey even as a darker tree passes behind it.
        cut = lo+max(6,(hi-lo)*.43)
        ink = (cut-crop)/max(20,hi-lo)
        if k in (0,2):
            # On the trunk even its darkest value may be close to the
            # projected star. Compare with the same patch before impact.
            quiet=[]
            for i in (7403,7404,7405,7413,7414):
                sx,sy,_=relative(pictures[n],pictures[i],(13,12,468,87))
                quiet.append(translate(F(pictures[i]),-sx,-sy)[t:b,l:a])
            ground=np.median(np.stack(quiet),axis=0)
            threshold=lo+np.clip((ground-lo)*.46,3.,35.)
            ink=(threshold-crop)/38.
            ink=cv.GaussianBlur(ink,(3,3),.56)
        count,labels,_,_ = cv.connectedComponentsWithStats(D(ink>0))
        if count < 2:
            raise ValueError(f"No star at {n}/{k}")
        yy,xx = np.indices(ink.shape)
        distance = np.hypot(xx+l+.5-x,yy+t+.5-y)
        coverage = np.bincount(labels[distance<r*.45].ravel(),minlength=count)
        label = int(np.argmax(coverage[1:])+1)
        ink[labels!=label] = np.minimum(ink[labels!=label],-.08)
        for c in outlines(ink,minimum=2.):
            c.knots += [l,t]
            c.owner = k+1
            yield c
