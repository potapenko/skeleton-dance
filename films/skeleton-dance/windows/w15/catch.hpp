#pragma once
#include "curves.hpp"

namespace four_faces {

struct Catch: Pencil {
    using Pencil::Pencil;
    void joint(Point p,double w,double h,double tilt=0) {
        oval(p.x,p.y,w,h,tilt);
        greyLight(p,w,1.);
    }
    void limb(Point start,Point one,Point two,Point end,double w,double stem) {
        band(start,one,two,end,w,stem,stem,w*.89,22);
        greyLight(mix(start,end,.5),std::hypot(end.x-start.x,end.y-start.y)*.54,1.18);
    }
    void chest(double t) {
        if(t<3485||t>=3516)return;
        // On the rise the camera photographed pairs. The two little
        // neck marks project above the marker before the first rib does.
        const double h=track(t,{{3485,64},{3486,64},{3487,55},{3488,55},{3489,48},
            {3490,48},{3491,36},{3492,36},{3493,25},{3494,25},{3495,19},
            {3496,19},{3497,11},{3498,11},{3499,0},{3502,0},{3503,6},
            {3504,14.5},{3505,14.5},{3506,6},{3507,0},{3510,0},
            {3511,10},{3512,20},{3513,30},{3514,38},{3515,47},{3516,63}});
        const double drop=window(t,3502,3504,3505,3507);
        const double descent=range(t,3510,3514);
        const double lift=range(t,3491,3499)*(1-descent);
        Layer body(c);
        shift(-drop*2+descent,h);
        // Screen-left arm arcs around the side. Its distal end is the
        // last point to clear on the way up, and folds in on descent.
        Point elbow={36.-drop*1.6,151.-drop*1.8};
        Point wrist={34.-drop+3*descent,180.+4*drop};
        if(t>=3489){
            limb({68,134},{56,135},{46,144},elbow,2.4,1.36);
            joint({36.5,149.5},5.15,2.7,-8);
            if(t>=3493&&t<3494.75)joint({35,154},4.45,2.16,5);
            if(t>=3494.75 && t<3514.2){
                Layer arm(c);
                // As the arm tucks in the hidden wrist follows the same
                // rear plane, rather than sliding down the front face.
                move(19,120);line(62,120);line(62,194.-.4*h);line(19,213.-.68*h-30*descent);close();clip();
                limb(elbow,{34,159},{32,167},wrist,2.45,1.06+lift*.66);
                joint({35,154},4.45,2.16,5);
                joint(wrist,4.5,2.4,-23);
                limb(wrist,{30,184},{31,187},{31.,193.},2.55,1.15);
                limb({31,192},{30,194},{27,197},{22.8,200.4},.94,.52);
                limb({32,192},{31.5,198},{29,200},{27.6,203.8},.96,.6);
            }
        }
        if(t>=3494) {
            Layer rightElbow(c);
            // Below the exposed knuckles this arm turns behind the
            // slab. It never comes out again on the other side.
            cairo_rectangle(c,80,110,45,66.-h);clip();
            limb({100,130},{102,143},{106,153},{109,162},2.3,1.15);
            joint({111,161.6},5.9,2.66,10);
            joint({109.6,166.2},6.8,2.55,4);
            limb({109,168},{106,172},{105,174},{105,177},1.9,1.5);
        }
        // Vertebral chain behind the cage. Do not fill its negative spaces.
        static constexpr Point vertebrae[]={{62,181},{62,174},{62,167},{63,160},
            {66,153},{69,147},{74,141},{80,136},{84,131},{88,125},{91,119}};
        for(size_t j=1;j<std::size(vertebrae);j++) {
            auto p=vertebrae[j-1],q=vertebrae[j];
            if(t<3490 && q.y>136)continue;
            if(j>=7||flat)limb(p,mix(p,q,.25),mix(p,q,.75),q,j<6?3.05:2.43,1.95);
            else {
                band(p,mix(p,q,.25),mix(p,q,.75),q,3.16,1.9,1.9,2.97);
                fillEdge(0x998679,1.09,dark());
            }
        }
        if(t<3502) {
            double lag=track(t,{{3485,-4.5},{3488,-4.5},{3491,-3},{3495,-1},
                         {3497,-2},{3499,0},{3500,0},{3501,1}});
            joint({94.+lag,113.8},3.35,2.28,-15);
            joint({98.+lag,103},3.62,2.35,-15);
        }
        if(t<3489)return;
        // Each rib is a closed loop. Far arcs pass behind the sternum.
        // Rounded ends and unequal tapers preserve the small intervening gaps.
        auto rib=[&](Point l,Point a,Point b0,Point r,Point d,Point e,double w) {
            auto trace=[&](){m(l);b(a,b0,r);b(d,e,l);close();};
            trace();stroke(w+2.22,dark());
            m(l);b(a,b0,r);
            if(flat)stroke(w*.79,0xb7b7b7);
            else {
                // Let illumination turn around each end. Both sides of a
                // rib have the same colour at their common tangent.
                Gradient far(l.x,l.y,r.x,r.y);
                far.at(0,0xfff2ce);far.at(.1,0xbaa18b);
                far.at(.24,0x978686);far.at(.76,0x978686);
                far.at(.96,0xbaa18b);far.at(1,0xd5be9e);
                lineWash(far,w*.79);
            }
            m(r);b(d,e,l);
            if(flat)stroke(w,0xc7c7c7);
            else{
                Gradient front(l.x,l.y,r.x,r.y);
                front.at(0,0xfff2ce);front.at(.43,0xe6cda6);
                front.at(.85,0xfdebc7);front.at(1,0xd5be9e);
                lineWash(front,w);
            }
        };
        rib({54,179},{56,171},{92,158},{97,164},{100,169},{54,197},2.6);
        rib({53,170},{50,164},{94,150},{99,155},{103,160},{56,185},2.77);
        rib({54,157},{54,151},{92,141},{101,148},{91,148},{52,175},2.39);
        rib({60,145},{61,138},{88,131},{101,136},{107,143},{53,161},3.32);
        rib({68,130},{71,120},{77,128},{91,127},{113,119},{97,150},3.44);
        limb({90,138},{94,145},{96,159},{90.,171.},2.72,2.18);
        joint({93.,172.},4.1,1.88,11);
    }

