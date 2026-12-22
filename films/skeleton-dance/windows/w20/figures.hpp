#pragma once
#include "light.hpp"

namespace balance {

inline void trace(cairo_t* c, const Loop& p) {
    // Cardinal tangents along a flank, shortened at a cusp so that a
    // tooth or a finger web cannot grow past the observed point.
    auto tangent = [](Point a, Point b, Point z) {
        Point x = b-a, y = z-b;
        double h = std::hypot(x.x, x.y), k = std::hypot(y.x, y.y);
        if (h*k < 1.e-7 || dot(x,y) < .12*h*k) return Point{0,0};
        return (x*(1./h)+y*(1./k))*(std::min(h,k)/6.);
    };
    size_t n = p.size();
    cairo_move_to(c, p[0].x, p[0].y);
    for (size_t i=0; i<n; ++i) {
        Point a = p[(i+n-1)%n], b = p[i], z = p[(i+1)%n], w = p[(i+2)%n];
        Point left = b+tangent(a,b,z), right = z-tangent(b,z,w);
        cairo_curve_to(c, left.x,left.y, right.x,right.y, z.x,z.y);
    }
    cairo_close_path(c);
}

struct Pair {
    Score score;
    Enamel ivory;

    template<class Times>
    void paint(cairo_t* c, const Cue& cue, const Times& times, unsigned visible=3,
               bool unlit=false) {
        Layer layer(c);
        const int d = cue.drawing;
        const double t = cue.phase();
        const int key = t > .5 ? d+1 : d;
        auto& pose = score.pose(key);
        auto& entry = score.at(key);
        std::array<Pins, 2> now;
        for (unsigned i=0; i<2; ++i)
            now[i] = between(score, times, d, i, t);
        bool joined = d < 5100 || d >= 5130;
        std::array<Articulation, 2> bend{{
            {score, key, 0, now, joined}, {score, key, 1, now, joined}
        }};

        cairo_set_fill_rule(c, CAIRO_FILL_RULE_WINDING);
        cairo_set_line_join(c, CAIRO_LINE_JOIN_ROUND);
        cairo_set_line_cap(c, CAIRO_LINE_CAP_ROUND);
        cairo_new_path(c);
        cairo_set_source_rgb(c, .039, .031, .125);
        bool dark = true;
        for (const auto& island : pose.islands) {
            if (island.actor < 2 && dark) {
                cairo_fill(c);
                dark = false;
            }
            unsigned i = (island.actor & 1) ^ entry.exchange;
            if (!(visible & (1u<<i))) continue;
            for (auto path : island.paths) {
                for (Point& p : path) {
                    p = p + entry.offset;
                    if (t != 0.) p = bend[i].carry(p);
                }
                trace(c, path);
            }
        }
        cairo_set_source_rgb(c, .039, .031, .125);
        cairo_set_line_width(c, 2.35);
        cairo_stroke_preserve(c);
        if (unlit) {
            cairo_set_source_rgb(c, .83, .83, .83);
            cairo_fill(c);
        } else {
            ivory.light(c, now);
        }
    }
};
} // namespace balance
