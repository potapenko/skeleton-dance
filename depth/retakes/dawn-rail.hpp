#pragma once
#include "../../films/skeleton-dance/units/lawn/plate.hpp"

namespace panorama {
// These three catches travel on the final roll. The carpenter's
// joints show through the light. Keep the original glows, surveyed
// edges and shadows, changing only the small sharp centre of each.
struct MorningBrush : playphraseme::Brush {
    using Brush::Brush;
    void shine(double x,double y,double radius,Color pigment,double angle,double opacity){
        auto gleam=[&](Point centre,double rx,double ry,double tilt,double strength){
            Layer local(c);
            shift(centre.x,centre.y);rotate(tilt);
            halo({0,0},rx,ry,pigment,strength*opacity);
        };
        if(x==1254.){
            // The ascending rail turns almost horizontal at the post.
            gleam({x-.4,y+.6},8.2,3.5,-7.,.75);
            gleam({x+.1,y+2.7},3.4,6.8,-3.,.48);
        }else if(x==1418.){
            // The two rail ends meet the solid face of a short
            // crosspiece. At the old cut two dark grooves in its
            // reflection made the end look like an open ring.
            {
                Layer joint(c);
                shift(x,y);
                move(-8.45,.87);
                curve(-5.8,.91,.2,1.6,4.4,2.15);
                line(4.9,8.2);
                curve(.2,8.,-5.9,6.8,-8.3,5.25);
                curve(-8.55,4.4,-8.58,1.9,-8.45,.87);
                close();
                Gradient wood(-8.5,2.,4.6,5.);
                auto warm=blend(0xcda4af,pigment,.34);
                wood.at(0.,warm,.42);wood.at(.18,warm,.70);
                wood.at(.38,warm,.71);wood.at(.73,warm,.22);wood.at(1.,warm,0.);
                fill(wood);
            }
            gleam({x-.8,y+3.8},10.6,5.3,7.,.79);
            gleam({x+.2,y+2.1},4.8,9.6,-4.,.59);
        }else if(x==1582.){
            // The pale uneven ties cross two separate slats, with
            // the stronger edge on the upper slat.
            gleam({x+.8,y+.2},10.9,3.3,5.,.64);
            gleam({x-.6,y+6.8},8.4,3.3,7.,.48);
            gleam({x+.2,y+2.8},3.1,11.4,18.,.61);
            gleam({x-.6,y+3.2},2.9,9.5,-17.,.41);
        }else Brush::shine(x,y,radius,pigment,angle,opacity);
    }
};
} // namespace panorama

// The source plate keeps its own geometry. Scope the brush to the
// roll alone, before either the actors or the optical iris are drawn.
#define Brush MorningBrush
#include "../../films/skeleton-dance/units/lawn/paint.hpp"
#undef Brush
