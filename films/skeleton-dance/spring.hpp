#pragma once
#include "clock.hpp"

namespace cats {

// The repeated arch uses five distinct poses. The values below are readings
// of the same anatomical landmarks over several cycles of the owner's scan.
// The two cats have different eyelid shapes and do not share a face transform.
struct Spring: Brush {
    const Style& style;
    const bool right;
    const double f,level,watch,lift,gasp;
    static constexpr Color solid=0xffffff;
    static double phase(double t) {
        if(t<=2151)return 0.;
        if(t<2153)return track(t,{{2151,0},{2152,1.},{2153,2.}});
        if(t>=2253.)return 4.;
        double q=std::fmod(t-2149,16.);
        return track(q,{{0,0},{.95,.04},{2,.96},{3,1.14},{4,2.},{5,2.12},
            {6,2.97},{7,3.10},{8,4.},{9,3.962},{10,3.05},{11,2.86},
            {12,2.},{13,1.87},{14,1.02},{15,.84},{16,0}});
    }
    Spring(cairo_t* c,const Style& s,double t,bool side):
        Brush(c),style(s),right(side),f(t),level(phase(t)),
        watch(range(t,2254.,2256.)),
        lift(track(t,{{2265,0},{2267,.1},{2269,.36},{2271,.72},{2273.6,1}})),
        gasp(track(t,{{2265,0},{2266,.24},{2267,.51},{2270,.92},{2272.8,1}})){}
    double k(double a,double b,double d,double e,double g) const {
        return track(level,{{0,a},{1,b},{2,d},{3,e},{4,g}});
    }
    Point eye() const {
        if(f>2254.) {
            Point v=motion(f,{{2254,166.5,138.65},{2255,160.,138.1},{2256,155.1,136.},
                       {2265,155.1,136.},{2266,154.,135.},{2267,152.,133.},
                       {2268,147.8,131.},{2269,145.6,127.2},{2270,142,121.5},
                       {2271,139.9,118.5},{2272,132.9,111.6},{2273.7,126.8,107.3}});
            return right?v+Point{-2.-.53*watch,.9+.40*watch-.8*lift}:v;
        }
        if(right)return {k(159.9,159.95,164,163.25,164.45),k(166.95,162.4,156.,149.5,139.55)};
        return {k(161.8,163.4,166.12,166.0,166.4),k(166.3,162.5,156.7,149.2,138.6)};
    }
    void tail() {
        const double rise=phase(f-.52)/4.;
        Point end{right?35.:41.,198.+2.7*rise};
        Point root{k(80,81,83,84,85),k(156,155,151,146,141)};
        root=root+Point{-9*watch-9*lift,10*watch-40*lift};
        Point c1=mix({root.x-8,176.-11*rise},{62,174},watch);
        Point c2=mix({61,195.-2*rise},{45,187},watch);
        end=mix(end,{20,189},watch);
        double riseTail=range(f,2265,2273.6);
        end=mix(end,{-29,76},riseTail);
        c1=mix(c1,{37,101},riseTail);
        c2=mix(c2,{3,102},riseTail);
        double width=5.45+6*range(f,2265,2269);
        band(root,c1,c2,end,6.2,5.+lift*4,width+1,width,30);
        fill(solid);round(end,width,solid);
        if(gasp>0) {
            for(int j=0;j<15;++j){
                double t=(j+1)/16.,r=1.-t;
                Point p=root*(r*r*r)+c1*(3*t*r*r)+c2*(3*t*t*r)+end*(t*t*t);
                double sign=j%2?1.:-1.;
                m(p);l(p+Point{-12*gasp,sign*(width+4*gasp)});
                l(p+Point{9,sign*width*.48});close();fill(solid);
            }
        }
    }
    void hind() {
        // Curved heel and two differently shaped, planted feet. The hole
        // under the bent knee grows as the hips rise.
        const double x=k(70.7,74.3,75.4,75.4,77.2)-watch*7.-lift*12.;
        const double y=k(164,162,158,153,149)+5.*watch-41.*lift;
        const double a=k(102.,105.,105.,104.,102.)-watch*4.-lift*21.;
        const double b=k(166.6,162.,157.3,151.,148.3)+watch*9.-lift*42.;
        const double knee=k(182.,176.,174.,167.,165.)+watch*11.-lift*15.;
        const double hx=k(84.,87.,87.,87.,86.)-lift*5.;
        move(x,y-2.5);
        curve(x+4,y-18,a-11,b-15,a+1,b-4.);
        curve(a-2,b+1.6,114.-16*lift,knee-12.,117.2-.67*level-3*watch-14*lift,knee-.5);
        curve(119.-level-3*watch-14*lift,knee+6.,112.-18*lift,knee+6,111.-6*lift,188.8);
        curve(110.,192.1,110.,194.8,114.,195.2);
        curve(118.,192.5,124.,192.2,126.7,195.8);
        curve(130.2,202.,118.1,205.,109.1,205.1);
        curve(104,203.,101.,197.5,k(99.,100.,101.7,101.3,101.),194.);
        line(k(98.,98.,100.,100.,100.),k(195.,193.,190.,188.,184.3));
        curve(hx+10.,194.,hx+11.,196.,hx+13.,198.8);
        curve(106.,198.2,114.,196.5,117.5,200.2);
        curve(122.3,207.6,111.8,209.,101.,209.);
        curve(91.,209.,hx-2,207.,hx-1.,199.);
        curve(hx-2.,190.,hx+5.-4*lift,186.-12*lift,k(90.,91.7,92.,91.,89.)-12*lift,knee+1);
        curve(90.-17*lift,knee-7,x-1.,y+10,x,y-2.5);close();fill(solid);
    }
    void body() {
        double x=k(70.,73.,75.2,75.,77.)-watch*7.-lift*12.;
        double y=k(164.,160.,158.,153.,148.)+watch*6.-lift*41.;
        double top=k(142.,137.,132.,125.,119.)+watch*13.-lift*42.;
        double peak=k(103,108,109,109,112)-watch*10.-lift*23.;
        double chest=k(123,128,130,132,134)-watch*8.-lift*16.;
        double belly=k(169,163,157.,151.,147.)+watch*10.-lift*45.;
        double heart=k(178.,171.,166.,161.,152.)+watch*15.-lift*30.;
        double recoil=watch*8.+lift*22.;
        // The ridge continues through uneven sprigs of hair into the rear ear.
        move(x,y+1);
        curve(x-.3,y-16.,peak-18.,top+.3,peak-4,top);
        line(peak-3,top-1.25);line(peak+5.,top+.2);line(peak+4,top-2.);
        curve(peak+10.,top-.1,peak+11.,top+1.4,peak+16.,top+2.1);
        line(peak+15.,top+.15);
        curve(peak+19.,top+2.,134-recoil,top+4.6,141.-recoil,top+13.7);
        line(139.8-recoil,top+9);line(150.-recoil,top+17.8);line(150.-recoil,heart+.1);
        line(chest,heart+1.4);
        curve(chest-7.,heart-2,111.-recoil,belly-.8,104.-recoil,belly);
        curve(93.-recoil,belly+3.,x+2.,y+4,x,y+1);close();fill(solid);
        if(f>2265){
            for(int i=0;i<18;++i){
                double t=i/17.,p=range(f,2265.1+2.*t,2268.+t);
                double z=3.+p*(9.+4.2*lift*lift+4*std::sin(9*i)+4*std::cos(2*i));
                double dx=66.*(t-.4);
                Point foot{peak+dx,top+8.+dx*dx*.009};
                band(foot,foot+Point{-4,-3},foot+Point{-z*.41,-z},
                     foot+Point{-(1.43-t)*z,-z*1.44},4.,3.,1.56,.15,9);fill(solid);
            }
        }
    }
    void fore() {
        // The opening is defined by two independent curved strokes.
        // On the way down the elbows fold together, the shoes never slide.
        double y=k(173.,168.,163.,155.,147.)+9.*watch-37.*lift;
        double a=k(118.,121.,124.,127.5,129.8)-7.*watch-12.*lift;
        double b=k(115.,119.,123.,124.,129.5)-.9*watch-10.*lift;
        double l=k(125.,132.,136.6,137.65,140.1)-7.*watch-11.*lift;
        double r=k(136.,140.,145.,145.7,147.8)-7.*watch-11.*lift;
        move(l+2.-11*lift,y);curve(l,y+10.,l-1.+6*watch,186.,k(135.,138.,141.,141.,141.),199.);
        line(k(146.,147.,151.,150.,149.),199.);
        curve(r+5*watch,188.,r-.64,174.-11*lift,r+1.-11*lift,y);close();fill(solid);
        move(k(120.,126.,129.7,130.,129.)-9*watch-18*lift,y);
        curve(a,y+6,b,187.,k(124.,125.,127.,127.,129.),199.);
        line(k(139.,136.,137.,136.,138.),201.);
        curve(k(130.,131.,133.,134.,138.)-10*lift,187.,k(130.,128.,133.,136.,137.8)-7*watch-12*lift,
              y+9.,k(138.,137.,139.,139.,137.5)-9*watch-18*lift,y);close();fill(solid);
        // The last held dark drawing has two bristling sleeves. Give
        // them weight before the empty coat pulls away from the ankles.
        const double fright=range(f,2271.58,2273.);
        if(fright>0.) {
            // Grow the sleeve along the existing arm. A separate diagonal
            // at the start of the lift reads as a third foreleg.
            double x=lerp(119,110,fright);
            band({x,127.},{x+7,154.},{135,178},{139,196},
                 6.3*fright,10.1*fright,10.4*fright,7.3*fright);fill(solid);
            band({80,125},{83,154},{93,182},{92,199},
                 9*fright,12*fright,10.3*fright,9*fright);fill(solid);
            for(int j=0;j<13;++j){
                double y=130.+j*4.5;
                for(double side:{-1.,1.}){
                    double reach=(7.1+3.8*std::abs(std::sin(j*2.1)))*range(fright,.28,1.);
                    double sx=lerp(x,139.,(y-127)/69.);
                    move(sx,y-9.);
                    line(sx+side*reach+3.,y+9.);line(sx,y);close();fill(solid);
                    move(86.,y-10.);line(86.+side*reach+1.7,y+9.);line(86.,y);close();fill(solid);
                }
            }
        }
        oval(152.-level*.43,198.85,11.45,5.78,-11);fill(solid);
        oval(141.,202.25,14.,5.96,1.4);fill(solid);
        oval(133.,199.,5.4,4.9);fill(solid);
    }
    void cheek() {
        Point e=eye();Layer local(c);shift(e.x,e.y);
        double nose=k(8.95,5.54,3.95,3.93,5.25)-watch*3.1-lift;
        double chin=k(25.1,22.,21.,21.6,22.3)+lift*17.;
        double tip=k(right?15.4:16.85,16.,15.2,16.35,16.1)+2.65*watch;
        double outer=k(8.25,8.34,7.35,7.56,7.8)+2.3*watch;
        // Both ears and nose are part of the ink contour. Preserve the
        // hooked bridge and concave transition at the tip of the muzzle.
        move(-37.,-6.);
        line(-27.,-6);line(-29.,-12.7);
        curve(-26.,-14.,-25.6,-8,-20.2,-7.8);
        line(-26.4,-18.1);curve(-23.2,-20.6,-22.,-10.6,-13.,-11.9);
        line(-6.6,-12.+4*watch);line(-11.5,-17.25+.9*watch);
        curve(-10.,-18.7,-5.1,-13.+3.*watch,3.7,-7.75+1.88*watch);
        curve(outer-1.7,-6.+1.5*watch,outer,-1.2,outer,nose-1.5+3.4*watch);
        curve(outer+4.,nose-5.3,tip-1.1,nose-4.3-4*watch,tip,nose-.6-2*watch);
        curve(tip+.28,nose+1.6+3*watch,tip-4.,nose+5.35,outer+.26,nose+6.1);
        if(gasp>0.){
            double straighten=range(f,2270.,2273.);
            Point tipOfJaw{outer-2.-gasp*6.-3.*straighten,chin-5.};
            curve(outer-20*gasp+11*straighten,nose+5.,outer-22*gasp+10*straighten,
                  chin+.1,tipOfJaw.x,tipOfJaw.y);
            curve(tipOfJaw.x+3,chin+1.,-3,chin+2.1,-11.,chin-1.4);
        }else curve(outer-2.45,chin-2.2,-3.8,chin+1.0,-12.3,chin-.94);
        curve(-17.,chin-1.8,-20.9,chin-7.4-6*lift,-26.,chin-8.5-15*lift);
        curve(-31.,chin-9.-22*lift,-36.,chin-10.-26*lift,-37.,-6);
        close();fill(solid);
        if(gasp>.08){
            double fang=range(gasp,.08,.82);
            move(6,6);line(6,7+fang*5);line(10,8);
            line(12,7+fang*4);line(15,4);close();fill(solid);
        }
    }
    void features() {
        Point e=eye();Layer local(c);shift(e.x,e.y);
        // On the upstroke the dark lid catches up after the shoulders.
        // Use the same delay on every cycle, including in-between poses.
        const double q=std::fmod(f-2149.,16.);
        if(f>=2153. && f<2253. && !right)shift(0.,.99*window(q,4.,5.,5.17,6.));
        double lid=right?k(.85,.86,.66,.88,.87):k(.86,.96,.81,.84,.82);
        double height=right?k(.96,.96,.89,.965,.965):.965;
        scale(lerp(lid,1.29,watch),height-.04*watch-.16*std::sin(pi*lift));
        // The pupil touches the outer lid. Its edge is read from the
        // bright opening and the adjoining poses, never a floating dot.
        double outer=k(4.78,5.,5.02,5.17,5.53);
        double tilt=k(-4.3,-4.27,-3.9,-4.45,-4.3);
        if(!style.flat)halo({.5,1.},10.3,12.6,0xffbf66,.125);
        double start=tilt-1.26*watch;
        move(start,-7.59);
        curve(-1.,-6.4,outer,-3.8,outer+.32,-1.1);
        curve(outer+.87,1.4,outer+.2+1.5*watch,5.,outer-.65+1.9*watch,7.52);
        curve(-3.2+watch*1.75,6.4,start-1.3+3.8*watch,.85,start,-7.59);close();
        Gradient light(-2,-6,3,7);light.at(0,0xfffced);light.at(.62,0xfff2c6);light.at(1,0xffcf7c);
        if(style.flat)fill(0xffecbc);else fillEdge(light,.62,pen);
        move(outer+.03-1.31*watch,-2.15-2.04*watch);
        curve(outer-1.24,-.36,outer-1.51+1.21*watch,4.7,outer-.63+2.04*watch,7.92);
        line(outer+2.8,6.);line(outer+1.3,.1);close();fill(pen);
    }
    void draw() {
        tail();
        {
            Layer hold(c);
            if(right)shift(-1.9,0.);
            hind();body();fore();
        }
        cheek();
    }
    void paint() {
        Layer local(c);
        if(right){shift(471,0);scale(-1,1);}
        // The right actor is mirrored about x=471 in a 488-unit aperture.
        // Include the top of the bristling back and all of the camera edge.
        cairo_rectangle(c,-26,0,224,221);clip();
        if(!style.flat){
            halo({116,205},42,4.6,0x221632,.7);
            halo({146,203},20,4.,0x3a2842,.74);
        }
        double y=k(141,137,132,124,118)+watch*13.-lift*42.;
        Color base=right?0x0e0b26:0x0a0a22;
        Gradient fur(84,y-3,102,204);
        fur.at(0,style.flat?base:(right?0x2a2241:0x292044));
        fur.at(.3,style.flat?base:(right?0x18132e:0x15122f));
        fur.at(.72,base);fur.at(1,style.flat?base:0x0d0c24);
        double sign=style.fromRight()==right ?1.:-1.;
        silhouette([&]{draw();},fur,{.7*sign,.82},right?0xf5bfb1:0xcab6ee,style.flat?0.:.87);
        features();
    }
};
} // namespace cats