    void land(double t) {
        if(t<3498||t>=3518)return;
        // The upper crop reveals the teeth first. The weight arrives
        // just before the compression of the shoulders, then releases.
        Point centre=motion(t,{{3498,98,-10},{3499,96,25},{3500,96,57},
            {3501,96,91},{3502,94,104.5},{3503,89,112.8},{3504,87,120.},
            {3505,87,120.},{3506,89,112.8},{3507,94,104.5},{3510,94,104.5},
            {3511,95,114},{3512,94,125},{3513,94,135},{3514,94,148},
            {3515,91,161},{3516,90,177},{3517,86.5,189},{3518,91,205}});
        auto squash=window(t,3502,3504,3505,3507);
        auto turn=range(t,3499,3502);
        Layer face(c);
        shift(centre.x,centre.y);
        rotate(13.2*squash+4*range(t,3511,3515));
        scale(1.+.04*squash,1.-.085*squash);
        move(-5,14.9);
        curve(-15.5,14.2,-23.3,6.9,-20.5,-5);
        curve(-18.5,-14.5,-4.3,-20.9,6.4,-19.2);
        curve(17.6,-18,24.2,-9.2,20.5,1.);
        curve(16.9,8.5,15.5,7.9,12,9);
        line(3,11);line(1,13);close();
        greyLight({1,-2},21,1.46);
        // The jaw and forehead share a light field even in the recoil.
        move(1,8);curve(-1,11,-1.6,14,-1,19);
        curve(.2,23,16,21,21,17);
        curve(25,14,15,15,18,7.4);line(13,8);line(6,9);close();
        greyLight({1,-2},21,1.28);
        // Erase the construction line under the cheek with the same light.
        move(1.,4.5);line(10,5);line(8,10);line(.3,11);close();
        if(flat)fill(0xd2d2d2);else {
            Gradient patch(-3.62,-6.83,33.18);
            patch.at(0,0xfff7da);patch.at(.39,0xfff0ce);
            patch.at(.68,0xf3e2c0);patch.at(.86,0xdfcaa9);patch.at(1,0xcdb9a1);
            fill(patch);
        }
        move(-.5,14);curve(-1,11,1,7,2,6);stroke(1.04,dark());
        move(4,7);curve(2,11,2,13,2,15);stroke(1.27,dark());
        move(5,9);curve(10,10,14,9,17.7,8);stroke(1.2,dark());
        if(squash<.75) {
            lineTo({9,7.8},{8.3,12.1},1.27,dark());
            lineTo({14.2,7.4},{13.1,11.3},1.21,dark());
        } else {
            move(-14,7);curve(-12,8,-9,8,-6,6);stroke(.98,dark());
            lineTo({-12,3},{-7,2.5},.9,dark());
        }
        oval(11.1,-5.6,2.16,3.95,-15.-5*squash);fill(dark());
        oval(17.6,-7,1.72,3.12,-17.);fill(dark());
        move(12.2,4.4);curve(13.4,1,15.4,-.1,16.5,.2);
        line(17.8,5.2);curve(15.7,5.4,12.1,6.2,12.2,4.4);fill(dark());
        if(turn<1.){
            oval(-3.,13.3,3.*(1-turn),1.05,-10);fill(dark());
        }
    }
};
} // namespace four_faces
