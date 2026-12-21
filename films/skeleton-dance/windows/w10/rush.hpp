#pragma once
#include "enamel.hpp"

namespace flight {

struct Aperture {
    double x,y,w,h;
};
struct RushPose {
    double x,top,temple,cheek,edge,chin,corner;
    Aperture left,right,nose;
    static RushPose sample(double f) {
        // The two eye openings and the nasal notch change independently.
        // A rigid enlargement misses the lowering right cheek and the
        // last trace of the nose when the upper skull leaves the picture.
        static constexpr RushPose keys[]={
            {235,113,24,153,22,173,15,{217,141,16,12},{236,141,16,12},{228,146,12,12}},
            {235,109,25,152,25,175,17,{216,138,16,12},{237,137,17,14},{229,143,11,11}},
            {235,101,28,151,27,178,19,{213,133,20,15},{238,133,17,16},{228,139,13,14}},
            {234,95,32,151,30,182,22,{209,130,22,18},{235,130,22,16},{225,138,14,14}},
            {235,91,36,150,34,184,24,{207,125,25,20},{237,125,24,21},{226,134,16,17}},
            {235,81,39,149,39,188,26,{203,120,28,22},{236,120,29,22},{226,131,17,16}},
            {234,72,44,144,43,191,31,{199,115,32,24},{236,114,32,24},{224,125,20,18}},
            {231,61,48,141,50,195,34,{189,108,37,29},{235,108,35,29},{220,121,22,20}},
            {233,41,55,140,55,201,37,{189,104,39,31},{238,104,40,31},{222,116,23,22}},
            {233,21.5,63.5,133,67,215,45,{179,95,48,33},{239,96,47,34},{216,107,31,28}},
            {238,-4,79,129,79,231,55,{171,83,55,38},{243,88,54,40},{213,96,41,35}},
            {240,-41,99,115,105,260,71,{154,65,69,50},{245,65,72,55},{209,84,46,43}},
            {244,-91,128,112,132,285,91,{137,45,85,65},{247,49,94,65},{204,66,59,53}},
            {242,-128,147,108,155,316,109,{117,31,100,69},{250,29,102,74},{205,54,62,55}},
            {242,-170,165,101,180,350,123,{102,16,114,81},{254,17,118,87},{200,44,73,58}},
            {241,-223,190,111,198,383,147,{82,-1,131,91},{260,.6,133,96.4},{196,30,82,63}},
            {237,-280,216,115,220,428,173,{58,-14,142,99},{265,-17,141,110},{189,19,94,67}},
            {239,-342,236,95,248,502,202,{30,-61,176,117},{273,-47,168,126},{186,-27,106,93}},
            {235,-412,271,69,290,596,243,{-5,-139,195,148},{280,-114,197,142},{183,-104,105,85}},
            {234,-540,327,-100,354,762,304,{-71,-325,242,185},{292,-286,241,184},{170,-232,134,94}}
        };
        const int i=std::clamp(int(f)-2509,0,18);
        const auto &a=keys[i],&b=keys[i+1];
        double u=unit(f-2509.-i);
        auto v=[&](double x,double y){return lerp(x,y,u);};
        auto hole=[&](Aperture x,Aperture y){
            return Aperture{v(x.x,y.x),v(x.y,y.y),v(x.w,y.w),v(x.h,y.h)};
        };
        return {v(a.x,b.x),v(a.top,b.top),v(a.temple,b.temple),v(a.cheek,b.cheek),
                v(a.edge,b.edge),v(a.chin,b.chin),v(a.corner,b.corner),
                hole(a.left,b.left),hole(a.right,b.right),hole(a.nose,b.nose)};
    }
};

struct Rush : Denture {
    const RushPose p;
    Rush(cairo_t* ctx,const Style& s,double f,RushPose pose)
        :Denture(ctx,s,f,{pose.x+(s.fromRight()?.38:-.38)*pose.temple,
                    lerp(pose.top,pose.cheek,.27)},pose.temple),p(pose){}
    void socket(Aperture a,bool right) {
        Layer local(c);
        shift(a.x,a.y);scale(a.w,a.h);
        if(right){shift(1,0);scale(-1,1);}
        const double broaden=range(t,2516,2524);
        double corner=right?.088:.017;
        double brow=right?.08:lerp(.12,.22,broaden);
        move(.006,.39);
        curve(-.02,.205,.12,brow-.035,.36,brow*.37);
        curve(.77,-.05,.96,-.048,.989,.136+corner);
        curve(1.052,.35,.90,.52,.81,.72);
        curve(.72,.958,.6,1.025,.424+corner,.996);
        curve(.22,.964,.002,.61,.006,.39);close();
        recess();
    }
    void nostril(){
        Layer local(c);shift(p.nose.x,p.nose.y);scale(p.nose.w,p.nose.h);
        move(.5,.006);curve(.33,.018,.36,.25,.14,.59);
        curve(.011,.79,-.085,.99,.114,.997);
        curve(.23,1.01,.37,.804,.493,.808);
        curve(.63,.812,.75,1.02,.909,1.);
        curve(1.047,.98,1.01,.81,.872,.637);
        curve(.646,.345,.69,-.02,.5,.006);close();recess();
    }
    void cranium(){
        const auto [x,y,r,b,w,chin,k,le,re,no]=p;
        const double side=range(t,2511.,2523.);
        const double radiusY=(b-y)*.56;
        const double l=x-w,h=x+w;
        // The mandible widens under the last molars, then turns up
        // into the zygomatic arch. Keep the throat black all the way
        // to the back teeth.
        const double A=b+(.26*(chin-b));
        const double B=b+(.77*(chin-b));
        move(x-k-1.,b);
        curve(x-k-1.5,A,x-k-2.,B-3.,x-k+1.4,B);
        curve(x-k*.77,B+(chin-B)*.51,x-k*.61,chin-.5,x-k*.25,chin-1.1);
        curve(x+k*.14,chin+.75,x+k*.46,chin+.62,x+k*.64,chin-(chin-B)*.28);
        curve(x+k*.87,chin-(chin-B)*.74,x+k*.99,B,x+k*.99,B-1.);
        curve(x+k+1.,B*.76+b*.24,x+k+2.,A,x+k+1.,b);close();
        surface();
        move(x,y);
        curve(x-r*.61,y-.01*radiusY,x-r,y+.34*radiusY,x-r,y+.97*radiusY);
        curve(x-r,y+1.32*radiusY,l+w*.07,b-.32*radiusY,l+w*.047,b-.196*radiusY);
        curve(l+w*.041,b-.108*radiusY,l-w*.045,b-.023*radiusY,l+w*.024,b+.088*w);
        curve(l+w*.095,b+.18*w,x-k-.03*w,b+.16*w,x-k,b+.32*w);
        curve(x-.26*k,b+.11*w,x+.41*k,b+.09*w,x+k,b+.32*w);
        curve(x+k+.02*w,b+.17*w,h-w*.057,b+.20*w,h-.02*w,b+.056*w);
        curve(h+.023*w,b-.049*w,h-.097*w,b-.10*radiusY,h-.077*w,b-.22*radiusY);
        curve(h-.05*w,b-.375*radiusY,x+r,y+1.38*radiusY,x+r,y+.90*radiusY);
        curve(x+r,y+.28*radiusY,x+.59*r,y-.021*radiusY,x,y);
        close();cairo_path_t* outline=cairo_copy_path(c);surface();
        if(!light.flat) {
            Layer keep(c);cairo_append_path(c,outline);clip();
            // The two dark wedges lie on the cheek planes. Neither
            // crosses the teeth or restarts the light under the mouth.
            for(int i=0;i<2;i++){
                Layer half(c);shift(x,b);scale(i?-w:w,w);
                move(.29,-.043);curve(.45,-.025,.68,.048,.75,.007);
                curve(.9,-.043,.91,.07,.97,.037);
                curve(1.01,-.07,.92,-.23,.90,-.34);
                curve(i?.87:.786,-.49,i?.93:.76,-.90,1.04,-1.33);
                line(1.4,-1.5);line(1.5,.42);line(.32,.43);
                curve(.59,.23,.63,.12,.29,-.043);
                close();fill(0x51455c,.66+.08*side);
                if(t<2519){
                    move(.46,-.13);curve(.65,-.023,.84,-.11,.88,-.19);
                    stroke(.012,0xfffbe5,.59);
                }
            }
            if(t<=2519.)halo({x+.29*r,y+.22*radiusY},r*.53,r*.18,0xfffef7,.26);
        }
        cairo_path_destroy(outline);
        if(!light.flat){
            const auto& n=no;
            move(n.x-.32*n.w,n.y);
            curve(n.x,n.y-.28*n.h,n.x+n.w,n.y-.22*n.h,n.x+1.27*n.w,n.y);
            line(n.x+n.w,n.y+n.h*.49);
            curve(n.x+n.w*.73,n.y+.22*n.h,n.x+n.w*.54,n.y-.42*n.h,n.x,n.y+n.h*.54);
            close();fill(0xaa7c6c,.16);
        }
        socket(le,false);socket(re,true);nostril();
    }
    void play(){
        if(t<2528.)cranium();
        teeth();
    }
};

} // namespace flight
