#pragma once
#include "curves.hpp"

namespace answer {
struct Impacts:Brush {
    static constexpr Color dark=0x130f2c;
    double now;
    Impacts(cairo_t* ctx,double f):Brush(ctx),now(f){}

    void star(Point place,double w,double h,double turn,bool reflection=false){
        Layer layer(c);shift(place.x,place.y);rotate(turn);scale((reflection?-w:w)/36.,h/34.);
        // Long lower tip, cropped left shoulder and a deeper right cleft.
        move(-11,-14);curve(-12,-18,-9,-16,-6,-15);
        line(2,-10);curve(8,-11,17,-18,19,-14);
        curve(20,-12,12,-5,10,-2);line(11,11);
        curve(10,14,5,9,1,9);line(-4,17);line(-7,17);line(-7,5);
        line(-17,6);line(-18,4);line(-9,-5);close();fill(dark);
    }
    void broken(Point a, Point b, double width=1.05){
        lineTo(a,mix(a,b,.26),width,dark,.85);
        lineTo(mix(a,b,.56),b,width,dark,.78);
    }
    void fleck(Point at,double len,double turn,double r=1.7){
        Layer layer(c);shift(at.x,at.y);rotate(turn);
        move(-len*.55,0);curve(-len*.06,-r,len*.49,-r*1.6,len*.49,0);
        curve(len*.49,r*1.6,-len*.2,r,-len*.55,0);fill(dark);
    }
    void dissipate(Point o,double t,bool reverse){
        Layer layer(c);
        shift(o.x,o.y);scale(reverse?-1:1,1);
        // Four flecks remain after the travelling point breaks up.
        double grow=1.-.63*t;
        fleck({-18+13*t,-3-3*t},9*grow,-138,2.35*grow);
        fleck({-24+14*t,5},8*grow,174,1.92*grow);
        fleck({-21+16*t,13-2*t},7*grow,138,1.74*grow);
        fleck({-9+7*t,6},4.4*grow,41,1.46*grow);
    }
    void entry(){
        if(now<1851.){
            // At drawing 1849 the centre was near (258,150). The tail
            // of the flash is still moving right on the first in-between.
            double u=now-1850.;
            Point p=motion(now,{{1848,229,154},{1849,258,150},{1850,296.5,143.3},
                                {1851,319,140},{1852,329,137}});
            star(p,36.7-12*u,33.-9*u,4.+9*u);
            broken(p+Point{-35,2},p+Point{-16,.5},1.2);
            broken({265+24*u,100-14*u},{288+24*u,90-14*u},.93);
            Point q{62.-16*u,36.-25*u};
            star(q,31.-12*u,32.-13*u,-5,true);
            broken(q+Point{8,10},q+Point{23,31});
            Point a{202+10*u,46-26*u};
            star(a,26.-13*u,23.-12*u,12.);
            broken(a+Point{-4,10},a+Point{-13,26});
            broken({114,4},{116,20});
            Point low{48.-17*u,272.+23*u};
            star(low,27.-10*u,37.-16*u,16.,true);
            broken(low+Point{8,-11},low+Point{26,-37});
        }else if(now<1853.)dissipate({336,133},(now-1851.)*.5,false);
    }
    void returnBlow(){
        if(now<1974 || now>=1981)return;
        if(now>=1979){
            double u=(now-1979)*.5;
            dissipate({131,134},u,true);
            if(now<1980){
                broken({169,80},{190,89});
                fleck({438,10},9,-44);fleck({431,16},6,121);fleck({445,17},7,32);
                fleck({438,285},8,144);fleck({448,288},6,-27);fleck({442,298},7,66);
            }
            return;
        }
        double a=now-1974;
        Point left=motion(a,{{0,296,159},{1,270,155},{2,244,153},{3,214,151},
                              {4,175,143},{5,149,137}});
        Point up=motion(a,{{0,312,134},{1,301,117},{2,295,97},{3,282,72},{4,270,45},{5,261,17}});
        Point moon=motion(a,{{0,356,124},{1,365,109},{2,377,89},{3,394,65},{4,412,37},{5,433,13}});
        Point lower=motion(a,{{0,308,203},{1,296,229},{2,286,264},{3,271,296},{4,255,325},{5,242,352}});
        Point far=motion(a,{{0,350,189},{1,363,207},{2,384,227},{3,401,253},{4,426,274},{5,444,292}});
        const double w=track(a,{{0,16},{1,28},{2,29},{3,34},{4,36},{5,17}});
        star(left,w,w*.99,-5,true);
        star(up,w*.91,w*1.1,-16,true);
        star(moon,w*1.04,w*1.06,12.,true);
        star(lower,w*.92,w*1.22,-9,true);
        if(a>=1.45)star(far,w*.95,w*1.19,-3,true);
        broken(left+Point{12,1},left+Point{32,2});
        broken(up+Point{7,9},up+Point{15,26});
        broken(moon+Point{-7,12},moon+Point{-18,29});
        if(a<4.1){
            broken({289-18*a,149-13*a},{304-18*a,156-13*a});
            broken({335+5*a,142-32*a},{332+5*a,160-32*a});
        }
        if(a<3)broken(lower+Point{9,-15},lower+Point{19,-35});
    }
    void paint(){if(now<1853)entry();else returnBlow();}
};
} // namespace answer
