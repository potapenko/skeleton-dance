#pragma once

#include "scene.hpp"

namespace playphraseme {

// A lock stays attached to its moving root. Each strand keeps its identity
// when a pose is revisited or rendered out of order. Only the bend changes.
struct Fibre {
    Point a,b,c,d;
    Point at(double u) const {
        double v=1-u;
        return a*(v*v*v)+b*(3*u*v*v)+c*(3*u*u*v)+d*(u*u*u);
    }
    Point across(double u) const {
        double v=1-u;
        return normal((b-a)*(v*v)+(c-b)*(2*v*u)+(d-c)*(u*u));
    }
};

struct Tufts {
    Brush& brush;
    Random random;
    Color ink, reflected;
    bool flat;
    double breeze;
    void lock(Fibre v,double root,double end,double density,int strands) {
        auto p=v.across(.06), q=v.across(.88);
        if(density>0){
            brush.band(v.a,v.b,v.c,v.d,root*.78,root*.92,end*1.24,.06,17);
            brush.fill(ink,density);
        }
        for(int j=0;j<strands;++j) {
            double u=random.between(-1.,1.);
            double s=root*u, e=end*u;
            double drift=random.between(-2.5,2.5)+breeze*(.4+.55*std::abs(u));
            Point a=v.at(random.between(.0,.21))+p*(s*.9);
            const auto length=v.d-v.a;
            Point z=v.at(random.between(.61,1.04))+q*(e+drift)+length*random.between(-.11,.105);
            Point b=v.b+p*(s*1.3)+q*(drift*.33);
            Point c=v.c+q*(e*1.4+drift*.68)+p*random.between(-2,2);
            double w=random.between(.41,1.37);
            brush.band(a,b,c,z,w*.58,w,w*1.48,.04,12);
            bool lit=!flat && j%7==1;
            brush.fill(lit?reflected:ink,lit?.58:random.between(.73,1.));
        }
    }
    void fringe(Fibre v,double count,Point direction,double length) {
        for(int j=0;j<count;++j) {
            double u=(j+random.next())/count;
            auto a=v.at(u);
            auto n=v.across(u);
            double spread=random.between(-.8,.83);
            double h=length*random.between(.48,1.38);
            auto z=a+direction*h+n*(h*spread)+Point{breeze,0};
            auto m=mix(a,z,.54)+Point{.21*h,-.15*h};
            brush.band(a,m,m+(z-a)*.24,z,1.18,1.72,.68,0.,9);
            brush.fill(!flat&&j%11==4?reflected:ink,.87);
        }
    }
};
} // namespace playphraseme
