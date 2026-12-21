#pragma once
#include "cemetery.hpp"
#include "coat.hpp"
#include "visitor.hpp"

namespace cats {
class Scene {
    const Style style;
    Sheet set;
    Sheet frame;
public:
    explicit Scene(int h,Style s={}):style(s),set(h*61/45,h),frame(h*61/45,h) {
        double zoom=h/360.;
        for(cairo_t* c:{set.ctx,frame.ctx})cairo_scale(c,zoom,zoom);
        Cemetery(set.ctx,style).background();
        if(!style.flat)paper(set);
    }
    Sheet& draw(int slot) {
        return draw(sample(slot));
    }
    Sheet& draw(const Cue& cue) {
        const double pose=cue.pose();
        frame.copy(set);
        if(style.left)Cat(frame.ctx,style,pose,false).perform();
        if(style.right)Cat(frame.ctx,style,pose,true).perform();
        if(style.visitor)Visitor(frame.ctx,style,pose).perform();
        Cemetery(frame.ctx,style).twig(pose);
        frame.check();
        return frame;
    }
};
}
