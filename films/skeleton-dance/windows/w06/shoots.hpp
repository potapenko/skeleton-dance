#pragma once
#include "../../../../engine/scene.hpp"
#include "../../../../engine/clock.hpp"

namespace playphraseme::howl {

// Each shoot pivots at its own fork. Split the tips explicitly: a pair
// can overlap in projection without becoming one permanently wide bud.
struct Shoots : Brush {
    Color ink;
    int drawing;
    double phase;
    Shoots(cairo_t* c,const Cue& cue,bool flat) : Brush(c),
        ink(flat?0x151515:0x110e27),drawing(cue.drawing),phase(cue.phase()) {}

    // The overswing is already present in the key positions. Carry the
    // tangent through moving keys but stop at an actual reversal.
    template<class T> Point point(const T (&table)[16], Point T::*member, bool tree=false) const {
        auto key=[&](int i) {
            // The two left branches are exposed a beat early at 1452
            // and then held. The right spray continues without the skip.
            int d=drawing+i;
            if (tree && d==1452) ++d;
            Point p=table[(d-1438+16)%16].*member;
            // The long twig falls short of its normal return at 1501.
            if (tree && d==1501) p=p+Point{-3.12,1.08}*range(p.x,48.,86.);
            if (!tree && d==1502) p=p+Point{-1.6,-.13}*range(p.y,285,170);
            if (!tree && d==1518) p=p+Point{1.91,.35}*range(p.y,285,170);
            if (!tree && d==1574) p=p+Point{2.43,1.06}*range(p.y,285,170);
            return p;
        };
        if (phase==0.) return key(0);
        auto coord=[&](double Point::*axis) {
            return track(phase,{{-1,key(-1).*axis},{0,key(0).*axis},
                                {1,key(1).*axis},{2,key(2).*axis}});
        };
        return {coord(&Point::x),coord(&Point::y)};
    }

    void bud(Point base,Point direction,double rx,double ry) {
        Layer local(c);
        shift(base.x,base.y);
        cairo_rotate(c,std::atan2(direction.x,-direction.y));
        scale(rx,ry);
        move(-.09,1.08);
        curve(-.41,.98,-1.07,.52,-.99,-.13);
        curve(-.91,-.74,-.52,-1.08,.14,-1.01);
        curve(.81,-.97,1.06,-.48,.96,.03);
        curve(.87,.57,.33,.89,-.09,1.08);
        close();fill(ink);
    }

    void sprig(Point p,Point q,Point r,Point s,double width) {
        // All adjoining cubics meet on the same cross-section. Individual
        // spans still swell and taper between the joints. A round cap fills
        // the outside of the bend without leaving square butt ends.
        constexpr double joint=.962;
        band(p,q,r,s,joint,width*.54,width*.416,joint);
        fill(ink);
        round(p,joint,ink);
        round(s,joint,ink);
    }

