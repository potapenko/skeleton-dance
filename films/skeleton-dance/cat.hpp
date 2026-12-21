#pragma once
#include "clock.hpp"

namespace cats {
// The eye, hip, wrists, tail and coat run on separate continuous channels.
// A mirrored model keeps the two contacts symmetric. The opening is a duet
// with different actions. The shared bounce starts on exposure 2141.
struct FelinePose {
    double f,stand,turn,grin;
    bool right;
    Point eye,back,hip,neck;
    double angle;
    FelinePose(double time,bool r):f(time),right(r) {
        stand=track(f,{{2133.65,0},{2135,.2},{2137,.55},{2139,.88},{2141,1}});
        turn=r?1.-range(f,2124,2127):0.;
        grin=r?turn:1.-range(f,2134,2136.9);
        Point start=r?Point{122.9,126.48}:Point{124.28,122.27};
        eye=motion(f,{{2110,start.x,start.y},{2134,start.x,start.y},
                      {2135,138,130.6},{2136,138,130.9},{2137,152.,142.35},
                      {2138,152.2,142.7},{2139,161,156.3},{2140,161,156.6},{2141,161.8,166.3}});
        if(r)eye.x+=track(f,{{2125,0},{2127,-6.1},{2128,2.5},{2134,2.5},
                              {2135,-1.5},{2137,-2.7},{2139,-2.},{2141,-1.9}});
        hip=motion(f,{{2134,88,169},{2135,84,172},{2137,81,171},{2139,81,165},{2141,84,163}});
        back=motion(f,{{2134,83,141},{2135,99,131},{2137,109,132.4},{2138,109,133},
                      {2139,105,139.1},{2141,103,142}});
        neck=motion(f,{{2134,101,145},{2135,112,149},{2137,125,157},{2138,126,157},
                      {2139,131,163},{2141,136,171}});
        angle=track(f,{{2110,r?-3.:0.},{2134,r?-3.:0.},{2135,9},{2138,2},{2141,11}});
        if(r && f<2128)angle=track(f,{{2125,2},{2127,-15},{2129,-3}});
    }
};

struct Cat: Brush, FelinePose {
    const Style& style;
    const Color base, sheen;
    static constexpr Color solid=0xffffff;
    Cat(cairo_t* ctx,const Style& s,double when,bool other):
        Brush(ctx),FelinePose(when,other),style(s),
        base(other?0x0e0b26:0x0a0a22),sheen(other?0x705386:0x56457e) {}

