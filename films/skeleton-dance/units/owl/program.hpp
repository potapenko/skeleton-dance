#pragma once
#include "perch.hpp"
#include "wings.hpp"
#include "face.hpp"

namespace owl {
struct Bird: Brush {
    const Glance& g;
    const Direction& style;
    const Camera& camera;
    const Cue& cue;
    double f,crown,cx,cy,r,bodyTop,seat,bodyX,faceWidth,headTurn;
    Point extent;
    static constexpr Color ink=0x0a081e;
    Bird(cairo_t* ctx,const Glance& pose,const Direction& s,const Camera& view,const Cue& time):
        Brush(ctx),g(pose),style(s),camera(view),cue(time),f(g.f) {
        crown=track(f,{{511,-69},{514,-29},{516,8},{518,34},{520,43},{522,63},{524,74},
             {526,95},{528,99},{530,107},{532,112},{534,121},{536,127},{538,132},
             {540,138},{542,142},{544,146},{546,149},{548,152},{550,156},{552,157},
             {554,159},{556,162},{558,162},{575,162},{577,158},{581,148},{585,138},
             {589,130},{591,126},{597,126},{599,130},{601,136},{603,145},{605,158},{607,164}})-4*g.exhale;
        const auto& b=g.box;
        cx=lerp(b.x,247.,g.turn*.58);
        cy=(b.top+b.y)*.5+.49*b.height;
        headTurn=range(f,598.,606.);
        faceWidth=(b.x+b.w-b.left)*.5;
        bodyX=track(f,{{512,245},{518,245},{522,250},{526,243},{531,246},{536,241},
                   {542,243},{550,244},{554,242},{558,247},{575,247},{586,245},{597,244},
                   {603,248},{607,249}});
        r=track(f,{{511,590},{518,418},{522,302},{524,264},{526,234},{528,212},
             {530,191},{532,169},{534,145},{536,131},{538,116},{540,102},{542,90},
             {544,81},{546,77},{548,73},{550,67},{552,62},{554,57},{556,53},{558,47},
             {575,47},{577,50},{581,60},{585,72},{589,80},{591,85},
             {597,85},{599,78},{601,66},{603,54},{605,45},{607,38}})+4.27*g.exhale;
        bodyTop=track(f,{{511,294},{516,168},{518,165},{522,152},{524,158},{528,163},
             {536,171},{542,178},{550,177},{558,180},{575,180},{581,162},{585,145},
             {589,134},{591,128},{597,128},{601,143},{605,161},{607,173}})-5*g.exhale;
        seat=camera.cap()+7.4*camera.branchScale();
        extent=camera.screen({247.5,318.});
    }
    void horns() {
        if(f>=558.){
            // Two asymmetrical tufts frame the brow. Their independent
            // roots turn with the upper contour of the face.
            const double t=g.f;
            Point left=motion(t,{{575,221.5,154.},{577,220.7,149.},{581,221.,142.},
                {585,221.8,132.},{590,226.5,119.3},{598,226.5,119.3},{601,225,130.5},
                {603,227.6,138.7},{605,230.,150.},{606,231.,157.8},{639,231.,157.8},
                {640,227.4,155.7}});
            Point right=motion(t,{{575,270.,154.},{577,268.,149.},{581,265.,141.},
                {585,264.,130.},{590,262.,117.7},{598,262.,117.7},{601,264,127.6},
                {603,266.,136.8},{605,267.,146.8},{606,264.5,154.2},{639,264.5,154.2},
                {640,266.,153.7}});
            left.y-=4.85*g.exhale;right.y-=4.62*g.exhale;
            double ls=range(t,582.,590.),peek=window(t,602.,606.,639.,640.);
            double join=lerp(7.1,2.9,ls)+4.*peek;
            Point lEnd{left.x+join,left.y+10.1-1.6*peek};
            Point rEnd{right.x-5.4,right.y+8.5-1.4*peek};
            m(left);b(left+Point{2.8,-.15},lEnd+Point{-3.,.6},lEnd);
            b(lEnd+Point{8.,-3.81+peek},rEnd+Point{-10.,-.82-peek},rEnd);
            b(rEnd+Point{4.,-2.1},right+Point{-1.51,1.7},right);
            b(right+Point{1.61,-1.21},right+Point{4.35+4.81*peek,4.6},
              right+Point{3.4+3.7*peek,10.65});
            b(right+Point{4.8,14.},right+Point{13.1,16.},right+Point{16.,30.});
            l({right.x+2.,crown+42.});l({left.x,crown+42.});
            b(left+Point{-5.,24.2},left+Point{-3.7,20.},left+Point{-2.4,15.5});
            b(left+Point{-4.1-2*ls,11.},left+Point{-4.5,1.3},left);
            close();fill(0xffffff);
            return;
        }
        double w=lerp(faceWidth*1.315,24.6,g.turn),h=.65*w;
        double x=cx-g.turn*5.;
        Layer hold(c);shift(x,crown);scale(w,h);
        move(-1.,.82);curve(-1.,.26,-.82,.04,-.4,.047);
        curve(-.08,-.025,.66,-.041,.88,.29);
        curve(1.04,.54,.96,1.24,.72,1.46);
        curve(.26,1.74,-.14,1.79,-.65,1.58);
        curve(-1.,1.39,-1.,1.,-1.,.82);close();fill(0xffffff);
        for(double sign:{-1.,1.}){
            Layer half(c);scale(sign,1);
            double lean=sign*g.turn;
            move(.53,.26);curve(.77,.09,.88,.045,.897+lean*.07,-.37-.18*g.turn);
            curve(1.13+lean*.14,.05,1.04,.38,.84,.63);line(.53,.26);close();fill(0xffffff);
        }
    }
    void outline(){
        if(f>=558.){
            Wings(c).draw(cue,crown,style.dynamics);
            horns();
            return;
        }
        const double x=bodyX,y=bodyTop,h=seat-y;
        const double bend=headTurn*.09;
        // Stations follow the feather line. A few wedges turn outwards
        // near each wing. Avoid a repeating sawtooth on a rounded breast.
        move(x,y-.015*h);
        auto wing=[&](double side) {
            const double flank=side>0?1.:-1.;
            auto point=[&](double u,double v){
                return Point{x+r*(side*u+bend*(1.-v)), y+h*v};
            };
            auto arc=[&](double ax,double ay,double bx,double by,double px,double py){
                b(point(ax,ay),point(bx,by),point(px,py));
            };
            const double tips=range(f,529.,559.)*(1.+.74*g.exhale-.52*g.ruff);
            const double opening=range(f,535.,560.);
            const double length=3.46*tips/r;
            const double rise=flank*.019*(1.-g.ruff);
            arc(.42,-.015,.86,.01,.946,.185-rise);
            l(point(.913-.38*length,.178-rise));
            arc(.986,.23,1.003,.30,1.001+.46*length,.402+rise);
            l(point(1.0-length*.31,.38+rise));
            arc(1.005,.494,.961,.58,.878+length,.664+rise);
            l(point(.865+.22*length,.642+rise));
            arc(.846,.722,.774,.807,.635+.55*length,.874-rise);
            l(point(.636,.841-rise));
            arc(.612,.881,.486,.947,.332,.976);
            arc(.28,.997,.136+.06*opening,1.,0,1.);
            close();fill(0xffffff);
        };
        wing(1.);
        move(x,y-.015*h);wing(-1.);
        cairo_rectangle(c,x-2.,y+1,4.,h-1.8);fill(0xffffff);
        horns();
    }
    void feet() {
        if(f<539)return;
        Layer save(c);camera.wood(*this);
        move(227,278);curve(233,280,255,280,261,277);
        line(260,309);curve(258,315,247,318,244,314);
        curve(238,322,232,316,232,310);curve(226,312,224,305,225,291);close();fill(ink);
        if(!style.flat){
            move(231,305);curve(233,310,238,312,241,309);stroke(.85,0x2d2854);
            move(251,309);curve(254,309,255,301,256,294);stroke(.84,0x423051);
        }
    }
    void paint(){
        if(!style.bird||f<511.01)return;
        feet();
        Layer area(c);
        cairo_rectangle(c,bodyX-r-22,std::min(bodyTop-40.,crown-faceWidth*.6-6.),
                        2*r+44.,seat-std::min(bodyTop-40.,crown-faceWidth*.6-6.)+13.);
        clip();
        Gradient feather(bodyX-r*.38,crown-3,bodyX+r*.14,seat);
        feather.at(0,style.flat?ink:0x231a38);feather.at(.39,style.flat?ink:0x121027);
        feather.at(.88,ink);feather.at(1,style.flat?ink:0x17132f);
        if(f<519.||style.flat){
            cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
            outline();
            cairo_pattern_t* m=cairo_pop_group(c);
            cairo_set_source(c,feather.p);cairo_mask(c,m);cairo_pattern_destroy(m);
        }else {
            silhouette([&]{outline();},feather,{.63,.86},0xffdeb8,style.flat?0.:.66);
        }
    }
    void beak(){
        if(!style.bird||!style.eyes||f<517.5)return;
        const auto& q=g.box;
        double x=lerp(q.x-4.3,q.x-1.8,range(f,518,542));
        double y=std::min(q.top+q.height,q.y+q.h)-.084*q.height;
        double size=std::max(1.22,q.height/28.);
        Layer keep(c);shift(x,y);scale(size,size);
        move(-5,0);curve(-2,-6,4,-7,6,0);curve(5,3,2,6,1,10);
        curve(-1,6.4,-5,4,-5,0);close();
        // The beak is initially in shadow. It picks up moonlight over
        // the retreat, just as the triangular catchlights recede.
        double light=track(f,{{518,.01},{522,.08},{526,.22},{530,.3},
                              {536,.52},{540,.69},{545,.89},{550,1.}});
        Gradient shell(-3,-2,4,8);
        shell.at(0,blend(0x14122b,0xffe2a3,light));
        shell.at(.65,blend(0x16102c,0xf4ba74,light));
        shell.at(1,blend(0x190f25,0xdc8f4d,light));
        if(style.flat)fillEdge(blend(0x101010,0xd8d8d8,light),.85,ink);
        else fillEdge(shell,.95,ink);
    }
};

class Scene {
    Direction style;
    Sheet plate;
public:
    explicit Scene(int height,Direction d={}):style(d),plate(height*61/45,height){
        double z=height/360.;cairo_scale(plate.ctx,z,z);
    }
    Sheet& draw(const Cue& time){
        const double f=(time.drawing>=480&&time.drawing<=483)?time.drawing:time.pose();
        Camera view(f);
        Glance gaze(inhaleTime(f));
        Perch set(plate.ctx,view,style);
        Bird bird(plate.ctx,gaze,style,view,time);
        if(f>=558.)bird.f=f;
        set.sky();set.bough();bird.paint();
        if(f>=550.)Face(plate.ctx,gaze,style).draw();
        else if(style.eyes){
            Eye eye(plate.ctx,gaze,style);
            bird.beak();
            eye.draw(true);eye.draw(false);
        }
        set.breeze();
        plate.check();return plate;
    }
    Sheet& draw(int n){return draw(sample(n));}
};
} // namespace owl

#ifndef PLAYPHRASEME_EMBED
namespace assignment { using Player=owl::Scene; }
#endif
