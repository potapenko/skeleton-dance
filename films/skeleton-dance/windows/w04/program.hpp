#pragma once
#define PLAYPHRASEME_EMBED
#include "../../units/owl/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "plumage.hpp"
#include "bill.hpp"
#include "reach.hpp"
#include "breeze.hpp"

namespace wood {
struct Options {
    owl::Direction paint;
    bool reach=true,twigs=true;
};

struct Actor: Brush {
    using Brush::Brush;
    void drawBird(const Cue& cue,const owl::Direction& style){
        if(!style.bird)return;
        Beat time(cue,style.dynamics);
        Layer save(c);
        cairo_rectangle(c,170,95,193,237);
        clip();
        weight(*this,time,style.flat);
        Gradient dark(226,153,255,284);
        dark.at(0,style.flat?0x0a081e:0x231a38);
        dark.at(.39,style.flat?0x0a081e:0x121027);
        dark.at(.88,0x0a081e);dark.at(1,style.flat?0x0a081e:0x17132f);
        silhouette([&]{
            chest(*this,time);
            turn(*this,time);
        },dark,{.63,.86},0xffdeb8,style.flat?0.:.66);
        collar(*this,time,style.flat);
        if(style.eyes)Expression(c,style.flat).draw(time);
    }
};

class Player {
    Options style;
    Sheet plate,frame;
public:
    explicit Player(int h,Options s={}):style(s),plate(h*61/45,h),frame(h*61/45,h) {
        for(auto ctx:{plate.ctx,frame.ctx})cairo_scale(ctx,h/360.,h/360.);
        owl::Camera camera(865);
        owl::Perch set(plate.ctx,camera,style.paint);
        set.sky();set.bough();
        plate.check();
    }
    Sheet& draw(const Cue& time){
        frame.copy(plate);
        Actor stage(frame.ctx);
        stage.drawBird(time,style.paint);
        if(style.twigs)Air(frame.ctx).loose(time);
        if(style.reach)Reach(frame.ctx).draw(time,style.paint.flat,style.paint.dynamics);
        frame.check();
        return frame;
    }
};
} // namespace wood

namespace assignment { using Player=wood::Player; }
