#pragma once
#include "performance.hpp"
#include "../../units/owl/perch.hpp"

namespace playphraseme::gust {

// The eight-drawing oscillation at the join shortens to four drawings,
// then travels to the right in two distinct stages. It does not restart
// with the bird. The far spray leaves the frame during the second stage.
struct WindKey {
    Point little,joint,upper,lower,far;
    double a,b,c;
};

inline WindKey wind(int n) {
    static constexpr WindKey first[]={
        {{152,20},{238,28},{306,40},{303,57},{384,11},40,20,26},
        {{148,17},{236,34},{304,38},{302,50},{385,4},45,13,22},
        {{150,21},{231,32},{304,42},{302,55},{384,-3},30,-6,-4},
        {{150,20},{237,21},{304,47},{301,61},{385,2},39,7,0},
        {{157,12},{235,27},{308,41},{307,56},{397,9},51,30,27},
        {{166,13},{234,39},{311,40},{307,52},{402,5},28,11,13},
        {{167,20},{241,37},{315,35},{315,49},{410,-2},8,-12,-10},
        {{171,23},{239,25},{320,36},{323,52},{415,3},21,-6,-13},
        {{172,21},{245,26},{321,40},{331,53},{417,5},24,8,7},
        {{177,18},{247,36},{324,35},{328,48},{418,6},39,15,18},
        {{184,18},{252,42},{329,29},{333,42},{427,4},5,-6,-6},
        {{186,18},{252,33},{326,34},{331,49},{431,7},-6,-6,-11},
        {{189,26},{259,31},{336,42},{337,53},{436,11},24,5,4},
        {{190,20},{262,39},{338,35},{341,47},{437,11},22,2,3},
        {{196,18},{265,44},{347,28},{349,43},{446,11},32,-2,13},
        {{200,27},{261,37},{345,34},{348,47},{448,13},15,-9,-10},
        {{203,32},{267,30},{347,42},{354,54},{451,16},10,-14,0},
        {{198,21},{269,35},{351,39},{353,51},{457,18},6,7,4},
        {{207,19},{277,44},{358,32},{356,45},{458,23},26,18,24},
        {{205,20},{275,42},{356,32},{356,44},{461,15},8,1,0},
        {{207,27},{279,36},{358,39},{359,52},{453,13},10,-8,0},
        {{203,25},{274,34},{355,37},{357,48},{459,18},17,-4,3}
    };
    static constexpr WindKey reach[]={
        {{221,25},{293,40},{363,28},{370,43},{468,17},8,4,-7},
        {{232,29},{325,35},{380,30},{384,48},{478,16},9,-18,4},
        {{243,39},{316,31},{388,32},{392,46},{482,19},5,5,6},
        {{249,41},{315,39},{405,33},{402,44},{486,29},15,10,9},
        {{258,31},{324,45},{408,30},{415,43},{500,19},26,-6,0},
        {{270,28},{324,35},{417,33},{429,42},{512,12},22,-8,-10},
        {{281,37},{330,30},{427,38},{433,51},{521,17},4,9,9},
        {{293,44},{341,38},{452,46},{437,55},{530,23},11,11,18},
        {{294,39},{344,43},{439,35},{442,50},{530,20},12,9,13},
        {{293,33},{343,40},{434,33},{446,43},{534,13},25,-16,-11},
        {{292,34},{340,34},{438,36},{440,53},{532,13},10,-8,5}
    };
    if(n>=807) {
        if(n<=813)return reach[n-807];
        if(n<=822 || n>=846)return reach[7+(n-814)%4];
        if(n<=829) {
            auto q=reach[829-n];
            if(n==823) {q.upper={434,38};q.lower={437,49};q.joint={342,49};}
            if(n==825) {q.upper={408,34};q.lower={414,48};q.joint={320,26};}
            if(n==827) {q.little={238,23};q.upper={389,27};q.lower={393,39};q.joint={322,43};}
            if(n==829) {q.little={222,25};q.upper={375,37};q.lower={372,49};q.joint={314,27};}
            return q;
        }
        if(n>=839)return reach[n-839];
        return first[18+(n-830)%4];
    }
    int age=n-(n>=790?790:n>=734?734:670);
    if(age<=0 || age>=48)return first[n%4];
    if(age>=16 && age<=32) return first[18+(age-16)%4];
    if(age<=15)return first[age+2];
    if(age%2==0)return first[50-age];
    // On the return stroke the projected lengths reverse but the cycle
    // of the two crossing shoots continues in its original direction.
    static constexpr WindKey restoring[]={
        {{206,26},{267,37},{349,34},{354,49},{454,12},9,-6,-2},
        {{194,22},{264,36},{345,39},{349,50},{448,14},22,8,11},
        {{193,23},{259,36},{343,33},{340,46},{439,9},14,-4,-9},
        {{190,19},{256,37},{330,37},{332,49},{427,8},21,8,6},
        {{183,20},{249,30},{325,33},{328,48},{416,4},4,-16,-7},
        {{176,18},{247,35},{322,41},{320,52},{410,3},28,10,12},
        {{158,15},{236,23},{309,37},{308,52},{398,7},29,-6,3},
        {{150,15},{235,36},{305,43},{304,55},{390,3},40,6,10}
    };
    return restoring[(age-33)/2];
}

struct Sprays : owl::Sprigs {
    const WindKey a,z;
    const double u;
    Sprays(cairo_t* cr,double f):owl::Sprigs(cr,owl::Perch::ink,f),
        a(wind(int(f))),z(wind(int(f)+1)),u(ease(f-std::floor(f))){}
    Point get(Point WindKey::*v) const {return mix(a.*v,z.*v,u);}
    double get(double WindKey::*v) const {return lerp(a.*v,z.*v,u);}
    double beat(double a,double b,double d,double e) const {
        return channelAt({a,b,d,e,a,b,d,e});
    }

