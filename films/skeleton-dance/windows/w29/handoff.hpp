#pragma once
#include "book.hpp"

namespace runhome {
using namespace playphraseme;

// One drawing continues into the next window. Use its two pen widths,
// lit exit profile and split far foot for the entire shared hold. This
// is the stationary construction of that joint, without a second player.
struct Handoff : Brush {
    bool flat;
    Handoff(cairo_t* context,bool unlit):Brush(context),flat(unlit) {}
    Color outline()const{return flat?0x161616:0x0a0820;}

    static Point handle(Point a,Point m,Point z) {
        Point u=m-a,v=z-m;
        double l=std::hypot(u.x,u.y),r=std::hypot(v.x,v.y);
        double factor=unit((u.x*v.x+u.y*v.y)/(l*r+1e-6)+.19);
        return (z-a)*(.46*factor*std::min(l,r)/(l+r+.00001));
    }
    void trace(const Lines& lines) {
        for(auto& curve:lines) {
            auto& p=curve.knots;
            auto count=p.size();
            m(p.front());
            Point left=handle(p.back(),p.front(),p[1]);
            for(size_t i=0;i<count;i++) {
                Point end=p[(i+1)%count];
                Point right=handle(p[i],end,p[(i+2)%count]);
                b(p[i]+left,end-right,end);
                left=right;
            }
            close();
        }
    }
    void bone(const Gradient& field,double width,double rim=0) {
        color(outline()); cairo_set_line_width(c,2*width); cairo_stroke_preserve(c);
        if(flat)color(0xe4e4e4);else cairo_set_source(c,field.p);
        if(rim>0) {
            cairo_set_line_width(c,2*rim); cairo_stroke_preserve(c);
        }
        cairo_fill(c);
    }
    void heads(const Lines& profiles) {
        Gradient ivory(90,235,90,335);
        ivory.at(0,0xfff7da); ivory.at(.48,0xffeecc); ivory.at(1,0xead5ae);
        poly({{74,211},{82,214},{82,235},{75,233},{73,228}});
        bone(ivory,1.15);
        auto opening=[&](double x,double y,double w,double h) {
            oval(x,y,w,h,9);fill(outline());
        };
        opening(92,247.7,6.5,5.6);
        opening(93.1,285.1,6.98,7.07);
        opening(91.8,326.3,4.6,3.1);
        opening(89.9,272.4,5.1,6.1);
        opening(87,311,4.2,6.1);
        trace(profiles);
        bone(ivory,1.34,.20);
        for(double x:{89.8,93.1,96.8})lineTo({x,266.3},{x-.2,268.7},.87,outline());
        lineTo({94,303.5},{94,306.1},.84,outline());
    }
    void stack(const Lines& body) {
        Gradient ivory(92,215,147,338);
        ivory.at(0,0xfff3ce); ivory.at(.59,0xffedc6); ivory.at(1,0xdfc9a5);
        auto tip=[&](Point root,Point h,Point k,Point end,double width) {
            m(root); b(h,k,end);
            color(outline()); cairo_set_line_width(c,width+2*1.18); cairo_stroke_preserve(c);
            if(flat)stroke(width,0xe4e4e4);else lineWash(ivory,width);
        };
        tip({118,222},{127,207},{134,202},{137,190},1.97);
        tip({115,219},{121,207},{129,201},{134,189},1.69);
        tip({112,215},{117,204},{124,197},{130,189},1.57);
        trace(body); bone(ivory,1.43,.12);
    }
};
} // namespace runhome
