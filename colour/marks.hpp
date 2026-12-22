#pragma once
#include "scene.hpp"

namespace playphraseme::colour {
// Two separate points and a short, sloping crest recur at the foot of
// one slab. The paper moves beneath the actors. A pair hidden by a jaw,
// hand or rib is never painted back over that foreground.
inline void baseMarks(cairo_t* ctx,Point camera) {
    double x=1486.-camera.x;
    x-=1973.*std::floor((x+11.)/1973.);
    if(x>493.)return;
    Layer saved(ctx);
    Brush brush(ctx);
    brush.shift(x,160.+camera.y);
    brush.move(-3.5,.1);
    brush.curve(-2.5,-1.8,-.4,-2.7,1.4,-4.0);
    brush.curve(2.4,-6.6,5.5,-7.7,9.35,-6.1);
    brush.curve(11.8,-4.8,10.6,-2.3,9.45,-.4);
    brush.curve(7.9,3.05,6.1,4.75,1.9,2.2);
    brush.curve(-.1,4.9,-4.4,3.7,-3.5,.1);
    brush.close();
    brush.fill(0x13172d,.91);
    brush.move(-2.,.6);
    brush.curve(-1.5,-.1,-.5,-.8,.65,-1.5);
    brush.curve(.41,-.2,1.9,1.1,.48,2.0);
    brush.curve(-.96,2.7,-2.35,1.81,-2.,.6);
    brush.close();
    brush.fill(0xc5baa2);
    brush.move(5.80,.7);
    brush.curve(6.08,-.25,7.32,-1.06,8.09,-.59);
    brush.curve(8.79,.0,7.68,1.6,6.79,1.82);
    brush.curve(6.0,1.97,5.66,1.28,5.80,.7);
    brush.close();
    brush.fill(0x9c9994);
    brush.move(3.30,-5.1);
    brush.curve(4.8,-6.21,7.3,-4.53,8.63,-3.46);
    brush.stroke(1.58,0xafacaf,.96);
}
} // namespace playphraseme::colour
