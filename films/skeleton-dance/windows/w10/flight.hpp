#pragma once
#include "../../scene.hpp"

namespace flight {
using namespace playphraseme;
using cats::Style;
using cats::pen;

// Local time is the source drawing minus 2300. The clothes come down
// before the backs compress. Both pairs of feet support the entire drop.
struct Escape : Brush {
    const Style& s;
    const double t;
    const bool right;
    static constexpr Color opaque=0xffffff;
    Escape(cairo_t* ctx,const Style& look,double f,bool side)
        :Brush(ctx),s(look),t(f-2300),right(side){}

    void catchCoat(){
        cats::Fright cat(c,s,2300+t,right);
        const double drop=range(t,2.,10.);
        Point rump=motion(t,{{2,42,29},{3,49,38},{4,54,47},{5,56,55},
               {6,64,67},{7,64,76},{8,62,84},{9,62,92},{10,63,102},{11,68,112}});
        Point collar=motion(t,{{2,90,29},{3,97,39},{4,101,45},{5,103,52},
               {6,101,65},{7,101,76},{8,108,79},{9,109,89},{10,108,100},{11,115,119}});
        double low=track(t,{{2,84},{3,100},{4,111},{5,120},{6,132},
                            {7,139},{8,155},{9,173},{10,196},{11,210}});
        {
            Layer body(c);
            double edge=track(t,{{9,-5},{10,76},{10.5,161},{10.7,176},{11,221}});
            if(t<8.){
                move(-22,260);line(-22,59);
                for(int k=0;k<32;++k)line(-14.+k*7.,59.+4.2*std::sin(4.5*k));
                line(204,260);close();clip();
            }else{cairo_rectangle(c,-24,edge,235,247);clip();}
            cat.paleCat();
        }
        // Keep the opening locks, including the split ends, through
        // their first descent. The leading cuffs then turn under.
        if(t<3.) {
            Layer moving(c);
            shift(rump.x-42,rump.y-29);
            scale(1.,1.+.06*(t-2));
            cat.flyaway();
            return;
        }
        Tufts hair{*this,{right?7311u:911u},0x0a0920,
                   right?0x3a3157u:0x33284eu,s.flat,1.4*std::sin(t)};
        if(right){
            double angle=window(t,2.,5.,8.,10.);
            collar.x+=2.7*angle;
            rump.x-=4.6*angle;
            rump.y-=5.5*angle;
            low-=6.6*angle;
        }
        if(right){
            double approach=window(t,2.4,5,8,10.3);
            rump.y-=2.9*approach;
            collar.x+=2.8*approach;
        }
        Point tailEnd{-23.,track(t,{{3,34},{4,38},{6,50},{8,73},{9,80},{10,81},{11,88}})};
        Point muzzle=motion(t,{{3,128,53},{5,139,70},{6,139,79},{7,141,81},
                                   {8,139,96},{9,143,104},{10,146,110},{11,143,111}});
        hair.lock({tailEnd,tailEnd+Point{20,-6},rump+Point{-26,10},rump},10,11,.95,32);
        Fibre back{rump,rump+Point{16,-16},collar+Point{-12,-12},collar};
        if(right&&t>2.9){
            double catchUp=window(t,2.9,5.,8.5,10.5);
            Point guide=mix(rump,collar,.43)+Point{0.,11.*catchUp};
            band(rump,guide,guide,collar,11.,19.,18.,12.);
            fill(0x09081d,.94);
        }
        hair.lock(back,16,13,.95,42);
        hair.fringe(back,45,{-1,-.8},14);
        hair.fringe(back,34,{0.,1.},15);
        if(right) {
            Point brow=collar+Point{18,-4};
            hair.lock({collar,brow,brow+Point{3,7},muzzle+Point{-4,7}},7.8,4.,.92,17);
        }
        hair.lock({collar,collar+Point{8,-14},muzzle+Point{-8,-12},muzzle},11,7,.94,21);
        if(right){
            for(int i=0;i<7;++i) {
                Point p=rump+Point{4.+i*3.,-4.};
                Point tip=p+Point{-27.+i*.9,-10.-i*3.};
                band(p,p+Point{-13.,-12.},tip+Point{10.,-2.},tip,2.,2.7,1.3,.045);
                fill(0x0e0920);
            }
        }
        if(t>9.4){
            // The dropped hood still crosses the top of the pupil on
            // 2310. The two eye wedges reappear as the cloth settles.
            double veil=window(t,9.4,10.,10.,10.5)*(right?.76:.94);
            if(veil>0.){
                hair.lock({collar,{96,98},{117,right?105.:109.},{135,right?104.:109.}},11*veil,7*veil,.86*veil,28);
                hair.fringe({collar,{113,103},{123,right?102.:106.},{133,right?103.:109.}},17,{.08,1.},10*veil);
            }
        }
        for(int i=0;i<4;++i) {
            bool front=i>=2;
            const double side=i%2?1.:-1.;
            const double split=lerp(7.,3.,range(t,4,7));
            Point root=(front?collar:rump)+Point{side*4,-4};
            double x=front?track(t,{{3,103},{5,106},{6,104},{7,108},{8,116},{9,123},{10,130},{11,139}})
                          :track(t,{{3,52},{5,59},{6,64},{7,68},{8,76},{9,83},{10,88},{11,94}});
            if(right)x+=window(t,2.,5.,8.,10.)*(front?7.6:-3.6);
            Point tip{x+side*split,low+(front?0.:-2.)+side*(front?3.4:-4.1)};
            Point mid=mix(root,tip,.63)+Point{(front?-3.:-5.)+side*1.5,-3};
            Point u=mix(root,tip,.22)+Point{front?-7.:4.,3.};
            double radius=(front?7.1:6.8)-drop*2;
            hair.lock({root,u,mid,tip},radius,radius*.75,.9,20);
            hair.fringe({mix(root,u,.5),u,mid,mix(tip,mid,.4)},15,{side*.3,1.},11);
            if(t<7.) {
                for(int k=0;k<3;k++){
                    Point p=tip+Point{(k-1)*3.,-2.-2.*std::abs(k-1)};
                    hair.lock({mid,mid+Point{3.,-1.},p+Point{-3.,-8.},p},2.5,1.4,.79,5);
                }
            }
        }
    }
    // Bind each leg to a hip or chest, a folding joint and a hock.
    // The projected far hock first shows in the slit above the near paw.
    void limb(Point root,Point knee,Point ankle,Point toe,double w,double angle=0){
        Point u=mix(root,knee,.42);
        Point v=mix(knee,ankle,.46);
        Point tangent=(ankle-root)*.15;
        band(root,u,knee-tangent,knee,w*1.18,w*1.23,w,w,16);fill(opaque);
        round(knee,w,opaque);
        band(knee,knee+tangent,v,ankle,w,.94*w,w*.85,w*.89,16);fill(opaque);
        round(ankle,w*.91,opaque);
        Point d=toe-ankle;
        Point b=mix(ankle,toe,.38)+Point{0,angle};
        band(ankle,b,toe-d*.26,toe,w*.95,w*.96,w*.94,w*.69);fill(opaque);
        round(toe,w*.69,opaque);
    }
    void spine(Point hip,Point shoulder,double h){
        const double press=range(t,12.,17.);
        Point a=mix(hip,shoulder,.34)+Point{0,-17.+press*6};
        Point b=mix(hip,shoulder,.75)+Point{0,lerp(-6.,9.,press)};
        if(t>20) {
            // Turn the shoulders before the hindquarters follow. Avoid
            // swapping the two edges of a ribbon at the frontal pose.
            const double u=range(t,20,23);
            a=mix(hip,shoulder,.29)+Point{6.-u*6.,-8.+u*4};
            b=mix(hip,shoulder,.69)+Point{10.-u*10.,-4.+u};
        }
        if(std::hypot(hip.x-shoulder.x,hip.y-shoulder.y)>3.){
            band(hip,a,b,shoulder,h,h*1.14,h*1.02,h*.94,30);fill(opaque);
        }
        oval(hip.x,hip.y,h*1.04,h);fill(opaque);
        if(t>=20&&t<23){
            double lean=range(t,20,22);
            Point at=hip+Point{lerp(20,-17,lean),-8};
            double dir=lerp(1.,-1.,lean);
            double haunch=window(t,20.,21.,21.,22.);
            if(haunch>0.){
                // The turning back is wider at the right shoulder, where
                // three short strands follow the lift of the free paw.
                Layer sweeping(c);
                shift(hip.x,hip.y);
                // Preserve coverage. Squeeze the tuft into the rolling
                // back with the same dark pigment throughout.
                scale(haunch,haunch);shift(-102,-140);
                move(87,145);curve(90,129,100,120,108,122);
                curve(113,122,123,123,128,127);line(124,127);
                curve(130,130,133,134,136,138);line(131,136);
                curve(134,139,137,143,136,149);line(131,145);
                curve(123,148,118,154,115,159);
                line(94,153);close();fill(opaque);
            }
            for(int j=0;j<2;++j){
                Point z=at+Point{2.+dir*5.*j,7.*j};
                poly({hip,z+Point{6*dir,4},z+Point{0,9}});fill(opaque);
            }
        }
        round(shoulder,h*.96,opaque);
    }
    void tail(Point hip){
        Point a=motion(t,{{11,45,116},{12,42,121},{14,42,136},{15,45,155},
            {16,39,164},{17,45,163},{18,45,163},{20,55,165},{21,49,161},
            {22,43,165},{23,139,157},{24,113,153},{25,96,142},
            {26,79,135},{27,59,128},{28,34,121},{29,4,118},{30,-20,117},{31,-46,115}});
        Point b=motion(t,{{11,11,99},{12,10,104},{14,8,136},{15,9,159},
            {16,14,162},{17,11,174},{18,11,174},{20,13,174},{21,13,176},
            {22,11,175},{23,165,150},{24,179,165},{25,111,153},
            {26,103,145},{27,76,133},{28,54,127},{29,18,120},{30,-9,121},{31,-35,121}});
        Point tip=motion(t,{{11,-19,84},{12,-17,94},{13,-18,116},{14,-18,135},
            {15,-16,158},{17,-12,171},{18,-12,171},{21,-12,168},{22,-15,169},
            {23,154,134},{24,160,144},{25,142,158},{26,118,150},
            {27,88,138},{28,60,128},{29,28,124},{30,-8,124},{31,-27,124},{32,-58,124}});
        // For one exposure the loop is seen edge-on around the rump.
        double cast=range(t,22.,23.);
        if(t>=22.&&t<23.) {
            a=mix(hip,{136,164},cast);
            b=mix(hip,{166,154},cast);
            tip=mix({108,187},{154,134},cast);
        }
        if(t>=23&&t<25){
            double unroll=range(t,23,24);
            double extend=range(t,24,25);
            a=mix(mix({135,156},{139,171},unroll),a,extend);
            b=mix(mix({169,150},{185,154},unroll),b,extend);
            tip=mix(mix({150,132},{150,135},unroll),tip,extend);
        }
        const double width=track(t,{{11,10},{15,8},{16,6.6},{20,6.4},{23,5.8},{26,6.4},{29,5.6}});
        band(hip,a,b,tip,width,width+.4,width+.8,width*.91,30);fill(opaque);
        round(tip,width*.92,opaque);
        if(t>=22.75&&t<24){
            Point z=mix({101,127},{150,135},range(t,23,24));
            band(tip,tip+Point{-6,-10},mix(tip,z,.62)+Point{0,-13},z,5.5,6,5,4.6);
            fill(opaque);round(z,4.6,opaque);
        }
    }

