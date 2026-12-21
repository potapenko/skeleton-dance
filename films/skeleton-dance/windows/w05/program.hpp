#pragma once
#include "chimes.hpp"
#include "church.hpp"
#include "dive.hpp"
#include "flock.hpp"
#include "gust.hpp"
#include "spider.hpp"
#include "yard.hpp"

namespace assignment {
// Switches are for studying attachments and the set under an occlusion.
// They never change the film clock or the registration of another layer.
struct View {
    bool flat=false, clock=true, bell=true, branches=true, reeds=true;
    bool flock=true, lower=true, upper=true, spider=true;
};

struct Player {
    const View view;
    playphraseme::Sheet still,frame;
    explicit Player(int height,View v={}):view(v),still(height*61/45,height),
        frame(height*61/45,height) {
        const double zoom=height/360.;
        auto c=still.ctx;
        cairo_scale(c,zoom,zoom);
        cairo_scale(frame.ctx,zoom,zoom);
        // Fixed registration of the masonry through both hard cuts.
        cairo_translate(c,0,-.75);
        midnight::Night sky(c,v.flat);
        midnight::Yard field(c,v.flat);
        midnight::Church church(c,v.flat);
        sky.sky();
        sky.copse();
        field.earth();
        church.draw();
        field.rows();
        field.stones();
        field.oak();
        sky.web();
        still.check();
    }
    playphraseme::Sheet& draw(const playphraseme::Cue& cue){
        if(cue.drawing<1158||cue.drawing>=1438||cue.globalFrame<2898||cue.globalFrame>=3599)
            throw std::out_of_range("Outside midnight");
        double t=cue.drawing==1437?279.:cue.pose()-1158.;
        frame.copy(still);
        auto c=frame.ctx;
        midnight::Chimes chimes(c,view.flat);
        midnight::Gust wind(c,view.flat,t);
        if(view.clock)chimes.dial(t);
        if(view.bell)chimes.bellAt(t);
        if(view.branches){wind.upper();wind.middle();}
        if(view.reeds)wind.reeds();
        if(view.flock)midnight::Flock(c,view.flat).draw(t);
        midnight::Dive(c,view.flat).draw(t,view.lower,view.upper);
        if(view.spider)midnight::Spider(c,view.flat).draw(t);
        frame.check();
        return frame;
    }
};
} // namespace assignment
