#pragma once
#define PLAYPHRASEME_EMBED
#include "../../units/procession/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "performers.hpp"

namespace assignment {
struct Player {
    procession::Stage stage;
    quartet::Cast cast;
    playphraseme::Sheet print;

    explicit Player(int height):print(height*61/45,height){
        cairo_scale(print.ctx,height/360.,height/360.);
    }
    // This three-drawing change passes over both the figures and the set.
    // On 4015 the feet dim first. At 4016 the right side is darkest.
    // The lower field has recovered by 4017. Do not spread the exposure
    // change to either neighbour or move the cel off its original anchor.
    static void exposure(cairo_t* ctx,int d){
        if(d<4015||d>4017)return;
        playphraseme::Layer state(ctx);
        playphraseme::Gradient veil(0,d==4016?220.:50.,
                                    d==4016?470.:0.,d==4016?55.:355.);
        if(d==4015){
            veil.at(0.,0x13132a,0.);veil.at(.3,0x13132a,0.);
            veil.at(.81,0x13132a,.17);veil.at(1.,0x13132a,.29);
        }else if(d==4016){
            veil.at(0.,0x13132a,.24);veil.at(.54,0x13132a,.36);
            veil.at(1.,0x13132a,.43);
        }else{
            veil.at(0.,0x13132a,.17);veil.at(.45,0x13132a,.07);
            veil.at(.68,0x13132a,0.);veil.at(1.,0x13132a,0.);
        }
        cairo_set_source(ctx,veil.p);cairo_paint(ctx);
    }
    playphraseme::Sheet& draw(const playphraseme::Cue& cue){
        cairo_t* ctx=print.ctx;
        stage.paint(ctx,cue);
        cast.paint(ctx,cue);
        exposure(ctx,cue.drawing);
        print.check();
        return print;
    }
};
}
