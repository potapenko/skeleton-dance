#pragma once
#include "flight.hpp"
#include "catch.hpp"
#include "quartet.hpp"
#include "set.hpp"

namespace assignment {
using namespace four_faces;
struct Player {
    Sheet plate,screen;
    const Curves input;
    bool flat;
    unsigned visible;
    int set=-1;
    explicit Player(int height,bool monochrome=false,unsigned cast=31):
        plate(height*61/45,height),screen(height*61/45,height),
        flat(monochrome),visible(cast) {
        for(auto ctx:{plate.ctx,screen.ctx})cairo_scale(ctx,height/360.,height/360.);
    }
    Sheet& draw(const Cue& time) {
        if(time.globalFrame<8501||time.globalFrame>=9142)
            throw std::out_of_range("Outside four faces");
        const bool closeUp=time.drawing>=3525;
        if(set!=int(closeUp)){
            Cemetery(plate.ctx,flat).paintSet(plate,closeUp?input.marker:input.clearing,closeUp);
            set=closeUp;
        }
        screen.copy(plate);
        auto c=screen.ctx;
        if(!closeUp && (visible&1)) {
            Flight(c,flat).paintHead(input,time);
            Layer clip(c);
            Cemetery(c,flat).outside(false);
            Catch visitor(c,flat);
            visitor.chest(time.pose());visitor.land(time.pose());
        }
        if(closeUp)for(int actor=0;actor<4;actor++){
            if(!(visible&(2<<actor)))continue;
            Face face(c,flat,actor,time);
            if(face.current.phase<0)continue;
            Layer depth(c);
            if(!face.high||face.current.phase<1.65)Cemetery(c,flat).outside(true);
            face.nod();
        }
        return screen;
    }
};
} // namespace assignment
