#pragma once
#include "gesture.hpp"

namespace wood {
// The small twigs alternate on fours under pressure. Once the gust
// subsides the longer eight-phase oscillation of the owl set resumes.
// The hand has a separate rhythm and repeatedly crosses the near twig.
inline int sweep(int i){
    if(i>=1057)i-=192;
    if(i<=870 || (i>=1006 && i<=1014) || i>=1038)return 864+i%4;
    if(i>=1015 && i<=1022)return i-144;
    if(i>=1023 && i<=1030)return 1023+(i-1023)%4;
    if(i>=1031)return i-32;
    if((i>=894 && i<910)||(i>=974 && i<983))return 894+(i-894)%4;
    if(i>=910 && i<974)return 910+(i-910)%8;
    return i;
}

struct Twig {
    Point bud,split,pendant,high,low,fringe;
    double turn,highBend,lowBend;
};
// The stem ends are attached independently. The shorter offshoot
// drifts past the pendant bud before the long fork reverses.
inline Twig motionOfAir(int k){
    switch(k){
    case 864:return {{292,34},{346,41},{343,40},{433.7,33.2},{446.6,44.1},{546,39},32,9,9};
    case 865:return {{292,33},{352,34},{341,35},{438.1,36.3},{440.5,52.8},{543,40},18,2,1};
    case 866:return {{294,44},{336,35},{341,37},{451.7,47.3},{436.35,54.75},{532,41},11,-8,-8};
    case 867:return {{293,39},{345,44},{343,43},{438.1,35.7},{441.1,50.2},{531,43},18,-7,2};
    case 871:return {{281,36},{344,45},{342,49},{434,39},{436,49},{528,33},18,-5,-6};
    case 872:return {{271,29},{343,38},{325,35},{417,33},{429,43},{517,26},34,4,7};
    case 873:return {{263,33},{318,24},{320,26},{409,34},{413,48},{504,20},6,3,3};
    case 874:return {{248,38},{309,36},{316,39},{404,33},{402,44},{486,28},31,0,-7};
    case 875:return {{239,26},{312,41},{322,45},{389,28},{393,39},{483,20},29,-3,2};
    case 876:return {{232,30},{316,34},{324,37},{380,31},{384,49},{478,17},8,4,1};
    case 877:return {{221,34},{258,35},{262,38},{375,38},{371,50},{470,17},26,-8,-13};
    case 878:return {{207,21},{270,40},{277,45},{359,33},{356,46},{459,24},30,-4,-6};
    case 879:return {{207,26},{291,44},{267,37},{347,34},{350,48},{458,14},6,-4,7};
    case 880:return {{203,32},{292,35},{268,30},{347,41},{353,54},{452,16},13,6,3};
    case 881:return {{193,23},{273,30},{264,38},{344,38},{344,49},{449,14},21,-4,0};
    case 882:return {{196,19},{279,41},{264,45},{346,28},{349,43},{445,12},32,-1,-3};
    case 883:return {{194,23},{259,33},{259,37},{343,33},{340,46},{439,9},14,-1,11};
    case 884:return {{189,27},{259,30},{259,32},{336,43},{337,54},{436,12},27,-1,0};
    case 885:return {{182,27},{255,33},{259,38},{331,37},{332,50},{427,9},23,-4,-3};
    case 886:return {{184,19},{251,39},{252,43},{329,30},{333,42},{426,4},13,-1,5};
    case 887:return {{180,21},{247,25},{249,31},{325,34},{329,49},{422,5},23,8,9};
    case 888:return {{172,21},{253,23},{245,26},{321,41},{332,53},{417,4},39,-4,-3};
    case 889:return {{179,15},{241,30},{247,35},{321,42},{322,52},{404,0},36,-5,-5};
    case 890:return {{166,20},{238,31},{240,37},{315,35},{314,50},{397,0},14,9,7};
    case 891:return {{161,18},{231,21},{236,25},{308,38},{307,52},{394,-2},29,4,7};
    case 892:return {{156,12},{236,24},{234,28},{307,42},{306,56},{396,9},54,-6,-9};
    case 893:return {{150,14},{236,34},{233,36},{308,42},{307,54},{388,3},52,-4,-2};
    case 894:return {{150,21},{231,26},{230,33},{304,42},{302,55},{383,0},34,7,6};
    case 895:return {{150,20},{233,19},{237,21},{303,47},{301,60},{383,-4},48,-1,3};
    case 896:return {{152,20},{235,23},{238,28},{305,40},{303,56},{385,10},55,-8,-7};
    case 897:return {{148,17},{231,31},{235,35},{304,38},{301,51},{384,4},59,-4,-3};
    case 910:return {{149,23},{232,24},{231,33},{307,42},{305,56},{383,-1},34,8,5};
    case 911:return {{150,20},{230,20},{237,26},{308,48},{303,60.5},{385,2},48,0,6};
    case 912:return {{155,22},{230,23},{240,29},{305,45},{301,58},{386,4},40,-3,1};
    case 913:return {{158,19},{233,25},{240,30},{306,43.5},{302,56},{387,8},53,-5,-2};
    case 914:return {{162,15},{236,33},{243,36},{307,38},{301.5,53},{385,10},55,-8,-5};
    case 915:return {{165,8},{239,38},{241,42},{309,32.5},{308,48},{384,8},69,-8,-8};
    case 916:return {{172,15},{231,39},{237,46},{306,29},{308,40},{386,6},39,-1,4};
    case 917:return {{163,17},{232,38},{234,42},{306,36},{306,50},{387,2},26,-1,3};
    case 983:return {{150,18},{230,19},{232,24},{300,45},{303,57},{393,0},41,-1,6};
    case 984:return motionOfAir(892);
    case 985:return {{167,16},{236,35},{234,41},{311,42},{307,54},{400,7},47,-5,-1};
    case 986:return motionOfAir(890);
    case 987:return {{171,24},{236,23},{239,27},{319,37},{322,53},{407,1},29,7,5};
    case 988:return motionOfAir(888);
    case 989:return {{176,20},{240,33},{247,38},{323,37},{327,50},{417,7},44,-6,-5};
    case 990:return motionOfAir(886);
    case 991:return {{184,19},{250,29},{251,35},{325,35},{330,50},{431,8},19,7,9};
    case 992:return motionOfAir(884);
    case 993:return {{191,21},{254,34},{262,39},{338,36},{341,48},{437,12},27,-2,-3};
    case 994:return motionOfAir(882);
    case 995:return {{200,28},{286,42},{261,38},{344,35},{348,49},{448,14},20,-3,6};
    case 996:return motionOfAir(880);
    case 997:return {{206,29},{263,31},{268,36},{351,41},{352,52},{456,20},21,-4,-4};
    case 998:return motionOfAir(878);
    case 999:return {{220,26},{287,35},{294,42},{363,30},{370,45},{467,19},10,3,6};
    case 1000:return motionOfAir(876);
    case 1001:return {{243,40},{307,30},{316,32},{388,33},{391,46},{483,19},12,-2,-2};
    case 1002:return motionOfAir(874);
    case 1003:return {{263,34},{321,46},{324,46},{408,31},{414,44},{493,30},33,-2,4};
    case 1004:return motionOfAir(872);
    case 1005:return {{281,39},{324,30},{330,32},{427,39},{433,52},{514,26},19,2,3};
    case 1023:return {{206,20},{298,43},{275,43},{356,34},{355,44},{460,17},21,-2,3};
    case 1024:return {{206,29},{270,32},{279,38},{358,40},{358,53},{452,15},18,4,2};
    case 1025:return {{203,27},{269,32},{275,36},{355,38},{357,50},{459,19},24,-2,-2};
    default:return motionOfAir(878);
    }
}

struct Air: Brush {
    using Brush::Brush;
    void loose(const Cue& cue) {
        const double f=cue.pose();
        if((f>=910 && f<=973)||f>=1102) {
            owl::Sprigs breeze(c,owl::Perch::ink,f);
            breeze.overhead();breeze.underfoot();
            return;
        }
        int k=sweep(cue.drawing),next=sweep(cue.drawing+!cue.held);
        auto windKey=[](int i,int key){
            auto q=motionOfAir(key);
            // On the second descent both free ends bow a little lower,
            // still attached to the same fork.
            if(key==866 && i>=1006){
                q.split.y+=.96;q.high.y+=.91;q.low.y+=1.06;
            }
            if(key==865 && i>=1006){
                q.high.y+=.54;q.low.y+=.69;
                q.high.x-=.58;q.low.x+=.54;
            }
            return q;
        };
        auto a=windKey(cue.drawing,k),b=windKey(cue.drawing+!cue.held,next);
        double u=cue.phase(),t=lerp(u,ease(u),.6);
        auto P=[&](Point Twig::*v){return mix(a.*v,b.*v,t);};
        auto Q=[&](double Twig::*v){return lerp(a.*v,b.*v,t);};
        constexpr Color bark=owl::Perch::ink;
        owl::Sprigs brush(c,bark,f);
        Point fork=P(&Twig::split),bud=P(&Twig::bud),low=P(&Twig::low),high=P(&Twig::high);
        double travel=unit((low.x-301.)/140.);
        auto profile=[&](int i){
            auto e=i==k?a:b;
            Point q=e.split;
            if(i==864)return Edge(42,13).c(112,0,121,26,222,19).c(279,15,303,30,q.x,q.y);
            if(i==865)return Edge(42,10).c(133,-9,149,8,214,25).c(263,43,292,17,q.x,q.y);
            if(i==866)return Edge(42,14).c(137,-3,123,-12,205,16).c(271,45,281,38,q.x,q.y);
            if(i==867)return Edge(42,12).c(118,37,175,5,221,11).c(269,14,304,44,q.x,q.y);
            if(i==871||i==1003)return Edge(43,12).c(91,-3,115,24,196,13).c(255,5,282,42,q.x,q.y);
            if(i==872||i==1004)return Edge(44,12).c(125,-13,116,41,210,23).c(280,11,288,38,q.x,q.y);
            if(i==873||i==1005)return Edge(42,13).c(138,-31,139,7,214,27).c(254,36,278,23,q.x,q.y);
            double h=unit((e.bud.x-150.)/90.);
            double turn=(i%2==0?1.:-1.)*(1.-h);
            Point knee{q.x-46.,q.y*.59+turn*6.};
            return Edge(lerp(131.,94.,h)+turn*7,-7)
                .c(knee.x-21.,knee.y-2.,knee.x-29.,knee.y-6.,knee.x,knee.y)
                .c(knee.x+16.,knee.y+turn*2.,q.x-16.,q.y-5.-turn*3.,q.x,q.y);
        };
        Beat tween(cue,false);tween.t=u;
        trace(*this,profile(k),profile(next),tween);stroke(1.52,bark);
        struct Fork { Point h,k,r,s; double pitch,roll; };
        auto arms=[](int i,const Twig& flow)->Fork{
            switch(i){
            case 864:return {{382,51},{405,49},{383,58},{418,58},-25,-26};
            case 865:{
                double dy=flow.high.y-36.3;
                return {{382,40.35+dy},{419,40.2+dy},{379,45.25+dy},{419,53.32+dy},-11,-3};
            }
            case 866:{
                double dy=flow.split.y-35.;
                return {{373,24.4+dy},{415,30.3+dy},{376,30.4+dy},{409,46.6+dy},13,20};
            }
            case 867:return {{372,50},{397,29},{383,49},{422,46.3},16,15};
            default:{
                Point h=mix(flow.split,flow.high,.54)+Point{0,flow.highBend*1.36};
                Point l=mix(flow.split,flow.low,.54)+Point{0,flow.lowBend*1.36};
                return {h-Point{12,0},h+Point{13,0},l-Point{12,0},l+Point{13,0},
                    std::atan2(flow.high.y-h.y,flow.high.x-h.x)/rad,
                    std::atan2(flow.low.y-l.y,flow.low.x-l.x)/rad};
            }}
        };
        Fork from=arms(k,a),to=arms(next,b);
        double reach=lerp(k==865?1.:0.,next==865?1.:0.,t);
        m(fork);this->b(mix(from.h,to.h,t),mix(from.k,to.k,t),high);stroke(1.42+.23*reach,bark);
        m(fork);this->b(mix(from.r,to.r,t),mix(from.s,to.s,t),low);stroke(1.56+.15*reach,bark);
        brush.bud(high,10.+.48*reach,4.+.28*reach,lerp(from.pitch,to.pitch,t));
        brush.bud(low,10.8+.49*reach,4.35+.17*reach,lerp(from.roll,to.roll,t));
        Point pendant=P(&Twig::pendant);
        auto attachment=[&](const Edge& v,Point at){
            double x=unit(1.-(v.end.x-at.x+6.)/(v.end.x-v.arcs.back().p.x));
            return v.arcs.back().at(x);
        };
        lineTo(mix(attachment(profile(k),a.pendant),attachment(profile(next),b.pendant),t),
               pendant,1.48,bark);
        brush.bud(pendant,8.5,4.26,lerp(41.,17.,travel));
        // Both ends of the offshoot are constrained. When the bud
        // swings in from above the frame, follow its actual host curve,
        // including the fraction between two exposed drawings.
        Point start=mix(profile(k).arcs.back().at(.38),
                        profile(next).arcs.back().at(.38),t);
        if(start.x>bud.x-6.) {
            // Here the small bud is on the second shoot entering from
            // above, rather than a fork growing back towards the trunk.
            start=bud-Point{21.+travel*26.,bud.y+5.};
        }
        m(start);this->b(mix(start,bud,.42),bud-Point{13,2},bud);stroke(1.25,bark);
        brush.bud(bud,8.81,3.83,Q(&Twig::turn));
        Point far=P(&Twig::fringe);
        auto top=[](int i,Point p) {
            if(i==864)return Edge(323,-12).c(397,10,388,14,503,17);
            if(i==865)return Edge(370,-9).c(409,7,454,27,504,20);
            if(i==866)return Edge(375,-6).c(418,-1,441,8,504,38);
            if(i==867)return Edge(323,-9).c(390,-3,450,8,503,28);
            return Edge(p.x-82.,-8.).c(p.x-61.,0,p.x-23.,p.y-6.,p.x,p.y);
        };
        auto clipped=[&](int i,const Twig& flow) {
            auto z=top(i,flow.fringe);
            if(i==866){
                double dy=flow.split.y-35.;
                z.arcs[0].h.y+=dy;
                z.arcs[0].k.y+=dy;
                z.arcs[0].q.y+=dy;
            }
            return z;
        };
        trace(*this,clipped(k,a),clipped(next,b),tween);stroke(1.76,bark);
        brush.bud(far,10.24,4.4,16.);
        Point small{lerp(216.,296.,travel),lerp(-1.,11.,travel)};
        lineTo(small-Point{25.,21.},small,1.45,bark);
        brush.bud(small,8.,4.3,39.);
        brush.bud({lerp(188.,337.,travel),lerp(-5.,1.,travel)},10.1,5.44,27.);
        // Two other leaves are cut by the gate above the fork.
        auto fringe=[](int i,bool outer)->Point{
            switch(i) {
            case 864:return outer?Point{471,5}:Point{412,7};
            case 865:return outer?Point{464,1}:Point{402,3};
            case 866:return outer?Point{460,4}:Point{401,2};
            case 867:return outer?Point{462,2}:Point{399,5};
            default:return outer?Point{457,-10}:Point{389,-9};
            }
        };
        for(bool outer:{true,false}){
            Point end=mix(fringe(k,outer),fringe(next,outer),t);
            lineTo(end-Point{22,19},end,1.51,bark);
            brush.bud(end,outer?9.7:12.4,outer?4.6:5.6,outer?35.:27.);
        }
        lower(cue,k,next,t);
    }
    void lower(const Cue&,int,int,double);
};
} // namespace wood

