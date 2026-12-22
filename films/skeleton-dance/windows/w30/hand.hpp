#pragma once
#include "curves.hpp"

namespace lastbone {
using namespace playphraseme;

struct Bone : Brush {
    bool flat;
    Bone(cairo_t* ctx,bool unlit):Brush(ctx),flat(unlit) {}
    Color inkColour() const {return flat?0x161616:0x0a0820;}
    void paintBone(const Gradient& ivory,double outline=1.55,double rim=0) {
        color(inkColour());
        cairo_set_line_width(c,2*outline);
        cairo_stroke_preserve(c);
        if(rim>0) {
            if(flat) color(0xe4e4e4); else cairo_set_source(c,ivory.p);
            cairo_set_line_width(c,rim*2);
            cairo_stroke_preserve(c);
        }
        if(flat) fill(0xe4e4e4); else fill(ivory);
    }
    void lit(const Gradient& ivory,double width, double outline) {
        color(inkColour());cairo_set_line_width(c,width+2*outline);
        cairo_stroke_preserve(c);
        if(flat) stroke(width,0xe4e4e4); else lineWash(ivory,width);
    }
    void exposed(const Drawings& shapes,int id,Point start,Point end,double border=1.55) {
        Gradient ivory(start.x,start.y,end.x,end.y);
        ivory.at(0,0xfff5d7);ivory.at(.66,0xffebc7);ivory.at(1,0xddc99f);
        shapes.trace(*this,id);
        paintBone(ivory,border,.19);
    }
};

struct Reach {
    double t;
    Point base, elbow, wrist;
    double bend, curl;
};

inline Reach reach(double pose) {
    // The visible elbow arrives last. The forearm is already turning
    // out from under the lid when the other joint clears the front rim.
    static constexpr Reach keys[]={
        {7703,{215,332},{215,332},{220,325},1,0},
        {7705,{222,332},{222,332},{228,314},1,0},
        {7707,{230,332},{230,332},{244,301},2,0},
        {7709,{234,332},{234,332},{261,293},4,0},
        {7711,{227,332},{227,332},{277,285},4,0},
        {7713,{227,332},{235,321},{289,277},5,0},
        {7715,{220,332},{249,304},{303,270},4,0},
        {7717,{216,332},{261,292},{321,264},4,0},
        {7754,{216,332},{261,292},{321,264},4,0},
        {7755,{218,332},{274,283},{352,263},6,1}
    };
    const Reach* a=keys;
    for (const auto& z:keys) {
        if(pose < z.t) {
            if(a==&z) return z;
            double f=unit(pose-z.t+1);
            return {pose,mix(a->base,z.base,f),mix(a->elbow,z.elbow,f),
                    mix(a->wrist,z.wrist,f),lerp(a->bend,z.bend,f),lerp(a->curl,z.curl,f)};
        }
        a=&z;
    }
    return *a;
}

inline void fingers(Bone& pen,double time) {
    const Reach key=reach(time);
    Point e=key.elbow,w=key.wrist;
    Gradient light(w.x,w.y-11,e.x,e.y+26);
    light.at(0,0xfff5d8); light.at(.58,0xffeece); light.at(1,0xdecba7);
    if(e.y<331) {
        pen.band(key.base,mix(key.base,e,.33)+Point{-2,0},mix(key.base,e,.7),e,3,3.4,3.1,3.6);
        pen.paintBone(light);
        pen.oval(e.x-3,e.y+2,5.45,3.55,32); pen.paintBone(light,1.3);
    }
    // One continuous radius with expanded ends, no shadow seam on the bend.
    Point axis=w-e, n=normal(axis);
    Point u{n.y,-n.x};
    Point a=mix(e,w,.31)+Point{-1,-key.bend}, b=mix(e,w,.61)+Point{0,-key.bend};
    pen.m(e+n*4);pen.b(a+n*2.95,b+n*3.7,w+n*3.45);
    pen.b(w-u*5+n*8.7,w+u*3+n*8.5,w+u*3);
    pen.b(w+u*4-n*7.6,w-u*2-n*8,w-u*4-n*3.4);
    pen.b(b-n*3.55,a-n*2.85,e+u*3-n*3.3);
    pen.b(e-u*1.2-n*7.5,e-u*5-n*4,e-u*3);
    pen.b(e-u*3+n*4.5,e+n*6.3,e+n*4);
    pen.close();pen.paintBone(light,1.36);

    // Order from the short high digit to the low bent fingertip. The
    // fingers spread before the wrist stops. The toe keeps clearing them.
    struct Digit { Point base, knuckle, turn, tip; double width; };
    static constexpr Digit open[]={
        {{3,-4},{11,-14},{20,-14},{24,-14},2.0},
        {{5,-2},{20,-10},{35,-4},{37,-1},2.35},
        {{5,.3},{21,-3},{36,5},{37,12},2.34},
        {{4,2},{18,4},{29,13},{28,18},2.15},
        {{3,4},{14,10},{15,19},{16,23},2.16}
    };
    double cluster=range(time,7703,7709);
    for (const auto& f:open) {
        auto joint=[&](Point pt) {
            double x=pt.x+key.curl*(pt.y*.4-2);
            double y=lerp(pt.y*.62+pt.x*.14,pt.y,cluster);
            return w+Point{x,y*(1-key.curl*.52)+key.curl*pt.x*.38};
        };
        Point p=joint(f.base),q=joint(f.knuckle),r=joint(f.turn),z=joint(f.tip);
        pen.m(p);pen.l(q);pen.b(mix(q,r,.34),mix(q,r,.67),r);pen.l(z);
        pen.lit(light,f.width,1.29);
        pen.oval(q.x,q.y,1.58,1.42);pen.fill(pen.flat?0xe4e4e4:0xffedc9);
    }
    pen.oval(w.x-1,w.y,2.3,6.35,15);pen.paintBone(light,1.05);
    pen.oval(w.x+2.7,w.y-.2,2.1,5.7,16);pen.paintBone(light,1.05);
}
} // namespace lastbone
