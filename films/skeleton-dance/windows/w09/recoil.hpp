#pragma once
#include "../../coat.hpp"

namespace w09 {
// The lower lip stretches down before the pale feet are visible. The
// leading sleeve edge goes behind that lip and peels away towards the ear.
struct Recoil : cats::Brush {
    using Brush::Brush;

    void face(const cats::Style& style, double f, bool right) {
        using namespace cats;
        if (f>2273. && f<2274.) Spring(c,style,f,right).paint();
        Layer keep(c);
        if (right) {
            shift(471.+2.28*range(f,2272.,2274.),0);
            scale(-1,1);
        }
        if (f>2273. && f<2277.) {
            // Same layer order and lighting as Cat::perform. Constrain the
            // clearing edge of the foreleg rather than painting over a gap.
            if (f>=2274.) Cat(c,style,f,right).shadow();
            Fright peel(c,style,f,right);
            {
                Layer rising(c);
                double edge = lerp(216,59,range(f,2273.42,2274.));
                move(-22,260); line(-22,edge);
                for (int i=0; i<32; ++i) line(-14.+i*7.,edge+4.2*std::sin(4.5*i));
                line(204,260); close(); clip();
                peel.paleCat();
            }
            Layer sleeve(c);
            double retreat = track(f,{{2274,0},{2275,6},{2276,12},{2277,18}});
            move(-24,0); line(212,0); line(212,88);
            line(139,104); line(126-retreat,114);
            curve(122-retreat,118,118-retreat,127,123-retreat,135);
            curve(126-retreat,143,123-retreat,145,130-retreat,153);
            line(195,217); line(-24,217); close(); clip();
            if (f<2274.) {
                cairo_push_group(c);
                peel.flyaway();
                cairo_pop_group_to_source(c);
                cairo_paint_with_alpha(c,range(f,2273.,2274.));
            } else peel.flyaway();
        }
        const double stretch = range(f,2272.,2273.);
        const double pale = range(f,2273.,2274.);
        const double strength = stretch*(1.-range(f,2275.5,2277.));
        Layer lip(c);
        shift(0,3*(1.-stretch));
        // Inner shadow and reflected edge terminate together, just below
        // the fangs. Only the thin edge is lit during the dark stretch.
        move(134.3,117.5); curve(129,121,125,133,127,144.6);
        stroke(3.05,pen,strength);
        move(133.9,119.4); curve(129.6,124,126.7,135.1,127.4,143.8);
        stroke(.89,style.flat?0xbcbcbc:0xb1a39e,strength*.87);
        if (pale<1.) {
            move(132.5,116.5); curve(137,115.6,143,115.,145.5,115.);
            line(141.1,121.3); line(140.1,118.5); line(136.4,119.);
            line(134.6,122.); close();
            fill(pen,stretch*(1.-pale));
        }
    }
};
} // namespace w09
