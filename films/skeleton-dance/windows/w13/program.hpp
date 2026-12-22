#pragma once
#include "call.hpp"
#include "dancer.hpp"
#include "set.hpp"

namespace assignment {
using namespace call_and_hide;
enum class View { Print, Pencil, Scenery };

class Player {
    Survey survey;
    Sheet stage,frame;
    View view;
    int set=0;
public:
    explicit Player(int height,View mode=View::Print):
        stage(height*61/45,height),frame(height*61/45,height),view(mode) {
        for(auto sheet:{&stage,&frame})cairo_scale(sheet->ctx,height/360.,height/360.);
    }
    Sheet& draw(const Cue& cue) {
        if(cue.drawing<3013 || cue.drawing>=3261 || cue.globalFrame<7540 || cue.globalFrame>=8161)
            throw std::out_of_range("Outside the two calls and the run");
        const bool owl=cue.drawing<3069 || cue.drawing>=3197;
        const int scene=owl?1:2;
        const bool flat=view==View::Pencil;
        if(flat)Pen(frame.ctx).paint(owl?0xd4d4d4:0x797979);
        else {
            if(scene!=set) {
                Layer restore(stage.ctx);
                Set(stage.ctx).draw(stage,survey,owl);
                set=scene;
            }
            frame.copy(stage);
        }
        if(view!=View::Scenery) {
            Layer restore(frame.ctx);
            if(owl)Call(frame.ctx,survey,cue,flat).draw();
            else Dancer(frame.ctx,flat).draw(survey,cue);
        }
        frame.check();
        return frame;
    }
};
} // namespace assignment

