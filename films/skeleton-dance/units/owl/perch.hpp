#pragma once
#include "sprigs.hpp"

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
        return track(f,{{516,862},{528,571},{536,458},{540,394},{542,372},
            {544,355},{546,344},{548,331},{550,321},{552,312},
            {554,298},{556,286},{558,275}});
    }
    double branchScale()const{
        return track(f,{{516,5.4},{535,2.6},{542,1.81},{546,1.56},{550,1.36},
            {552,1.26},{554,1.15},{556,1.068},{558,1.}});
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
        if(view.f<=512.){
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
    // The retreat changes the spacing of the joints as well as the scale.
    // Project the bends independently and carry BOTH sides of each stroke
    // with its wood. Once the camera settles all the offsets are zero.
    struct Timber {
        Point stub,neck,eye,waist,crook,crest,well,lip,rail,knuckle,arch,hook,fingers,wrist;
        double z,roll,taper,depth,spread,ledge;
        explicit Timber(const Camera& v) {
            const double t=v.f;
            z=v.branchScale();
            stub=motion(t,{{544,-42,6},{546,-6,17},{548,15,20},{550,29,18},
                {552,34,33},{554,47,38},{556,60,42},{558,75,39}});
            neck=motion(t,{{546,-22,54},{548,-5,51},{550,3,56},{552,15,64},
                {554,30,60},{556,50,61},{558,69,61}});
            eye=motion(t,{{546,-73,168},{548,-42,167},{550,-12,166},
                {552,5,171},{554,27,166},{556,47.5,167},{558,66,164}});
            waist=motion(t,{{548,-77,265},{550,-54,257},{552,-39,253},
                {554,-16,249},{556,6.5,247},{558,21,246}});
            crook=motion(t,{{544,-41,423},{546,-17,406},{548,-5,390},
                {550,12,380},{552,23,368},{554,39,354},{556,56,337},{558,73,329}});
            crest=motion(t,{{540,-8,367},{542,10,342},{544,20,338},{546,36,327},
                {548,51,314},{550,68,305},{552,78,298},{554,94,285},{556,101,280},{558,109,270}});
            well=motion(t,{{542,76,417},{544,85,402},{546,92,386},{548,101,373},
                {550,119,364},{552,123,350},{554,127,330},{556,132,326},{558,146,311}});
            lip=motion(t,{{540,97,375},{542,108,355},{544,116,340},{546,121,329},
                {548,126,318},{550,139,308},{552,130,302},{554,146,289},{556,150,277},{558,160,270}});
            rail={v.x,v.cap()};
            knuckle=motion(t,{{540,432,374},{542,411,350},{544,397,340},{546,381,327},
                {548,369,315},{550,356,302},{552,348,294},{554,335,284},{556,319,272},{558,305,259}});
            arch=motion(t,{{542,510,389},{544,481,370},{546,460,357},{548,435,342},
                {550,417,333},{552,396,320},{554,381,309},{556,361,292},{558,339,277}});
            hook=motion(t,{{546,505,379},{548,472,368},{550,455,354},
                {552,435,336},{554,412,323},{556,390,307},{558,366,293}});
            fingers=motion(t,{{546,463,399},{548,437,385},{550,415,367},
                {552,391,355},{554,380,344},{556,362,325}});
            wrist=motion(t,{{546,359,395},{548,350,373},{550,333,356},
                {552,327,345},{554,315,328},{556,308,312}});
            roll=track(t,{{550,0},{552,1},{554,1},{556,.3},{558,0}});
            taper=track(t,{{550,1},{554,1},{556,.6},{558,0}});
            depth=track(t,{{548,8.4},{550,7.6},{552,8.3},{554,5.3},{556,2.4},{558,0}});
            spread=track(t,{{542,14},{544,16},{546,14},{548,12},{550,9},{552,4},{554,1.8},{558,0}});
            ledge=track(t,{{544,8.},{546,6.8},{548,5.9},{550,4.},{552,3.8},{554,3.},{556,4.},{558,0.}});
        }
        Point place(double x,double y)const{
            Point p{x,y};
            if(z==1.)return p;
            auto between=[](double v,double a,double b){return unit((v-a)/(b-a));};
            auto at=[&](Point base,Point here){return here+(p-base)*z;};
            auto blendX=[&](Point a,Point b,double left,double right){
                return mix(a,b,between(x,left,right));
            };
            if(y<224.||x<73.||(x==73.&&y>320.)){
                Point tip=at({75,39},stub),knot=at({66,164},eye);
                Point hollow=at({21,246},waist);
                if(y<61.){
                    tip.y-=roll*8.*between(39-y,0,15);
                    tip.x+=roll*(7.*between(x,75,89)-3.*between(56-x,0,14));
                    return mix(tip,at({69,61},neck),between(y,39.,61.));
                }
                if(y<164.)return mix(at({69,61},neck),knot,between(y,70.,157.));
                if(y<246.)return mix(knot,hollow,between(y,183.,246.));
                return mix(hollow,at({73,329},crook),between(y,246.,329.));
            }
            if(x<109.){
                Point inner=at({109,270},crest);
                inner.x=crest.x+(x-109.)*(1.+.28*(z-1.))+taper*3.;
                inner.y-=taper*std::min(9.,std::max(0.,(y-270.)*.48));
                return mix(inner,at({73,329},crook),between(y,309.,329.));
            }
            Point edge=at({160,270},lip);
            if(x<183.){
                Point low=at({146,311},well);
                if(x<146.)return blendX(at({109,270},crest),low,109,146);
                if(x<160.)return mix(edge,low,between(y,270.,311.));
            }
            Point rest=at({247.5,275},rail);
            double under=depth*between(y,278.,292.)*between(335.-x,0.,49.);
            if(y>300.)under*=between(321.-y,0.,21.);
            if(x<247.5){
                Point beam=blendX(edge,rest,160.,227.);
                beam.y+=under*.71+ledge*between(x,160.,170.)*between(214.-x,0.,32.);
                return beam;
            }
            Point joint=at({305,259},knuckle);
            if(x<305.){
                Point beam=blendX(rest,joint,269.,305.);
                double bend=between(x,267.,288.)*between(306.-x,0.,13.);
                beam.x+=spread*bend;
                beam.y+=.56*under+depth*bend+ledge*between(292.-x,0.,20.)*between(300.-y,0.,24.);
                return beam;
            }
            return x<326.?joint:at({339,277},arch);
        }
    };
    void fork(const Timber& wood,double approach){
        // The hook folds in while the two lowest prongs clear the bottom
        // of the field. Keep a single contour from the ridge to the wrist.
        auto joint=[&](double x,double y,double a,double d){
            return mix({x,y},wood.arch+Point{a,d},approach);
        };
        auto hook=[&](double x,double y,double a,double d){
            return mix({x,y},wood.hook+Point{a,d},approach);
        };
        auto tip=[&](double x,double y,double a,double d){
            return mix({x,y},wood.fingers+Point{a,d},approach);
        };
        auto wrist=[&](double x,double y,double a,double d){
            return mix({x,y},wood.wrist+Point{a,d},approach);
        };
        b(joint(322,291,-6,29),joint(327,294,-12,14),joint(330,285,-9,8));
        b(joint(335,274,-6,-2),joint(340,275,0,-2),joint(347,279,6,3));
        b(joint(351,280,10,6),joint(352,287,7,12),hook(357,290.5,-12,-1));
        b(hook(360,294,-8,-1),hook(364,292,-4,1),hook(368,293,1,1));
        b(hook(373,293,10,2),hook(374,299,11,11),hook(370,302,6,14));
        b(hook(368,305,5,19),hook(373,307,3,23),hook(367,313,-2,27));
        b(hook(364,317,-6,31),hook(358,320,-12,32),hook(356,318,-13,29));
        b(hook(354.5,316,-14,27),hook(361,314,-8,24),hook(361.5,312,-6,21));
        b(hook(363,308,-2,17),hook(360,307,-2,14),hook(360,302,-5,13));
        b(hook(355,302,-14,12),hook(354,297,-13,9),joint(350,295,11,18));
        b(joint(345,293,6,18),joint(345,287,6,13),joint(339,288,4,16));
        b(joint(336,288,3,22),joint(337,293,2,27),tip(332.5,295.5,-2,-5));
        b(tip(334.5,301,-3,-4),tip(343,304,1,-1),tip(348,305,1,0));
        b(tip(354,306,2,3),tip(351,310,-5,1),tip(348,310,-10,-1));
        b(tip(344,310,-11,1),tip(340,309.5,-6,3),tip(338,309.5,0,5));
        b(tip(345,314,10,12),tip(343,316,6,13),tip(337.4,315,-12,9));
        b(tip(341,318,-11,12),tip(345,322,3,23),tip(338,321,-10,19));
        l(tip(329.5,322,-17,17));b(tip(338,324,-14,22),tip(340,326,-9,30),tip(330,328.5,-16,28));
        b(tip(322,331,-25,28),wrist(310,324,13,22),wrist(307,311,7,17));
        b(wrist(306,306,5,10),wrist(299,305,5,6),wrist(298,299,4,4));
        b(wrist(298,295,4,1),wrist(299,286,2,0),wrist(296.5,289,0,0));
    }
    // A connected silhouette goes behind the bird. Interrupted, variable
    // width patches of light sit inside the outline, including both knots.
    void bough(){
        if(view.f<540.||!style.perch)return;
        Layer bind(c);
        const Timber wood(view);
        const double approach=1.-range(view.f,556.,558.);
        const double turn=window(view.f,544.,548.,550.,554.);
        auto M=[&](double x,double y){m(wood.place(x,y));};
        auto L=[&](double x,double y){l(wood.place(x,y));};
        auto C=[&](double a,double u,double d,double v,double x,double y){
            b(wood.place(a,u),wood.place(d,v),wood.place(x,y));
        };
        M(-24,-12);L(36,-12);
        C(34,0,31,10,28,10);L(22,7);
        C(19,7,22,17,19,18);L(11,13);
        C(6,20,8,38,16,44);
        C(25,49,29,50,35,58-10*approach);
        C(42,63-10*approach,39,54-9*approach,34,47-7*approach);
        C(20,24,41,21,41,11);L(42,-12);L(51,-12);L(49,8);
        C(57,8,57,13,64,15);C(71,17,71,25,75,26);
        C(78,27,77,16,83,16);C(93,15,90,29,83,32);
        C(80,33,82,39,75,39);C(69,39,57,23,52,25);
        C(47,31-5*approach,61,36,61,43);C(60,52,69,49,70,59);
        C(72,70,63,74,62,79);C(56,94,42,86,41,94);
        C(41,99,44,98,39.5,104);C(35,113,50,109,50,121);
        C(50,125,59,126,60,133);C(62,142,62,145,69,148);
        C(76,153,76,174,63,186);
        C(58,190,63-5*approach,195,55,200);C(49,204,53-4*approach,208,47,215);
        C(37,223,20,230,21.5,246);
        C(23,260,45,265,53,276);C(62,286,58,304,60,309);
        C(60,311,66,310,66,317);
        C(65,324,67,330,73,329.4);
        C(86,328,73.5,315,73.5,307);
        C(73,294,83-6*approach,286-8*approach,92,278-5*approach);
        C(99,272-2*approach,105,268+approach,114,270);C(120,271,121,274-2*approach,129,276);
        C(131,277,130,280,133,282);
        C(143,291,130,303,146,311);
        C(151,311,156,307,156-4*approach,302);
        C(142,293,143,279,153,272);
        C(158,268,160,269.5,166,270);
        C(188,270,202,271,221,273.3);
        C(233,275,254,275,266,275);
        C(276,265+5*approach,284,274,289+2*turn,268+turn);
        C(294+2*turn,263-2*turn,296,258.5,305,258.5);
        C(317,258.2,320.5,268,317.8,276);
        C(316,279,320,281,319,287);
        fork(wood,approach);
        C(291,295,288,294,284,296);
        C(269,301,248,300,225,297);
        C(211,295,204,296,191,293);
        C(179,292,188,298,184,307);
        C(188,326+6*approach,163,351+6*approach,139,339.5+3*approach);
        C(134,339,130,340,127,338);
        C(120-8*approach,329,115-10*approach,318,104+3*approach,321.5+1.9*approach);
        C(114-5*approach,335,111-6*approach,339,98,381);
        L(-24,381);close();
        Gradient bark(71,-15,145,352);
        bark.at(0,0x08061c);bark.at(.53,0x18102f);bark.at(1,ink);
        if(style.flat)color(ink);else cairo_set_source(c,bark.p);
        cairo_fill_preserve(c);
        {
            Layer clipWood(c);clip();
            // The broken silver rim above and below the narrow neck.
            Gradient gleam(25,0,78,325);
            gleam.at(0,0x8a7aa4);gleam.at(.5,0xab9fc3);gleam.at(1,0xb59dc0);
            auto light=[&]{if(style.flat)fill(0x999999);else fill(gleam);};
            M(7,35);C(10,38,14,42,15,46);C(11,45,9,39,7,35);light();
            if(view.f>552.){
                M(55-5*approach,37-13*approach);
                C(60,42,60,44,59+3*approach,48+8*approach);
                C(56+2*approach,48,57,42,55-5*approach,37-13*approach);light();
                M(63,52);C(71,55,69,67,64,71);C(60,71,69,61,63,52);light();
            }
            if(approach<1.){
                M(39,96);C(43,98,35,102,38,108);L(41,112);
                C(34,111,34,102,35,99);L(39,96);light();
            }
            M(46-7*approach,121-14*approach);C(48,125,57,125,59,134);
            C(60,144,64,146,68,148);
            C(74,154,74,174,59-3*approach,187+9*approach);
            C(54-7*approach,188+20*approach,60,182,62,177);
            L(57.5,175);C(57,172,62,168,58,164);
            C(62,151,57,151,60,148);
            C(55,143,55,138,51,134);L(52.5,131);
            C(48,127,46,126,46-7*approach,121-14*approach);light();
            Point knot=wood.place(66,164);
            oval(knot.x,knot.y,2.85*wood.z,5.95*wood.z,7.+9.*(1.-range(view.f,556.,558.)));fill(ink);
            if(approach<1.){
                M(44,133);C(47,133,52,140,50,142);C(48,141,44,137,44,133);light();
                M(40,293);C(45,301,46,305,45,308);C(42,308,44,304,40,293);light();
            }
            M(50,205);C(44,221,25,219,16,236);L(14,250);
            C(13,253,17,257,18.5,265);
            C(25,265,24,274,37,272);L(47,279);
            C(51,290,54,300,56,311);
            C(57,316,61,311,62,322);C(66,334,66,315,64,314);
            L(58,309);C(58,289,57,280,42,271);
            C(8,253,16,235,42,219);C(47,215,50,212,50,205);light();

            // The crescent over the S has two breaks. Leave a dark line
            // between every patch of reflected light and the sky.
            M(80-2*approach,292+5*approach);C(84-3*approach,285-6*approach,102,269,110,271.6);
            C(119,272,125,279-5*approach,129,277+approach);L(129,282+3*approach);
            C(122,278+2*approach,119,276,115,276.5);L(109,274+3*approach);
            C(100,273+4*approach,93-5*approach,285-3*approach,88-5*approach,285+4*approach);
            L(80-2*approach,292+5*approach);light();
            M(130,283);C(138,286,135,294,135,300);
            C(132,294,133,289,130,283);light();
            M(135,302);C(139,307,140,310,144,311);
            C(139,313,135,308,135,302);light();
            M(184,307);C(185,316,180,326,173,330);
            C(178,324,182,315,184,307);light();

            Gradient gold(143,283,318,269);
            gold.at(0,0xc5aac4);gold.at(.21,0xffdda7);gold.at(.7,0xf9d9b4);gold.at(1,0xffe3ae);
            auto rim=[&]{if(style.flat)fill(0xababab);else fill(gold);};
            M(149,293+3*approach);C(144.5,282,152,270.5,160,271);
            C(178,273,192,270,221,274.8);
            C(208,275,198,272,175,274);L(170,275);
            C(160,273+4*approach,159,273+6*approach,162,280);
            C(155,282-3*approach,155,285,159-4*approach,291-6*approach);
            C(152,287-5*approach,152,285,149,293+3*approach);rim();
            M(270,274+2*approach);C(279,268+4*approach,284,276,292+2*turn,268+turn);
            C(296+2*turn,264-2*turn,299,260,305,260.2);
            C(317,261,318.5,271,316,277);
            C(315,280,319,281,317,286);
            C(311,280,316,277,311+3*turn,273-6*approach);
            C(304,270-4*approach,305,262+2*approach,295+1.8*turn,269+approach);
            C(287,274,286,275,270,274+2*approach);rim();
            if(view.f>557.){
                Point hole=wood.place(310,266.5);
                double q=range(view.f,557.,558.);
                oval(hole.x,hole.y,4.65*q,2.56*q,25.);fill(ink);
            }
            if(view.f>=557.||int(view.f)==552){
                M(330,285);C(333,279,336,276,342,279);L(345,281);
                C(338,279,335,281,330,285);light();
            }
        }
        // The thin division under the fingers is angular. The two ends
        // stay planted while the moving branch below passes in front.
        if(approach<1.){
            shift(approach*(wood.fingers.x-345.),approach*(wood.fingers.y-299.));
            move(329,327);line(335,339.6);line(350,336.8);stroke(1.74,ink);
            move(344,338);curve(348,347,346,348,355.7,346);stroke(1.91,ink);
        }
    }
    void breeze() {
        if(view.f<548.)return;
        Sprigs wind(c,ink,view.f);
        wind.overhead();
        wind.underfoot();
    }
};
} // namespace owl