    Point four(Point a,Point b,Point d,Point e) const {
        return {beat(a.x,b.x,d.x,e.x),beat(a.y,b.y,d.y,e.y)};
    }
    // At the second extension both little buds are on side shoots.
    // Follow the deflected stem from its actual seat on the upper trunk.
    void extended(Point near,Point joint,Point high,Point low) {
        Point first=four({178,21},{162,8},{168,7},{172,16});
        Point second=four({249,19.5},{260,33},{262,34},{245,16});
        Point split=four({366,46.6},{348,35.8},{348,34.5},{348,45.1});
        move(48,14);
        b(four({88,-3},{91,7},{85,18},{83,4}),four({103,-11},{121,-6},{125,-1},{119,27}),first);
        b(four({200,22},{187,13},{205,0},{201,13}),
          four({228,19},{225,35},{231,24},{218,6}),second);
        Point controlA=four({316,19},{291,30},{287,45},{286,24});
        Point controlB=four({310,35},{308,20},{322,39},{312,43});
        b(controlA,controlB,split);
        stroke(1.58,ink);
        m(split);
        b(four({394,48},{375,40},{380,26},{377,46}),
          four({415,46},{414,40},{411,33},{408,28}),high);stroke(1.43,ink);
        m(split);
        b(four({386,57},{375,44},{385,35},{372,48}),
          four({426,54},{397,53},{411,49},{412,47}),low);stroke(1.54,ink);
        bud(high,10.8,4.55,get(&WindKey::b));
        bud(low,10.55,4.7,get(&WindKey::c));
        m(second);b(mix(second,near,.35),near+Point{-13,-3},near);stroke(1.51,ink);
        bud(near,9.7,4.2,get(&WindKey::a));
        double u=beat(.83,.9,.91,.91),v=1.-u;
        Point attach=second*(v*v*v)+controlA*(3*u*v*v)+controlB*(3*u*u*v)+split*(u*u*u);
        lineTo(attach,joint,1.44,ink);
        bud(joint,8.62,4.25,beat(22,18,9,16));
        Point top=four({298,10},{296,11},{294,14},{295,10});
        m(top-Point{19,17});l(top);stroke(1.52,ink);
        bud(top,10.55,4.46,40.);
        bud({beat(342,335,327,333),beat(3,3,2,4)},9.66,5.5,30);
        Point cropped=four({412,7},{402,6},{412,3},{403,3});
        m(cropped-Point{48,20});b(cropped-Point{6,-3},cropped+Point{20,6},
            {502,beat(17,26,36,28)});stroke(1.61,ink);
        bud(cropped,12,4.5,26);
        bud({beat(472,466,460,464),beat(5,3,4,3)},10.1,4.8,31.);
    }
    // The gust preceding the reach pulls a second length of stem into
    // the camera. Locate the little shoot at its junction on the stem,
    // not vertically over the free end. The fork moves beyond the bud
    // on the dip and behind it on the rise.
    struct Bow {
        Point root,lead,crest,split,down,up,fork;
        double highA,highB,lowA,lowB;
    };
    static Bow bend(int n) {
        static constexpr Bow out[]={
            {{134,-7},{158,4},{166,16},{181,16},{250,15},{245,20},{307,44},42,24,49,46},
            {{151,-7},{183,25},{203,27},{220,27},{248,26},{279,12},{326,35},44,36,40,48},
            {{49,-4},{83,-11},{145,-18},{185,9},{235,38},{222,30},{304,29},25,28,24,39},
            {{49,14},{119,-12},{150,-1},{199,11},{243,24},{258,45},{312,37},26,27,30,35},
            {{48,14},{97,-12},{110,24},{205,10},{244,8},{272,41},{344,45},47,28,50,40},
            {{48,14},{117,-16},{119,40},{225,20},{284,12},{300,28},{355,41},43,38,52,53},
            {{48,14},{102,-12},{126,-6},{226,29},{287,45},{298,15},{344,31},38,41,36,49}
        };
        static constexpr Bow back[]={
            {{48,14},{115,-9},{128,26},{208,15},{252,13},{284,38},{342,48},43,28,42,36},
            out[5],
            {{48,14},{106,-12},{127,1},{199,24},{262,43},{275,26},{317,25},25,35,26,49},
            out[3],
            {{48,-6},{89,-15},{136,21},{189,11},{237,8},{267,31},{320,42},32,23,50,39},
            out[1],
            {{145,-6},{163,5},{168,10},{184,13},{233,51},{273,25},{305,26},26,26,26,47}
        };
        if(n>=839)n-=32;
        if(n<=813)return out[std::clamp(n-807,0,6)];
        return back[std::clamp(n-823,0,6)];
    }
    void travelling(Point little, Point joint, Point high, Point low) {
        const Bow a=bend(int(t)),z=bend(int(t)+1);
        auto point=[&](Point Bow::*field){return mix(a.*field,z.*field,u);};
        auto y=[&](double Bow::*field){return lerp(a.*field,z.*field,u);};
        Point fork=point(&Bow::fork),split=point(&Bow::split);
        Point c1=point(&Bow::down),c2=point(&Bow::up);
        m(point(&Bow::root));b(point(&Bow::lead),point(&Bow::crest),split);
        b(c1,c2,fork);stroke(1.65,ink);
        double trail=window(t,808.,809.,809.,810.)+window(t,840.,841.,841.,842.);
        m(split);b(mix(split,little,.4)+Point{0,3.+6.2*trail},
                   little+Point{-16,-.4+.9*trail},little);
        stroke(1.33,ink);
        bud(little,9.1,4.01,get(&WindKey::a));
        // Project the junction onto its actual cubic instead of attaching
        // it to the straight chord between its two moving supports.
        double l=0.,r=1.;
        auto location=[&](double v) {
            double w=1.-v;
            return split*(w*w*w)+c1*(3*w*w*v)+c2*(3*v*v*w)+fork*(v*v*v);
        };
        for(int i=0;i<12;++i) {
            double v=.5*(l+r);
            if(location(v).x<joint.x)l=v;else r=v;
        }
        lineTo(location(l),joint,1.6,ink);
        bud(joint,8.73,4.22,beat(19,14,16,23));
        auto twig=[&](Point end,double a,double b0,double radius,double angle) {
            m(fork);b({lerp(fork.x,end.x,.32),a},{lerp(fork.x,end.x,.73),b0},end);
            stroke(1.43,ink);bud(end,radius,4.48,angle);
        };
        twig(high,y(&Bow::highA),y(&Bow::highB),9.77,get(&WindKey::b));
        twig(low,y(&Bow::lowA),y(&Bow::lowB),10.56,get(&WindKey::c));
    }
    void upper() {
        Point small=get(&WindKey::little),q=get(&WindKey::joint);
        Point high=get(&WindKey::upper),low=get(&WindKey::lower),far=get(&WindKey::far);
        if ((t>=813. && t<824.) || t>=845.) {
            extended(small,q,high,low);
            return;
        }
        double s=unit((high.x-304.)/54.),lift=unit((high.x-358.)/81.);
        bool travels=(t>=807 && t<813)||(t>=824 && t<830)||(t>=839 && t<845);
        if(travels)travelling(small,q,high,low);
        else regular(small,q,high,low,s);
        if(far.x<504) {
            m(far-Point{73,26});
            b(far+Point{-50,beat(-1,-7,-22,-5)},far+Point{-24,beat(3,1,-16,-4)},far);
            stroke(1.51,ink);
            bud(far,10.6,4.37,beat(-4,-8,28,15));
        }
        Point budOne{218+34*s+43*lift,-2+5.7*s+8*lift};
        m(budOne-Point{16,14});l(budOne);stroke(1.4,ink);
        bud(budOne,9.4,4.6,35);
        bud({180+9*s+136*lift,-7.+8.2*s+1.1*lift},7.8,4.9,43);
        bud({273+31*s+102*lift,-5+7.7*unit(s*1.85)-4.*range(s,.87,1)+4.5*lift},8,5,33);
    }

