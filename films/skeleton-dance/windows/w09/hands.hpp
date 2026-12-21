#pragma once
#include "../../visitor.hpp"

namespace w09 {
using namespace cats;

// Before the roll over the slab, the two fans turn at different rates.
// Points run in screen order on each hand. A short visible end on the
// outside of the right group must not disappear when that hand opens.
struct Hands : Visitor {
    using Visitor::Visitor;
    struct Digit { Point bend, tip; };
    struct Pose { Point palm; Digit fingers[4]; };

    // Hand-keyed bends and free ends. One drawing pair per action.
    // The wrists follow the fans until the arms straighten below them.
    static constexpr Pose left[] = {
        {{214,218}, {{{207,198},{206,190}},{{213,197},{212,188}},{{219,198},{220,189}},{{224,202},{226,194}}}},
        {{214,203}, {{{205,184},{204,173}},{{213,177},{213,164}},{{221,177},{221,165}},{{226,190},{229,183}}}},
        {{215,185}, {{{204,168},{201,151}},{{212,164},{211,147}},{{222,157},{225,146}},{{227,178},{231,166}}}},
        {{215,173}, {{{206,153},{199,142}},{{213,151},{214,141}},{{222,149},{228,139}},{{229,168},{232,157}}}},
        {{214,157}, {{{199,130},{194,145}},{{214,124},{217,129}},{{226,128},{224,139}},{{231,153},{231,139}}}},
        {{216,166}, {{{203,145},{194,161}},{{216,140},{217,148}},{{226,143},{231,159}},{{229,160},{235,159}}}},
        {{215,174}, {{{202,164},{203,188}},{{215,158},{215,187}},{{226,158},{226,187}},{{232,172},{235,182}}}}
    };
    static constexpr Pose right[] = {
        {{257,218}, {{{249,199},{248,191}},{{255,198},{255,190}},{{261,199},{262,191}},{{267,201},{269,194}}}},
        {{257,203}, {{{247,192},{245,185}},{{252,180},{251,165}},{{259,179},{259,166}},{{266,182},{267,168}}}},
        {{256,186}, {{{244,179},{243,166}},{{251,163},{250,150}},{{258,159},{259,149}},{{266,165},{269,151}}}},
        {{256,174}, {{{241,167},{243,154}},{{248,150},{250,140}},{{258,151},{261,140}},{{266,154},{272,146}}}},
        {{254,158}, {{{240,149},{244,141}},{{248,126},{249,129}},{{259,131},{262,129}},{{273,136},{270,147}}}},
        {{255,167}, {{{244,165},{237,158}},{{249,141},{247,154}},{{260,145},{259,152}},{{272,153},{270,170}}}},
        {{256,174}, {{{240,172},{237,182}},{{246,159},{244,173}},{{256,158},{255,186}},{{268,159},{262,184}}}}
    };

    void fan(const Pose (&poses)[7], bool far) {
        // The second exposure holds the same spread. Release only on the
        // intervening slots before the next pair, on the film clock.
        const int key = std::min(5, int(f-2189.)/2);
        const double u = range(f, 2190.+2*key, 2191.+2*key);
        const auto& a = poses[key];
        const auto& b = poses[key+1];
        Point root = mix(a.palm,b.palm,u);
        const double curl = range(f,2196.,2197.);
        const double roll = range(f,2200.,2201.);
        const double sign = far ? -1. : 1.;
        Point wrist = root+Point{0,6};
        Point low = {far?255.:216.,198.};
        if (root.y<193.) {
            bone(low,wrist,5.,sign*1.35);
            knuckle(wrist,4.1,sign*6.);
            if (f>2198.) knob(low,4.5*range(f,2198.,2199.));
        }
        auto palmShape = [&] {
            if (root.y>204.) return;
            knuckle(root,7.4,sign*lerp(-16.,4.,curl));
            if (!style.flat) {
                move(root.x-4,root.y+1);
                curve(root.x-1,root.y-2,root.x+1,root.y+1,root.x+3,root.y);
                stroke(.83,0x92786a,.8);
            }
        };
        if (roll>.5) palmShape();
        for (int i=0; i<4; ++i) {
            const bool thumb = i==(far?0:3);
            Point tip = mix(a.fingers[i].tip,b.fingers[i].tip,u);
            Point bend = mix(a.fingers[i].bend,b.fingers[i].bend,u);
            Point base = root+Point{(i-1.5)*4.4,thumb?1.:-1.7};
            Point joint = mix(base,bend,.5)+Point{sign*(i-1.5)*.62,1.-1.8*roll};
            bone(base,joint,3.6,.45*sign);
            bone(joint,bend,3.55,-.53*sign);
            // Each terminal curls back after its knuckle changes direction.
            Point bias = Point{(i==0?-1.:1.)*(1.05*curl+.4),0};
            band(bend,mix(bend,tip,.35)+bias,mix(bend,tip,.68)+bias,tip,
                 1.8,1.7,1.38,1.18-.63*curl);
            fillEdge(ivory,.95,pen);
            knob(joint,1.73);
            knob(bend,1.82);
            if (curl<1.) knob(tip,1.65*(1.-curl));
        }
        if (roll<=.5) palmShape();
    }

    void draw() {
        // Both hands are behind the cap until the pilot takes over the
        // curling contact. Their visible span is clear of the two cats.
        Layer keep(c);
        move(185,105); line(282,105); line(282,199);
        line(275,199); line(197,197.5); line(185,199); close(); clip();
        fan(left,false);
        fan(right,true);
    }
};
} // namespace w09
