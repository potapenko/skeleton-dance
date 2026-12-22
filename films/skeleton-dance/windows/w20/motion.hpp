#pragma once
#include "score.hpp"

namespace balance {
using namespace playphraseme;

inline double dot(Point u, Point v) { return u.x*v.x+u.y*v.y; }
inline Point perpendicular(Point p) { return {-p.y, p.x}; }

// Each actual drawing stays fixed at its own time. The feet and hands
// have separate paths with tangents measured in output slots, even on
// the alternating three and two slot intervals.
template<class Times>
Pins between(const Score& score, const Times& offsets, int d, unsigned actor, double t) {
    auto prev = score.pins(d-1, actor);
    auto from = score.pins(d, actor);
    auto to = score.pins(d+1, actor);
    auto after = score.pins(d+2, actor);
    int i = d-first;
    double span = offsets[i+1]-offsets[i];
    double left = i ? offsets[i]-offsets[i-1] : span;
    double right = d+1 < stop ? offsets[i+2]-offsets[i+1] : span;
    Pins result{};
    for (size_t j=0; j<result.size(); ++j) {
        auto channel = [&](double Point::*value) {
            double a = prev[j].*value, b = from[j].*value;
            double c = to[j].*value, e = after[j].*value;
            double l = i ? tangent({-left,a}, {0.,b}, {span,c}) : (c-b)/span;
            double r = d+1 < stop ? tangent({0.,b}, {span,c}, {span+right,e}) : (c-b)/span;
            return lerp(b, c, ease(t)) + span*t*(1.-t)*((1.-t)*l-t*r);
        };
        result[j] = {channel(&Point::x), channel(&Point::y)};
    }
    return result;
}


// Local rigid fit about the moving joint chain. Distances set influence
// on the drawing plane. The visible stroke widths survive foreshortening.
// Never cross-fade two sets of teeth or create a second outline.
class Articulation {
    std::array<Point, 32> source, target;
    size_t count;
public:
    Articulation(const Score& score, int key, unsigned actor,
                 const std::array<Pins, 2>& now, bool joined)
        : count(joined ? 32 : 16) {
        // Around a loaded grip the two hands and supporting ankle have
        // one displacement field. A crossing finger must never drag a
        // shin after release. Use independent fits on the free jumps.
        for (unsigned side=0; side<count/16; ++side) {
            auto i = actor ^ side;
            auto pins = score.pins(key, i);
            std::copy(pins.begin(), pins.end(), source.begin()+16*side);
            std::copy(now[i].begin(), now[i].end(), target.begin()+16*side);
        }
    }

    Point carry(Point p) const {
        Point a{}, b{};
        double weights[32], sum = 0;
        for (size_t i=0; i<count; ++i) {
            Point v = p-source[i];
            double radius = dot(v,v)+144.;
            double w = 1./(radius*radius);
            weights[i] = w;
            sum += w;
            a = a + source[i]*w;
            b = b + target[i]*w;
        }
        a = a*(1./sum);
        b = b*(1./sum);
        double c=0, s=0;
        for (size_t i=0; i<count; ++i) {
            Point x = source[i]-a, y = target[i]-b;
            c += weights[i]*dot(x, y);
            s += weights[i]*dot(perpendicular(x), y);
        }
        double length = std::hypot(c, s);
        Point r = p-a;
        if (length < 1e-12) return b+r;
        return b + (r*c+perpendicular(r)*s)*(1./length);
    }
};
} // namespace balance