namespace wood {
struct Sway {Point crest,split,high,low; double curl;};
inline Sway floorKey(int k){
    switch(k){
    case 864:return {{397,376},{433,362},{495,343},{533,356},-9};
    case 865:return {{408,374},{450,365},{500,346},{524,360},0};
    case 866:return {{395,357},{459,368},{508,359},{534,350},-4};
    case 867:return {{401,363},{447,354},{502,352},{517,350},-5};
    case 871:return {{389,356},{452,367},{498,352},{509,376},-1};
    case 872:return {{382,363},{432,355},{497,344},{500,353},-3};
    case 873:return {{371,357},{426,366},{485,343},{497,359},-2};
    case 874:return {{387,356},{428,369},{496,348},{505,356},-6};
    case 875:return {{384,365},{444,352},{499,344},{498,359},-4};
    case 876:return {{326,358},{446,354},{490,347},{507,361},-6};
    case 877:return {{346,353},{410,363},{477,344},{492,358},-9};
    case 878:return {{310,359},{421,356},{474,345},{491,350},-19};
    case 879:return {{303,354},{387,357},{471,345},{490,358},-18};
    case 880:return {{285,357},{407,353},{468,342},{486,355},-9};
    case 881:return {{284,357},{378,361},{464,346},{472,354},-14};
    case 882:return {{288,354},{417,359},{461,349},{475,361},-16};
    case 883:return {{291,352},{385,353},{463,349},{467,359},-6};
    case 884:return {{274,347},{376,368},{452,342},{462,354},-14};
    case 885:return {{256,350},{405,355},{462,344},{454,366},-22};
    case 886:return {{273,345},{394,358},{451,344},{448,366},-23};
    case 887:return {{277,344},{374,359},{444,346},{443,357},-12};
    case 888:return {{286,343},{357,369},{426,347},{442,347},-9};
    case 889:return {{260,342},{373,353},{424,348},{437,360},-12};
    case 890:return {{267,347},{350,358},{431,346},{434,365},-12};
    case 891:return {{252,346},{368,356},{424,349},{428,360},-13};
    case 892:return {{303,341},{373,358},{408,340},{425,351},3};
    case 893:return {{254,343},{347,348},{413,351},{425,361},-5};
    case 894:return {{253,346},{336,366},{405,346},{416,357},-19};
    case 895:return {{256,348},{345,367},{404,346},{412,354},-4};
    case 896:return {{256,346},{359,354},{405,345},{409,354},-6};
    case 897:return {{261,347},{346,354},{404,349},{412,357},-10};
    case 910:return {{255,346},{337,364},{403,345},{414,357},-17};
    case 911:return {{267,343},{337,368},{388,341},{418,357},-6};
    case 912:return {{272,343},{352,367},{408,348},{422,359},-8};
    case 913:return {{277,342},{372,371},{412,348},{425,365},-6};
    case 914:return {{291,340},{358,356},{415,354},{417,370},3};
    case 915:return {{275,342},{340,357},{407,351},{415,362},-9};
    case 916:return {{255,349},{345,346},{419,354},{409,363},-3};
    case 917:return {{253,348},{349,355},{408,345},{417,360},-9};
    case 983:return {{251,345},{363,373},{421,345},{433,357},-5};
    case 984:return floorKey(892);
    case 985:return floorKey(893);
    case 986:return floorKey(890);
    case 987:return floorKey(887);
    case 988:return floorKey(888);
    case 989:return floorKey(889);
    case 990:return floorKey(886);
    case 991:return floorKey(883);
    case 992:return floorKey(884);
    case 993:return floorKey(885);
    case 994:return floorKey(882);
    case 995:return floorKey(879);
    case 996:return floorKey(880);
    case 997:return floorKey(881);
    case 998:return floorKey(878);
    case 999:return floorKey(875);
    case 1000:return floorKey(876);
    case 1001:return floorKey(877);
    case 1002:return floorKey(874);
    case 1003:return floorKey(871);
    case 1004:return floorKey(872);
    case 1005:return floorKey(873);
    case 1023:return {{325,355},{442,352},{486,348},{496,358},-5};
    case 1024:return {{320,353},{419,362},{479,347},{491,357},-13};
    case 1025:return {{337,358},{427,355},{477,346},{482,352},-6};
    default:return floorKey(878);
    }
}
inline void Air::lower(const Cue& cue,int k,int next,double t){
    Sway a=floorKey(k),b=floorKey(next);
    auto at=[&](Point Sway::*v){return mix(a.*v,b.*v,t);};
    auto p=at(&Sway::crest),q=at(&Sway::split),h=at(&Sway::high),l=at(&Sway::low);
    double curl=lerp(a.curl,b.curl,t);
    constexpr Color ink=owl::Perch::ink;
    Point root{p.x-43,375};
    band(root,root+Point{7,-24},p-Point{23,0},p,3.,2.3,1.46,1.05);fill(ink);
    m(p);this->b(p+Point{28,0},q-Point{27,3},q);stroke(1.98,ink);
    m(q);this->b(q+Point{18,curl},h-Point{22,4},h);stroke(1.73,ink);
    m(q);this->b(q+Point{19,1.+curl*.61},l-Point{22,7},l);stroke(1.45,ink);
    owl::Sprigs(c,ink,cue.pose()).bud(l,10.5,5.1,8.);
}
} // namespace wood
