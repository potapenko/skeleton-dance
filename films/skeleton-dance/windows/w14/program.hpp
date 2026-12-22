#pragma once
#include "stage.hpp"
#include "actors.hpp"

namespace assignment {
class Player {
    Survey survey;
    Sheet set,frame;
    Layers layers;
    int painted=0;
public:
    explicit Player(int height,Layers visible={}):set(height*61/45,height),
        frame(height*61/45,height),layers(visible) {
        double scale=height/360.;
        for(auto* page:{&set,&frame})cairo_scale(page->ctx,scale,scale);
    }
    Sheet& draw(const Cue& cue){
        if(cue.globalFrame<8161 || cue.globalFrame>=8501 ||
           cue.drawing<3261 || cue.drawing>=3397)
            throw std::out_of_range("Outside the throw");
        int section=cue.drawing<3333?15:16;
        if(painted!=section){
            Stage stage(set.ctx,survey,layers.flat);
            if(layers.set)stage.prepare(set,section==16);
            else stage.paint(0x777777);
            painted=section;
        }
        frame.copy(set);
        Cast players(frame.ctx,survey,layers);
        if(section==15)players.thrower(cue);
        else players.onBranch(cue);
        frame.check();
        return frame;
    }
};
}
