#pragma once
#define PLAYPHRASEME_EMBED
#include "../../units/procession/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "articulation.hpp"

namespace assignment {
class Player {
    procession::Stage stage;
    split::Book poses;
    playphraseme::Sheet print;
public:
    explicit Player(int height):print(height*61/45,height) {
        cairo_scale(print.ctx,height/360.,height/360.);
    }
    playphraseme::Sheet& draw(const playphraseme::Cue& cue) {
        return observe(cue,"picture");
    }
    playphraseme::Sheet& observe(const playphraseme::Cue& cue,const std::string& layer) {
        auto *ctx=print.ctx;
        if(layer=="picture"||layer=="set")stage.paint(ctx,cue);
        else if(layer=="flat"||layer=="torso"||layer=="bone"){
            cairo_set_source_rgb(ctx,.36,.36,.36);
            cairo_paint(ctx);
        }else throw std::runtime_error("Choose picture, set, flat, torso or bone");
        if(layer!="set"){
            split::Motion motion(poses,cue);
            split::Dancer(ctx,motion,layer=="flat"||layer=="torso").draw(layer!="torso");
        }
        print.check();
        return print;
    }
};
} // namespace assignment
