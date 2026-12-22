#pragma once
#include "../../../../engine/scene.hpp"

namespace percussion {
using namespace playphraseme;

// Fixed scenery on the two rib performances. The playing surface, the
// strikers, cast shadows at contact and the rooster belong to the shots.
struct Yard : Brush {
    using Brush::Brush;
    void branch(Point a,Point b0,Point b1,Point z,double w,double t,Color col,double opacity=1.) {
        band(a,b0,b1,z,w,w*.93,w*.58,t);fill(col,opacity);
    }
    void light(Point at,double w,double h,double angle,Color color,double strength) {
        Layer local(c);shift(at.x,at.y);rotate(angle);halo({0,0},w,h,color,strength);
    }
    void tuft(double x,double y,double w,double h,uint32_t seed,bool shaded) {
        Random pen{seed};
        if(shaded){
            halo({x,y-h*.16},w*1.27,h*.67,0x14102d,.62);
            halo({x-w*.33,y},w*1.06,h*.29,0x14112d,.7);
        }
        for(int j=0;j<int(w*2.2);++j){
            double u=pen.between(-1.,1.);
            Point foot{x+w*.77*u,y+pen.between(-.12,.13)*h};
            double rise=h*(1.-.66*std::abs(u))*pen.between(.28,1.28);
            double run=u*rise*.85+rise*pen.between(-.38,.4);
            Point tip=foot+Point{run,-rise};
            Point middle=foot+Point{run*.28,-rise*.63};
            blade(foot,middle,tip,pen.between(.8,2.9),
                  j%6==0?0x9eb5c0:shaded?0x141530:0x2a2750,
                  j%6==0?.18:shaded?.69:.38);
        }
    }
    void distance(){
        Gradient g(0,-9,0,149);
        g.at(0,0x21193e);g.at(.44,0x604877);g.at(.75,0xa87798);g.at(1,0x7b6b9c);
        paint(g);
        halo({299,52},131,90,0xf6bed5,.22);
        halo({93,81},105,48,0xe1abbb,.12);
        // Contour of the far growth, interrupted by the thin central trunk.
        move(-2,42);
        curve(5,39,2,26,11,24);curve(21,29,12,38,28,40);
        line(48,22);line(74,56);line(85,24);line(92,14);
        curve(96,28,81,40,93,54);curve(98,51,96,41,104,39);
        curve(100,62,93,69,110,72);line(118,85);
        curve(132,81,130,58,137,51);curve(141,58,133,78,149,81);
        line(151,70);line(158,84);line(166,72);line(172,82);
        curve(192,94,202,68,225,84);
        curve(236,71,225,52,240,20);curve(247,39,241,54,250,57);
        curve(254,55,252,46,260,43);curve(250,80,259,96,277,93);
        line(280,65);line(273,21);curve(288,26,280,14,287,7);
        curve(291,23,300,16,302,24);line(298,28);line(302,45);
        line(316,47);line(331,66);line(338,50);line(351,75);line(384,91);
        curve(393,89,389,65,395,65);line(402,98);line(407,93);line(412,107);
        curve(421,85,404,75,417,68);curve(426,74,416,87,428,83);
        line(429,71);line(438,63);line(442,76);line(444,53);line(449,49);
        line(454,61);line(459,51);line(466,77);line(491,75);
        line(491,150);line(-2,150);close();
        Gradient hedge(0,29,0,133);
        hedge.at(0,0x4e3968,.74);hedge.at(1,0x29274f);fill(hedge);
        light({340,103},234,41,-3,0x916a90,.28);
    }
    void roots(){
        Gradient p(24,-12,81,78);
        p.at(0,0x17112d);p.at(.42,0x0d0c24);p.at(.77,0x302042);p.at(1,0x432d53);
        move(7,-9);curve(18,3,10,22,38,26);
        curve(34,61,36,64,21,92);line(50,97);
        curve(58,84,68,78,89,104);curve(95,88,71,84,80,58);
        curve(89,44,85,33,75,21);curve(81,8,80,-4,91,-11);close();fill(p);
        branch({30,95},{54,68},{29,59},{75,-9},10,6,0x18102e);
        // Let the reflected edge roll over the curved face of the bark.
        // The fork and its outside profile still have independent ink.
        for(int i=10;i>=1;--i){
            double h=double(i)/10.;
            branch({57,94},{63-h,71},{98+2*h,41},{73,25},
                   1.+6.*h,1.4*h,blend(0xffdfc9,0x916886,h),.23-.095*h);
        }
        branch({57,94},{63,71},{98,41},{73,25},.89,.2,0xf0ccbf,.58);
        branch({71,54},{61,86},{88,95},{102,99},1.44,.4,0xcd9eaf,.76);
        branch({38,84},{56,61},{40,55},{65,13},2.94,1.12,0x493358);
        branch({37,32},{20,17},{32,7},{3,-8},3.22,1.26,0x907495,.45);
        branch({83,-11},{76,17},{44,32},{48,58},3.,.3,0x6e547e,.54);
        branch({65,7},{45,14},{43,44},{34,58},1.,.17,0x785887);
        // A fork as thin as a pen line stands between the two left trunks.
        branch({117,103},{123,75},{103,68},{133,-13},5.6,1.5,0x17132b);
        branch({122,36},{124,7},{106,14},{105,-5},2.33,.35,0x17132b);
        branch({124,18},{127,4},{140,5},{138,-6},1.71,.34,0x17132b);
        branch({122,76},{129,80},{152,96},{158,82},2.85,.35,0x231738);
        branch({118,74},{122,93},{137,94},{143,111},4.1,.4,0x17132b);
        branch({117,66},{115,84},{112,88},{101,107},3.2,.25,0x18132c);
        // Broken sliver of reflected light on the central bole.
        move(193,-8);curve(193,14,181,47,194,59);
        line(195,90);line(185,106);line(231,108);line(243,112);
        curve(236,87,228,66,235,54);line(230,41);line(232,24);
        line(238,17);line(234,10);line(242,-11);close();
        Gradient bark(186,28,239,31);
        bark.at(0,0x14102e);bark.at(.56,0x1e1636);
        bark.at(.84,0x472f51);bark.at(1,0x816482);fill(bark);
        branch({212,-9},{201,28},{224,43},{208,78},4.,.15,0x0a0a24,.81);
        branch({219,65},{224,34},{208,25},{233,-7},2.41,.33,0x6d526d,.78);
        for(int i=9;i>=1;--i)
            branch({230,68},{224-.17*i,41},{237,33},{228,22},
                   .58+.43*i,.26,0xe6c0b7,.16);
        branch({230,71},{223,41},{237,33},{228,22},.92,.13,0xffd3b8,.61);
        branch({230,23},{226,14},{238,10},{234,-8},1.75,.51,0xe3b9bc,.78);
        branch({229,60},{236,78},{239,98},{265,107},1.81,.6,0x947499,.81);
        branch({223,60},{228,91},{254,108},{270,105},7.21,.4,0x1f1430,.75);
        // The right tree splits twice. The empty span under the short
        // branch stays open even against the distant hedge.
        move(360,-9);curve(350,15,368,19,357,43);
        curve(363,64,351,82,350,116);line(383,136);line(408,133);
        curve(370,119,377,94,381,63);curve(393,44,371,33,400,-8);close();
        Gradient trunk(353,59,390,57);
        trunk.at(0,0x18112d);trunk.at(.6,0x292043);trunk.at(1,0x4f355b);fill(trunk);
        branch({379,58},{382,32},{412,61},{406,-13},4.,1.2,0x251a36);
        branch({403,29},{421,23},{406,12},{422,-8},1.89,.3,0x191334);
        branch({367,24},{343,18},{354,5},{347,-13},3.29,1.44,0x16112d);
        branch({372,11},{374,26},{391,24},{386,-12},2.55,1.24,0x16112d);
        branch({383,80},{377,104},{389,125},{408,123},1.33,.55,0x977197,.82);
        branch({362,74},{378,60},{352,28},{367,23},1.33,.16,0x513961,.88);
        branch({371,98},{366,77},{380,60},{373,51},3.45,.4,0x16122d,.63);
    }
    void floor(){
        move(-5,88);curve(52,70,88,103,149,96);
        curve(198,92,216,124,267,120);curve(312,124,394,111,426,121);
        curve(451,126,456,104,500,116);line(499,373);line(-9,373);close();
        Gradient pool(0,90,0,376);
        pool.at(0,0x64547e);pool.at(.18,0x51496b);
        pool.at(.44,0x405577);pool.at(.69,0x344765);pool.at(1,0x191932);
        fill(pool);
        light({102,112},152,31,8,0xf6c3bd,.24);
        light({284,196},183,52,-4,0x82cccf,.35);
        light({320,192},142,36,-3,0xecd7b5,.16);
        light({86,263},227,65,-12,0x7dc5c9,.38);
        light({259,308},235,101,13,0x7899b4,.22);
        light({386,319},163,45,13,0x37305a,.24);
        light({488,342},154,120,0,0x0c0c26,.61);
        // Ink strokes and tufts sit on separately shaded ground.
        for(auto at : {Point{53,95},{113,98},{145,105},{172,106},{196,98},
                       {242,101},{263,113},{367,116},{413,119},{454,127}}){
            light(at,36,9,3,0x9788a2,.42);
        }
        Random r{5389};
        for(int j=0;j<1800;++j){
            double x=r.between(-2,490),y=86+.081*x+r.between(0,81);
            Point u{x,y};double h=r.between(1.,7.)*range(193-y,0,31);
            blade(u,u+Point{.44,-.7*h},u+Point{r.between(-3,5),-h},
                  r.between(.8,3.),j%2?0x201a40:0x9bb1b2,r.between(.08,.28));
        }
        tuft(117,104,14,18,12,true);tuft(154,115,12,13,34,true);
        tuft(174,114,11,9,7,true);tuft(259,109,10,13,24,true);
        tuft(427,132,15,15,37,false);tuft(452,133,20,15,85,true);
        tuft(14,305,35,21,31,false);tuft(476,359,17,19,67,true);
    }
    void sides(){
        // Block behind the player's shoulders.
        light({218,113},69,21,4,0x161530,.66);
        move(175,69);line(191,59);line(214,72);line(206,118);
        line(183,125);close();fill(0x100d26);
        move(191,59);curve(204,62,213,69,231,67);
        line(240,111);line(196,115);curve(199,99,194,75,191,59);close();
        Gradient bevel(194,58,220,121);
        bevel.at(0,0x463964);bevel.at(.42,0x615275);bevel.at(1,0x9c8c99);fillEdge(bevel,1.,0x2a1a37);
        lineTo({230,67},{239,112},1.31,0xc7a6b2,.79);
        move(180,71);curve(178,63,188,63,191,59);stroke(1.,0x865575);
        light({193,117},30,13,-8,0x30203f,.62);
        tuft(195,119,26,13,61,false);
        branch({184,114},{179,118},{171,121},{163,119},1.44,.2,0x291937,.58);
        light({227,115},28,15,8,0x767392,.49);
        tuft(190,119,12,11,735,true);
        // Far right, partly cut off by the aperture.
        poly({{460,121},{466,48},{495,48},{496,124}});fill(0x15112b);
        poly({{467,50},{492,48},{495,61},{470,64}});
        Gradient rim(466,50,489,63);rim.at(0,0xffedc3);rim.at(1,0x807694);
        fillEdge(rim,.95,0x221938);
        poly({{466,50},{470,64},{465,120},{461,120}});fill(0x796894);
        lineTo({466,57},{462,116},1.04,0xfdf0da,.69);
        tuft(460,139,18,19,518,true);
    }
    void standing(){
        // Three faces of the sloping stone. The top is not parallel to
        // the ground. A small kink at the lower corner breaks the bevel.
        light({323,154},111,26,4,0x100f26,.8);
        light({348,159},64,10,1,0x110b21,.77);
        move(266,68);line(279,54);curve(305,52,320,46,344,45);
        line(347,47);line(327,70);close();
        Gradient top(267,53,344,54);
        top.at(0,0xaf9ba2);top.at(.47,0xffe4c2);top.at(1,0xe3c0b8);
        fillEdge(top,1.05,0x17152e);
        move(326,63);line(345,45);
        curve(352,52,355,99,359,121);line(361,137);line(333,154);
        line(335,115);close();
        Gradient right(332,52,365,142);
        right.at(0,0xe9c4b8);right.at(.38,0xb497ae);right.at(.75,0x71658e);right.at(1,0x63577c);
        fillEdge(right,.95,0x312342);
        move(266,68);curve(290,66,315,66,326,63);
        curve(333,83,339,102,340,128);
        curve(340,142,337,153,333,154);line(281,152);
        curve(284,136,273,109,272,100);line(266,68);close();
        Gradient face(283,60,308,157);
        face.at(0,0x171333);face.at(.43,0x0e0c27);face.at(1,0x211631);
        fillEdge(face,1.2,0x100d27);
        lineTo({268,68},{324,64},.84,0xe3c7b7,.65);
        branch({344,48},{341,58},{334,55},{328,64},.52,.14,0xffdfbc);
        move(339,127);curve(346,124,355,125,361,121);stroke(1.,0x352444,.95);
        move(340,129);curve(346,126,355,127,358,123);stroke(1.,0xceafaf,.58);
        branch({355,118},{354,102},{348,75},{348,69},.46,.12,0xffdaaf,.56);
        tuft(307,160,40,13,147,true);tuft(359,154,25,18,719,true);
        tuft(277,157,21,13,150,true);tuft(391,160,19,9,588,false);
    }
    void left(){
        light({63,189},118,24,-8,0x16102b,.83);
        move(-9,183);line(21,106);line(44,105);line(78,132);
        line(63,181);line(14,203);close();fill(0x110d25);
        move(24,106);line(46,104);curve(55,108,64,116,76,130);
        line(54,133);curve(46,120,34,112,24,106);close();
        Gradient top(22,105,72,131);
        top.at(0,0xdcb1b5);top.at(.55,0xffedcb);top.at(1,0xcba9ba);
        fillEdge(top,.85,0x41304d);
        move(53,132);curve(60,132,72,131,76,130);
        curve(71,149,66,167,61,181);line(29,192);close();
        Gradient face(56,128,68,189);
        face.at(0,0xead2c2);face.at(.37,0xc0a2b9);face.at(.72,0x817696);face.at(1,0x44395e);
        fillEdge(face,.98,0x21142e);
        branch({25,106},{31,107},{47,119},{52,133},.84,.42,0xffe7cc,.75);
        branch({43,172},{46,166},{51,153},{53,135},.9,.32,0xefd5b7,.52);
        move(64,172);line(75,149);line(62,181);close();fill(0x34284d);
        light({90,193},57,13,-11,0x19112b,.8);
        move(78,195);curve(80,172,111,168,122,184);
        line(127,192);curve(107,196,93,197,78,195);close();fill(0x171632);
        move(83,191);curve(91,168,114,177,119,183);line(111,187);close();
        Gradient pebble(93,177,98,192);pebble.at(0,0xd6b7b2);pebble.at(1,0xa68896,.26);
        fill(pebble);
        tuft(118,193,30,29,748,true);
        tuft(8,208,39,22,374,true);tuft(57,195,38,27,7481,true);
        tuft(75,190,18,25,3387,true);
    }
    void flowers(){
        // Four visible lobes at the rail of shadow and a second, partly
        // cropped bloom beside the far stone.
        halo({42,215},34,15,0x211c40,.71);
        for(auto p:{Point{31,211},{45,199},{58,209},{43,219}}){
            oval(p.x,p.y,p.x==43?6.:9.,p.x==43?5.:7.,p.x==31?-27.:p.x==45?-68.:-19.);
            Gradient petals(p.x,p.y-8,p.x+1,p.y+8);
            petals.at(0,0xffedcb);petals.at(.7,0xc7b2ba);petals.at(1,0x867f9d);
            fill(petals);
        }
        oval(46,208,8.9,7.6,-18.);fill(0x221531);
        halo({47,209},11,8,0x12132b,.74);
        for(auto p:{Point{477,120},{483,115},{482,128},{490,122}}){
            oval(p.x,p.y,4.7,3.32,-24);fill(0xc1b5c6,.78);
        }
        oval(484,121,3.8,4.1,-12);fill(0x261b39);
    }
    void draw(){
        distance();roots();floor();sides();standing();left();flowers();
    }
};
} // namespace percussion