    void regular(Point small,Point q,Point high,Point low,double s) {
        Point fork=q+Point{beat(-7,-7,-1,-6),-5.1};
        Point start{small.x+beat(1,5,-3,-10)-34.*s,-6.};
        Point lead=small+Point{beat(25,27,35,16),beat(6,-15,-21,-2)};
        Point control=mix(lead,fork,.49)+Point{1,beat(-1,4,-5,-7)};
        double sweep=range(s,.48,.92);
        lead=mix(lead,small+Point{-6,beat(0,1,-9,-8)},sweep);
        control=mix(control,fork+Point{-35,beat(-5,-2,-8,-13)},sweep);
        m(start);b(lead,control,fork);stroke(1.56,ink);
        Point connection{small.x-20.-20.*s,-4.};
        m(connection);b(mix(connection,small,.47),small+Point{-11,-3},small);stroke(1.26,ink);
        bud(small,8.9,4.15,get(&WindKey::a));
        lineTo(fork,q,1.92,ink);
        bud(q,8.3,4.45,beat(26,18,53,36));
        Point h1=mix(fork,high,.31)+Point{3,beat(-6,-2,10,2)};
        Point h2=mix(fork,high,.68)+Point{1,beat(-8,-7,6,-7)};
        Point l1=mix(fork,low,.35)+Point{2,beat(-10,-2,6,-3)};
        Point l2=mix(fork,low,.72)+Point{-2,beat(-3,-6,7,1)};
        // At the top of the first gust the short fork bends *above*
        // the two buds, then reverses while the long stem is still out.
        double crest=range(s,.35,.98)*beat(0,0,1,0);
        h1.y-=10.6*crest;
        h2.y-=17.4*crest;
        l1.y-=9.2*crest;
        l2.y-=11.8*crest;
        double trailing=beat(0,0,0,1);
        double drift=window(t,710.,711.,711.,712.)+window(t,774.,775.,775.,776.);
        h1.y+=3.6*drift;
        h2.y+=4.35*drift;
        double liftHigh=beat(1,0,0,0)*sweep;
        h1.y+=13.*trailing+15.*liftHigh;
        h2.y+=12.*trailing+10.*liftHigh;
        l1.y+=12.*trailing+13.*liftHigh;
        l2.y+=12.*trailing+7.*liftHigh;
        m(fork);b(h1,h2,high);stroke(1.32,ink);
        m(fork);b(l1,l2,low);stroke(1.39,ink);
        bud(high,9.35,4.05,get(&WindKey::b));
        bud(low,10.1,4.35,get(&WindKey::c));
    }

