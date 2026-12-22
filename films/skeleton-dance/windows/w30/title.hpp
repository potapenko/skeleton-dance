#pragma once
#include "curves.hpp"
#include "../../../../engine/clock.hpp"

namespace lastbone {
using namespace playphraseme;

// The inset card is stationary. Preserve the black surround and the small
// differences in rise, tail and counter between the two musical S forms.
struct Title : Brush {
    bool flat;
    const Drawings& forms;

    Title(cairo_t* ctx,const Drawings& drawings,bool unlit)
        :Brush(ctx),flat(unlit),forms(drawings) {}

    static double exposure(const Cue& cue) {
        // Hold through the *last slot* of 7925. There is no slow dimming
        // during the preceding cadence. The last four frames are black.
        if(cue.drawing<=7925) return 1;
        if(cue.drawing>=7935) return 0;
        if(cue.drawing==7934) return .087;
        static constexpr double stops[]={.877,.805,.733,.586,.505,.398,.286,.198,.087,0.};
        int i=cue.drawing-7926;
        return lerp(stops[i],stops[i+1],cue.phase());
    }

    void background() {
        paint(0);
        Layer save(c);
        cairo_rectangle(c,52,12.5,383.5,334.5);
        clip();
        if(flat) return paint(0x202020);
        Gradient paper(158,194,244);
        paper.at(0,0x382f43);paper.at(.43,0x292336);
        paper.at(.75,0x1f192b);paper.at(1,0x16121e);
#if CAIRO_VERSION >= CAIRO_VERSION_ENCODE(1,18,0)
        cairo_pattern_set_dither(paper.p,CAIRO_DITHER_GOOD);
#endif
        paint(paper);
    }
    void staff() {
        Color silver=flat?0x5b5b5b:0x85768a;
        for (int j=0;j<5;j++) {
            double a=j*7.93;
            move(72,73.25+a);
            curve(101,73.3+a,107,67.05+a,139,67.3+a);
            curve(174,67.5+a,205,77.25+a,247,77.1+a);
            curve(285,77.1+a,299,65.3+a,340,65.5+a);
            curve(376,65.9+a,385,73.7+a,421,73.25+a);
            stroke(1.05,silver,flat?1:.77);
        }
        for(double x:{72.,75.,418.,421.}) lineTo({x,73},{x,105.1},1.03,silver,flat?1:.77);
    }
    void lettering(int row) {
        if (!flat) {
            Layer under(c);
            shift(row==2?.6:1.15,1.15);
            forms.trace(*this,row);
            fillEdge(0x090715,1.32,0x100c18,.82);
        }
        forms.trace(*this,row);
        if(flat) return fill(0xececec);
        double top=row==1?56:row==2?168:291;
        Gradient stock(185,top,187,top+(row==1?76:row==2?53:17));
        stock.at(0,0xfff8da);stock.at(.53,0xfff1d1);stock.at(1,0xe7d3b2);
        fill(stock);
    }
    void draw(bool ink=true,bool music=true) {
        background();
        shift(.35,-.47);
        if(music) staff();
        if(ink) {
            lettering(1);
            // The middle line and the small credit each have their own
            // baseline. Preserve the two different heights of the E.
            shift(-.35,.47);
            lettering(2); lettering(3);
        }
    }
};
} // namespace lastbone
