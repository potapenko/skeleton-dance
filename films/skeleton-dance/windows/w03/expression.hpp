#pragma once
#include "performance.hpp"
#include "../../units/owl/face.hpp"

namespace playphraseme::gust {

// Coordinates are ordered by the screen. After the turn the narrow eye
// is on the left. Each aperture has its own brow, bridge, cheek and pupil.
struct Socket {
    Point high, inside, low, outside, pupil;
    double rx,ry,angle,roundness;
};
struct Pair {Socket left,right;};
inline constexpr Pair gaze[]={
    {{{247.5,164.2},{264.2,172.6},{254.5,191.4},{242.9,176.5},{256.4,178.05},4.36,8.24,-2,.17},
     {{270,166.6},{265,170.7},{271.5,187.6},{277.7,176.5},{270.9,176.9},3.18,6.8,1,.33}},
    {{{241.3,167.9},{258.2,175},{248.3,193.6},{238.8,180.4},{250,180.9},4,7.8,3,.09},
     {{269.2,167},{259.1,174.8},{267.1,190.6},{274.6,178.7},{266.9,179.1},3.9,7.6,0,.1}},
    {{{236,167.3},{251.9,174.8},{242.4,196},{231.1,183.4},{243.1,182.2},4.,7.6,5,.05},
     {{264.3,167.1},{253,175.8},{259,193.5},{269.8,180.5},{261.7,180.3},3.8,8,5,.16}},
    {{{232.3,166.7},{245.4,175.1},{235.6,195.9},{226.1,184.4},{237.25,181.6},4.09,8,3,.06},
     {{260.6,166.3},{247.1,175.05},{255.2,195.95},{266.7,182.3},{256.,181.55},4.,7.7,9,.11}},
    {{{232.2,167.3},{244.2,175.7},{235,196.2},{226.6,184.3},{235.8,182.1},4,8.1,3,.05},
     {{260.4,166.7},{245,175.5},{254.5,196},{264,180.7},{255.1,181.6},4.5,8.5,2,.09}},
    {{{232,167.1},{245,174.2},{234,195.3},{226.1,184.7},{236.2,180.9},4.4,7.8,6,.04},
     {{260.9,166.7},{246,174.5},{255.3,195.6},{265.1,182.7},{255.4,181.5},4.6,7.8,3,.1}},
    {{{232.1,167},{245.6,175},{234.6,196},{226.8,182.6},{235.9,180.4},4.6,7.5,12,.03},
     {{258.6,166.5},{246.4,175},{254.6,195.3},{265.2,181.3},{254.4,180.8},4.1,7.8,-2,.1}},
    {{{232.1,167.1},{246,175.8},{234.7,195.9},{225.7,184.5},{236.1,181.3},4.1,7.5,6,.08},
     {{259.8,167},{246.7,175.2},{255.8,195.9},{264.8,181.9},{254.8,181.5},4,7.4,6,.04}},
    {{{233.1,166.4},{245.85,175.2},{234.9,195.9},{225.7,184.7},{236.2,181.2},4.1,8,6,.09},
     {{259.1,166.3},{246.7,174.6},{255.4,195.5},{264.5,182.7},{254.6,180.4},4.5,8.7,5,.12}},
    {{{233.3,161.1},{244.9,177.8},{233.7,195.4},{225.2,181.2},{235,178.3},4.4,9.2,0,.95},
     {{255.1,161},{245.9,178.1},{254.4,195.5},{264,178.9},{253.6,178.7},4.7,9.5,-1,.97}},
    {{{237,158},{244.6,176.3},{235.1,197.2},{225.4,177.2},{235,177.2},4.4,11.6,3,1},
     {{255.4,159.4},{245.2,178.6},{254.2,197.2},{265,178.3},{253.9,177.4},4.6,11,-2,1}},
    {{{235,157.7},{244.7,177.4},{235.6,195.5},{225.6,177.5},{236,176.7},4.7,10.6,-2,1},
     {{253.7,157.6},{246,177.6},{255.1,196.7},{265.3,177.3},{254.2,175.2},4.3,9.9,0,1}},
    {{{237.7,152.1},{235.4,165.5},{221.8,177.9},{223.7,162.1},{229.6,164.3},3.1,9.1,34,1},
     {{256.5,154},{239.6,162.5},{238.8,183.7},{256.1,174.1},{242.4,168.6},4.7,10.3,31,1}},
    {{{243.2,146.3},{234.4,158.8},{220,165.8},{228.7,153.5},{229.8,155.2},3.04,14.7,44,1},
     {{252.2,147},{235,155.3},{230.4,172.1},{253.2,164.7},{236.2,156.35},4.85,14.1,45,1}},
    {{{243.1,145.8},{233.4,158.6},{220.3,166.3},{227.3,153.1},{229.1,154.8},3,12,46,1},
     {{252,146.7},{234.3,155.6},{230.7,173.1},{253.7,165.5},{235.9,155.8},4.7,13.9,46,1}},
    {{{254,140},{244,151},{232,158},{241,147.3},{241.2,147.4},2.4,13,47,1},
     {{263,138.7},{244.1,148.7},{242,166.7},{266.8,156},{247.3,148.3},4.8,14.2,50,1}}
};

struct Expression : Brush {
    const Performance& p;
    const owl::Direction& style;
    static constexpr Color ink=owl::Face::black;
    Expression(cairo_t* cr,const Performance& motion,const owl::Direction& d):
        Brush(cr),p(motion),style(d){}

