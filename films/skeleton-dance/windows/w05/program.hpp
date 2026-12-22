#pragma once
#include "chimes.hpp"
#include "church.hpp"
#include "dive.hpp"
#include "flock.hpp"
#include "gust.hpp"
#include "spider.hpp"
#include "stage.hpp"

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
        midnight::Stage(c,v.flat,{}).paint(v.flat);
        still.check();
    }
    void live(cairo_t* c,double t,playphraseme::depth::Camera camera)const{
        using namespace playphraseme;
        midnight::Chimes chimes(c,view.flat);
        midnight::Gust wind(c,view.flat,t);
        {
            Layer inTower(c);
            cairo_translate(c,camera.offset(midnight::Stage::churchPlane),0);
            if(view.clock)chimes.dial(t);
            if(view.bell)chimes.bellAt(t);
        }
        if(view.branches){
            Layer onTree(c);
            cairo_translate(c,camera.offset(midnight::Stage::oakPlane),0);
            wind.branches();
        }
        if(view.reeds){
            Layer inGrass(c);
            cairo_translate(c,camera.offset(midnight::Stage::reedPlane),0);
            wind.reeds();
        }
        if(view.flock)midnight::Flock(c,view.flat).draw(t);
        midnight::Dive(c,view.flat).draw(t,view.lower,view.upper);
        if(view.spider)midnight::Spider(c,view.flat).draw(t);
    }
    playphraseme::Sheet& draw(const playphraseme::Cue& cue){
        if(cue.drawing<1158||cue.drawing>=1438||cue.globalFrame<2898||cue.globalFrame>=3599)
            throw std::out_of_range("Outside midnight");
        double t=cue.drawing==1437?279.:cue.pose()-1158.;
        frame.copy(still);
        live(frame.ctx,t,{});
        frame.check();
        return frame;
    }
};
} // namespace assignment
