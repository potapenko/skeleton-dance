#pragma once
#include "light.hpp"

namespace call_and_hide {
struct Set : Pen {
    using Pen::Pen;
    static constexpr Color deep=0x120f2a;
    void perch(const Survey& survey) {
        // The photographed branch contains a narrow second line along
        // its lit side. Keep the background visible inside the small loops.
        Layer keep(c);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
        contours(survey.bough);
        Gradient bark(0,0,80,336);
        bark.at(0,0x0b0923);bark.at(.53,0x1d1233);bark.at(1,0x0b091f);
        fill(bark);
        contours(survey.bough);clip();
        move(151,277);curve(151,260,168,256,179,272);
        curve(194,275,202,280,224,278);
        move(264,273);curve(296,271,323,270,325,288);
        move(332,297);curve(337,270,378,254,396,302);
        move(420,357);curve(381,322,400,294,432,279);
        curve(477,249,426,224,419,209);
        stroke(2.6,0xdbaf9d,.28);
        move(403,146);curve(405,125,442,107,429,87);
        move(401,51);curve(395,22,428,22,413,0);
        stroke(1.6,0x9b7e9c,.34);
    }
    void horizon(const Survey& survey) {
        Gradient haze(0,71,0,159);
        haze.at(0,0x594570,0);haze.at(.67,0x584273,.6);haze.at(1,0x352c51);
        move(-2,92);curve(60,100,74,127,116,114);
        curve(153,106,176,133,223,130);
        curve(253,132,284,137,315,121);
        curve(364,98,376,111,401,128);
        curve(426,123,441,98,491,105);
        line(490,199);line(-2,201);close();fill(haze);
        trunks();
        Gradient early(0,0,0,135);
        early.at(0,0x2f234e);early.at(.57,0x3e3058);early.at(1,0x282445);
        contours(survey.brush);
        fill(early);
        // Broken rails at the right of the field.
        poly({{402,126},{435,114},{437,117},{402,131}});fill(0x3e3250);
        poly({{414,139},{419,131},{451,121},{454,124},{424,134},{419,141}});fill(0x3a3054);
        lineTo({404,125},{435,114},1.22,0xc2a79e);
        lineTo({421,131},{440,124},1.32,0xd8b799);
        poly({{401,124},{408,123},{409,145},{402,146}});fill(0x211c3b);
        lineTo({408,125},{408,144},1.2,0xc7a7a1);
    }
    void earth(const Survey& survey) {
        Gradient floor(0,121,50,378);
        floor.at(0,0x615780);floor.at(.28,0x496b8c);floor.at(.60,0x42778e);
        floor.at(1,0x1c3056);
        move(-1,134);curve(29,120,55,112,90,129);curve(147,118,178,140,220,133);
        curve(280,142,304,121,329,130);curve(403,112,402,156,490,126);
        line(490,364);line(-1,363);close();fill(floor);
        halo({92,283},285,158,0x9bced0,.59);
        halo({184,227},186,49,0x9ed4c8,.34);
        halo({103,184},116,43,0x152441,.67);
        halo({400,299},189,45,0x141534,.64);
        halo({428,225},235,95,0x183458,.47);
        halo({60,144},102,29,0xb9d6c6,.71);
        halo({356,170},132,48,0x181531,.86);
        halo({283,128},75,21,0x82799e,.5);
        halo({398,154},69,28,0xc9c0b7,.29);
        halo({232,166},73,25,0x1c1a38,.57);
        halo({435,203},71,32,0x789fa8,.4);
        halo({13,314},154,107,0x9cbec4,.36);
        halo({225,313},55,32,0x39728b,.38);
        for(int i=0;i<2;++i) {
            const auto& strokes=survey.grass[i];
            for(const auto& blade:strokes) {
                Point d=blade[2]-blade[1];
                double len=std::hypot(d.x,d.y);
                double w=std::min(1.18,.28*len);
                band(blade[0],blade[1]-d*.45,blade[1]+d*.56,blade[2],.12,w,w*.8,0,5);
                fill(i?0x151332:0xbbe9d3,.027+.033*len);
            }
        }
    }
    void masonry() {
        // The two stones at camera left have different tilts and planes.
        poly({{2,106},{12,105},{16,129},{4,132}});fill(0x393158);
        poly({{12,105},{33,104},{38,126},{23,121},{15,128}});
        fillEdge(0xb8a9ae,.86,0x47324b);
        halo({99,170},68,16,0x16142d,.64);
        poly({{85,151},{136,147},{142,161},{96,169}});fill(0x332d51);
        poly({{130,148},{141,146},{144,165},{132,169}});fill(0xa697a5);
        poly({{65,105},{108,104},{131,150},{88,150}});fillEdge(0x473b61,1.3,deep);
        poly({{65,105},{78,99},{120,98},{108,104}});fillEdge(0xdac3b0,.9,0x483553);
        poly({{108,104},{120,98},{144,144},{131,150}});fillEdge(0xcbb3aa,1.0,0x44324a);
        lineTo({109,105},{131,149},1.28,0xffe6be,.67);
        poly({{74,111},{105,110},{121,142},{90,142}});fill(0x2d274b,.46);
        // The offset faces of the smaller leaning stone.
        halo({344,174},53,23,0x0a0a24,.8);
        poly({{312,109},{326,102},{328,137},{316,171},{298,172},{315,137}});
        fillEdge(0x18112f,.9,deep);
        poly({{326,102},{360,101},{363,135},{327,138}});fillEdge(0x786b88,1.4,deep);
        lineTo({327,102},{357,101},1.05,0xd4b2a1,.66);
        Gradient face(0,135,0,174);face.at(0,0x43375d);face.at(1,0x201936);
        poly({{327,138},{363,135},{354,171},{315,173}});fill(face);
        // Scattered worn marks, without trying to decipher an inscription.
        for(Point a:Line{{333,112},{339,115},{344,114},{352,113},{336,126},{347,124},{353,125}})
            lineTo(a,a+Point{.7,2.2},1.67,0x453350,.53);
    }
    void marker() {
        Gradient g(206,97,224,163);
        g.at(0,0x4e3e62);g.at(.28,0x352c51);g.at(.72,0x2d284c);g.at(1,0x393961);
        move(207,101);curve(222,100,247,99,261,100);
        curve(263,124,259,132,261,161);line(209,164);
        curve(210,142,205,121,207,101);close();
        fillEdge(g,1.35,0x19152f);
        move(207,101);line(209,98);line(236,97.4);line(257,96.9);
        line(260,97.3);line(261.3,101);line(239,100.3);line(220,101.5);
        line(210,101.1);close();fillEdge(0xdcc5a9,1.35,0x272037);
        lineTo({210,99.6},{257,98.6},.8,0xffedcc,.78);
        lineTo({260.4,102},{260.1,147},.97,0xd5a998,.39);
        lineTo({208.8,110},{209.3,145},1.18,0x9c8298,.24);
    }
    void trunks() {
        // The limbs resolve higher than the fork. Trace wood behind
        // the lit side of the leaning slab, down into the uneven bank.
        Color wood=0x2c2449;
        move(132,132);curve(130,112,125,95,133,85);
        curve(138,77,132,64,135,55);
        curve(134,67,143,70,141,79);
        curve(145,75,144,64,146,58);
        curve(145,84,141,94,147,108);
        curve(153,125,157,133,164,136);
        line(157,140);line(149,136);line(144,144);close();fill(wood);
        auto fork=[&](Point a,Point b,Point d,Point e,double height) {
            band(a,b,d,e,height,height*.77,height*.25,.17);
            fill(wood);
        };
        fork({140,94},{139,79},{128,35},{124,-2},1.6);
        fork({139,73},{148,41},{151,21},{149,-4},1.87);
        fork({141,78},{152,44},{164,36},{161,8},1.24);
        fork({134,88},{127,87},{119,64},{120,17},1.15);
        fork({129,75},{126,71},{115,56},{115,36},1.12);
        fork({137,56},{133,49},{136,32},{134,8},.99);
        fork({140,113},{157,103},{154,80},{154,53},1.7);
        fork({143,113},{168,105},{162,88},{162,77},1.17);
        fork({145,60},{144,49},{155,39},{154,3},.72);
        move(3,111);curve(5,88,15,49,9,-1);
        line(32,-1);curve(40,49,19,59,32,105);close();fill(wood,.74);
        fork({24,55},{37,31},{46,14},{39,-1},2.14);
        fork({25,67},{44,53},{49,27},{52,14},1.14);
        fork({22,71},{9,67},{2,53},{-1,46},1.7);
        // Low, unlit foliage sinks behind the turf.
        auto bank=[&](double left,double right,double level,double height) {
            Random rng{uint32_t(left*863+125)};
            for(double x=left;x<right;x+=rng.between(1.,3.)) {
                double y=level+rng.between(-2,2);
                double h=height*std::sin(pi*(x-left)/(right-left))*rng.between(.26,1.);
                double d=rng.between(-6,5);
                band({x,y},{x-d*.14,y-.48*h},{x+d*.6,y-.72*h},{x+d,y-h},3,2.5,1.5,.2,9);
                fill(0x352844,rng.between(.31,.68));
            }
        };
        bank(1,74,129,66);bank(127,212,138,18);
        bank(262,332,150,28);bank(347,408,144,46);bank(417,465,130,74);
    }
    void roots() {
        // A stone has weight in the grass. Let strands overlap only
        // at the measured base, well clear of the opening above it.
        Random rng{63251};
        auto tuft=[&](double l,double r,double y,double height,Color tint) {
            halo({(l+r)*.5,y},(r-l)*.74,height*1.2,0x191334,.46);
            for(double x=l;x<r;x+=rng.between(.47,1.7)) {
                Point p{x,y+rng.between(-2,4)};
                double h=rng.between(3,height),dx=rng.between(-4,4);
                band(p,p+Point{dx*.12,-h*.46},p+Point{dx*.58,-h*.84},p+Point{dx,-h},
                    1.64,1.56,.65,.04,8);
                fill(blend(0x282447,tint,rng.next()),rng.between(.36,.9));
            }
        };
        tuft(0,48,137,17,0xbebbbb);
        tuft(62,154,171,14,0x6e8798);
        tuft(191,276,168,11,0x8194a7);
        tuft(289,379,178,18,0x344763);
        tuft(365,398,171,10,0x537088);
        tuft(404,474,236,12,0x444864);
    }
    void trunk() {
        halo({450,225},53,14,0x0b0b22,.82);
        Gradient bark(426,137,489,125);
        bark.at(0,0x100a25);bark.at(.53,0x17112b);bark.at(.86,0x38243c);bark.at(1,0x62415d);
        move(383,-5);curve(385,14,411,38,432,28);
        curve(446,38,462,48,462,65);curve(461,82,444,100,455,129);
        curve(463,152,478,162,461,185);
        curve(450,208,470,215,450,225);
        curve(440,230,428,231,420,230);curve(443,235,471,244,476,220);
        line(491,235);line(492,-4);line(415,-4);
        curve(425,5,411,24,396,13);line(391,-3);close();
        fillEdge(bark,1.12,deep);
        move(458,2);curve(460,33,493,43,480,77);
        curve(471,100,468,119,482,142);
        curve(504,180,454,183,483,220);
        stroke(4.5,0x98728a,.51);
        move(469,4);curve(470,31,496,55,485,73);
        move(482,83);curve(473,104,474,122,483,136);
        move(487,168);curve(479,184,468,191,477,209);
        stroke(1.16,0xf8c28b,.82);
        move(429,6);curve(455,30,475,49,468,77);
        curve(451,126,470,137,480,153);curve(495,182,446,190,468,225);
        stroke(2.,0x080821,.83);
    }
    void draw(Sheet& target,const Survey& survey,bool owl) {
        if(owl) {
            Light::field(target,Light::moon,1.05);
            perch(survey);
        } else {
            Light::field(target,Light::dusk,1.24);
            horizon(survey);
            earth(survey);
            masonry();
            marker();
            trunk();
            roots();
        }
    }
};
} // namespace call_and_hide

