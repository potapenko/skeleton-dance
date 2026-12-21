#pragma once
#include "../../scene.hpp"

namespace flight {
using namespace playphraseme;
using cats::Style;
using cats::pen;
constexpr Color ivory=0xffedc1;

// The silhouette and the secondary marks are drawn in camera units.
// The head, including both rows and the entire mandible, uses one field.
struct Enamel : Brush {
    const Style& light;
    Gradient face;
    const double edge;
    Enamel(cairo_t* ctx,const Style& s,Point key,double rx,double ry,double line=1.26)
        :Brush(ctx),light(s),face(0,0,1),edge(line){
        cairo_matrix_t matrix;
        cairo_matrix_init_scale(&matrix,1./rx,1./ry);
        cairo_matrix_translate(&matrix,-key.x,-key.y);
        cairo_pattern_set_matrix(face.p,&matrix);
        face.at(0,0xfffdec);face.at(.33,0xfff1ce);face.at(.59,0xf8e8c7);
        face.at(.8,0xe8dac3);face.at(1,0xb7bbca);
    }
    void surface(double weight=1.) {
        if(light.flat)color(ivory);
        else cairo_set_source(c,face.p);
        if(weight>0.){cairo_fill_preserve(c);stroke(edge*weight,pen);}
        else cairo_fill(c);
    }
    void recess(double opacity=1) {
        // Complete darkness in an opening, even on the moon.
        fill(pen,opacity);
    }
};

struct Bones : Brush {
    const Style& light;
    explicit Bones(cairo_t* ctx,const Style& style):Brush(ctx),light(style){}
    // The arms catch the light while the torso turns into shadow.
    // Keep a faint reflected colour on the dark joints and finger tips.
    void finish(const Gradient& field,double dim,double line=1.18){
        if(light.flat)fillEdge(blend(ivory,0x484555,dim),line,pen);
        else fillEdge(field,line,pen);
    }
    void plane(Point centre,double span,double dim=0.,double line=1.18){
        double sign=light.fromRight()?1:-1;
        Gradient g(centre.x+.32*span*sign,centre.y-.21*span,span*1.42);
        g.at(0,blend(0xfffce3,0x756282,dim));
        g.at(.4,blend(0xffedbf,0x544462,dim));
        g.at(.72,blend(0xecd6bb,0x372e53,dim));
        g.at(1,blend(0xacaab5,0x23213f,dim));
        finish(g,dim,line);
    }
    void joint(Point p,double radius,double angle,double dim=0.,double line=1.15) {
        Layer local(c);shift(p.x,p.y);rotate(angle);scale(radius,radius);
        move(-.46,.72);curve(-1.27,.85,-1.41,-.61,-.46,-.56);
        curve(-.23,-1.37,.93,-1.14,1.01,-.34);
        curve(1.22,.29,.84,.87,.44,.76);curve(.05,1.14,-.14,1.,-.46,.72);
        plane({0,0},1.15,dim,line/radius);
    }
    void shaft(Point a,Point z,double w,double bend=0,double dim=0,double line=1.14,double taper=1.){
        auto n=normal(z-a);
        if(std::hypot(z.x-a.x,z.y-a.y)<.5)return;
        auto u=mix(a,z,.3)+n*bend,v=mix(a,z,.68)+n*bend;
        band(a,u,v,z,w*.62,w*.31,w*.33*taper,w*.59*taper,18);
        double sign=(n.x*(light.lightX-a.x)+n.y*(light.lightY-a.y))<0?-1.:1.;
        auto r=n*(w*.56*sign);
        auto mid=mix(a,z,.5)+n*(.64*bend);
        Gradient g(mid.x-r.x,mid.y-r.y,mid.x+r.x,mid.y+r.y);
        g.at(0,blend(0x9da8b6,0x231c37,dim));
        g.at(.28,blend(0xe0c7ae,0x342a4b,dim));
        g.at(.68,blend(0xffedc2,0x4c3c60,dim));
        g.at(1,blend(0xfff9dc,0x726187,dim));
        finish(g,dim,line);
    }
    void digit(Point start,Point mid,Point tip,double w,double dim,double arc=0.,double end=.25){
        Point side=normal(tip-start);
        Point u=mid-(tip-start)*.26+side*arc;
        Point v=mid+(tip-start)*.17-side*arc;
        band(start,u,v,tip,w,w*.96,w*.77,end*w);
        plane(mid,std::hypot(tip.x-mid.x,tip.y-mid.y)*1.85+2,dim,.89);
    }
};

struct Action {
    const double f;
    // Only the last exposure of a held pair leads into the next key.
    explicit Action(double time):f(time){}
    static double change(double f,double at) {return range(f,at-1.,at);}
    double turn() const {
        return (change(f,2331)+change(f,2333)-change(f,2343)-change(f,2345))*.5-
               (change(f,2347)+change(f,2349)-change(f,2363)-change(f,2365))*.5;
    }
    double fold() const {return change(f,2375)*.22+change(f,2377)*.29+
                                change(f,2379)*.2+change(f,2381)*.29;}
    double shade() const {return (change(f,2375)*.51+change(f,2377)*.33+
                             change(f,2379)*.16)*(1.-.41*change(f,2497)-.45*change(f,2499)-.14*change(f,2501));}
    double jaw() const {
        if(f<2406||f>2429)return 0.;
        double t=f>2418?f-16:f;
        return track(t,{{2406,0},{2407,.19},{2408,.43},{2409,.72},{2410,1},
                        {2411,1},{2412,.39},{2413,0}});
    }
    double chatter() const {
        if(f<2442||f>=2477)return 0.;
        const auto beat=std::fmod(f-2442.,4.);
        return window(beat,0.,1.,2.,3.);
    }
    // The upper arms sink, the wrists travel in the opposite direction.
    double gesture() const {
        return change(f,2375)+change(f,2377)+change(f,2379)+change(f,2381)
               +change(f,2495)+change(f,2497)+change(f,2499)+change(f,2501)
               +std::max(0.,f-2509.);
    }
};
} // namespace flight
