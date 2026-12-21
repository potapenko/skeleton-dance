#pragma once
#include "perch.hpp"
#include "wings.hpp"
#include "face.hpp"
#include "feather-light.hpp"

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
            double hollow=1.-range(t,575.,579.);
            b(right+Point{4.8-2.2*hollow,14.},right+Point{13.1-9.5*hollow,16.},
              right+Point{16.-10.*hollow,30.});
            l({right.x+2.,crown+42.});l({left.x,crown+42.});
            b(left+Point{-5.,24.2},left+Point{-3.7,20.},left+Point{-2.4,15.5});
            b(left+Point{-4.1-2*ls,11.},left+Point{-4.5,1.3},left);
            close();fill(0xffffff);
            return;
        }
        // During the pullback the tufts have different heights and the
        // cheeks clear the camera edges on different exposures. The bend
        // below each outer tip is the border of the same head.
        Point lt=motion(f,{{512,-70,-104},{514,-13,-71},{516,47,-25},{518,85,0},
            {520,93,17},{522,113,29},{524,118,40},{526,130,59},{528,138,64},
            {530,149,70},{532,154,82},{534,169,94},{536,174,99},{538,182,101},
            {540,188,107},{542,195,120},{544,203,125},{546,204,128},{548,207,134},
            {550,212,140},{552,210,144},{554,214,148},{556,215,151},{558,221.5,154}});
        Point rt=motion(f,{{512,558,-105},{514,529,-70},{516,477,-22},{518,423,-18},
            {520,411,4},{522,399,29},{524,365,40},{526,347,60},{528,347,67},
            {530,345,73},{532,340,83},{534,333,91},{536,325,99},{538,315,102},
            {540,305,114},{542,297,124},{544,292,128},{546,291,132},{548,286,137},
            {550,284,140},{552,277,146},{554,277,145},{556,273,152},{558,270,154}});
        Point li=motion(f,{{512,30,-54},{514,64,-11},{516,111,23},{518,139,44},
            {520,139,61},{522,156,73},{524,152,87},{526,156,101},{528,170,104},
            {530,173,111},{534,191,120},{538,202,129},{542,205,142},{546,217,148},
            {550,220,156},{554,223,161},{558,229,164}});
        Point ri=motion(f,{{512,472,-57},{514,439,-8},{516,398,25},{518,375,49},
            {520,364,65},{522,363,86},{524,342,90},{526,314,98},{528,313,104},
            {530,316,112},{534,305,122},{538,296,134},{542,288,146},{546,276,152},
            {550,271,158},{554,268,160},{558,264,162}});
        Point lo=motion(f,{{512,-48,66},{514,7,65},{516,48,72},{518,76,93},
            {520,94,95},{522,113,107},{524,119,114},{526,125,130},{528,139,130},
            {530,148,135},{534,168,141},{538,181,146},{542,193,154},{546,203,155},
            {550,210,162},{554,212,166},{558,219,169}});
        Point ro=motion(f,{{512,546,62},{514,502,58},{516,468,73},{518,430,89},
            {520,415,105},{522,401,125},{524,374,123},{526,346,120},{528,347,129},
            {530,340,131},{534,328,140},{538,314,149},{542,300,156},{546,291,158},
            {550,284,162},{554,276,165},{558,273,165}});
        Point lb=motion(f,{{512,-87,150},{514,-41,147},{516,15,147},{518,52,159},
            {520,70,158},{522,92,158},{524,100,161},{526,110,169},{528,125,171},
            {530,134,174},{534,155,175},{538,171,178},{542,186,179},{546,196,181},
            {550,206,181},{554,211,181},{558,218,179}});
        Point rb=motion(f,{{512,575,150},{514,542,150},{516,510,176},{518,450,171},
            {520,430,174},{522,413,175},{524,388,177},{526,368,173},{528,362,178},
            {530,353,180},{534,338,177},{538,319,182},{542,302,182},{546,295,181},
            {550,287,183},{554,278,181},{558,274,177}});
        double wl=lo.y-lt.y,wr=ro.y-rt.y;
        double dip=track(f,{{516,2},{518,-2},{524,-2},{526,-5},{530,0},{536,-2},{558,0}});
        const double edge=1.-range(f,514.,516.);
        m(lb);b(lb+Point{.04*wl,-.39*wl},lo+Point{(-.21+.12*edge)*wl,.28*wl},lo);
        b(lo+Point{(-.19+.14*edge)*wl,-.19*wl},lt+Point{-.23*wl,.26*wl},lt);
        b(lt+Point{-.009*wl,.26*wl},li+Point{-.26*wl,-.036*wl},li);
        b(li+Point{(cx-li.x)*.27,(crown-li.y)*.83},{cx-.22*wl,crown+dip},{cx,crown});
        b({cx+.32*wr,crown+dip},ri+Point{-.33*wr,(crown-ri.y)*.59},ri);
        b(ri+Point{.27*wr,-.084*wr},rt+Point{.029*wr,.25*wr},rt);
        b(rt+Point{.31*wr,.30*wr},ro+Point{.29*wr,-.23*wr},ro);
        b(ro+Point{.16*wr,.23*wr},rb+Point{.02*wr,-.29*wr},rb);
        l({rb.x-5.,bodyTop+31.});l({cx,bodyTop+52.});
        l({lb.x+5.,bodyTop+31.});close();fill(0xffffff);
    }
    void outline(){
        if(f>=526.){
            if(f<558.)Wings(c).draw(cue,bodyTop,style.dynamics,seat);
            else Wings(c).draw(cue,crown,style.dynamics);
            horns();
            return;
        }
        // Only the upper shoulders have entered the field at this scale.
        // Their free edges are still below the camera.
        const double left=track(f,{{514,-40},{516,15},{518,52},{520,70},{522,92},{524,100},{526,110}});
        const double right=track(f,{{514,542},{516,510},{518,450},{520,430},{522,413},{524,388},{526,368}});
        const double l=track(f,{{514,147},{516,147},{518,159},{520,158},{522,158},{524,161},{526,169}});
        const double r=track(f,{{514,150},{516,176},{518,171},{520,174},{522,175},{524,177},{526,173}});
        double bottomL=track(f,{{514,147},{516,147},{518,172},{520,190},{522,223},{524,238},{526,294}});
        double bottomR=track(f,{{514,150},{516,176},{518,176},{520,187},{522,215},{524,251},{526,300}});
        move(-1,362);line(-1,bottomL);
        curve(.26*left,lerp(bottomL,l,.58),.7*left,l,left,l);
        curve(174,l,323,r,right,r);
        curve(lerp(right,489.,.47),r,lerp(right,489.,.88),lerp(r,bottomR,.6),489,bottomR);
        line(489,362);close();fill(0xffffff);
        horns();
    }
    void feet() {
        if(f<539)return;
        Layer save(c);camera.wood(*this);
        // The lower lobe clears the beam on the retreat. Keep its roots
        // inside the timber as the visible length changes below the rail.
        double reach=track(f,{{550,0},{552,4.9},{554,2.3},{556,-2.6},{558,0}});
        double drift=track(f,{{550,0},{552,-1.6},{554,.9},{556,.4},{558,0}});
        shift(drift,reach);
        move(227,278);curve(233,280,255,280,262,277);
        line(261,307);curve(260,310,258,311,256,311);
        curve(254,315,249,315,246,315.4);
        curve(239,320,234,318,234,310);
        curve(225,311,226,305,226,291);close();fill(ink);
        if(!style.flat){
            move(231,305);curve(233,310,238,312,241,309);stroke(.85,0x2d2854);
            move(251,309);curve(254,309,255,301,256,294);stroke(.84,0x423051);
        }
    }
    void paint(){
        if(!style.bird||f<=512.)return;
        feet();
        Layer area(c);
        cairo_rectangle(c,bodyX-r-22,std::min(bodyTop-40.,crown-faceWidth*.6-6.),
                        2*r+44.,seat-std::min(bodyTop-40.,crown-faceWidth*.6-6.)+13.);
        clip();
        Gradient feather(bodyX-r*.38,crown-3,bodyX+r*.14,seat);
        feather.at(0,style.flat?ink:0x231a38);feather.at(.39,style.flat?ink:0x121027);
        feather.at(.88,ink);feather.at(1,style.flat?ink:0x17132f);
        // The broad wash becomes visible on the retreat and the intake
        // of breath. Ease out with the silhouette before the calling pose
        // shared with the following shot. Leave the mask and rim intact.
        if(!style.flat && f<606. && r>42.5)
            featherLight::expose(c,feather,range(r,42.5,54.));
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
        const double f=(time.drawing>=480&&time.drawing<=483)?time.drawing:pullTime(time.pose());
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