    // The spikes fan outwards, then collapse into the rounded hold.
    // The right coat has a longer outer edge against the moon.
    void fringe(){
        if(t>=16.7)return;
        double splay=track(t,{{11,.81},{12,.85},{13,.89},{14,.98},{15,1.18},{16,.17},{16.7,0}});
        Point start=motion(t,{{11,55,104},{12,58,104},{13,58,111},
            {14,59,120},{15,61,134},{16,71,149},{17,79,151}});
        Point end=motion(t,{{11,114,111},{12,118,114},{13,122,119},
            {14,123,126},{15,124,130},{16,130,146},{17,138,151}});
        Point apex=mix(start,end,.46)+Point{0,track(t,{{11,-30},{12,-24},{13,-22},{14,-21},{15,-24},{16,-23}})};
        Fibre arc{start,mix(start,apex,.92)+Point{-14,1},mix(end,apex,.9)+Point{8,-3},end};
        struct Barb{double u,dx,dy,w;};
        static constexpr Barb left[]={{.02,-5,1,3},{.15,-9,-3,3},{.25,-10,-5,4},
            {.37,-6,-11,3.6},{.50,-10,-12,4},{.61,-5,-12,3.2},{.74,-6,-14,3.6},
            {.85,-3,-9,3.6},{.96,0,-7,2.7}};
        static constexpr Barb other[]={{.02,-9,-2,3},{.10,-11,-5,4},{.24,-9,-6,4.8},
            {.34,-9,-10,3.4},{.47,-8,-10,3.3},{.57,-7,-13,3.8},{.72,-8,-12,4.1},
            {.84,-6,-9,3.3},{.95,-1,-9,2.6}};
        m(start+Point{5,9});l(start);
        for(auto k:right?other:left) {
            Point p=arc.at(k.u);
            double fan=window(t,11.,13.,15.,16.);
            Point z=p+Point{k.dx*(1.+fan*(.4-k.u)),k.dy}*splay;
            z.y+=fan*(1.-k.u)*3.;
            b(p+Point{-3,1},p+Point{-2,0},z);
            l(p+Point{k.w,1.});
        }
        l(end+Point{0,10});l(mix(start,end,.52)+Point{0,12});close();fill(opaque);
        if(t<15.95){
            double y=track(t,{{11,107},{12,117},{13,127},{14,132},{15,155},{16,160}});
            for(Point p:{Point{24,-2},Point{37,1},Point{45,3}}) {
                Point at{p.x,y+p.y};
                poly({at+Point{-5.,10.},at+Point{-7.,-10.},at+Point{8.,12.}});fill(opaque);
            }
        }
    }
    void feet(Point hip,Point shoulder){
        const double curl=range(t,15.1,17.);
        const double w=track(t,{{11,5.1},{13,4.6},{15,5.5},{17,6.2},{18,6.2},{20,6.8},
                                 {22,6.2},{23,7.2},{25,6.4},{29,5.6}});
        // Two sets of hocks open as the paws leave the cap. Their free
        // ends trail the upper legs by almost a drawing at takeoff.
        Point farKnee=motion(t,{{11,93,159},{13,94,159},{14,100,165},{15,99,173},{17,108,177},{18,108,177},
            {19,104,177},{20,105,171},{21,90,174},{22,99,177},{23,104,186},
            {24,89,176},{25,91,169},{26,65,160},{27,38,151},{28,21,144},{29,1,143},{30,-20,142},{31,-48,143}});
        Point farFoot=motion(t,{{11,107,197},{15,107,197},{17,111,195},{18,111,195},{19,106,197},{20,111,195},{21,99,197},
            {22,112,195},{23,98,194},{24,101,189},{25,104,182},{26,84,169},{27,68,155},
            {28,44,152},{29,19,152},{30,-11,154},{31,-33,151}});
        Point farTip=motion(t,{{11,124,198},{18,124,198},{19,123,199},{20,122,197},{21,105,202},
            {22,104,203},{23,92,198},{24,94,196},{25,104,191},{26,98,180},{27,78,164},
            {28,56,158},{29,31,153},{30,-6,154},{31,-29,151}});
        Point hock=motion(t,{{11,86,162},{12,84,159},{13,88,161},{14,96,165},{15,91,172},{16,98,173},
            {17,97,177},{18,97,177},{19,97,176},{20,89,176},{21,86,171},{21.33,87,174},{21.67,126,183},{22,133,177},
            {23,112,173},{24,95,171},{25,92,161},{26,75,159},{27,55,151},
            {28,27,145},{29,2,144},{30,-25,143},{31,-48,141}});
        Point ankle=motion(t,{{11,90,201},{15,91,201},{17,90,197},{18,90,197},{20,90,200},{21,91,201},{21.33,90,195},{21.67,118,194},{22,127,195},
            {23,129,188},{24,127,188},{25,123,187},{26,99,163},{27,76,150},
            {28,54,143},{29,28,142},{30,-5,143},{31,-36,144}});
        Point toe=motion(t,{{11,113,203},{18,113,203},{19,112,203},{20,110,202},{21,105,203},{21.33,96,201},{21.67,111,198},
            {22,118,196},{23,119,197},{24,118,197},{25,125,197},{26,114,176},
            {27,95,160},{28,71,151},{29,41,145},{30,0,144},{31,-15,146},{32,-48,145}});
        limb(hip+Point{5.,2.},farKnee,farFoot,farTip,w,1.);
        limb(hip,hock,ankle,toe,w+.64,1.);
        if(t>=26.3)return;
        if(t>=11&&t<20.25) {
            const double settle=window(t,10.4,11.,19.,20.25);
            oval(102,202.2,15.7*settle,5.5*settle,-3);fill(opaque);
            oval(142,201.,13.7*settle,5.35*settle,-3);fill(opaque);
        }
        Point frontKnee=motion(t,{{11,131,158},{13,133,158},{14,140,165},{15,137,166},{17,140,181},{18,140,181},
            {19,143,174},{20,150,173},{21,141,164},{21.33,145,156},{21.67,77,162},{22,68,162},{23,82,164},{24,54,156},{25,8,156},{26,-28,145}});
        Point frontFoot=motion(t,{{11,150,198},{18,150,198},{19,149,198},{20,151,197},
            {21,131,184},{21.33,133,171},{21.67,69,165},{22,55,156},{23,59,171},{24,29,153},{25,-13,143},{26,-28,141}});
        Point frontTip=motion(t,{{11,160,199},{18,160,199},{19,159,199},{20,159,198},{21,136,188},{21.33,137,172},{21.67,65,170},
            {22,47,164},{23,65,184},{24,10,154},{25,-23,143},{26,-44,136}});
        limb(shoulder,frontKnee,frontFoot,frontTip,w+.2);
        if(t>20.55&&t<22.75){
            Layer free(c);
            shift(frontFoot.x,frontFoot.y);
            rotate(track(t,{{20.55,40},{21,8},{22,157},{22.75,226}}));
            double split=window(t,20.55,21,22,22.75);
            scale(split,split);
            move(-5,-6);curve(2,-6,6,4,15,0);curve(19,3,13,6,6,5);
            curve(9,9,12,10,9,12);curve(5,12,1,7,-4,6);close();fill(opaque);
        }
        Point nearKnee=motion(t,{{11,120,163},{13,120,161},{14,127,166},{15,122,171},{17,128,181},{18,128,181},
            {19,120,179},{20,111,169},{21,114,172},{22,106,169},{23,87,166},
            {24,67,151},{25,20,147},{26,-18,136}});
        Point nearFoot=motion(t,{{11,136,201},{18,136,201},{19,129,198},{20,101,197},{21,110,197},
            {22,95,179},{23,82,181},{24,35,161},{25,-8,143},{26,-26,132}});
        Point nearTip=motion(t,{{11,150,202},{18,150,202},{19,144,202},{20,107,200},{21,119,198},
            {22,111,171},{23,95,174},{24,21,161},{25,-21,143},{26,-44,129}});
        limb(shoulder+Point{-6,1},nearKnee,nearFoot,nearTip,w+.36-.75*window(t,16.,17.,18.,19.),-1.-curl);
    }

