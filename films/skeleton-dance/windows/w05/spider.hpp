#pragma once
#include "night.hpp"

namespace midnight {
struct Spider : Inks {
    using Inks::Inks;
    // Eye bridge. The oscillations get smaller, stop, then the whole
    // animal sinks through the bottom of the camera and turns.
    static Point position(double t){
        if(t>=231&&t<243){
            t=231+std::fmod(t-231,4.);
        }
        return motion(t,{{203,237,-43},{204,238,3.8},{205,237.6,43.9},{206,237,76},
            {207,239.2,108.7},{208,240.6,137.6},{209,241,166},{210,239.6,194},
            {211,240.4,219.8},{212,241.3,246.6},{213,242.1,268},{214,242,287.6},
            {215,241.6,298},{216,242,304.7},{217,242,304.7},{218,241.9,294.3},
            {219,241.6,282},{220,241.5,267.6},{221,240.8,253.6},{222,240.4,240},
            {223,240.7,226.7},{224,240.34,218.25},{225,240.6,219},{226,240,229.8},
            {227,239.5,242},{228,239.5,255.3},{229,239.1,268.4},{230,239.3,278.2},
            {231,239.7,289},{232,239.4,286.5},{233,239.2,284},{234,239.1,286.5},
            {235,239.7,289},{242,239.1,286.5},{243,239.7,289},{244,240.4,306.3},
            {245,240,322.7},{246,238.8,338.1},{247,239,354.6},{248,240,362.8},
            {249,240,362.8},{250,250,354.3},{251,265,343.6},{252,282.6,337.4},
            {253,303,341.7},{254,318.4,348.7},{255,341.3,343.5},{256,357.6,344.4},
            {257,379,332},{258,397.5,338},{259,413.4,341.2},{260,434.6,341.3},
            {261,451.7,340},{262,471,335.1},{263,491,329.5},{264,505.4,327.3},
            {265,523,328},{266,538,327},{267,553,324},{268,584,320}});
    }
    void silk(double t,Point head){
        if(t<205||t>=265)return;
        auto ink=tone(0x100c28,21);
        if(t<251){
            auto end=head-Point{std::max(0.,head.x-242.)*.68,17};
            auto x=track(t,{{205,238},{209,239.4},{214,240.8},{219,240},{224,238.1},
                 {229,238},{233,239.6},{246,239.4},{249,239.8},{251,237}});
            arc({x,-2},{x-.45,end.y*.39},{end.x-.8,end.y*.73},end,1.44,ink);
            return;
        }
        // After release the loose end winds towards the eye of the spiral.
        // Its radius and number of coils grow as the straight segment shortens.
        auto p=motion(t,{{251,244,320},{252,250,294},{253,251.4,274},{254,251.5,256},
              {255,254,234},{256,255,210},{257,258.6,190},{258,260.5,166.7},
              {259,264.5,141.5},{260,266,115.7},{261,266.06,90.91},{262,267.1,72.15},
              {263,269.7,46.7},{264,268.2,20.9},{265,266.2,-16}});
        double r=track(t,{{251,1},{252,8.1},{253,11.8},{254,14},{256,14.2},
                          {258,16.8},{260,18.4},{262,19.7},{264,21.2}});
        double turns=track(t,{{251,0},{252,1.1},{253,1.51},{254,1.87},{255,2.24},
                               {257,2.46},{259,2.82},{260,3.14},{262,3.59},{264,3.83}});
        Point end=p-Point{r,0};
        m({237,-5});b({235,51},{end.x-2,p.y*.65},end);
        int steps=std::max(1,int(52*turns));
        for(int i=1;i<=steps;++i){
            double u=double(i)/steps,a=2*pi*turns*u;
            l(p+Point{-std::cos(a),std::sin(a)*.972}*(r*(1-u*.946)));
        }
        stroke(1.92,ink);
    }

