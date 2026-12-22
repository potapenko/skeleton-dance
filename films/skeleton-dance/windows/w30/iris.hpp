#pragma once
#include "../../../../engine/scene.hpp"
#include "../../../../engine/clock.hpp"

namespace lastbone {
using namespace playphraseme;

struct Aperture {
    Point centre;
    double width, height, tilt;
    Aperture at(const Aperture& target,double f) const {
        return {mix(centre,target.centre,f),lerp(width,target.width,f),
                lerp(height,target.height,f),lerp(tilt,target.tilt,f)};
    }
};

// The first glimpse of the shutter is in the upper right. Later the
// centre crosses the tree roots, then comes to rest above the lid.
inline Aperture iris(double drawing) {
    static constexpr Aperture keys[] = {
        {{236,200},280,292,0}, {{232.5,202},254,258,0},
        {{220.5,213},238,239,0}, {{210,220},217,221,0},
        {{190,232.5},190,196,0}, {{189.5,232},171,177,3},
        {{180.5,238.5},151,153,20}, {{172.5,242.5},128,129,46},
        {{163,251},104,106,17}, {{154.5,256},81,84.5,51},
        {{147,261.5},61,62.5,41}, {{136,269},38,39,17},
        {{126.5,275.5},21,21.5,0}, {{120,280},0,0,0}
    };
    // Exposed on twos. The second anchor still shows the same opening.
    // Round only the moving interval, never advance the shutter on the hold.
    double tick=std::floor(drawing);
    double pos=std::clamp(std::floor((tick-7776.)*.5)
                          +(int(tick)%2?drawing-tick:0.),0.,13.);
    int left=std::min(12,int(pos));
    return keys[left].at(keys[left+1],pos-left);
}

inline void shutter(Brush& pen,const Cue& cue,bool flat) {
    if (cue.drawing<7776) return;
    if (cue.drawing>=7802) { pen.paint(0); return; }
    Layer keep(pen.c);
    auto opening=iris(cue.pose());
    pen.shift(opening.centre.x,opening.centre.y); pen.rotate(opening.tilt);
    pen.scale(1,opening.height/opening.width);
    if (flat) {
        cairo_rectangle(pen.c,-650,-650,1300,1300);
        pen.oval(0,0,opening.width,opening.width);
        cairo_set_fill_rule(pen.c,CAIRO_FILL_RULE_EVEN_ODD); pen.fill(0);
    } else {
        // A narrow optical penumbra moves with the aperture. Outside is
        // genuine black, independent of the illumination on the set.
        double r=opening.width;
        Gradient stop(0,0,r+1.4);
        stop.at(0,0,0); stop.at((r-1.4)/(r+1.4),0,0);
        stop.at(r/(r+1.4),0,.51); stop.at(1,0,1); pen.paint(stop);
    }
}
} // namespace lastbone