    Point eye() const {
        const double correction=right?track(t,{{11,-1},{12,.5},{13,-1.5},{14,-1},{15,-1},
                                          {16,-2},{17,-2},{18,-2},{19,-1},{20,0},{22,-1}}):0.;
        return motion(t,{{11,128,106},{12,134,112},{13,141,117},{14,143,120},{15,145,127},
                  {16,155,136},{17,161,149},{18,161,149},{19,150,156},{20,124,159},
                  {21,98,152},{22,85,144},{23,53,139},{24,25,131},{25,-2,128},{26,-29,125}})+Point{correction,0};
    }
    void face(Point e,Point shoulder) {
        if(t>=26)return;
        const double turn=range(t,18.3,21);
        Point nose=motion(t,{{11,143,109},{12,147,115},{13,151,120},{14,157,123},
            {15,159,127},{16,165,140},{17,173,153},{18,173,153},{19,164,157},
            {20,144,161},{21,103,161},{22,69,151},{23,37,145},{24,8,137},{25,-18,135},{26,-41,130}});
        Point cheek=e+Point{-8.+turn*12.,5.-turn};
        band(shoulder,shoulder+Point{2,1},cheek,cheek,12.,13.,12.,11.5);fill(opaque);
        oval(cheek.x,cheek.y,14,11,12);fill(opaque);
        const double gaze=range(t,20,22);
        Point rear=e+Point{lerp(-15,15,gaze),-3.};
        Point high=e+Point{lerp(-6.,8.,gaze),-7.};
        double r=track(t,{{11,12},{12,14},{15,11},{17,12},{18,12},{19,8},{20,9},{21,5},{22,5},{23,4},{24,5}});
        Point top=high+Point{lerp(-5.,7.,gaze),-r};
        m(rear+Point{-3.,11.});l(rear+Point{lerp(-4.,7.,gaze),-r});
        l(rear+Point{0,1.});l(top);l(high+Point{2.,4.});l(cheek);close();fill(opaque);
        Point muzzle=nose+Point{0,4};
        oval(e.x+gaze*3,e.y,12.+turn*3.2,8.5+turn*6.,lerp(36.,-5.,turn));fill(opaque);
        band(cheek,e,mix(e,muzzle,.5),muzzle,8.,9.,6.,3.6);fill(opaque);
        oval(nose.x,nose.y,5.2,3.2,lerp(-52.,19.,turn));fill(opaque);
        if(t<18.95){
            double gap=track(t,{{11,29},{12,28},{13,22},{14,22},{15,20},{16,13},{17,6.8},{18,6.8},{19,2}});
            Point end{nose.x-track(t,{{11,10},{13,9},{15,7},{16,8},{17,5},{18,5},{19,1}}),nose.y+gap+7};
            Point corner=e+Point{-9.,9.};
            band(corner,corner+Point{-2.,gap*.89},end+Point{-8,3.},end,5.8,3.8,2.3,1.42);
            fill(opaque);round(end,1.32,opaque);
            for(double dx:{-7.,-2.}) {
                Point p=muzzle+Point{dx,0};
                double length=track(t,{{11,7},{12,5},{13,10},{14,8},{15,7},{16,6},{17,2},{18,2},{19,0}});
                poly({p+Point{-3.,-2.},p+Point{1.,length},p+Point{2.,-2.}});fill(opaque);
            }
        }
    }
    void eyes(Point e){
        if(t>=25.5)return;
        const double turn=range(t,18.,20);
        const double gain=range(t,18.1,19.5);
        const double slit=track(t,{{11,.86},{12,1},{14,1},{15,.6},{16,1},{17,1.05},{18,1.05},{19,1.15},{20,1}});
        Point far=motion(t,{{18,164,148},{19,154,151},{20,137,157},{21,108,152},{22,73,143},
                            {23,45,138},{24,16,130},{25,-11,127},{26,-40,119}});
        auto white=[&](Point at,bool second){
            Layer local(c);shift(at.x,at.y);
            if(second)scale(gain,gain);
            double a=track(t,{{11,36},{12,46},{14,42},{15,25},{16,46},{18,45},{19,36},{20,60},
                                {21,67},{22,74},{23,87},{24,80},{25,77}});
            rotate(a);
            double w=track(t,{{11,9},{12,9.9},{14,10.6},{15,9.1},{17,11.6},{18,11.6},{19,9.6},
                                 {20,9.5},{21,8.5},{22,10.5},{23,10},{24,9.8}});
            if(second)w*=track(t,{{19,.93},{20,1.},{21,1},{22,.76},{23,.59},{24,.86}});
            double h=lerp(5.*slit,track(t,{{20,6.8},{21,5.2},{22,4.9},{24,5}}),turn);
            if(second)h*=track(t,{{19,.52},{20,1.02},{21,.91},{22,.71},{23,.45},{24,.69}});
            move(-w,0);curve(-w,-h*(.84+.5*turn),w,-1.45*h,w,0);
            curve(w,1.25*h,-w,1.46*h,-w,0);close();
            fillEdge(s.flat?0xfff6d6:0xfff7d4,1.15,pen);
            double pupil=track(t,{{11,1.},{12,.19},{13,.46},{14,.2},{15,.06},{16,.14},{17,0},{18,0},
                                  {19,.1},{20,.76},{21,1.},{22,1.},{23,1.},{24,1.},{25,.9}});
            if(t>=18.8&&t<=19.3&&!second){lineTo({-6,-4},{7,-3},2.4,pen);} if(pupil>.16){
                Layer cut(c);
                oval(0,0,w,h);clip();
                double dx=lerp(.99,0.,turn);
                oval(dx*w,lerp(-.34,-.02,range(t,20,21))*h,w*.69*pupil,h*.55,0);
                fill(pen);
            }
        };
        if(t>21.&&t<22.) {
            // Near and far exchange roles during the turn. Preserve
            // screen order through the exchange so that the two pupils
            // never travel through each other.
            const double turnOut=range(t,21.,22.);
            Point first=mix({98.,152.},{73.,143.},turnOut);
            Point second=mix({108.,152.},{right?84.:85.,144.},turnOut);
            white(first,turnOut>=.5);
            white(second,turnOut<.5);
        } else {
            if(gain>.01)white(far,true);
            white(e,false);
        }
        if(t>18.48){
            Point centre=motion(t,{{18,166,163},{19,153,170},{20,130,172},{21,107,166},
                                  {22,85,159},{23,57,153},{24,31,146},{25,2,143},{26,-25,141}});
            Layer mouth(c);shift(centre.x,centre.y);
            rotate(track(t,{{19,-14},{20,0},{21,5},{23,8},{25,0}}));
            double length=track(t,{{18.48,.01},{19,6.5},{20,6.8},{21,8.4},{22,6.8},{23,7.6},{24,7.8}});
            oval(0.,0.,length+3,3.1);fill(pen);
            const double div[]={-1,-.51,.17,.75,1};
            for(int i=0;i<4;++i){
                double x=length*(div[i]+div[i+1])*.5;
                oval(x,0,length*(div[i+1]-div[i])*.44,1.81-.6*std::abs(div[i]));
                fill(0xffefc6);
            }
        }
    }
    void run(){
        Layer side(c);
        if(right){shift(track(t,{{2,473.28},{10,473.28},{11,473.5},{17,474},{18,474},{20,472.2},
                             {21,472},{22,476},{23,474},{24,472},{25,479},{26,474},{28,473},{29,471},{30,468},{31,473}}),0);scale(-1,1);}
        if(t<11) {
            Layer pale(c);
            cairo_rectangle(c,-24,0,236,270);clip();
            cats::Cat(c,s,t+2300,right).shadow();
            catchCoat();
            if(t<10.5)return;
        }
        const double x=right?-1.5:0.;
        Point hip=motion(t,{{11,74,108},{12,75,111},{13,75,115},{14,76,123.5},
            {15,77,134},{16,86,143},{17,94,145},{18,94,145},{19,92,144},{20,96,142},
            {21,102,140},{22,119,137},{23,112,144},{24,84,140},{25,65,136},
            {26,35,132},{27,5,129},{28,-14,132},{29,-44,129},{30,-70,125},{32,-134,121}});
        Point shoulder=motion(t,{{11,111,121},{12,112,126},{13,116,131},{14,127,138},
            {15,129,144},{16,137,148},{17,140,155},{18,140,155},{19,133,155},{20,120,151},
            {21,104,146},{22,87,143},{23,74,145},{24,48,135},{25,11,130},{26,-16,129},
            {27,-53,130},{28,-81,130},{30,-142,128},{32,-216,120}});
        hip.x+=x;
        double size=track(t,{{11,14},{12,13.8},{14,13},{15,14.1},{16,15.4},{17,15.5},{18,15.5},{19,16},
                            {20,17.8},{21,18.2},{22,17.6},{23,14.5},{24,13.6},{26,13.3}});
        if(!s.flat&&t<26)halo({118,205},45,4.8,0x201634,.83*(1.-range(t,24,26)));
        Point e=eye();
        Gradient fur(90,hip.y-24,102,205);
        Color base=right?0x0e0b26:0x0a0a22;
        fur.at(0,s.flat?base:(right?0x231c36:0x251d3a));
        fur.at(.29,s.flat?base:(right?0x18132e:0x15122f));fur.at(.78,base);fur.at(1,0x0d0c24);
        Layer moving(c);
        cairo_rectangle(c,-32,50,234,172);clip();
        if(t<11){
            // Overlap the narrowing pale mask. The old cut at y=100
            // erased the two eye lights on the sole intervening slot.
            double height=lerp(180.,226.,range(t,10.5,11.));
            move(-25,0);line(-25,height);
            for(int i=0;i<76;++i){
                double edge=height+7.4*std::sin(i*3.86)+3.2*std::cos(i*1.61);
                line(-23.+i*3.,edge);
            }
            line(202,0);close();clip();
        }
        silhouette([&](){
            tail(hip);feet(hip,shoulder);spine(hip,shoulder,size);
            fringe();face(e,shoulder);
        },fur,{right?1.5:-1.5,1.9},right?0xf4b483:0xc091bc,s.flat?0:.61);
        eyes(e);
    }
};
} // namespace flight
