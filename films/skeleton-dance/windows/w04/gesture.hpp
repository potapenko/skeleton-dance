#pragma once
#include "../../../../engine/clock.hpp"
#include "../../../../engine/scene.hpp"

namespace wood {
using namespace playphraseme;

// The second performance is cut two drawings before the return to front.
// The head makes four revolutions on ones. The call is on twos, with
// single exposures on the pickup. The body holds while the head turns.
inline int posture(int i) {
    if (i>=1057) i-=192;
    if (i<868) return i;
    if (i<894) return i==893?868:868+(i-868)%6;
    if (i<900) return i-i%2;
    if (i<960) {
        if (i<=906 || (i>=934 && i<=938)) return 900;
        if (i<=909 || (i>=939 && i<=941)) return i>930?i-32:i;
        if (i>=928 && i<934) return 909-(i-928)/2;
        return 910+2*((i-910)%4/2);
    }
    if (i<966) return i-i%2;
    if (i<990 || (i>=1019 && i<1030)) return 966;
    if (i>=1016 && i<1019) return 2008-i;
    if (i>=1030 && i<=1032) return i-40;
    if (i<993) return i;
    if (i<1039) return 994-i%2;
    if (i<1048) return i>=1042 && i<1047?1040+i%2:i;
    return 1048+i%2;
}

struct Beat {
    int a,b;
    double t;
    bool dynamics;
    explicit Beat(const Cue& cue,bool inertia):
        a(posture(cue.drawing)),b(posture(cue.drawing+!cue.held)),
        t(a==b?0.:cue.phase()),dynamics(inertia){
        // The eyes lock forward through the lift before the sudden pivot.
        // On the release of the call the bill starts the return and the
        // compressed shoulder follows. Both land on the original drawing.
        if(a==1040 && b==1047)t*=t;
        if(a==910 && b==909)t=lerp(t,t*t,.45);
    }
    // A light free end trails its socket then catches it. The excursion
    // vanishes on both anchors, including reversals and pairs.
    double follow(double drag=0.) const {
        return lerp(t,ease(t),.6)-(dynamics?drag*t*(1.-t):0.);
    }
};

struct Cubic {
    Point p,h,k,q;
    double flex;
    Point at(double t) const {
        double u=1.-t;
        return p*(u*u*u)+h*(3*u*u*t)+k*(3*u*t*t)+q*(t*t*t);
    }
    Point derivative(double t) const {
        double u=1.-t;
        return (h-p)*(3*u*u)+(k-h)*(6*t*u)+(q-k)*(3*t*t);
    }
    Cubic slice(double a,double b) const {
        Point x=at(a),y=at(b);
        return {x,x+derivative(a)*((b-a)/3.),y-derivative(b)*((b-a)/3.),y,flex};
    }
};

// Direct the silhouette with arcs and pairs of tip / return marks.
// A short curved cap preserves the rounding at a narrow tip. A return
// can be higher than its tip on a hanging feather.
struct Edge {
    Point start,end;
    std::vector<Cubic> arcs;
    Edge(double x,double y):start{x,y},end(start){}
    Edge& add(Point a,Point b,Point z,double flex=0.) {
        arcs.push_back({end,a,b,z,flex});
        end=z;
        return *this;
    }
    Edge& c(double x1,double y1,double x2,double y2,double x,double y) {
        return add({x1,y1},{x2,y2},{x,y});
    }
    Edge& to(double x,double y,double bow=0.,double flex=0.) {
        Point z{x,y},bend=normal(z-end)*(bow*1.33333);
        return add(mix(end,z,.33)+bend,mix(end,z,.67)+bend,z,flex);
    }
    Edge& plume(double x,double y,double u,double v,double bow=0.,double curl=0.,double radius=.9) {
        Point tip{x,y},root{u,v};
        double reach=std::hypot(x-end.x,y-end.y),back=std::hypot(x-u,y-v);
        Point first=mix(tip,end,std::min(.48,radius/std::max(.01,reach)));
        Point last=mix(tip,root,std::min(.48,radius/std::max(.01,back)));
        // Open the shaft on either side of its axis. Do not let a long
        // feather end as a mathematical spike or bridge its next valley.
        Point side=normal(tip-mix(end,root,.5));
        double gap=(root.x-end.x)*side.x+(root.y-end.y)*side.y;
        double breadth=std::min({.94,.19*std::abs(gap),.2*reach,.25*back});
        side=side*(gap<0?-breadth:breadth);
        first=first-side*.73;
        last=last+side*.73;
        Point forward=normal(side)*(gap<0?-.21:.21);
        add(mix(end,first,.4)+normal(first-end)*bow,
            mix(first,end,.28)+normal(first-end)*(bow*1.37)-side*.42,first,.38);
        add(tip-side*.59-forward,tip+side*.59-forward,last,.48);
        return add(mix(last,root,.29)+normal(root-last)*(curl*1.56)+side*.47,
                   mix(root,last,.14)+normal(root-last)*curl,root,.05);
    }
};

// Match the authored joints where topology agrees. When points emerge
// or fold back, subdivide the two curves at common arc fractions. This
// keeps corners on both keys and avoids snapping from one count to another.
inline void trace(Brush& pen,const Edge& a,const Edge& b,const Beat& time,bool begin=true) {
    double t=time.follow();
    Point p=mix(a.start,b.start,t);
    if(begin) pen.m(p); else pen.l(p);
    if(!t) {
        for(auto& v:a.arcs) pen.b(v.h,v.k,v.q);
        return;
    }
    auto curve=[&](Cubic l,Cubic r) {
        double u=time.follow((l.flex+r.flex)*.5);
        pen.b(mix(l.h,r.h,lerp(t,u,.45)),mix(l.k,r.k,u),mix(l.q,r.q,u));
    };
    if(a.arcs.size()==b.arcs.size()){
        for(size_t i=0;i<a.arcs.size();++i)curve(a.arcs[i],b.arcs[i]);
        return;
    }
    auto measure=[](const Edge& e){
        std::vector<double> d{0.};
        for(auto& v:e.arcs){
            double s=.01;
            for(int i=0;i<5;++i){
                auto delta=v.at((i+1)*.2)-v.at(i*.2);
                s+=std::hypot(delta.x,delta.y);
            }
            d.push_back(d.back()+s);
        }
        for(double& x:d)x/=d.back();
        return d;
    };
    auto x=measure(a),y=measure(b);
    double pos=0.;
    size_t i=0,j=0;
    while(i<a.arcs.size() && j<b.arcs.size()){
        double next=std::min(x[i+1],y[j+1]);
        auto part=[&](const Edge& e,const std::vector<double>& d,size_t n){
            double w=d[n+1]-d[n];
            return e.arcs[n].slice((pos-d[n])/w,(next-d[n])/w);
        };
        curve(part(a,x,i),part(b,y,j));
        pos=next;
        if(x[i+1]<=next)++i;
        if(y[j+1]<=next)++j;
    }
}
} // namespace wood
