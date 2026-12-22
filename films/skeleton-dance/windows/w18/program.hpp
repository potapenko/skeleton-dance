#pragma once
#define PLAYPHRASEME_EMBED
#include "../../units/procession/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "actors.hpp"

namespace assignment {
struct Player {
    playphraseme::Sheet picture;
    procession::Stage stage;
    quartet::Dancers dancers;
    explicit Player(int height) : picture(height*61/45,height) {}
    playphraseme::Sheet& draw(const playphraseme::Cue& cue) {
        playphraseme::Layer save(picture.ctx);
        cairo_scale(picture.ctx,picture.width/488.,picture.height/360.);
        stage.paint(picture.ctx,cue);
        dancers.paint(picture.ctx,cue);
        return picture;
    }
};
} // namespace assignment