    static Point handle(Point a,Point b) {return (a-b)*.276142;}
    // Four cubics make the aperture. A pointed lid crosses the pupil on
    // the inward slope. A round lid joins the arcs with a common tangent.
    using Aperture=std::array<Point,12>;
    static Aperture lid(Pose k,bool right) {
        Socket s=right?gaze[k].right:gaze[k].left;
        Point t=s.high,i=s.inside,b=s.low,o=s.outside;
        double sign=right?-1.:1.;
        Point h=handle(i,o),v=handle(b,t);
        double a=s.roundness;
        if(k>=Pivot) {
            if(!right) {
                if(k==Pivot)
                    return {t,{239,155.5},{237,162},i,{233,170},{224,175},b,
                              {220,175},{222.1,166},o,{226,157},{236,151}};
                return {t,t+Point{-1.2,3},i+Point{1.8,-1.5},i,
                          i+Point{-5.6,5},b+Point{3,-1.6},b,
                          b+Point{1.1,-3.6},o+Point{-1.6,2.3},o,
                          o+Point{3,-3.8},t+Point{-3.6,1}};
            }
            // The upper near edge lies under the narrow far lid. Its
            // lower arc grows toward the cheek on the backward glance.
            if(k==Pivot) return {t,{249,150},{243,156},i,{235,168},{231.8,179},b,
                                 {244.8,186.8},{252,180},o,{259,169},{262,157}};
            return {t,t+Point{-6.5,-.8},i+Point{3,-3.4},i,
                      i+Point{-5.5,4.3},b+Point{-5.7,-5.4},b,
                      b+Point{5.5,5.8},o+Point{-7.4,6},o,
                      o+Point{7,-6.8},t+Point{11,-.5}};
        }
        return {t,mix(t+Point{sign*2.1,2.4},t+h,a),mix(i-Point{sign*5,2.6},i-v,a),
                i,mix(i+Point{sign*1.75,10.6},i+v,a),b+h*1.28,b,b-h*1.19,o+v,
                o,o-v,mix(t-Point{sign*3.4,-2.9},t-h,a)};
    }
    void eye(bool right) {
        auto l=lid(p.a,right),r=lid(p.b,right);
        auto at=[&](int j){return p.at(l[j%12],r[j%12]);};
        auto path=[&]{
            m(at(0));for(int i=1;i<12;i+=3)b(at(i),at(i+1),at(i+2));close();
        };
        Layer guard(c);
        path();
        Gradient wash(at(0).x,at(0).y,at(6).x,at(6).y+1);
        wash.at(0,0xffefb4);wash.at(.62,0xffdf9b);wash.at(1,0xe3bd84);
        if(style.flat)fillEdge(0xe0e0e0,1.12,ink);else fillEdge(wash,1.12,ink);
        path();clip();
        auto a=right?gaze[p.a].right:gaze[p.a].left;
        auto z=right?gaze[p.b].right:gaze[p.b].left;
        Point q=p.at(a.pupil,z.pupil);
        oval(q.x,q.y,p.at(a.rx,z.rx),p.at(a.ry,z.ry),p.at(a.angle,z.angle));
        fill(ink);
    }

