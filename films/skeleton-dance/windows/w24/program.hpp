#pragma once
#define PLAYPHRASEME_EMBED
#include "../../units/procession/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "paint.hpp"
#include "seal.hpp"

namespace assignment {
class Player {
    procession::Stage stage;
    laugh::Book book{laugh::seal};
    playphraseme::Sheet frame;
public:
    explicit Player(int height):frame(height*61/45,height) {
        cairo_scale(frame.ctx,height/360.,height/360.);
    }
    playphraseme::Cue cue(int drawing,int step)const{
        const auto& row=book.sample(drawing);
        return {row.first+step,drawing,step,row.end-row.first,drawing==6276};
    }
    playphraseme::Sheet& project(const playphraseme::Cue& cue,laugh::Pass pass){
        cairo_t* ctx=frame.ctx;
        playphraseme::Layer state(ctx);
        if(pass==laugh::Pass::Print||pass==laugh::Pass::Scenery)
            stage.paint(ctx,cue);
        else playphraseme::Brush(ctx).paint(0x717171);
        if(pass!=laugh::Pass::Scenery){
            const laugh::ExposureDrawing sample(book,cue);
            laugh::BoneLight character(ctx,sample,pass==laugh::Pass::Unlit);
            character.body();
            character.skull();
        }
        frame.check();
        return frame;
    }
    playphraseme::Sheet& draw(const playphraseme::Cue& cue){
        return project(cue,laugh::Pass::Print);
    }
};
} // namespace assignment