    void bristle(Point p,Point v,double w){
        auto h=normal(v)*.93;
        band(p,p+v*.28+h,p+v*.66-h*.2,p+v,w,w*.81,.44*w,0,6);fill(tone(0x100b22,17));
    }
    // A hooked limb has a short high joint, then a long free segment.
    // Hair directions follow those tangents, not the camera.
    void hook(Point root,Point elbow,Point tip,double bend,int side,Color fur){
        Point s{double(side),0},lift{0,-1};
        Point mid=mix(root,elbow,.55);
        Point q=elbow+s*bend,p=tip+s*(bend*.6+3);
        band(root,root+lift*6+s*4.,mid+lift*11.,elbow,4.35,3.1,4.67,3.38);fill(fur);
        round(elbow,3.46,fur);
        band(elbow,q,p,tip,3.38,4.96,3.73,1.52);fill(fur);
        bristle(mid+lift*3.,lift*4.-s*4.1,.86);
        bristle(mix(mid,elbow,.47)+lift*1.7,lift*4.7+s*2.6,1.01);
        bristle(elbow+lift*.33,lift*2.9+s*4,.95);
        for(double k:{.12,.18,.24,.35,.46,.51,.58,.73,.81,.91}){
            double j=1.-k;
            Point v=elbow*(j*j*j)+q*(3*j*j*k)+p*(3*j*k*k)+tip*(k*k*k);
            auto n=normal((q-elbow)*(j*j)+(p-q)*(2*k*j)+(tip-p)*(k*k));
            double f=std::sin(42*k+tip.y*.064);
            bristle(v+n*2.3,n*(3.8+f)+lift*(2.8+4*f),.95);
            bristle(v-n*1.9,n*(-4.6+f)-lift*4.7,.93);
        }
        if(tip.y>12 && tip.x<42){
            band(tip+s*6+lift*4,tip+s,tip,tip-s*5,2.9,3.55,3.44,.8);fill(fur);
        }
        bristle(tip+s,{-2.1*side,4.2},1.35);
        bristle(tip,{3.2*side,4.5},1.32);
        bristle(tip-s*1.5,{-3.82*side,2.1},.89);
    }
    void legs(double t,int side){
        Layer local(c);
        if(side<0)scale(-1,1);
        bool left=side<0;
        double out=track(t,{{204,0},{213,-1},{217,-2},{220,3},{223,8},{225,9},{228,8},{231,4},{243,4},{246,0}});
        double gather=track(t,{{204,1},{209,.8},{213,.32},{216,.18},{220,.1},{224,0},{226,0},{230,.7},{234,1},{243,1}});
        double fall=track(t,{{204,0},{213,1},{216,1},{222,.25},{224,0},{228,.45},{231,.23},{245,.24}});
        double g=std::fmod(std::max(0.,t-231.),4.);
        double step=track(g,{{0,0},{1,1},{2,0},{3,-1},{4,0}})*(left?1.:-1.);
        double high=track(t,{{204,0},{210,4},{214,-2},{218,1},{224,-5.4},{230,-1.8},{238,0},{244,-1}});
        auto upper=tone(0x1c132d,25),middle=tone(0x120d24,16),fore=tone(0x090926,11);
        double k=left?1.:-1.;
        if(t<208)scale(.97,1.);
        // The inner pair folds first on descent. One side is still hanging
        // open as the other starts up. The four low gestures then repeat.
        double opening=track(t,{{204,2},{209,5},{213,1},{217,3},{220,6},{224,4.6},{228,5.1},
                           {231,0},{232,5},{233,8},{234,6},{235,0},{243,1},{244,4},{246,0}});
        double tuck=track(t,{{204,1},{212,.89},{217,.73},{221,.4},{224,0},{227,.1},
                        {230,.88},{231,.97},{232,.74},{233,1},{234,.58},{235,.95},{244,.84}});
        double d=track(t,{{204,-2},{207,1.3},{211,0},{215,2.4},{220,-1},{225,2},{228,-2},{231,0}});
        double drawIn=track(t,{{204,.3},{207,.7},{214,.3},{219,.45},
                   {222,.63},{224,.97},{227,.52},{230,.95},{231,.26},{233,.61},{235,.26},{244,.25}});
        if(t<207){
            // The hooked pair overlaps the upper curl on entry.
            double reach=track(t,{{204,1},{205,.74},{206,.4},{207,0}});
            gather+=reach*.17;
        }
        if(t<208){
            double follow=track(t,{{204,5.9},{205,5.5},{206,4},{208,0}});
            shift(0,follow);
        }
        if(t>=220&&t<=232){
            double spread=track(t,{{220,0},{224,1},{226,.7},{230,1},{232,0}});
            if(left)shift(8.1*spread,1.15*spread);
            else shift(.29*spread,-2.03*spread);
        }
        hook({13,-22},{30.+k*1.9+out*.54,-35+high-2*k+step*6.2-opening*.43},
             {43.6+out*.75+step*8.2,-3.4+gather*13.5+d+step*11.3-drawIn*6.2},14,1,upper);
        hook({19,-17},{41+out*.67+d+opening*.58,-29+high+step*7.7},
             {45+out+step*9.,9.+fall*6.-k*5.1+step*11.4-drawIn*5.2},12.4,1,middle);
        hook({21,-12},{36.4+out*.65,-18.7+k*3.-step*8.3-opening*.45},
             {42+out*1.42-10*gather-step*8,23.-step*8.+fall*12-10*drawIn},15,1,upper);
        hook({13,-6},{32.2+out-k*3.7+step*12.,-8.4+step*6.+high+6*tuck},
             {47+out*.69-tuck*(left?19:15)+step*7.,17.4+d+gather*11.6+fall*10.+k*3.4-7*drawIn},
             11+gather*3.+k*2.6,1,fore);
    }
    void eyes(double t,double profile){
        Color light=tone(0xffefd0,218),pupil=tone(0x07051b,7);
        double left=track(t,{{204,4.5},{209,4.36},{218,4.42},{224,4.38},{231,4.51},{249,4.38},{250,6.2},
            {251,4.96},{252,5.9},{254,6.46},{256,5.5},{259,4.12},{262,5.31}});
        double h=track(t,{{204,6.4},{210,6.05},{212,6.37},{216,6.42},{220,5.96},{226,6.14},
            {231,5.63},{233,6.73},{235,5.59},{237,6.76},{239,5.68},{241,6.75},{243,5.58},
            {247,6.12},{250,6.8},{252,7.41},{254,8.1},{258,8.83},{262,7.95}});
        for(int s:{-1,1}){
            Layer keep(c);
            bool near=s<0;
            double vanish=near?1:track(t,{{249,1},{250,.82},{251,.56},{252,.39},{254,.23},{256,.11},{258,0}});
            if(vanish<=.02)continue;
            shift(near?lerp(-5.07,-.42,profile):lerp(5.14,7.02,profile),near?.12:-.27);
            scale((near?left:4.38)*vanish*(near?1:-1),h);
            if(profile<.56){
                move(-.66,-1.07);curve(-1.32,-.31,-1.07,.98,.04,1.02);
                curve(.77,1.06,1.34,.07,.82,-.45);
                curve(.38,-.45,-.27,-.83,-.66,-1.07);close();
            }else oval(0,0,1,1,.18);
            color(light);cairo_fill_preserve(c);clip();
            auto gaze=track(t,{{204,0},{214,.1},{221,-.05},{230,.08},{248,.02},{250,.29},{255,.66},
                                   {258,.72},{259,1.46},{261,1.33},{262,.52}});
            oval((near?.035:-.026)+(near?gaze:-gaze),-.092,.652,.837,profile*8);fill(pupil);
        }
    }
    void run(double t,double f,bool inFront){
        // In profile a raised knee covers the near eye on alternate steps.
        double phase=(t-253)*pi;
        double walk=std::cos(phase),kick=std::sin(phase);
        if(!inFront){
            for(int n=0;n<3;++n){
                double v=std::sin(phase*.5+n*2.5);
                double back=track(t,{{250,56},{253,79},{256,87},{259,72},{262,56},{263,75},
                    {264,87},{265,83},{266,91},{267,91},{268,86}});
                hook({-19.-n*6,-13},{-36.-n*6.,-17-v*12},
                     {-back+n*11.,26.+kick*9.-n*4.},13,-1,tone(0x130f27,18));
            }
            band({-52,-3},{-39,-17},{-20,-17},{-3,1},13,21,23,19);
            fill(tone(0x0f0c23,12));
            hook({-14,-17},{-5+11*kick,-32+7*walk},{18.+kick*9,19+12*walk},12,1,dark());
            return;
        }
        double cross=track(t,{{250,0},{252,0},{253,1},{254,0},{255,1},{256,0},{257,1},
                               {258,.18},{259,0},{261,0},{262,.6},{263,0}});
        if(f>.7){
            hook({-20,-9},{12-12*cross,-18-10*walk},
                 {16.-20*cross,9.+kick*13},8,1,tone(0x0f0a21,13));
        }
    }
    void draw(double t){
        if(t<204||t>=268)return;
        auto head=position(t);
        if(t>=216&&t<217)t=216;
        if(t>=235&&t<243)t=231+std::fmod(t-231.,4.);
        silk(t,head);
        Layer keep(c);shift(head.x,head.y);
        double turn=range(t,249,252);
        if(turn<.62)legs(t,-1);
        if(turn<.62)legs(t,1);
        if(turn>.01)run(t,turn,false);
        {
            Layer body(c);shift(-turn*20,-1);
            double weight=track(t,{{204,1},{212,1},{216,1.11},{219,.94},{224,.98},{227,1.04},{232,1},{243,1},{249,1.18},{253,.92},{259,.88}});
            scale(weight,1.);
            // Unequal bristles at the crown and short bunches under the chin.
            if(t<206)scale(1.09,1.31);
            if(t>215&&t<232){
                auto amount=track(t,{{215,1},{224,1.16},{230,1.09},{232,1}});
                scale(amount,amount);
            }
            Point centre{-.9,-16};
            for(auto tip:{Point{-27,-21},{-25,-32},{-21,-35},{-17,-36},{-16,-41},
                      {-11,-36},{-7,-42},{-4,-38},{1,-41},{4,-39},{8,-44},{10,-39},
                      {17,-41},{19,-35},{23,-36},{26,-28},{28,-25},{33,-21},{31,-11},
                      {28,-4},{22,1},{21,3},{-22,4},{-26,-1},{-31,-3},{-29,-11},{-34,-19}}){
                auto d=tip-centre;
                bristle(centre+d*.52,d*.48+Point{std::sin(t*.8+tip.x)*1.6,0},1.7);
            }
            Gradient fur(2,-7,37);
            fur.at(0,0x0b0920);fur.at(.63,0x14102a);fur.at(1,0x33203e);
            for(double u:{-1.,1.}){
                for(int j=0;j<8;++j){
                    bristle({u*22,-16.+j*.8},{u*(5.+j*.78),-3.+j*1.4},1.1);
                }
            }
            oval(0,-16.54,27.01,21.6,2.3);wash(fur,16);
            for(auto v:{-.97,-.86,-.74,-.65,-.5,-.22,.31,.57,.66,.85,.96}){
                double x=22*v;
                bristle({x,-30.+7.*v*v},{5*v,-8-4*std::abs(v)},1.29);
            }
        }
        for(auto tip:{Point{-14,10},{-11,15},{-7,12},{-3,17},{2,16},{6,13},{10,15},{13,10}}){
            double v=std::sin(t*1.31+tip.x)*2;
            bristle({tip.x*.64,1},{tip.x*.36+v,tip.y+1.2},2.65);
        }
        for(int s:{-1,1}){
            for(int j=0;j<6;++j){
                double x=16.-j;
                bristle({s*x,-2.-j*.72},{s*(6.-.33*j),6.+j*.13},1.17);
            }
        }
        oval(-turn*4.,-2.1,15.4,11,-2);fill(tone(0x0d0920,13));
        eyes(t,turn);
        if(turn>.01)run(t,turn,true);
    }
};
} // namespace midnight