    void lower() {
        // The small fork below the grip has two independent return arcs.
        // The leaf at its lower end is often entirely out of frame.
        double s=unit((get(&WindKey::upper).x-304.)/54.);
        double far=unit((get(&WindKey::upper).x-358.)/81.);
        Point crest{beat(250,246,255,261)+57*s+43*far,
                    beat(346,346,344,345)+12.4*s+9.7*far};
        Point knot{beat(335,320,340,330)+52*s+46*far,
                    beat(359,354,360,360)+beat(5,1,-6,5)*s+5*far};
        Point upper{beat(407,402,404,389)+83*s+48*far,
                    beat(346,347,348,346)+beat(-7,-5,-3,5)*s+2*far};
        Point lower{beat(412,415,417,405)+80*s+46*far,beat(355,357,357,357)+3*s+4*far};
        Point start=crest+Point{-40,28};
        band(start,start+Point{12,-18},crest-Point{22,0},crest,3.6,2.1,1.6,1.06);fill(ink);
        m(crest);b(crest+Point{26,-2},knot+Point{-34,beat(-5,10,-4,-11)},knot);
        b(knot+Point{25,beat(7,-3,-15,8)},upper+Point{-37,beat(22,7,-14,-7)},upper);
        stroke(1.75,ink);
        m(knot);b(knot+Point{28,beat(2,1,-6,3)},lower+Point{-39,beat(7,-6,-11,-2)},lower);stroke(1.44,ink);
        // A separate arc enters the bottom of the camera in the broadest gust.
        double amount=unit(.78*s+.22*far);
        Point arch{beat(431,471,397,443)+36*far,lerp(381.,beat(345,342,352,349),range(amount,.47,.76))};
        m(arch-Point{50,-27}); b(arch+Point{-25,1},arch+Point{-18,.6},arch);
        b(arch+Point{23,-4},arch+Point{47,9},arch+Point{72,14});stroke(1.74,ink);
        bud(lower,10.7,4.4,beat(-6,3,-3,-8));
    }
    void draw() {upper();lower();}
};
} // namespace playphraseme::gust
