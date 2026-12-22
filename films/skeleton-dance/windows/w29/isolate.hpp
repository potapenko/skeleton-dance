#pragma once
#include "motion.hpp"

namespace runhome {
// During assembly one outside contour can pass through several skulls.
// Inspect a head in the actual unlit stack. Intersect the neighbouring
// half-planes at the neck without drawing new edges or filling in occlusions.
// These apertures are for the solo witnesses only.
inline bool isolate(cairo_t* c,const Gesture& pose,int role) {
    auto& heads=pose.key().head;
    auto i=static_cast<size_t>(role-1);
    if(i>=heads.size())return false;
    auto project=[&](size_t k){return pose.point(heads[k])+pose.shift();};
    Point p=project(i);
    cairo_rectangle(c,p.x-35,p.y-35,70,70);
    cairo_clip(c);
    for(size_t j=0;j<heads.size();j++) {
        if(j==i)continue;
        Point q=project(j),v=q-p;
        double span=std::sqrt(length2(v));
        if(span<1. || span>95.)continue;
        Point across=v*(1./span),side=Point{-across.y,across.x}*65.;
        // On the assembled neck the tooth line lies toward the root.
        double offset=pose.key().key<7436?0.:(i<j?-5.5:5.5);
        Point end=mix(p,q,.5)+across*offset,back=end-across*120.;
        Brush pen(c);
        pen.poly({end-side,end+side,back+side,back-side});
        pen.clip();
    }
    return true;
}
} // namespace runhome