    void tail() {
        if(right) {
            double p=std::fmod(f-2110.,8.);
            if(f>=2124.)p=std::min(10.,f-2118.);
            Point root=motion(f,{{2134,83,193},{2135,82,181},{2137,79,176},
                                 {2139,77,165},{2140,77,165},{2141,80,156}});
            Point b=motion(p,{{0,59,211},{1,58,205},{2,61,187},{3,57,186},{4,53,179},
                           {5,53,194},{6,55,202},{7,56,210},{8,51,209},{9,51,214},{10,50,218}});
            Point d=motion(p,{{0,32,219},{1,36,225},{2,43,201},{3,31,197},{4,27,174},
                           {5,35,173},{6,35,193},{7,35,206},{8,32,207},{9,27,211},{10,32,217}});
            Point e=motion(p,{{0,33,193},{1,23,206},{2,30,232},{3,43,214},{4,20,197},
                           {5,11,178},{6,17,165},{7,35,177},{8,28,187},{9,24,196},{10,18,209}});
            Point c1=motion(p,{{0,24,212},{1,19,223},{2,46,226},{3,25,201},{4,14,175},
                         {5,23,167},{6,32,166},{7,37,191},{8,34,197},{9,23,201},{10,22,213}});
            Point c2=motion(p,{{0,19,198},{1,20,204},{2,45,232},{3,32,209},{4,17,194},
                         {5,13,172},{6,25,166},{7,39,181},{8,34,191},{9,23,197},{10,19,208}});
            // Close the first circle continuously. Only the second turn
            // uncoils into the lower resting position.
            const double loop=f<2118.?range(p,7.,8.):0.;
            b=mix(b,{59,211},loop);d=mix(d,{32,219},loop);
            c1=mix(c1,{24,212},loop);c2=mix(c2,{19,198},loop);e=mix(e,{33,193},loop);
            // Follow the hip into the tuck instead of leaving the base at
            // shoe height. The tip trails the change in the spine.
            double settle=range(f,2137.,2141.);
            b=motion(f,{{2134,b.x,b.y},{2135,54,211},{2137,61,197},
                        {2139,62,185},{2140,62,185},{2141,64,184}});
            const double curl=window(f,2134,2136,2138,2141);
            d=mix(d,{33,213},curl);
            c1=mix(c1,{27,213},curl);c2=mix(c2,{21,212},curl);
            d=mix(d,{50,193},settle);
            c1=mix(c1,{52,193},settle);c2=mix(c2,{40,197},settle);e=mix(e,{35,198},settle);
            Point tangent=(d-root)*.19;
            band(root,mix(root,b,.54),b-tangent,b,6.25,5.5,5.3,5.4);fill(solid);
            round(b,5.38,solid);
            band(b,b+tangent,d-(c1-d)*.53,d,5.4,5.25,5.15,5.38);fill(solid);
            round(d,5.35,solid);
            band(d,c1,c2,e,5.38,5.65,6.3,5.76);fill(solid);round(e,5.77,solid);
        }else{
            double follow=range(f,2134,2142);
            Point a=mix({74,217},{74,192},follow);
            Point b=mix({41,222},{48,199},follow);
            Point tip=mix({16,244},{41,195},follow);
            Point root=motion(f,{{2134,85,188},{2137,76,181},{2139,74,170},{2141,80,156}});
            band(root,a,b,tip,5.6,4.9,7.,5.7);fill(solid);round(tip,5,solid);
        }
    }
    void rearFeet() {
        // Far hock is visible through the space under the belly.
        if(right&&f<2136.) {
            const double bend=1.-range(f,2134.,2136.);
            oval(110.,181.,15.45*bend,9.24*bend,-37);fill(solid);
            oval(104.,199.,20.*bend,7.*bend,0);fill(solid);
        }
        Point near=motion(f,{{2134,90,173},{2135,109,178},{2137,121,181},
                             {2138,121,181},{2139,107,184},{2141,102,184}});
        Point far=near+Point{7,-2};
        Point seat=mix({86,190},{94,197},stand);
        Point hint=mix({107,190},{108,197},stand);
        // One shared thigh curves into two hocks. The two feet keep their
        // contacts even when the rump folds down against the rear ankle.
        m(hip+Point{-9,0});
        b(hip+Point{-10,12},near+Point{-9,-8},near+Point{-9,2});
        b(near+Point{-6,12},far+Point{6,10},far+Point{5,0});
        b(far+Point{6,-7},hip+Point{10,6},hip+Point{11,-5});
        b(hip+Point{10,-16},hip+Point{-6,-10},hip+Point{-9,0});
        fill(solid);
        for(int k=0;k<2;++k){
            Point knee=k?near:far;
            Point ankle=k?seat:hint;
            round(knee,6.45,solid);
            band(knee,knee+Point{-3.,10},ankle+Point{-2.,-7},ankle,
                 7.,6.2,4.4,4.3);fill(solid);
        }
        double sit=window(f,2134,2135,2138,2140.8);
        oval(108,199-4.*(1.-stand)+sit*2.45,17,6.8,-6);fill(solid);
        oval(101,201-1.*(1.-stand),15.4,7.3,-1);fill(solid);
        if(sit>0) {
            oval(92,177,18*sit,10.6*sit,9);fill(solid);
            oval(94,201,13*sit,5*sit,0);fill(solid);
        }
        if(stand<1){
            oval(92,198,19*(1-stand),7.8*(1-stand),3);fill(solid);
            Point p=mix({111,180},{95,176},stand);
            oval(p.x,p.y,15*(1-stand),10*(1-stand),-44);fill(solid);
        }
    }
    void paw(Point wrist, double theta,double fingers) {
        Layer keep(c);shift(wrist.x,wrist.y);rotate(theta);
        oval(0,0,9.1,6.8);fill(solid);
        const bool splay=right&&f<2134;
        for(int j=-1;j<=(splay?2:1);++j){
            Layer digit(c);
            rotate(splay?(j==2?115.:j*64.):j*37.);
            double reach=8+(j?8:10)*fingers;
            if(splay&&j==2)reach-=3.*fingers;
            band({4,0},{6,0},{reach-4,-1},{reach,2},3.5,3.4,2.4,.6,10);fill(solid);
        }
    }
    // The far arm sweeps across the eye. Keep the palm and four pointed
    // fingers separate. Interpolate the wrist first and rotate the fan
    // through the short arc of each gesture.
    void swing(bool near,Point& elbow,Point& wrist,
               double& angle,double& claws) {
        double p=std::fmod(f-2110.,8.);
        const double rest=range(f,2124.,2128.);
        if(f>=2124.)p=6.;
        if(near) {
            elbow=motion(p,{{0,123,126},{1,121,124},{2,117,122},{3,127,125},
                         {4,124,128},{5,136,138},{6,134,151},{7,131,139},{8,123,126}});
            wrist=motion(p,{{0,113,143},{1,99,124},{2,102,106},{3,126.3,110},
                         {4,150.64,129.36},{5,150,153},{6,139,172},{7,121,154},{8,113,143}});
            angle=track(p,{{0,76},{1,194},{2,239},{3,309},{4,359.9},
                           {5,382},{6,434},{7,445},{8,436}});
            claws=track(p,{{0,.6},{1,0},{2,.06},{3,.88},{4,1},
                            {5,1.},{6,.66},{7,.69},{8,.6}});
            if(f>=2124.){
                wrist=motion(f,{{2124,139,172},{2125,137,169},{2126,137,168},
                         {2127,134,169},{2128,133,165}});
                elbow=motion(f,{{2124,134,151},{2125,136,153},{2126,132,153},
                         {2127,130,154},{2128,130,158}});
                angle=lerp(74.,58.,rest);
            }
        }else{
            elbow=motion(p,{{0,51,130},{1,48,146},{2,55,161},{3,56,154},
                           {4,54,131},{5,59,131},{6,63,127},{7,56,123},{8,51,130}});
            wrist=motion(p,{{0,33,142},{1,42,169},{2,64,170},{3,72,153},
                           {4,60,133},{5,75.4,125.8},{6,66,108},{7,35,111},{8,33,142}});
            angle=track(p,{{0,76},{1,99},{2,-8},{3,2},{4,-26},{5,250},{6,299},
                            {7,203},{8,76}});
            claws=track(p,{{0,.34},{1,.58},{2,0.},{3,0.},{4,0.},
                            {5,.03},{6,.91},{7,.76},{8,.34}});
            if(f>=2124.){
                wrist=motion(f,{{2124,66,108},{2125,67,127},{2126,76,151},
                         {2127,79,151},{2128,79,161}});
                elbow=motion(f,{{2124,63,127},{2125,66,133},{2126,63,140},
                         {2127,68,145},{2128,68,154}});
                angle=track(f,{{2124,299},{2125,276},{2126,320},{2128,383}});
                claws*=1.-range(f,2125.,2126.);
            }
        }
    }
    void forelegs() {
        for(int k=0;k<2;++k) {
            Point shoulder=neck+Point{k?5.:-7.,-4};
            if(!right && f<2135.){
                // The elbows form two angular windows over the hips.
                const double a=range(f,2134,2135);
                if(k){
                    move(97+4*a,133);line(112+5*a,141);
                    line(128.-7*a,158.-4*a);line(113+7*a,176-10*a);
                    line(107+5*a,169-5*a);line(117+3*a,159-4*a);
                    line(102+2*a,152);close();
                }else{
                    move(98,128);curve(83+12*a,138,69+25*a,144,57.5+44*a,155);
                    line(76+39*a,182-13*a);line(84+32*a,171-9*a);
                    line(70+38*a,157);line(91+25*a,146);line(101,135);close();
                }
                fill(solid);
                if(a<.001)continue;
            }
            Point elbow=k?Point{123,159}:Point{62.5,155.6};
            Point wrist=k?Point{111,171}:Point{78,172};
            double direction=k?148:44, claws=0;
            if(right){
                swing(k,elbow,wrist,direction,claws);
                if(!k&&f<2124.){
                    // The crossing paw covers the outside corner of the eye.
                    // A gap here admits the moon through an otherwise closed arm.
                    const double span=window(std::fmod(f-2110.,8.),4.2,5.,5.12,5.85);
                    if(span>0.){
                        oval(wrist.x,wrist.y,10.35*span,10.4*span,-21);fill(solid);
                        band(wrist,wrist+Point{-6.,4.},elbow+Point{-1.,-4.},
                             elbow+Point{-5.,-5.},8.4*span,7.6*span,5.6*span,.46*span);
                        fill(solid);
                    }
                }
            }
            double reach=range(f,2133.6,2139);
            // Three paired exposures. The right cat lands first, with
            // overlapping forepaws. The left is still spreading its claws.
            const double contact=right?range(f,2138.,2139.):range(f,2140.,2141.);
            if(f>2134.) {
                auto descent=[&](Point start,Point curl,Point reachOut,Point lower,Point end) {
                    return motion(f,{{2134,start.x,start.y},{2135,curl.x,curl.y},
                        {2136,curl.x,curl.y},{2137,reachOut.x,reachOut.y},
                        {2138,reachOut.x,reachOut.y},{2139,lower.x,lower.y},
                        {2140,lower.x,lower.y},{2141,end.x,end.y}});
                };
                Point foot=k?Point{146,198}:Point{133,200};
                Point planted{k?127.:124.,184};
                if(right) {
                    wrist=k?descent(wrist,{140,171},{150,181},{151,198},foot)
                           :descent(wrist,{134,167},{134,182},{138,200},foot);
                    elbow=k?descent(elbow,{121,154},{126,168},{132,181},planted)
                           :descent(elbow,{116,152},{114,167},{121,181},planted);
                } else {
                    wrist=k?descent(wrist,{124,161},{139.6,171.7},{155,185},foot)
                           :descent(wrist,{121,160},{127,180},{134,191},foot);
                    elbow=k?descent(elbow,{118,152},{129,162},{137,174},planted)
                           :descent(elbow,{106,150},{112,163.2},{116,170},planted);
                }
            }
            claws=lerp(claws,1,reach)*(1.-contact);
            double r=lerp(right?6.65:4.85,3.85,stand)+1.66*window(f,2135,2136,2140,2141);
            // Keep the slanted gap between the two bent arms on both
            // exposures before they stretch down towards the marker.
            if(!right)r-=.43*window(f,2136.,2137.,2138.,2139.);
            if(!right && f<2135.)r*=range(f,2134.,2135.);
            const double bend=right?5.0*(1.-stand):0.;
            band(shoulder,mix(shoulder,elbow,.24)+Point{0,-bend},elbow+Point{0,-4},elbow,
                 7.,5.1,r,r);fill(solid);
            round(elbow,r,solid);
            Point control=mix(elbow,wrist,.57)+Point{double(k?1:-1)*bend*.74,-bend*.61};
            control.x-=stand*2.;
            band(elbow,mix(elbow,control,.51),control,wrist,r,r,r-.9,r);fill(solid);
            if(contact<1.) {
                Layer keep(c);shift(wrist.x,wrist.y);
                double grasp=(1.-.9*contact)*(right?1.:range(f,2134,2135.));
                scale(grasp,grasp);
                double angle=lerp(direction,k?47.:72.,reach);
                const double fold=range(f,2134.,2135.);
                const double curlAngle=right?(k?44.:68.):(k?83.:74.);
                paw({0,0},lerp(angle,curlAngle,fold),lerp(claws,.59,fold));
            }
            if(contact>0) {
                oval(wrist.x+5*contact,wrist.y+1,(12+2*stand)*contact,6.75*contact,-7);fill(solid);
            }
        }
    }
    void torso() {
        double lifted=1.-stand;
        double tuck=window(f,2134.,2135.3,2138.,2141.);
        if(tuck>.001){
            Layer brace(c);
            double a=window(f,2134,2137,2138,2140.9);
            shift(91,174);scale(.22+.78*a,.52+.48*a);
            move(-16,8);curve(-14,20,22,16,28,7);line(23,-2);
            curve(16,0,-4,-7,-10,-6);close();fill(solid);
        }
        // The brace above consumes its own path. Start the back here so
        // the curve still has its hip origin throughout the crouch.
        m(hip+Point{-9,1});
        b({hip.x-10-6*lifted+8*tuck,back.y+8+tuck*13.},{back.x-14,back.y-2+3*tuck},back);
        b(back+Point{14,-1},neck+Point{-12,-22},neck+Point{12,-13});
        b(neck+Point{20,-4},neck+Point{9,13},neck+Point{-6,8});
        Point hollow={hip.x+13,hip.y+2};
        b({neck.x-12,neck.y+5},{back.x+1,back.y+28},hollow);
        b(hollow+Point{-4,3},hip+Point{-2,13},hip+Point{-9,1});
        close();fill(solid);
        if(lifted>.001) {
            oval(94,166,20.6*std::sqrt(lifted),32*std::sqrt(lifted),7);fill(solid);
            if(!right&&f<2135.){
                Layer hips(c);
                double pose=1.-range(f,2134,2135);
                shift(94,180);scale(pose,pose);shift(-94,-180);
                move(76,152);line(106,143);line(115,155);
                curve(111,164,116,165,121,170);
                curve(129,177,121,185,116,192);
                curve(124,194,128,197,125,201);
                curve(121,210,94,207,80,206);
                curve(67,201,70,171,76,152);close();fill(solid);
            }
        }
        if(stand>.8) {
            for(int k=8;k<12;++k){
                double q=k/11.;
                double x=back.x-23+q*57, y=back.y+4+18*std::pow(q-.34,2)+lifted*9;
                band({x+4,y+8},{x,y+3},{x-1.06,y-1.3},{x-1.78,y-2},4.4,3.1,1.3,.04,10);
                fill(solid);
            }
        }
        if(stand>.6){
            double v=range(stand,.6,.99);
            for(Point d:{Point{-5,2},Point{14,3},Point{22,6}}) {
                Point p=back+d;
                m(p+Point{4,5});l(p+Point{-4*v,-4*v});
                l(p+Point{10,4});close();fill(solid);
            }
        }
    }
    // A pose is described by landmarks on the original camera. In the
    // held taunt the near ear points back and the other points up. Their
    // roots are part of the head. Both tips follow the turn into the tuck.
    void sideSilhouette() {
        Layer keep(c);shift(eye.x,eye.y);rotate(angle);
        const double tuck=range(f,2134.,2135.);
        const double foldEar=range(f,2136.,2137.);
        const double pin=range(f,2138.,2141.);
        const double change=right?1.:0.;
        const double longNose=range(f,2134,2135);
        const double noseX=13.75+3.35*longNose+change*2.4*(1.-tuck);
        double height=6.+1.45*right-1.33*pin;
        // Tips move relative to the rotating eye. The near ear starts
        // almost horizontal, then pivots upright as the shoulders roll.
        Point tip=right
            ?motion(f,{{2134,-38.6,-11.8},{2135,-38.4,-2.9},{2136,-38.2,-3.},
                       {2137,-34.6,-11.9},{2138,-34.6,-11.9},{2140,-28.,-9.},{2141,-26.,-10.}})
            :motion(f,{{2134,-41.,-7.1},{2135,-38.4,-10.7},{2136,-38.4,-10.7},
                       {2137,-30.8,-20.7},{2138,-30.8,-20.7},{2139,-29.,-17.8},
                       {2140,-29.,-17.8},{2141,-26.,-12.}});
        Point up=right
            ?motion(f,{{2134,-20.6,-18.5},{2135,-22.7,-10.8},{2136,-22.7,-10.8},
                       {2137,-21.,-14.8},{2138,-21.,-14.8},{2139,-23.,-15.},
                       {2140,-23.,-15.},{2141,-17.,-14.}})
            :motion(f,{{2134,-22.1,-19.3},{2135,-21.4,-16.4},{2136,-21.4,-16.4},
                       {2137,-19.1,-20.4},{2138,-19.1,-20.4},{2139,-19.6,-19.7},
                       {2140,-19.6,-19.7},{2141,-16.,-16.}});
        Point root{-29.+tuck*3.2,-2.9+2.*change+.5*tuck};
        const double folded=range(f,2135.,2137.)*(1.-range(f,2139,2141));
        Point notch{up.x+6.6-2.9*foldEar,-11.4-1.3*foldEar};
        m(root);
        b(root+Point{-4.+2.*foldEar,-.4},tip+Point{.2,3.2},tip+Point{0.,1.1});
        b(tip+Point{-.7,-.12},tip+Point{2.,-.3},mix(tip,notch,.24)+Point{0,-.55});
        b(mix(tip,notch,.45)+Point{0,-.51},notch+Point{-5.,.4},notch);
        b(notch+Point{-1.6,-1.9},up+Point{-1.9,-.1},up);
        curve(up.x+2.3,up.y-.63,-4.4,-13.,1.6,-10.);
        curve(9.3,-4.,9.24,.03,7.24,height+2.);
        curve(8.3,height+1.9,noseX-.2,height-2.3-2.34*tuck,noseX,height+.2-1.2*tuck);
        curve(noseX+.78,height+4.,10.3,height+6.4,5.1,height+6.8);
        curve(1.35,18.,-2.5,21.,-11.,21.-3.4*folded);
        curve(-21.6,22.-3.9*folded,-34.,11.,root.x,root.y);close();fill(solid);
    }
    void profile() {
        Layer keep(c);shift(eye.x,eye.y);rotate(angle);
        const double reach=range(f,2134,2135);
        if(!style.flat)halo({.3,.9},12,14,0xffb966,.14);
        {
            Layer lid(c);
            shift(.24, .28);
            scale(.947+.312*reach+.15*right*(1.-reach),.963+.135*reach);
            move(-4.42,-7.96);curve(-1.8,-6.89,4.2,-2.84,5.22,-.98);
            curve(5.29,1.75,4.36,4.2,4.45,6.61);
            curve(-1.24,6.44,-5.,3.2,-4.42,-7.96);close();
            Gradient iris(-4,-6,3,7);iris.at(0,0xfffdf1);iris.at(.68,0xfff3b6);iris.at(1,0xffbf61);
            if(style.flat)fill(0xffedaa);else fillEdge(iris,.56,pen);
            move(4.6,-1.8);curve(3.78,-.25,3.35,4.2,4.28,6.58);
            line(5.25,6.37);line(5.48,.86);close();fill(pen);
        }
        if(grin>0.001&&!right) {
            Layer smile(c);shift(-10.51+3.1*reach,10.34+4.4*reach);
            rotate(-32.*reach);scale(1.,.01+(.99-.18*reach)*grin);
            move(-8.31,-1.43);line(-5.91,-5.3);
            curve(-2.26,-2.44,2.94,.82,7.58,3.31);
            curve(1.3,4.52,-3.6,1.42,-8.31,-1.43);close();fill(0xffeac0);
            lineTo({-2.72,-3.6},{-5.09,.97},1.06,pen);
            lineTo({.81,-1.21},{-2.0,2.51},1.08,pen);
        }
    }
    // The last swing hands the expression to the side view. The far eye
    // narrows to one sliver before the bridge of the nose covers it.
    void turnAside(bool features) {
        auto p=[&](double a,double b,double d,double e,double g) {
            return track(f,{{2124,a},{2125,b},{2126,d},{2127,e},{2128,g}});
        };
        double yaw=range(f,2124.,2128.);
        Point eyeA{p(97.,107.,113.,115.5,122.8),p(127.,129.,128.,127.5,126.6)};
        Point earA{p(87,84,86,86,85.5),p(113,117,117,117,118.9)};
        Point high{p(100,101,103,103,102.6),p(111,111,110.6,110,108.3)};
        double a=p(86.,86.,90.,91.,94.);
        double r=p(119.,124.,126.,128.,131.);
        double end=p(119.,126.,134.,135.,139.);
        double ny=p(132,131,127,130,132);
        if(!features){
            move(a,134);curve(a-1.5,132,a-2.,123,a,122);
            l(earA+Point{.06,1});l(earA);
            curve(earA.x+7.,earA.y+5.-6*yaw,98,122-6*yaw,high.x+4.,high.y+7.);
            l(high);curve(high.x+3,high.y-.4,r,117,r,ny+2.7);
            if(end-r>.001){
                curve(r+1,ny+2.7,end-2,ny-2.5,end,ny+.2);
                curve(end+1,ny+3.,end-3,ny+7.,r-.67,ny+6.);
            }
            curve(r-3.,145.5,r-4.,148.,105.,148.);curve(a,148.,a-2,140.,a,134.);
            close();fill(solid);
            return;
        }
        {
            Layer local(c);shift(eyeA.x,eyeA.y);rotate(p(9,24,39,48,53));
            double rx=p(7.6,8.38,7.6,8.,7.4),ry=p(3.96,6.21,4.4,5.17,4.61);
            scale(rx,ry);
            move(-1,0);curve(-.97,-.77,-.57,-1.,.12,-1.);
            curve(.78,-1.,1.,-.65,1.,.08);
            curve(.72,.98,-.88,1.59,-1.,0.);close();fill(0xfff3c7);
            if(f<2127.){
                move(-1,.25);curve(-.42,-.29,.42,-.29,1,.32);
                stroke(.21,pen,1.-range(f,2126.,2127.));
            }
        }
        if(f<2127.8){
            Layer lid(c);
            double w=p(5.25,1.65,.84,.63,0.);
            shift(p(111,118,122,124,128),p(126,127,128,127.8,127));
            rotate(p(-15,-13,-7,-5,0));
            oval(0,0,w,4.31);fill(0xffeecd);
            if(f<2124.98)lineTo({-w,0},{w,0},1.,pen,1.-range(f,2124,2125));
        }
        double width=p(10,6.7,7.7,4.3,0);
        if(width>.15) {
            Layer teeth(c);
            shift(p(105,105,109,115,117),p(140.,141.,140.,142.,142.));
            rotate(-5.);scale(width/10.,p(.86,.92,1.,.57,.13));
            move(-10,-1.5);curve(-3,-1.,3,-2.,10,-1.);
            curve(9,3.,-7.,3.,-10,-1.5);close();fill(0xffefcc);
            for(double x:{-3.,3.6})lineTo({x,-2.},{x+.94,2.8},1.,pen);
        }
    }
    // Per-drawing facial landmarks on the local (reflected) camera. The arm
    // crosses the far eye on the fifth beat. It opens again on the recovery.
    void front(bool features) {
        const double beat=std::fmod(std::min(f,2124.)-2110.,8.);
        Point earA=motion(beat,{{0,76,109},{1,79,107},{2,79,109},{3,72,108},{4,74,107},
            {5,81,107},{6,87,114},{7,79,109},{8,76,109}});
        Point earB=motion(beat,{{0,109,113},{1,100,108},{2,95,106},{3,102,109},{4,104,107},
            {5,109,108},{6,101,111},{7,111,107},{8,109,113}});
        Point a=motion(beat,{{0,84,122.5},{1,76.6,125},{2,70,126.1},{3,78,125},{4,84.7,122.7},
             {5,88.1,124},{6,97.7,127.3},{7,91.8,123.2},{8,84,122.5}});
        Point b=motion(beat,{{0,98.6,122},{1,88.3,125},{2,86.6,125.6},{3,91.8,124.5},
             {4,98.5,123.5},{5,103.3,124.9},{6,111.5,126.2},{7,106.3,123.1},{8,98.6,122}});
        Point smile=motion(beat,{{0,90.,137.4},{1,87.,139},{2,80.6,141.6},{3,88.,136.3},
             {4,90.5,135.1},{5,96.,139.5},{6,105.,141.1},{7,97.,136.5},{8,90.,137.4}});
        Point axis=mix(a,b,.5);
        if(!features) {
            // There is a full mass behind each ear. Constrain their bases
            // to opposite sides of the brow when the near paw hides a tip.
            Point left{axis.x-18.4,axis.y+4.};
            Point rightEdge{axis.x+18.9,axis.y+4.};
            Point top{axis.x,axis.y-7.86};
            earA.x=std::clamp(earA.x,axis.x-24.,axis.x-10.);
            earA.y=std::min(earA.y,axis.y-8.6);
            earB.x=std::max(earB.x,axis.x+10.55);
            earB.y=std::min(earB.y,axis.y-10.);
            Point socket{axis.x-15.6,axis.y-4.};
            m(left);
            Brush::b(left+Point{-.65,-4.6},socket+Point{-3.,1.},socket);
            Brush::b(mix(socket,earA,.3),earA+Point{-1.,.42},earA);
            Brush::b(earA+Point{.54,-.31},top+Point{-8.,3.1},top+Point{-7.,.6});
            Brush::b(top+Point{-3.,-.5},top+Point{3.9,0},top+Point{8.3,.55});
            Brush::b(top+Point{9.,.2},earB+Point{-1.35,-.58},earB);
            Brush::b(earB+Point{.9,1.3},axis+Point{15.03,-5.},axis+Point{16.4,-3.1});
            Brush::b(axis+Point{18.8,-.93},rightEdge+Point{.7,-3.},rightEdge);
            Brush::b(rightEdge+Point{0.,10.},smile+Point{13.,9.},smile+Point{0.,9.});
            Brush::b(smile+Point{-13.,9.},left+Point{-2.,8.},left);
            close();fill(solid);
            return;
        }
        auto slit=[&](Point e,double w,double h,double slope) {
            if(w<.5)return;
            Layer lid(c);shift(e.x,e.y);rotate(slope);scale(w/7.,h/4.);
            move(-6.92,.3);curve(-5.12,-5.94,4.6,-5.3,7.,.55);
            curve(5.,5.4,-6.,4.9,-6.92,.3);close();fill(0xfff0c5);
            move(-6.9,-.1);curve(-3.4,-2.25,3.2,-1.31,7.3,.26);stroke(1.03,pen);
        };
        double closeFar=window(beat,4.15,5.,5.1,5.78);
        double glance=track(beat,{{0,8},{1,23},{2,21},{3,44},{4,39},{5,33},{6,12},{7,28},{8,8}});
        slit(a,6.93*(1.-closeFar),4.25,glance);
        const double farWidth=track(beat,{{0,6.6},{1,5.25},{2,8.2},{3,7.9},{4,7.2},{5,8.55},
                                     {6,5.35},{7,5.56},{8,6.6}});
        slit(b,farWidth,4.23,-glance*.86);
        Layer teeth(c);shift(smile.x,smile.y);
        rotate(track(beat,{{0,-3},{1,6},{2,8},{3,-1},{4,-6},{5,5},{6,-7},{7,7},{8,-3}}));
        move(-11,1.45);curve(-6,-4.2,7,-4.8,10.5,1.27);
        curve(5.1,3.18,-8.,3.18,-11,1.45);fill(0xffefcc);
        for(double x:{-3.15,3.4})lineTo({x,-3.7},{x+1.2,3},1.15,base);
    }
    void shadow(){
        if(style.flat)return;
        halo({118,205},40,4.5,0x221632,.7);
        halo({143,203},19.,4.,0x3a2842,stand*.74);
    }
    void darkCat(){
        // Group the interlocking body pieces before applying the rim.
        // Only the outside of the union catches the key light.
        Gradient fur(84,back.y-3,102,204);
        fur.at(0,style.flat?base:(right?0x2a2241:0x292044));
        fur.at(.3,style.flat?base:(right?0x18132e:0x15122f));
        fur.at(.72,base);fur.at(1,style.flat?base:0x0d0c24);
        const double sign=style.fromRight()==right ? 1.:-1.;
        silhouette([&]{
            tail();rearFeet();torso();forelegs();
            if(right&&f>=2124.&&f<2128.)turnAside(false);
            else if(turn>.01)front(false);else sideSilhouette();
        },fur,{.7*sign,.82},right?0xf5bfb1:0xcab6ee,style.flat?0.:.87);
        if(right&&f>=2124.&&f<2128.)turnAside(true);
        else if(turn>.01)front(true);else profile();
        if(!style.flat&&stand>.95) {
            move(90,199);curve(91,194,93,190,94,185);stroke(1.,sheen,.25);
            move(130,201);curve(135,195,140,198,143,197);stroke(.83,sheen,.4);
        }
    }
    void perform();
};
} // namespace cats
