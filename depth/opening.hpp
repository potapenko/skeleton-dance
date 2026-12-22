#pragma once
#include "camera.hpp"

namespace playphraseme::relief {
#if PLAYPHRASEME_WINDOW >= 2 && PLAYPHRASEME_WINDOW <= 4
class Opening {
    photographed::Player actor;
    Sheet sky,landscape;
    bool cached=false;
public:
    explicit Opening(int h):actor(h),sky(h*61/45,h),landscape(h*61/45,h){
        for(auto c:{sky.ctx,landscape.ctx})cairo_scale(c,h/360.,h/360.);
    }
    Sheet& draw(const Cue& cue,colour::Grade& grade){
#if PLAYPHRASEME_WINDOW == 2
        double t=cue.drawing>=480&&cue.drawing<=483?cue.drawing:owl::pullTime(cue.pose());
#elif PLAYPHRASEME_WINDOW == 3
        double t=cue.pose();
#else
        double t=865.;
#endif
        owl::Camera view(t);
        owl::Direction art;
        Camera lens=parallax(cue);
        double delta=lens.offset(1.);
        // Hold both brief exposures and the photographed zoom. Only the
        // distant disc can slip behind the locked toes once the zoom ends.
        if(t<558.){
            owl::Perch(landscape.ctx,view,art).sky();
            // Reach the long-shot softness on the last visible steps
            // of the retreat. Paired holds share pullTime and its radius.
            double spread=.31*range(t,539.,558.);
            if(spread>0.)scatter(landscape,spread*landscape.height/360.,.16);
        }else{
            if(!cached){
                owl::Perch(sky.ctx,view,art).sky();
                scatter(sky,.31*sky.height/360.,.16);
                cached=true;
            }
            place(landscape.ctx,sky,delta);
        }
        owl::Perch(landscape.ctx,view,art).bough();
        if constexpr(emptySet){
            Sheet clearFront(landscape.width,landscape.height);
            return grade.layers(landscape,clearFront,cue,nullptr,{view.x+delta,view.y,view.r,t});
        }
        return grade.layers(landscape,actor.draw(cue),cue,nullptr,{view.x+delta,view.y,view.r,t});
    }
};
#elif PLAYPHRASEME_WINDOW == 5
class Midnight {
    photographed::Player stage;
    Sheet moving;
    colour::Coverage stillWall;
public:
    explicit Midnight(int h):stage(h),moving(h*61/45,h),stillWall(stage.still){
        cairo_scale(moving.ctx,h/360.,h/360.);
        midnight::Stage(stillWall.context(),true,{}).paint(true,"church");
    }
    Sheet& draw(const Cue& cue,colour::Grade& grade){
        Camera lens=parallax(cue);
        auto& front=stage.frame;
        clear(front);
        if(!emptySet)stage.live(front.ctx,cue.drawing==1437?279.:cue.pose()-1158.,lens);
        if(lens.travel==0.)return grade.layers(stage.still,front,cue,&stillWall);
        midnight::Stage(moving.ctx,false,lens).paint(false);
        colour::Coverage shiftedWall(moving);
        midnight::Stage(shiftedWall.context(),true,lens).paint(true,"church");
        return grade.layers(moving,front,cue,&shiftedWall);
    }
};
#elif PLAYPHRASEME_WINDOW == 6
class Howl {
    howl::Score score;
    Sheet sky,frame;
    Stack edge;
public:
    explicit Howl(int h):sky(h*61/45,h),frame(h*61/45,h),edge(h/360,{0x70768d,.13,.86,.14}){
        for(auto c:{sky.ctx,frame.ctx})cairo_scale(c,h/360.,h/360.);
        howl::Bank(sky.ctx,false).sky();
        scatter(sky,.38*h/360.,.16);
        edge.support("rear-rise",.49);
        edge.add({"crossed-pales",Material::timber,0,Relation::planted,"rear-rise",1.15},
                 {302,204,498,360},.73,[](Sheet& page){howl::Bank(page.ctx,false).fence();});
    }
    Sheet& draw(const Cue& cue){
        auto c=frame.ctx;
        Camera lens=parallax(cue);
        place(c,sky,lens.offset(1.));
        howl::Bank bank(c,false);
        bank.tree();
        howl::Shoots wind(c,cue,false);
        wind.upper();
        wind.rush();
        edge.expose(c,lens);
        howl::Step step(score,cue);
        if(!emptySet)howl::Hound(c,step,false).draw(cue);
        bank.earth();
        frame.check();
        return frame;
    }
};
#elif PLAYPHRASEME_WINDOW == 7
class Challenge {
    const cats::Style look{};
    const dare::Score score;
    const dare::Ink ink;
    CatsSet yard;
    Sheet frame;
public:
    explicit Challenge(int h):ink(h,look),yard(h,look),frame(h*61/45,h){
        cairo_scale(frame.ctx,h/360.,h/360.);
    }
    Sheet& draw(const Cue& cue){
        yard.paint(frame,cue);
        if(emptySet)return frame;
        dare::Performance actors(frame.ctx,look,score,cue,ink);
        dare::Secondary effects(frame.ctx,score,cue,look);
        effects.branch();
        actors.halo({118,205},40,4.5,0x221632,.67);
        actors.halo({354,205},40,4.5,0x221632,.67);
        actors.feline(false);actors.feline(true);
        effects.hiss();effects.impact();
        frame.check();return frame;
    }
};
#elif PLAYPHRASEME_WINDOW == 8
class Answer {
    const cats::Style look{};
    answer::Drawings drawings;
    CatsSet yard;
    Sheet frame;
public:
    explicit Answer(int h):yard(h,look),frame(h*61/45,h){
        cairo_scale(frame.ctx,h/360.,h/360.);
    }
    Sheet& draw(const Cue& cue){
        yard.paint(frame,cue);
        if(emptySet)return frame;
        answer::Action action{drawings,cue.drawing,cue.phase()};
        answer::Performance(frame.ctx,look,action).play();
        frame.check();return frame;
    }
};
#endif
} // namespace playphraseme::relief