    void bill() {
        struct Beak {Point bridge,left,tip,right;};
        static constexpr Beak bills[]={
            {{265,181.5},{262,187},{268.6,196.9},{270.3,187.6}},
            {{259,183.3},{254.9,191.5},{259.3,199.1},{263.1,190.7}},
            {{252.7,186.8},{248,194.3},{251,202.1},{256.6,191.7}},
            {{246.3,183.7},{240.55,194.7},{245.9,203.2},{250.6,194.7}},
            {{244.3,188.6},{239.6,195.2},{244.1,202.5},{249.1,195.6}},
            {{245,186.8},{239.4,194.6},{245,201.9},{250.1,194.5}},
            {{244.9,187.7},{239.6,194.9},{244.6,201.8},{250,194.6}},
            {{245.7,186.6},{239.7,194.6},{245.1,201.9},{250.2,194.7}},
            {{245.8,187.3},{239.6,194.9},{245.4,202.6},{250.8,195.2}},
            {{245,183.9},{239.3,194.1},{245.2,203.4},{250.3,194.1}},
            {{245.4,189.6},{240.7,196.1},{245,202.3},{249.2,196.3}},
            {{245,186.7},{240.3,194.5},{245.3,202.2},{249.9,194.6}},
            {{232,172.6},{225.4,175.5},{223.6,185.7},{234.7,180.2}},
            {{227.1,165.9},{217.5,169.7},{216.5,179.6},{229,172.6}},
            {{227.1,166.6},{217.3,169.3},{216.1,178.7},{228.9,172.5}},
            {{239.5,156.7},{231.1,158.6},{229.2,166.4},{240.9,163.2}}
        };
        auto q=[&](Point Beak::*field){return p.at(bills[p.a].*field,bills[p.b].*field);};
        Point top=q(&Beak::bridge),left=q(&Beak::left),tip=q(&Beak::tip),right=q(&Beak::right);
        double turn=range(p.cue.pose(),854,855);
        double open=range(p.cue.pose(),855,856);
        double call=range(p.cue.pose(),864,865);
        if(open>0){
            // One hinge for the hook and the narrow crescent beneath it.
            Point front=mix(tip,right,.27+.23*call);
            Point base=front+Point{.1,-2.1*open};
            Point chin=mix(front,right,.49)+Point{.52+call,(5.3+10.5*call)*open};
            Point heel=right+Point{.86+call,.3};
            m(base);
            b(front-Point{.84,0},chin+Point{-3.9,-1.15},chin);
            b(chin+Point{4,-.22},heel+Point{1.45,5*open},heel);
            l(top);close();fillEdge(style.flat?0xbcbcbc:0xe6a363,.65,ink);
            Point corner=right-Point{.8,.07};
            Point deep=chin-Point{-.4,1.85};
            m(base+Point{1.1,.1});
            b(front+Point{.85,.48},deep-Point{2.6,1.6},deep);
            b(deep+Point{1.94,-.2},corner+Point{1.4,2.2},corner);
            l(top);close();fill(ink);
        }
        m(top);
        b(mix(top,left,.4)+Point{-2.05*turn,-2.15*turn},mix(top,left,.75)+Point{.87*turn,-.5-1.15*turn},left);
        b(mix(left,tip,.42)+Point{.4-2*turn,0},mix(left,tip,.86)+Point{.3-1.2*turn,0},tip);
        b(mix(tip,right,.32)+Point{.65-1.2*turn,-.55-2.5*turn},
          mix(tip,right,.65)+Point{.8,-3.1*turn},right);
        b(mix(right,top,.28)+Point{-.65*turn,0},mix(right,top,.64)+Point{.45-turn,0},top);
        close();
        Gradient shell(top.x,top.y,tip.x,tip.y);
        shell.at(0,0xffebaf);shell.at(.55,0xf7c77f);shell.at(1,0xde8e4d);
        if(style.flat)fillEdge(0xd8d8d8,1,ink);else fillEdge(shell,1,ink);
    }
    void draw(const owl::Glance& glance) {
        if(p.a==Release) {
            // Carry both shared sockets and the closed hook into the turn.
            // The far lid expands faster than the near lid translates.
            owl::Face release(c,glance,style);
            auto carry=[&](Point origin,Point next,double width,double height) {
                auto v=p.at(origin,next);
                shift(v.x,v.y);scale(p.at(1.,width),p.at(1.,height));
                shift(-origin.x,-origin.y);
            };
            {
                Layer keep(c);
                carry({271,177.1},{266.6,179},1.24,1.06);
                release.sockets(true);
            }
            {
                Layer keep(c);
                carry({265.9,181.9},{258.3,184.5},.94,.96);
                release.beak();
            }
            {
                Layer keep(c);
                carry({256.3,178.1},{250.6,180.65},.95,.98);
                release.sockets(false);
            }
            return;
        }
        eye(true);eye(false);bill();
    }
};

} // namespace playphraseme::gust
