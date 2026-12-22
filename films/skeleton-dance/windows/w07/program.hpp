#pragma once
#include "effects.hpp"

namespace assignment {
class Player {
    const cats::Style style;
    const dare::Score score;
    const dare::Ink ink;
    playphraseme::Sheet set, frame;
public:
    explicit Player(int height,cats::Style look={})
        :style(look),ink(height,look),set(height*61/45,height),frame(height*61/45,height){
        const double scale=height/360.;
        for(auto c:{set.ctx,frame.ctx})cairo_scale(c,scale,scale);
        cats::Cemetery cemetery(set.ctx,style);
        cemetery.heavens();
        cemetery.farGround();
        cemetery.willow();
        for(int slab=0;slab<3;++slab)cemetery.stone(slab);
        cemetery.thicket();
        {
            // The later study has a high spur as far as x=51. It would
            // meet the recoiling tail a drawing early in this passage.
            playphraseme::Layer bark(set.ctx);
            cemetery.move(-1,-1);cemetery.line(100,-1);cemetery.line(100,74);
            cemetery.line(25,78);cemetery.curve(12,94,22,114,29,128);
            cemetery.line(100,131);cemetery.line(100,361);cemetery.line(-1,361);
            cemetery.close();cemetery.clip();
            cemetery.trunk();
        }
        if(!style.flat)cats::paper(set);
    }
    playphraseme::Sheet& draw(const playphraseme::Cue& cue){
        if(cue.globalFrame<3979||cue.globalFrame>=4630)
            throw std::out_of_range("Outside the first challenge");
        frame.copy(set);
        dare::Performance actors(frame.ctx,style,score,cue,ink);
        dare::Secondary effects(frame.ctx,score,cue,style);
        effects.branch();
        if(!style.flat){
            if(style.left)actors.halo({118,205},40,4.5,0x221632,.67);
            if(style.right)actors.halo({354,205},40,4.5,0x221632,.67);
        }
        if(style.left)actors.feline(false);
        if(style.right)actors.feline(true);
        if(style.left&&style.right)effects.hiss();
        if(style.left)effects.impact();
        frame.check();
        return frame;
    }
};
} // namespace assignment
