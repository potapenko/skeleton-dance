#pragma once
#define PLAYPHRASEME_EMBED
#include "../../units/procession/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "figures.hpp"

namespace assignment {
class Player {
    procession::Stage stage;
    balance::Pair dancers;
    playphraseme::Sheet frame;
public:
    explicit Player(int height) : frame(height*61/45, height) {
        cairo_scale(frame.ctx, height/360., height/360.);
    }

    playphraseme::Sheet& draw(const playphraseme::Cue& cue) {
        auto ctx = frame.ctx;
        stage.paint(ctx, cue);
        dancers.paint(ctx, cue, sheet::times);
        frame.check();
        return frame;
    }
};
} // namespace assignment
