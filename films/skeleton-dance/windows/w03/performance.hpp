#pragma once
#include "../../../../engine/scene.hpp"

namespace playphraseme::gust {

// These are local acting poses, not uniformly timed samples. The two
// exposed wind drawings alternate *after* the three drawings of onset.
enum Pose {
    Release, Quarter, Nearly, Rest, Stir, Catch, Blow, Sweep, Spread,
    Flinch, Wide, Taller, Pivot, Raised, Back, Next
};

inline Pose poseAt(int n) {
    if (n < 642) return Release;
    if (n < 644) return Quarter;
    if (n < 646) return Nearly;
    if (n >= 865) return Next;  // tangent target outside the projection
    if (n >= 856) return n%2 ? Back : Raised;
    if (n == 855) return Pivot;
    if (n >= 848) return n%2 ? Taller : Wide;
    if (n == 847) return Flinch;
    for (auto span : {Interval{678,709}, {742,775}, {798,827}, {838,861}}) {
        if (n < span.begin || n >= span.end) continue;
        int age=std::min(n-span.begin,span.end-1-n);
        if (age < 3) return Pose(int(Stir)+age);
        return n%2 ? Sweep : Spread;
    }
    return Rest;
}

struct Performance {
    Cue cue;
    Pose a,b;
    double u;
    explicit Performance(Cue t): cue(t),a(poseAt(t.drawing)),b(poseAt(t.drawing+1)),
        u(a==b ? 0. : ease(t.phase())) {}
    double at(double x,double y) const {return lerp(x,y,u);}
    Point at(Point p,Point q) const {return mix(p,q,u);}
    template<class T,std::size_t N>
    T pick(const T (&keys)[N]) const {
        static_assert(N == Next+1);
        return at(keys[a],keys[b]);
    }
};

} // namespace playphraseme::gust