    void upper() {
        // Small fork fixed on the upper crook. One side carries a single
        // bud. The second leaves the frame even at maximum deflection.
        struct Branch { Point arc, fork, seed, left, right; };
        static constexpr Branch twig[16]={
            {{23,63},{23,47},{29,15},{41,-5},{50,-5}},
            {{29,59},{30,40},{30,14},{38,-5},{47,-5}},
            {{33,58},{32,37},{29,10},{36,-5},{43,-5}},
            {{36,59},{38,36},{33,12},{34,-5},{43,-5}},
            {{36,60},{40,32},{34,13},{33,-5},{43,-5}},
            {{40,60},{46,31},{44,19},{41,-5},{51,-5}},
            {{40,60},{49,39},{47,22},{48,-5},{56,-5}},
            {{45,60},{52,43},{55,33},{59,-5},{67,-5}},
            {{48,60},{61,43},{67,28},{74,-5},{81,-5}},
            {{39,60},{46,50},{62,31},{75,-5},{81,-5}},
            {{34,60},{41,49},{60,28},{79,-5},{88,-5}},
            {{30,60},{39,44},{59,25},{79,-5},{87,-5}},
            {{27,60},{31,49},{50,24},{77,-5},{88,-5}},
            {{27,60},{30,45},{44,21},{62,-5},{83,-5}},
            {{25,60},{27,42},{35,19},{51,-5},{69,-5}},
            {{23,60},{24,40},{33,17},{46,-5},{60,-5}}
        };
        auto t=[&](auto member){return point(twig,member,true);};
        Point p=t(&Branch::fork),a=t(&Branch::arc),b=t(&Branch::seed);
        Point l=t(&Branch::left),r=t(&Branch::right);
        Point turn=(p-Point{20.5,87.5})*.165;
        sprig({21.,87.5},mix({21.,87.5},a,.49)+Point{1.,0},a-turn,a,2.55);
        sprig(a,a+turn,p-(b-a)*.19,p,2.32);
        sprig(p,mix(p,b,.52),b,b,2.25);
        sprig(b,mix(b,l,.31),mix(b,l,.67),l,2.14);
        sprig(p,mix(p,r,.3)+Point{-2.2,0},mix(p,r,.7)+Point{-1.5,0},r,2.25);
        bud(b,l-p,3.45,8.36);

        // The long branch carries two distinct buds lower down. At its
        // farthest lean two pairs of returning tips enter from the top.
        struct Fork { Point bend, joint, low, high, a, b, c, d; };
        static constexpr Fork branch[16]={
            {{61,101},{92,23},{78,74},{84,55},{106,-10},{116,-27},{124,-10},{140,-23}},
            {{71,101},{95,24},{85,73},{89,54},{106,-10},{114,-28},{120,-10},{132,-24}},
            {{75,101},{95,32},{91,79},{98,58},{108,-9},{114,-25},{120,-10},{128,-26}},
            {{81,101},{100,33},{97,82},{103,61},{106,-8},{107,-23},{118,-8},{122,-25}},
            {{88,101},{102,39},{100,84},{109,64},{101,-2},{101,-18},{111,-2},{117,-16}},
            {{91,101},{111,43},{107,86},{118,66},{112,-2},{116,-17},{122,-1},{131,-16}},
            {{95,101},{120,43},{113,88},{125,70},{124,1},{128,-18},{137,2},{147,-14}},
            {{99,101},{131,52},{117,90},{131,72},{143,-3},{151,-20},{152,5},{162,-12}},
            {{99,101},{145,50},{124,89},{141,76},{160,10},{168,-9},{166,21},{174,6}},
            {{91,101},{145,50},{118,89},{136,73},{162,12},{170,-7},{170,19},{177,4}},
            {{82,101},{137,51},{111,88},{130,74},{163,13},{176,-4},{172,21},{179,8}},
            {{76,101},{134,40},{105,83},{123,68},{158,14},{172,-1},{170,21},{182,5}},
            {{71,101},{125,39},{95,80},{113,67},{156,12},{172,0},{169,16},{180,6}},
            {{70,101},{119,30},{93,78},{113,61},{147,3},{164,-12},{156,11},{171,1}},
            {{65,101},{110,26},{88,76},{107,59},{134,-1},{150,-12},{146,5},{161,-6}},
            {{64.65,101},{105,17},{83,74.5},{96.2,56.3},{117,-2},{128,-16},{128,1},{146,-9}}
        };
        auto at=[&](auto member){return point(branch,member,true);};
        Point m=at(&Fork::bend),j=at(&Fork::joint),low=at(&Fork::low),high=at(&Fork::high);
        Point root{52.4,142.4};
        Point tangent=(j-root)*.121;
        double lean=unit((m.x-61.)/38.);
        sprig(root,root+Point{3.+14.*lean,-13},m-tangent,m,2.57);
        struct Rise { Point shoulder; };
        static constexpr Rise rise[16]={
            {{75,55}},{{81,55}},{{88,55}},{{96,55}},{{102,55}},{{110,55}},{{118,55}},{{130,55}},
            {{142,55}},{{139,55}},{{132,55}},{{116,55}},{{103,55}},{{96,55}},{{88,55}},{{80,55}}
        };
        Point shoulder=point(rise,&Rise::shoulder,true);
        Point turnUp=(j-m)*.128;
        sprig(m,m+tangent,shoulder-turnUp,shoulder,2.08);
        sprig(shoulder,shoulder+turnUp,mix(shoulder,j,.76),j,1.93);
        Point attach=mix(root,m,.42)+Point{.9,0};
        sprig(root,attach+Point{-1.8,2.},low+(low-high)*.53,low,2.15);
        sprig(low,mix(low,high,.24),mix(low,high,.63),high,1.79);
        double returnBend=range(high.x,114,95);
        bud(low,high-attach,4.11-.63*returnBend,8.52-1.85*returnBend);
        bud(high,high-low+Point{3.2,.0},3.94,8.28);
        auto prong=[&](Point u,Point v,double drift) {
            sprig(j,mix(j,u,.45)+Point{drift,-1.4},mix(j,u,.83),u,2.11);
            lineTo(u,v,1.63,ink);
            bud(u,v-j,4.13,8.72);
            bud(v,v-u,3.93,8.81);
        };
        prong(at(&Fork::a),at(&Fork::b),-3.4);
        prong(at(&Fork::c),at(&Fork::d),1.);
    }

