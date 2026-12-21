#pragma once
#include "../../../../engine/scene.hpp"

namespace playphraseme::howl {

struct Bank : Brush {
    bool flat;
    static constexpr Color wood=0x100c25;
    Bank(cairo_t* context,bool mono): Brush(context),flat(mono) {}

    void sky() {
        if (flat) paint(0x707070);
        else {
            Gradient twilight(20,0,44,365);
            twilight.at(0.,0x302553);
            twilight.at(.29,0x554274);
            twilight.at(.61,0x796294);
            twilight.at(.81,0x645486);
            twilight.at(1.,0x2e2953);
            paint(twilight);
            halo({165,185},249,227,0xde8caa,.38);
            halo({51,249},157,108,0x736496,.46);
            halo({365,311},169,81,0x201937,.53);
            halo({299,169},211,210,0xffaa85,.73);
            halo({298,159},170,173,0xffdc9e,.7);
        }
        // The disk remains level as the bough traverses its right edge.
        // Retain the slight vertical elongation and uneven lower lip.
        move(295.4,23.25);
        curve(368.3,23.25,425.3,83.5,425.3,155.3);
        curve(425.3,228.5,367.5,288.8,295.4,288.8);
        curve(224.3,288.8,165.,229.9,165.,156.8);
        curve(165.,82.1,222.4,23.25,295.4,23.25);
        close();
        if (flat) {fill(0xd5d5d5);return;}
        Layer keep(c);
        clip();
        Gradient moon(266,99,214);
        moon.at(0.,0xffffec);
        moon.at(.37,0xfff8d1);
        moon.at(.67,0xffeab5);
        moon.at(.89,0xffd392);
        moon.at(1.,0xfabc7d);
        paint(moon);
        halo({245,105},115,112,0xffffee,.33);
        halo({358,205},73,82,0xf1a480,.079);
        halo({298,100},53,101,0xffe3a1,.083);
        halo({369,110},50,84,0xf4b989,.095);
        halo({312,214},95,58,0xfff8bd,.10);
    }

    void tree() {
        // The dark gable at the left cuts in front of the returning trunk.
        auto crook=[&] {
            move(-6,-4); line(7,-4);
            curve(12,12,1,21,8,31);
            curve(20,43,24,47,15,65);
            curve(12,72,17,80,24,87);
            curve(31,100,48,110,52,129);
            curve(61,141,48,152,46,163);
            curve(42,178,27,180,16,206);
        };
        crook();
        line(3,193); line(-5,177);
        curve(25,142,34,132,-6,104);
        close();
        if (flat) fill(0x171717);
        else {
            Gradient bark(-2,1,46,203);
            bark.at(0,0x130d26); bark.at(.46,0x19132d);
            bark.at(.71,0x0a0a20); bark.at(1.,0x211a33);
            fill(bark);
        }
        // Follow the two reflected kinks of the wood. The bright sliver
        // tapers out where the limb rolls under the shadow.
        // Cross-sections from the bark into the reflection. Shade only
        // the inside of the limb, with the narrowest highlight at the roll.
        {
            Layer inside(c);
            crook();
            line(-6,194);close();clip();
            Gradient kicker(16,20,35,178);
            kicker.at(0,0xae8da2);kicker.at(.34,0xb7949a);
            kicker.at(.63,0xffcf9c);kicker.at(.78,0xffedb9);
            kicker.at(.93,0xe5b499);kicker.at(1,0x986787,0.);
            Gradient penumbra(12,55,32,177);
            penumbra.at(0.,0xc58c8a,.125);
            penumbra.at(.62,0xe1aa94,.156);
            penumbra.at(.89,0xf8bb87,.093);
            penumbra.at(1.,0x805974,0.);
            for (int i=flat?0:14;i>=0;--i) {
                double d=double(i)/14.;
                move(5.1,-1);
                curve(9,14,-1,20,7,31);
                curve(16,43,20,44,12,63);
                curve(6,82,27,95,41,115);
                curve(59,144,48,159,28.8,177);
                if (i) lineWash(penumbra,1.64+9.*d*d);
                else if (flat) stroke(2.,0xc2c2c2);
                else lineWash(kicker,1.83);
            }
            band({47,123},{55,137},{54,144},{43,158},.1,2.1,2.45,.3);
            fill(flat?0xdddddd:0xffedbd,.88);
        }
        // The thin ink border is still visible outside the gleam.
        band({51,148},{45.5,163},{41,174},{25,186},.14,.9,.95,.14);
        fill(flat?0x222222:0x191428);
        move(-5,168);curve(3,182,10,186,16,201);
        line(26,216);line(25,219);line(41,240);line(38,241);
        line(26,252);line(18,248);line(19,269);line(16,270);
        line(20,294);line(18,296);line(21,320);line(18,336);line(-5,334);close();
        if(flat) fill(0x121212);
        else {
            Gradient boards(0,201,25,310);
            boards.at(0,0x0a0921);boards.at(.52,0x110f2a);boards.at(1.,0x0b0a20);
            fill(boards);
        }
        const Color light=flat?0xdadada:0xffe1ae;
        band({-1,175},{6,188},{11,190},{13,201},.16,.82,.24,1.02);fill(light,.76);
        band({13,200},{19,212},{24,213},{24,219},.93,.48,1.23,.79);fill(light,.84);
        band({24,219},{29,228},{36,236},{39.3,240.7},.88,.97,1.22,.33);fill(light);
        band({16.8,248},{17,262},{19,269},{17,268},.29,.81,1.,.31);fill(light,.36);
        band({15.7,270},{15.4,280},{21,292},{17.3,294},.37,.65,1.87,.81);fill(light,.66);
        band({16.6,295},{17,302},{21,316},{17,318},.39,.51,.93,.25);fill(light,.35);
    }

