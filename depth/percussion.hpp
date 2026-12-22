#pragma once
#include "camera.hpp"

namespace percussion {
// The second performance returns to exactly the same supports. Do not
// move this camera on a stroke, a rebound or the final silent pause.
class Stage {
    mutable std::unique_ptr<Sheet> still;
    static void build(Sheet& paper){
        auto c=paper.ctx;
        double d=paper.height/360.;
        cairo_scale(c,d,d);
        Yard pen(c);
        // The horizon is fully concealed by the ridge below y=150.
        // Diffuse behind the roots, not over their lit fissures.
        pen.distance();
        {
            Layer air(c);
            cairo_rectangle(c,0,0,488,150);cairo_clip(c);
            Brush(c).paint(0x9691a6,.079);
        }
        Sheet skyline(paper.width,int(166*d));
        cairo_set_source_surface(skyline.ctx,paper.surface,0,0);cairo_paint(skyline.ctx);
        playphraseme::relief::scatter(skyline,.72*d,.15);
        {
            Layer keep(c);cairo_identity_matrix(c);
            cairo_set_source_surface(c,skyline.surface,0,0);cairo_paint(c);
        }
        depth::Distance::layer(c,false,{0,0},{488,163},.235,.08,[&]{pen.roots();});
        pen.floor();
        depth::Distance::layer(c,false,{0,24},{488,214},.29,.11,[&]{pen.sides();});
        // The broken cap and the four near petals retain their ink.
        pen.standing();pen.left();pen.flowers();
        Paper::finish(paper);
    }
public:
    void paint(cairo_t* c,Cue cue)const{
        auto n=cue.drawing;
        if(!((n>=5389&&n<5893)||(n>=6697&&n<7117)))
            throw std::out_of_range("Outside the two percussion views");
        int d=playphraseme::relief::density(c);
        if(!still||still->height!=360*d){
            still=std::make_unique<Sheet>(488*d,360*d);
            build(*still);still->check();
        }
        playphraseme::relief::place(c,*still);
    }
};
} // namespace percussion
