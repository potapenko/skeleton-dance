#pragma once
#include "head.hpp"

namespace wood {

// Each aperture has its own tilt, compression and inner brow break.
// The iris takes its clipping from the lid, including the profiles where
// only an outside sliver of the dark pupil is still in view.
struct Lid {
    double x,y,w,h,tilt,px,py,rx,ry,angle,brow=0;
    Point local(double u,double v)const{
        double a=tilt*rad;
        return {x+w*u*std::cos(a)-h*v*std::sin(a),
                y+h*v*std::cos(a)+w*u*std::sin(a)};
    }
    static Lid shut(double x,double y,double angle=0.){
        return {x,y,0,0,angle,x,y,0,0,angle};
    }
};
struct Look {Lid l,r;};
inline Look gaze(int key) {
    auto profile=[](Lid eye){return Look{Lid::shut(eye.x-eye.w,eye.y,eye.tilt),eye};};
    switch(key) {
    case 865: return profile({252.9,154.2,10.2,18.7,49,245,149,4.3,14.4,50});
    case 866: return profile({268.9,147,9.2,19.2,57,262.5,144.2,3.9,15.1,49});
    case 867: return profile({285.3,142.5,9.1,19.7,66,277,137.5,3.6,13.9,55});
    case 868: return profile({305,138.7,9.05,20.75,65,299,134.,3.8,13.,56});
    case 869:
        return {{299.,138.1,6.66,15.,56,298.4,138.4,3.42,10.2,50},
                {315.2,143.4,10.85,16.85,62,309.6,141.8,3.82,11.,47}};
    case 870:
        return {{308.7,144.5,11.7,17,31,312,144.3,4.2,10.55,32},
                {327.4,152.2,9.5,15.2,27,327.3,150.1,4.2,10.65,29}};
    case 871:
        return {{328,149.5,11.8,18.9,-6,336,151,4.,12.4,-7},
                Lid::shut(339,150,0)};
    case 872:
        return {{329,149.2,4.75,17.1,-10,326.2,151.,3.8,16,-5},
                Lid::shut(332,143,34)};
    case 873:
        return {Lid::shut(284,142,48),{298.2,137.1,4.64,17.75,59,288.5,137.6,2.34,7.2,51}};
    case 894: return profile({285,143.3,9.5,19.2,61,277.7,138.9,3.8,12.,54});
    case 896: return profile({269.8,150.3,9.38,18.9,56,262.4,146.6,4.1,13,50});
    case 898: return profile({252.2,156.6,10.3,17.4,55,245.1,152.1,4.6,12.6,45});
    case 900: return profile({235.7,167.2,9.35,17.35,49,228.6,164.2,4.1,12.1,37});
    case 907: return profile({234.2,160.2,8.35,17.6,49,226.4,157.8,3.2,11.5,41});
    case 908: return profile({233.6,152.7,9.6,17.2,59,225.5,149,3.3,11.2,48});
    case 909: return profile({225.6,145.5,9.,16.3,49,219.9,140.7,3.65,10.7,40});
    case 910: return profile({220.9,140.7,8.26,16.7,55,214,136.9,3.25,10.4,45});
    case 912: return profile({218.,136.8,8.56,16.0,54,211,133.2,3.37,10.2,46});
    case 960:
        return {{219.8,147.9,4.2,14.9,44,216.5,147.7,2.81,10.35,41},
                {231.,150.1,9.1,17.4,47,225.3,148.3,3.62,11.32,42}};
    case 962:
        return {{221.8,157.2,4.4,13.7,28,218.4,157.6,2.83,10.2,24},
                {235.,158.5,10.35,16.1,33,230.1,158.3,3.64,10.4,29}};
    case 964:
        return {{227.9,166.55,6.62,13.65,32,227.2,166.29,2.95,8.37,30},
                {243.5,169.1,10.99,14.85,27,240.2,168.,2.92,9.,22}};
    case 966:
        return {{236.14,181.14,9.87,14.64,9,237.03,181.44,4.07,7.87,3,1.},
                {256.38,180.96,10.02,14.78,1,255.98,181.4,3.83,7.65,8,-1.}};
    case 990:
        return {{236,181.3,9.32,14.41,3,235.7,181.8,4,8,2,.96},
                {254.9,180.9,10.,14.7,4,255.2,181.4,4.4,8.5,1,-1.}};
    case 991:
        return {{235.6,180.9,10.,14.55,4,236,180.7,4.2,7.9,5,.93},
                {255.1,181,10.2,14.56,1,255.2,181.4,4.5,7.9,3,-.97}};
    case 992:
        return {{236.1,180.5,9.6,14.64,9,235.9,180.2,4.43,7.7,9,.96},
                {254.4,180.4,10.4,14.7,-2,254.1,180.4,4.1,7.6,-2,-.99}};
    case 993:
        return {{235.4,181.,10.,14.7,5,236,181.3,4.1,7.5,5,.88},
                {254.9,181.,9.77,14.68,1,254.7,181.5,3.9,7.3,6,-.93}};
    case 994:
        return {{235.3,180.7,10.1,15.1,7,236.1,181.,4.1,8.1,7,.91},
                {254.5,180.65,10.1,15.25,1,254.6,180.5,4.5,8.7,4,-.93}};
    case 1039:
        return {{235,179.35,10.3,17.4,-1,234.8,178.6,4.4,8.7,-2,.28},
                {254.6,179.25,9.8,17.55,-2,253.3,179,4.4,9.4,0,-.33}};
    case 1040:
        return {{234.3,177.6,9.65,19.6,1,234.1,177.3,4.1,11.3,3},
                {253.7,177.85,10.15,19.65,0,253.,177.5,4.4,10.9,-2,-.16}};
    case 1041:
        return {{235.2,177.2,10.1,19.9,-3,235.6,176.6,4.6,10.2,-2},
                {254.85,177.,9.7,20.,-6,253.8,175.4,4.,9.5,-1,-.14}};
    case 1047:
        return {{229.1,165.8,6.3,14.45,33,229.15,165.4,3.25,9.7,34},
                {247.,168.8,11.4,17.67,28,242.2,167.3,4.82,10.5,33}};
    case 1048:
        return {{230.6,156.7,3.75,15.5,46,228.6,156,2.9,12.6,45},
                {244.1,161.6,10.6,19.9,52,237.,158.3,4.3,12.9,45}};
    default:
        return {{229.9,156.5,4.05,15.,44,227.4,155.4,3.,12.8,43},
                {243.1,161.1,10.8,18.45,50,235.4,158.1,4.05,12.6,45}};
    }
}

struct Expression: Brush {
    bool flat;
    static constexpr Color black=0x090820;
    Expression(cairo_t* ctx,bool mono):Brush(ctx),flat(mono){}
    void aperture(Lid a,Lid b,double t) {
        double w=lerp(a.w,b.w,t),h=lerp(a.h,b.h,t);
        if (w<.3 || h<.65) return;
        double brow=lerp(a.brow,b.brow,t);
        double v=std::abs(brow),side=brow<0?-1.:1.;
        auto p=[&](double u,double z){return mix(a.local(u*side,z),b.local(u*side,z),t);};
        Layer hold(c);
        m(p(-1,0));
        this->b(p(-1,-.61),p(-.55,-1),p(-.57*v,-1));
        this->b(p(.55-.69*v,-1+.26*v),p(1.-.04*v,-.56+(side<0?.16:.04)*v),p(1,-(side<0?.356:.4)*v));
        this->b(p(1,.57),p(.56,1),p(0,1));
        this->b(p(-.62,1),p(-1,.6),p(-1,0));close();
        double x=lerp(a.x,b.x,t),y=lerp(a.y,b.y,t);
        Gradient honey(x-w,y-h,x+.2*w,y+h);
        honey.at(0,0xffefb4);honey.at(.62,0xffdf9b);honey.at(1,0xe3bd84);
        if(flat)color(0xe0e0e0);else cairo_set_source(c,honey.p);
        cairo_fill_preserve(c);
        color(black);cairo_set_line_width(c,1.16);cairo_stroke_preserve(c);clip();
        oval(lerp(a.px,b.px,t),lerp(a.py,b.py,t),lerp(a.rx,b.rx,t),lerp(a.ry,b.ry,t),
             lerp(a.angle,b.angle,t));fill(black);
    }
    void draw(const Beat& time);
};
} // namespace wood