    void fence() {
        const Color dark=flat?0x101010:0x0a091e, light=flat?0x242424:0x201731;
        const Color edge=flat?0x5d5d5d:0xa07a79;
        // Two descending rails, two rising ones, two broken crossed pales.
        // The short opening beside the far stub is sky.
        move(332,330);curve(361,322.3,385,314.,419,303.8);
        line(446,310);line(493,329);line(493,343);
        line(425,315);line(338,343);close();fill(dark);
        band({425,307},{448,313},{467,321},{492,332},.3,1.4,1.8,.85);fill(light);
        move(316,326);line(354,310.5);line(357,308.4);line(361,308);
        line(418,287.5);line(441,288.6);line(493,303);line(493,318);
        curve(472,311,451,303,424,298);curve(400,303,365,315.8,353,322.7);line(326,332);close();fill(dark);
        band({352,313},{377,304},{394,296},{418,291},.5,1,1.3,.22);fill(edge,.49);
        band({438,292},{458,296},{475,302},{494,306},1.1,1.47,1.7,1.5);fill(light);
        move(437,280);line(456,275);line(458,285);line(438,290);close();fill(dark);
        band({443,281},{450,278},{455,276},{455,278.5},.4,.69,1.5,.9);fill(edge,.69);
        move(400,334);curve(413,305,428,288,444,264);
        line(451,248);line(465,227);line(467.8,226.3);line(466,231);
        line(467,244);line(432,301);line(413,336);close();fill(dark);
        band({434,285},{447,273},{465,244},{465,231},1.6,3.77,3.63,.2);fill(light,.53);
        move(405,256);line(410,254);line(411,255);line(414,251);
        curve(424,270,427,282,436,296);
        line(459,341);line(445,343);curve(435,324,423,316,416,293);
        curve(414,283,409,269,405,256);close();fill(dark);
        band({414,254},{424,280},{428,285},{440,309},.51,2.95,1.,.1);fill(light,.56);
    }

    void earth() {
        move(-2,317.6);line(21,318.6);
        curve(32,322.5,43,317.8,50,318.4);
        curve(72,321.5,85,318.6,106,321.6);
        curve(119,324.,156,320.8,177,323.1);
        curve(209,325.4,230,326.8,248,323.9);
        curve(260,319,263,327,273,324.66);
        curve(298,325,306,327,336,320);
        curve(352,322,353,325,377,322);
        line(395,321);line(404,326);line(411,328);
        curve(427,335,456,338,490,341);line(490,365);line(-2,365);close();
        if (flat) fill(0x111111);
        else {
            Gradient g(216,318,216,360);
            g.at(0,0x09081e);g.at(.29,0x0a081b);g.at(1.,0x060617);
            fill(g);
        }
    }
};
} // namespace playphraseme::howl
