#pragma once
#include "gaze.hpp"

namespace owl {
struct Camera {
    double f,x,y,r;
    explicit Camera(double t):f(t) {
        // Track the two visible arcs on opposite sides of the retreat.
        x=track(t,{{516,245},{537,243},{542,242.6},{548,243.8},{554,244.5},{558,247.5}});
        y=track(t,{{516,98},{533,151},{539,178},{542,182.4},{548,190.4},{554,193.1},{558,198.8}});
        r=track(t,{{516,606},{528,461},{534,318},{538,266.5},{540,250.9},
                   {542,231.3},{544,218.2},{546,204.1},{548,192.4},{550,176.5},
                   {552,169.6},{554,157.6},{556,147.9},{558,140.3}});
    }
    double zoom()const{return r/140.3;}
    Point screen(Point v)const{return Point{x,y}+(v-Point{247.5,198.8})*zoom();}
    // The supporting wood and the disc are separate planes.
    double cap()const{
        return track(f,{{516,862},{528,571},{536,458},{540,394},{542,379},
            {544,355},{546,342},{548,329},{550,318},{552,312},
            {554,297},{556,288},{558,275}});
    }
    double branchScale()const{
        return track(f,{{516,5.4},{535,2.6},{542,1.81},{546,1.56},{550,1.31},
            {554,1.12},{558,1.}});
    }
    void wood(Brush& d)const{
        d.shift(x,cap());d.scale(branchScale(),branchScale());d.shift(-247.5,-275.);
    }
    void apply(Brush& d)const{
        d.shift(x,y);d.scale(zoom(),zoom());d.shift(-247.5,-198.8);
    }
};

struct Perch: Brush {
    const Camera& view;
    const Direction& style;
    static constexpr Color ink=0x09081e;
    Perch(cairo_t* ctx,const Camera& camera,const Direction& s):Brush(ctx),view(camera),style(s){}
    void sky() {
        if(view.f<514.5){
            paint(0x09081c);
            if(!style.flat){
                halo({243,168},316,245,0x34213e,.3);
                if(int(view.f)==481||int(view.f)==483){
                    // Keep both brief onsets. The original white field
                    // is reduced to a muted violet change in the dark.
                    paint(0x453755);
                    halo({239.,170.},344,284,0x976b8e,.31);
                }
            }
            return;
        }
        Gradient twilight(0,0,25,382);
        twilight.at(0,0x19133d);twilight.at(.27,0x463067);
        twilight.at(.66,0x896195);twilight.at(.92,0x573e73);twilight.at(1,0x27204a);
        if(style.flat)paint(0x694878);else paint(twilight);
        Layer keep(c);view.apply(*this);
        if(!style.flat){
            halo({215,211},234,252,0xe78da6,.47);
            halo({249,193},174,176,0xffc689,.79);
            halo({248,193},149,153,0xffde91,.66);
        }
        oval(247.5,198.8,140.3,142.);
        if(style.flat){fill(style.moon);return;}
        Gradient m(229,130,217);
        m.at(0,0xffffea);m.at(.41,0xfff8d1);m.at(.81,style.moon);m.at(1,blend(style.moon,0xf4ae72,.59));
        fillEdge(m,1.35,0xfff4c8);
        oval(247.5,198.8,139.7,141.45);clip();
        Random rng{93751};
        for(int j=0;j<42;++j){
            const double a=rng.between(0,2*pi),dist=rng.between(86,144);
            halo({247+dist*std::cos(a),199+dist*std::sin(a)},rng.between(6,25),
                 rng.between(5.,23.),j%3?0xe7a676:0xfffae8,.068);
        }
    }
    void bough(){
        if(view.f<536.||!style.perch)return;
        Layer bind(c);view.wood(*this);
        // The main branch is the support. Only the free wood flexes.
        double bend=track(view.f,{{538,35.},{544,27.},{546,22.},{548,16.},{550,10.},{554,4.},{558,0.}});
        const double drop=track(view.f,{{538,5.},{542,6.},{544,10.5},{546,4.2},
                                       {548,3.},{550,.6},{552,0}});
        move(-14,-16);line(59,-16);curve(50,7,58,17,82,23);
        curve(105,28,95,38,89,36);curve(85,35,89,31,82,33);
        curve(75,36,80,45,78,53);curve(69,47,71,41,63,38);
        curve(54,36,55,53,62,62);curve(73,79,70,92,61,99);
        curve(45,115,65,119,70,133);curve(81,149,67,166,52,182);
        curve(46,194,29,201,22,213);
        curve(7,243,41,253,48,270);
        curve(57,286,57,310,76,314);
        curve(68,288,88,268,104,271);
        curve(128,274,126,299,149,299);
        curve(164,300,143,275,160,273);
        curve(210,270,251,287+drop,286+bend,273+drop);
        curve(299+bend,267+drop,303+bend,255+drop,316+bend,265+drop);
        curve(321+bend,267+drop,319+bend,278+drop,317+bend,283+drop);
        curve(322+bend,299,344+bend,313,352+bend,313);
        curve(345+bend,319,339+bend,314,336+bend,315);
        line(344+bend,322);line(334+bend,321);line(339+bend,327);
        curve(312+bend,330,305+bend,313,298+bend,289);
        curve(271,311,218,295,184,296);
        curve(190,338,151,357,121,329);
        curve(101,312,122,365,79,378);line(-15,378);close();
        if(style.flat)fill(ink);else{
            Gradient wood(71,-15,145,352);
            wood.at(0,0x08061c);wood.at(.53,0x18102f);wood.at(1,ink);
            fill(wood);
        }
        // A hand-shaped fork is part of the wood in this view.
        {
        Layer detail(c);shift(bend,drop);
        Point base{318,289};
        double flick=std::sin((view.f-558.)*pi/8.);
        Point knob{340,279+flick};
        band(base,{332,303},{329,267},knob,6.3,2.8,6.,4.7);fill(ink);
        band(knob,{350,282},{351,301},{366,300+flick},4.8,1.2,2.2,4.9);fill(ink);
        move(357,299);curve(360,289,381,292,370,305);curve(364,315,374,310,359,320);
        curve(356,321,360,308,361,305);close();fill(ink);
        move(333,320);curve(328,340,351,343,346,331);
        curve(345,345,354,346,357,344);stroke(1.34,ink);
        }
        if(!style.flat) {
            move(1,181);curve(27,113,44,121,28,66);
            curve(44,124,41,157,1,181);fill(0x4a2e5d,.28);
            move(7,344);curve(27,308,-13,274,13,247);
            curve(6,276,57,333,7,344);fill(0x442c58,.38);
            move(82,307);curve(101,282,111,284,124,311);
            curve(100,291,122,334,112,355);curve(106,319,103,295,82,307);fill(0x3b2c51,.33);
            move(141,325);curve(174,338,154,280,182,283);
            curve(163,297,184,340,141,325);fill(0x3b3159,.35);
            oval(63,143,5.4,11.3,4);fill(0x9d83ae,.66);
            oval(61,141,3.91,8.9,-2);fill(0x100c25);
            move(283+bend,280+drop);curve(301+bend,267+drop,309+bend,267+drop,318+bend,286+drop);
            curve(304+bend,275+drop,302+bend,274+drop,283+bend,280+drop);fill(0x926a80,.54);
            // One thin broken highlight. The silver side looks at the disc.
            move(45,62);curve(59,68,69,84,58,96);stroke(2.08,0xa185b0,.78);
            move(55,122);curve(78,140,62,169,44,182);stroke(2.75,0xa99ccb,.85);
            move(55,175);curve(36,199,1,202,14,239);
            curve(24,264,45,258,51,286);stroke(4.1,0xab9fc3,.75);
            move(77,302);curve(83,256,122,266,134,288);stroke(3.36,0xc5aac4,.84);
            move(143,298);curve(168,311,125,257,178,271);stroke(3.2,0xffdda7,.74);
            move(162,274);curve(183,271,190,275,220,276);stroke(1.73,0xf9d9b4,.91);
            move(278+bend,275+drop);curve(292+bend,270+drop,302+bend,255+drop,315+bend,265+drop);stroke(2.35,0xffe3ae,.88);
            move(133,337);curve(150,348,188,331,179,301);stroke(2.21,0x78618f,.8);
            move(34,274);curve(35,308,41,313,58,318);stroke(2.74,0x47406a);
            oval(307+bend,267+drop,5,2.15,21);fill(ink);
        }
    }
    void breeze() {
        if(view.f<544.)return;
        Layer bind(c);view.wood(*this);
        double phase=(view.f-561)*pi/8.;
        double flex=std::sin(phase)*8.,wind=std::sin(phase+.62)*14.;
        Point fork{234.+wind*.35,29.+flex*.7};
        band({130,-8},{143,5},{165,28},fork,3.,2.,.92,1.04);
        fill(ink);
        for(int i=0;i<2;++i) {
            Point end{305+wind-i*13.,47.+flex+i*10.};
            band(fork,fork+Point{22.,-1.3},end-Point{22.,14.+flex*.3},end,
                 1.22,1.31,.86,.52);fill(ink);
            oval(end.x,end.y,9.35,3.8,13.+flex+i*10);fill(ink);
        }
        oval(fork.x,fork.y,10.3,4.,22);fill(ink);
        oval(155+wind*.35,13+flex*.62,9.,4.,48.);fill(ink);
        move(214,373);curve(287,310+flex,348,407,412,352+wind*.4);stroke(2.17,ink);
        oval(399,355+wind*.4,10.3,4.4,-15);fill(ink);
    }
};
} // namespace owl
