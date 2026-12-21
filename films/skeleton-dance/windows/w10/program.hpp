#pragma once
#include <optional>
#include "flight.hpp"
#include "visitor.hpp"
#include "rush.hpp"
#include "passage.hpp"

namespace assignment {
class Player {
    const cats::Style style;
    const int size;
    static cats::Style setOnly(cats::Style s){
        s.left=false;s.right=false;s.visitor=false;return s;
    }
    std::optional<cats::Scene> stage;
    bool entry=false;
public:
    explicit Player(int height,cats::Style s={}):style(s),size(height){}
    playphraseme::Sheet& draw(const playphraseme::Cue& cue) {
        const double f=cue.pose();
        if(!stage||entry!=(f<=2302.)){
            entry=f<=2302.;
            stage.emplace(size,entry?style:setOnly(style));
        }
        if(entry)return stage->draw(cue);
        auto background=cue;
        if(f>=2530.)background={cue.globalFrame,2303,0,1,true};
        auto& frame=stage->draw(background);
        if(style.visitor&&f<2530)flight::Performance(frame.ctx,style,f).play();
        if(style.visitor&&f>2509.&&f<2530.)
            flight::Rush(frame.ctx,style,f,flight::RushPose::sample(f)).play();
        if(style.visitor&&f>=2530.)flight::Passage(frame.ctx,style,f).through();
        if(f<2332) {
            if(style.left)flight::Escape(frame.ctx,style,f,false).run();
            if(style.right)flight::Escape(frame.ctx,style,f,true).run();
        }
        frame.check();
        return frame;
    }
};
} // namespace assignment
