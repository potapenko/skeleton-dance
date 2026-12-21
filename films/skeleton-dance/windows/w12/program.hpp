#pragma once
#include "dancer.hpp"
#define PLAYPHRASEME_EMBED
#include "../../units/lawn/program.hpp"
#undef PLAYPHRASEME_EMBED

namespace assignment {
using namespace stride;
enum class View { Print, Pencil, Scenery };

class Player {
    Measurements data;
    Score score;
    panorama::Stage background;
    Sheet print;
    View view;
public:
    explicit Player(int height, View kind=View::Print)
        :score(data),print(height*61/45,height),view(kind) {
        background.checkEmbedded(data);
        data.finish();
        cairo_scale(print.ctx,height/360.,height/360.);
    }
    Sheet& draw(Cue cue) {
        // One static exposure sequence and four held pairs lead into the turn.
        // Neither the pale sockets nor their return can start a slot early.
        if (cue.drawing>=2861 && cue.drawing<=2893) cue.held=true;
        Performer actor(print.ctx);
        if (view==View::Pencil) actor.paint(0x727272);
        else background.paint(print.ctx,cue);
        if (view!=View::Scenery) actor.draw(Turn(score,cue),view==View::Pencil);
        return print;
    }
};
}
