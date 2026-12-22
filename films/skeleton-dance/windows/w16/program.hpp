#pragma once
#include "quartet.hpp"
#define PLAYPHRASEME_EMBED
#include "../../units/procession/program.hpp"
#undef PLAYPHRASEME_EMBED

namespace assignment {
class Player {
    playphraseme::Sheet frame;
    procession::Stage stage;
    quartet::Book book;
public:
    explicit Player(int height):frame(height*61/45,height) {
        cairo_scale(frame.ctx,height/360.,height/360.);
    }
    playphraseme::Sheet& draw(const playphraseme::Cue& cue) {
        auto ctx=frame.ctx;
        {kvakva::Layer keep(ctx);stage.paint(ctx,cue);}
        quartet::paint(ctx,book,cue);
        return frame;
    }
};
} // namespace assignment