    void rush() {
        // The pairs of lower heads ride a different bend from the crown.
        struct Reed {
            Point waist, fork, left, right;
            Point low, high, middle, first, second, top;
        };
        static constexpr Reed reed[16]={
            {{385,225},{396,169},{414,115},{424,109},{401,231},{403,211},{403,181},{432,120},{440,106},{451,94}},
            {{389,225},{397,161},{412,111},{423,105},{404,233},{406,209},{402,182},{426,120},{432,108},{444,94}},
            {{400,225},{398,162},{406,112},{417,104},{410,233},{411,212},{407,180},{419,118},{426,103},{437,91}},
            {{406,225},{398,161},{404,112},{416,101},{417,236},{416,214},{408,182},{416,120},{422,103},{431,91}},
            {{411,225},{402,154},{400,111},{410,100},{422,239},{422,217},{412,180},{415,119},{419,104},{427,91}},
            {{415,225},{410,159},{408,115},{420,102},{426,240},{429,220},{420,180},{425,122},{429,108},{434,94}},
            {{422,225},{420,166},{424,121},{431,108},{431,245},{435,224},{430,185},{437,128},{439,110},{445,96}},
            {{433,225},{432,167},{433,124},{440,111},{437,248},{442,226},{438,187},{447,130},{451,113},{453,97}},
            {{439,225},{448,182},{449,129},{455,118},{441,248},{450,229},{452,192},{465,132},{464,116},{464,102}},
            {{431,225},{446,178},{450,130},{459,118},{437,248},{445,230},{451,192},{466,134},{468,119},{468,104}},
            {{420,225},{445,163},{453,126},{463,117},{433,246},{442,226},{446,189},{470,133},{471,118},{472,103}},
            {{413,225},{445,166},{457,127},{468,119},{425,245},{435,226},{442,187},{473,134},{476,120},{479,105}},
            {{406,225},{441,168},{461,124},{469,124},{416,240},{427,224},{428,187},{475,134},{478,121},{482,108}},
            {{401,225},{422,173},{448,121},{459,116},{410,239},{423,221},{427,185},{467,132},{472,118},{476,105}},
            {{394,225},{411,171},{434,120},{446,114},{407,237},{415,217},{419,183},{454,130},{461,116},{467,100}},
            {{389,225},{403,169},{422,116},{433,112},{403,233},{409,213},{412,182},{444,125},{452,111},{459,96}}
        };
        auto at=[&](auto member){return point(reed,member);};
        Point w=at(&Reed::waist),j=at(&Reed::fork);
        Point l=at(&Reed::left),r=at(&Reed::right);
        Point low=at(&Reed::low),high=at(&Reed::high);
        Point mid=at(&Reed::middle),u=at(&Reed::first),v=at(&Reed::second),z=at(&Reed::top);
        struct Arc { Point joint, foot, bend; };
        static constexpr Arc lower[16]={
            {{387.7,249},{390,279},{387,278}},{{395,243},{396,279},{393,278}},
            {{403,243},{404,279},{399,278}},{{410,237},{408,279},{405,278}},
            {{414,235},{412,279},{407,278}},{{418,227},{417,279},{410,278}},
            {{424,221},{419,279},{412,278}},{{434,219},{421,279},{416,278}},
            {{436,245},{426,279},{419,278}},{{432,239},{422,279},{414,278}},
            {{419,233},{413,279},{404,278}},{{409,245},{405,279},{397,278}},
            {{402,248},{399,279},{393,278}},{{399,251},{397,279},{394,278}},
            {{395,248},{396,279},{391,278}},{{389,250},{393,279},{389,278}}
        };
        Point joint=point(lower,&Arc::joint), foot=point(lower,&Arc::foot);
        Point bend=point(lower,&Arc::bend),root{391,325};
        // The roots stay behind the crossing. The stems bow through the
        // reveal at the right of the moon before the heavy ends follow.
        Point turn=(joint-root)*.15;
        sprig(root,mix(root,bend,.6),bend-turn,bend,3.4);
        sprig(bend,bend+turn,mix(bend,joint,.7),joint,3.0);
        Point tension=(j-joint)*.25;
        Point k=mix(mix(joint,j,.48),w,range(joint.y,230,242));
        sprig(joint,mix(joint,k,.53)+Point{-1.5,0},k-tension*.48,k,2.16);
        sprig(k,k+tension*.48,mix(k,j,.57)+Point{-2.7,0},j,2.25);
        double extended=range(j.x,431,447);
        double tight=range(j.x,410,396);
        double curve=-6.1-2.7*tight+4.1*extended;
        Point bow=mix(j,l,.44)+Point{curve,1.};
        sprig(j,bow,l+(j-l)*.31+Point{curve*.81,0},l,2.37);
        sprig(j,mix(j,r,.23)+Point{1.4,-2.},mix(j,r,.58)+Point{-4.6+7.1*extended,1.},r,2.33);
        bud(l,l-bow,3.56,9.27);
        bud(r,r-j,3.75,9.2);

        sprig(joint,mix(joint,mid,.45)+Point{-.9+5.7*extended,0},mid+(mid-u)*.3,mid,2.56);
        sprig(mid,mid+(u-mid)*.32+Point{-2.+4.*extended,0},
              mix(mid,u,.69)+Point{-4.+6.1*extended,0},u,2.2);
        lineTo(u,v,1.82,ink);lineTo(v,z,1.82,ink);
        bud(mid,u-joint,3.78,9.45);
        bud(u,v-mid,3.74,8.27);bud(v,z-u,3.95,8.26);bud(z,z-v,4.10,9.1);
        Point bowOut=(low-root)*.135;
        sprig(root,mix(root,foot,.38),foot-bowOut,foot,2.82);
        sprig(foot,foot+bowOut,low+(low-high)*.58,low,2.66);
        lineTo(low,high,1.75,ink);
        bud(low,high-low,4.11,9.18);
        bud(high,high-low,3.54,8.42);
    }
};
} // namespace playphraseme::howl
