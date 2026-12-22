#pragma once
#include "curves.hpp"

namespace answer {
// In front of the trunk the tips cross three different densities of
// wood, the left cap and the lawn. Continue across those boundaries
// with a tapered stroke from the narrow back end to the rounded front.
struct Trails: Brush {
    explicit Trails(cairo_t* ctx):Brush(ctx){}
    void drop(Point a,Point p,Point tip,double width,double base=.14) {
        band(a,mix(a,p,.75),mix(p,tip,.36),tip,base,width*.55,width*1.36,width);
        fill(0x100d29);
        round(tip,width,0x100d29);
    }
    void run(double t) {
        if(t<2106. || t>=2110.)return;
        // The broad lower stroke is the last to clear the cap.
        if(t>2109.){
            double u=t-2109.;
            t=2109.+u*(.34+.66*u*u);
        }
        Point end=motion(t,{{2106,98,241},{2107,69,278},{2108,43,304},
                            {2109,19,327},{2110,-17,351}});
        Point start=motion(t,{{2106,154,189},{2107,131,207},{2108,110,231},
                              {2109,83,265},{2110,51,302}});
        drop(start,mix(start,end,.51)+Point{-6,-1},end,4.3);
        Point a=motion(t,{{2106,193,205},{2107,157,212},{2108,135,213},
                          {2109,109,231},{2110,80,281}});
        Point b=motion(t,{{2106,112,280},{2107,96,253},{2108,76,278},
                          {2109,64,302},{2110,39,324}});
        drop(a,mix(a,b,.48)+Point{-3,-5},b,4.25);
        if(t>=2107.) {
            Point high=motion(t,{{2107,105,209},{2108,89,212},{2109,89,210},{2110,54,262}});
            Point low=motion(t,{{2107,83,240},{2108,59,249},{2109,58,251},{2110,36,290}});
            drop(high,mix(high,low,.5)+Point{1,1},low,3.95);
            Point h=motion(t,{{2107,111,230},{2108,78,245},{2109,54,254},{2110,28,264}});
            Point l=motion(t,{{2107,100,251},{2108,68,258},{2109,40,278},{2110,16,282}});
            drop(h,mix(h,l,.5),l,2.71);
        }
        // Short broken strokes against the fork and through the light
        // just above the carved knot. The upper strand leaves first.
        if(t>=2107.){
            Point q=motion(t,{{2107,56,164},{2108,38,199},{2109,29,228},{2110,14,255}});
            Point p=motion(t,{{2107,87,127},{2108,63,165},{2109,45,188},{2110,28,230}});
            drop(p,mix(p,q,.65)+Point{-1,-4},q,4.5);
        }
        if(t>=2108.){
            Point high=motion(t,{{2108,63,110},{2109,51,132},{2110,17,115}});
            Point low=motion(t,{{2108,19,158},{2109,13,167},{2110,-6,132}});
            drop(high,mix(high,low,.51)+Point{-7,-1},low,3.8);
            Point entry=motion(t,{{2108,65,139},{2109,57,158},{2110,21,183}});
            Point exit=motion(t,{{2108,45,159},{2109,29,181},{2110,5,212}});
            drop(entry,mix(entry,exit,.4)+Point{-2,-1},exit,3.25);
        }
        if(t>=2109.){
            Point source=motion(t,{{2109,67,172},{2110,36,220}});
            Point tip=motion(t,{{2109,44,201},{2110,17,249}});
            drop(source,mix(source,tip,.46)+Point{-1,-3},tip,4.48);
        }
    }
};
} // namespace answer
