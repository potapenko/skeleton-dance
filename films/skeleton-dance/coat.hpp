#pragma once
#include "cat.hpp"
#include "spring.hpp"
#include "../../engine/tufts.hpp"
namespace cats {

// The last gag has two bodies per performer. The startled, pale cat keeps
// its feet fixed as the black coat travels up, snags and begins to drop.
struct Fright: Brush {
    const Style& s;
    double f;
    bool right;
    Fright(cairo_t *c,const Style& s,double f,bool right):Brush(c),s(s),f(f),right(right){}
    void paleCat() {
        // The exposed body is a second pose with four narrow legs. Two back
        // limbs terminate behind the near pair. Preserve the open air below
        // the jaw and the dogleg at each wrist, including the tiny rear hock.
        Gradient coat(60,94,122,204);
        coat.at(0,0xfffae2);coat.at(.33,0xffedc8);coat.at(.65,0xffefca);
        coat.at(.87,0xddd4be);coat.at(1,0xfff1d3);
        Gradient away(68,106,136,197);
        away.at(0,0xf0dfbf);away.at(.45,0xf7e6c6);
        away.at(.8,0xcfccb9);away.at(1,0xffebc8);
        auto paintPart=[&](bool far=false){
            if(s.flat)fillEdge(0xffefd0,1.38,pen);
            else fillEdge(far?away:coat,1.38,pen);
        };
        // Far hind paw, high heel and ankle.
        move(70.4,114);curve(74,117.1,82.5,130.1,85.8,138);
        curve(91.8,148,91,156,94.5,166.2);
        curve(96.4,173.2,99.6,186,109.1,194.4);
        curve(115.2,194.7,122.2,191.5,126.9,195.9);
        curve(131.3,201.2,122.1,203,113.4,203);
        curve(107.2,203,104.5,199.1,102.3,194.9);
        curve(95.6,186,91.2,171.2,89.8,164.4);
        curve(86,145.1,77.7,134.7,69.4,124.2);close();paintPart(true);
        // Far front paw. Its forearm bends twice on the way down to the cap.
        move(115.8,130);curve(121.8,134.9,123.2,144.8,128.5,149.8);
        curve(131,153.7,135.1,154.7,134.3,158.1);
        curve(140,169.9,145.6,183.9,151.4,194.6);
        curve(156.1,193.9,164.5,194.2,163.6,198.7);
        curve(162.7,202.9,153.1,202.5,147.2,201.5);
        curve(143.1,191.1,136.4,173.3,131.4,164.3);
        curve(130.8,161.1,126.4,160.4,126.8,156.4);
        curve(122.2,148.6,116.1,141.8,111.7,135);close();paintPart(true);
        // Near contour. Keep the irregular tufts in the outside curve,
        // instead of painting a smooth oval and drawing marks over it.
        move(-9,86.8);curve(17.2,97.7,41.2,112.5,58.7,118.6);
        curve(58.6,110.4,59.6,105.5,62.1,102.1);
        line(60,99.7);line(63.4,100.5);
        curve(66,96.1,70.7,94,73.4,94.3);line(74.6,95.6);line(75.5,93.1);
        curve(77.1,92.5,80.5,92.8,82.5,93.2);line(83.8,89.2);line(85.5,94.1);
        line(91.2,96);line(94.8,93.5);line(93.7,97.5);
        curve(99,101.1,104.9,102.7,108.7,111);
        line(107.3,105.2);line(111.3,109.1);line(113.5,104.5);
        curve(115.3,100.7,114.4,98.3,114,96.6);
        line(118.5,101.5);
        curve(124.5,98.8,132,104.5,136.5,111.8);
        curve(139.8,114.6,144.2,110.8,145.5,115.1);
        curve(145.4,117.2,136.1,114.7,132.8,118.9);
        curve(127.6,123.6,126.6,136.5,128.2,144.3);
        curve(128.7,149.3,124.4,149.4,122,145.1);
        curve(119.8,137.9,115.7,136.6,111.4,131);
        curve(113.9,139.8,118.8,148.6,121.7,154.6);
        curve(123.6,157.3,126.6,160.6,124.7,164.8);
        curve(127.5,175,132.7,190.3,136.6,197.9);
        curve(142.1,197.7,149.6,197.4,153.3,199.5);
        curve(161.6,205.1,148.8,206.4,140.1,205.6);
        curve(130.2,205.9,128.1,203.1,132.7,199.8);
        curve(128.1,190.9,123.2,175.5,120.9,168.3);
        curve(119.5,164.9,115.6,162.5,116.8,157.9);
        curve(112.5,150,108.9,140.8,104.6,130.2);
        curve(101.5,129.2,97.1,125.1,92.3,124.2);
        line(91.1,125.6);line(89.9,123.2);line(83.6,120.1);
        line(82.1,122.6);line(80.5,118.6);
        curve(75.8,117.5,74.7,112.5,72.8,112.1);
        curve(67.5,123,80.7,134.5,85.6,147);
        curve(90.7,156.6,88,165.5,88.6,173.6);
        line(89.9,176.3);line(88.8,179.3);
        curve(89.6,187.2,92.3,196.4,93.3,199.4);
        curve(102.4,198.1,111.5,195.4,115.5,200.1);
        curve(121.9,207.8,102.1,208.4,92.9,206.9);
        curve(87.7,206,87.5,204.6,89.9,201.7);
        curve(86.9,192.2,85.9,186,84.6,180.9);
        curve(81.5,179.3,83.2,175,83.5,172.4);
        curve(84.1,155.3,82.1,154.8,77.4,145.2);
        curve(69.6,135.3,65.2,124.3,54,121.6);
        curve(31.5,110.5,13.4,98.5,-9,91.6);close();paintPart();
        if(!s.flat) {
            move(62,106);curve(70,90,91,93.6,103,105.4);stroke(1.15,0xfffefa,.84);
            move(73.9,110);curve(83,117.7,96,123.3,103.6,126.7);stroke(1.65,0xdbb48c,.56);
            move(123,157.2);curve(123.3,162,124.3,172.3,136.5,196.9);stroke(.91,0xfffbe5,.76);
            move(80,142.8);curve(90.5,156,84.1,170.9,87.8,182.1);stroke(.76,0xfffff0,.8);
        }
        // The eye lid, full pupil, two fangs and throat are distinct parts.
        move(133.8,117.4);curve(127.2,122,128.5,139,127.7,145.1);
        curve(125.5,145.1,121.9,142.7,124.1,133.1);
        curve(125,125.7,128.6,117.9,133.8,117.4);close();fill(pen);
        move(132.3,117.8);curve(139.1,116.1,140.6,117,145.7,115.6);
        line(141.2,121.6);line(139.9,118.8);line(135.5,119.4);line(134.4,122.3);close();fill(pen);
        move(134,117.5);line(134.8,120.2);line(136,117.2);close();fill(0xfff6da);
        move(140,116.6);line(141.1,119.1);line(142.5,116.5);close();fill(0xfff6da);
        move(118.6,101);curve(126.1,98.6,134.3,104.1,136.6,112.1);
        curve(127,116.6,119.1,109.9,118.6,101);close();fillEdge(0xfffce0,1.21,pen);
        move(128.8,102.6);curve(134.1,103.9,138.3,110.5,136.9,112.2);
        curve(132.4,110.9,130.5,107.9,128.8,102.6);fill(pen);
        oval(142.4,110,5.23,3.32,-42);fill(pen);
        if(!s.flat){oval(143.6,108.2,1.68,.66,-41);fill(0x7d7394,.83);}
        move(107.8,110.5);curve(110.3,114.9,109.6,118.4,109.6,121);stroke(1.03,pen);
        for(Point a:{Point{15,99},{30,108},{42,114},{56,119},{66,101},{78,99},
                     {87,105},{94,110},{102,121},{114,125},{118,120},{77,136},
                     {82,151},{87,164},{85,181},{117,151},{128,180},{136,169}}){
            Point d=a.y<100?Point{-1.6,-3.1}:a.y>135?Point{1.27,2.2}:Point{-2.3,-.9};
            lineTo(a,a+d,.86,pen,.88);
        }
        for(Point a:{Point{86,102},{95,112},{67,116},{113,127},{115,120}}){
            oval(a.x,a.y,1.18,.66,a.x>110?-55:14);fill(pen,.78);
        }
    }
    void flyaway() {
        // Follow the bend of the empty coat. The two forepaws separate
        // again in the air. Their tufted ends trail the quick lift.
        const double u=range(f,2274.,2285.);
        const double swing=std::sin((f-2285.)*pi/3.6+(right?.13:0.));
        const double lift=track(f,{{2272.5,0},{2274,4},{2276,21},{2278,42},
            {2280,62},{2282,80},{2284,96},{2286,103},{2289,101.8},{2292,103},
            {2295,101.8},{2298,103},{2299,101},{2300,97},{2301,89},{2302,80}});
        const double low=track(f,{{2273,208},{2274,194},{2276,164},{2278,132},
            {2280,112},{2282,93},{2284,67},{2286,54},{2290,56},{2293,53},
            {2296,55},{2299,52},{2300,61},{2301,75},{2302,85}});
        const double wave=swing*u;
        Point rump{64.-22*u+2*wave,111-lift+wave*2};
        Point shoulder{103.-13*u+2*wave,111-lift+3*wave};
        Point head{120.-10*u+2*wave,100-lift*.87-6*range(f,2273,2276)+wave};
        Point crown=mix(rump,shoulder,.34)+Point{0,-29.+u*9.};
        const Color fur=0x0a0920;
        Tufts hair{*this,{right?7311u:911u},fur,right?0x3a3157u:0x33284eu,s.flat,
                   2.1*std::sin((f-2274)*.79)};
        // Shag remains on the back and forelegs for the first two
        // exposures. The short guard hairs uncover the ankles first.
        const double peel=1.-range(f,2274,2276.2);
        if(peel>0.){
            cairo_push_group(c);
            Tufts under{*this,{right?561u:547u},fur,0x41375c,s.flat,.3};
            auto sleeve=[&](Point a,Point b,Point v,Point end,double radius){
                Fibre fibre{a,b,v,end};
                under.lock(fibre,radius*peel,radius*.76*peel,.98,32);
                under.fringe(fibre,21,{-.1,1.},13*peel);
            };
            const double y=low+2.*peel;
            sleeve({68,104.-lift},{66,123.},{89,151.},{92,y},14.2);
            sleeve({103,106.-lift},{111,127.},{130.,158.},{141,y-4},15.8);
            sleeve({69,101.-lift},{87,104.-lift},{110.,122.-lift},{127.,110.-lift},17.8);
            cairo_pop_group_to_source(c);cairo_paint_with_alpha(c,range(peel,0.,.37));
        }
        Point tail{-36.,81.-.66*lift};
        hair.lock({tail,tail+Point{32,-11},rump+Point{-31,12},rump},9,10,.93,33);
        Fibre back{rump,crown,shoulder+Point{-4,-7},head};
        hair.lock(back,16,13,.90,46);
        hair.fringe(back,63,{-1.,-.85},14);
        hair.fringe(back,45,{.01,1.},16);
        hair.lock({head+Point{-8,-4},head+Point{3,-7},head+Point{11,-3},
                   head+Point{16,10}},6,5,.9,16);
        for(int j=0;j<4;++j) {
            const double side=(j%2)?1.:-1.;
            const bool front=j>1;
            // The sleeves curl back towards the shoulder before the pelt
            // reaches the branch. A straight interpolation covers the eye.
            const double split=front?lerp(4.35,9.8,u):lerp(4.,8.,u);
            Point root=(front?shoulder:rump)+Point{side*3,-5};
            double x=(front?track(f,{{2273,143},{2274,139},{2276,115},{2278,99},
                         {2280,96},{2282,97},{2285,106},{2292,106},{2301,103}})
                      :track(f,{{2273,95},{2274,92},{2276,78},{2278,63},{2280,58},
                         {2284,52},{2291,47},{2301,49}}))+split*side;
            double bottom=low-(front?0.:u*6)-side*(front?2.:4.)+wave*(side*5.);
            Point paw{x+wave*(front?3.:-3.),bottom-11*u};
            Point joint=mix(root,paw,.61)+Point{(front?-7.+9.*peel:1.)+side*3.,2*wave};
            Point bend=mix(root,paw,.26)+Point{(front?-9.:8.)*u,6};
            Point heel=paw+Point{-5.*u,-4.*u};
            auto shaft=Fibre{root,bend,joint,heel};
            hair.lock(shaft,7.2,5.8,.96,23);
            hair.fringe({shaft.at(.12),shaft.at(.36),shaft.at(.52),shaft.at(.78)},
                        17,{.13*side,.98},11);
            if(u>.01){
                hair.lock({shaft.at(.54),joint,heel,paw},4,5,.86,12);
                for(int k=0;k<3;++k){
                    Point finger=paw+Point{(k-1)*4.*u,0};
                    double length=(k==1?12.:9.)*u;
                    Point z=finger+Point{5*u+wave,length};
                    hair.lock({finger+Point{-5*u,-5*u},finger+Point{5*u,-4*u},
                               z+Point{2*u,-3*u},z},2.75*u,2.*u,.79,5);
                }
            }
        }
    }
};
inline void Cat::perform(){
    if(f>=2141.&&f<2274.)Spring(c,style,f,right).paint();
    if(f>=2141.&&f<=2273.)return;
    Layer local(c);
    if(right){shift(471.+2.28*range(f,2272.,2274.),0);scale(-1,1);}
    // Bound the offscreen opacity groups to this performer's side.
    cairo_rectangle(c,-24,0,236,270);clip();
    if(f<2141.||f>=2274.)shadow();
    if(f<2141.)darkCat();
    if(f>2273.) {
        Fright surprise(c,style,f,right);
        {
            Layer peel(c);
            double edge=lerp(216,59,range(f,2273.42,2274.));
            move(-22,260);line(-22,edge);
            for(int k=0;k<32;++k)line(-14.+k*7.,edge+4.2*std::sin(4.5*k));
            line(204,260);close();clip();
            surprise.paleCat();
        }
        if(f<2274.){
            cairo_push_group(c);
            surprise.flyaway();
            cairo_pop_group_to_source(c);cairo_paint_with_alpha(c,range(f,2273.,2274.));
        }else surprise.flyaway();
    }
}
} // namespace cats
