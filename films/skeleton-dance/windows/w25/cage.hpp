#pragma once
#include "stance.hpp"
#include "skull.hpp"

namespace fiddle {
// The front of the rib cage faces the viewer for a few drawings of the
// pull. The sternum then turns outwards and the far bays foreshorten.
inline Plane ribPlane(int i){
    Point ref{200,132};
    auto turn=[&](double x,double y,double a,double sx=1,double sy=1){
        return Plane::at({x,y},ref,a,sx,sy);
    };
    switch(i){
    case 6277:return turn(147,181,-4,1,.9);
    case 6278:return turn(150,181,-3,1,.94);
    case 6279:return turn(151,183,-2,1,.95);
    case 6280:return turn(149,182,-2,1,.93);
    case 6294:return turn(124,169,9,.96,.97);
    case 6295:return turn(108,160,5,.96,.96);
    case 6296:return turn(98,143,-8,.97,.95);
    case 6297:return turn(84,126,-14,.98,.95);
    case 6298:return turn(107,119,-8,.94,1.02);
    case 6299:return turn(125,115,-9,.95,1);
    case 6300:return turn(145,117,-5,.96,.99);
    default:break;
    }
    if(i<=6314)return turn(163,119,10,1.,1);
    if(i==6315)return turn(174,123,-12,1.03,1.);
    if(i==6316)return turn(185,123,-11,1.04,1.02);
    if(i==6317)return turn(190,128,-4,1.,.97);
    if(i==6318)return turn(194,129,-2);
    if(i==6326||i==6342)return turn(203,132,1);
    if(i==6327||i==6341)return turn(207,132,0);
    if(i==6328||i==6340)return turn(211,132,1);
    if(i==6329||i==6339)return turn(217,132,0);
    if(i==6330||i==6338)return turn(224,131,-1);
    if(i>=6331&&i<=6337)return turn(230,130,1);
    return {};
}

inline void backbone(Cel& c,int i,const Balance& p,Plane cage){
    constexpr auto bone=Dye::bone;
    auto q=cage({i>=6295&&i<=6300?190.:184.,147});
    auto base=p.pelvis+Point{-1,-7};
    auto top=look(i).temple+Point{-25,18};
    c.group(Cast::player,spine-1,450);
    c.band(bone,1.28,cage({212,119}),cage({216,112}),top+Point{-5,4},top,{7,6,5,5},0,-9);
    for(int j=0;j<2;++j){
        auto mid=mix(cage({212,119}),top,.63+.24*j);
        c.span(bone,1,mid-Point{6,7},mid+Point{5,6},1.45);
    }
    for(int j=0;j<3;++j){
        auto a=mix(q,base,j/3.),b=mix(q,base,(j+1)/3.);
        Point mid=mix(a,b,.5),n=normal(b-a);
        for(double k:{1.,-1.}){
            Point tip=mid+n*(k*(j==2?11.:13.));
            c.band(bone,1.1,mid,mix(mid,tip,.27),mix(mid,tip,.66)-Point{0,k*.6},tip,{2.4,1.91,1.4,2.1});
        }
        c.band(bone,1.22,a,mix(a,b,.33),mix(a,b,.67),b,
               {7.2,6.1,6.67,7.6},.44,.28);
    }
}
inline void breast(Cel& c,int i,Plane map){
    c.group(Cast::player,ribs,500,map);
    constexpr auto bone=Dye::bone,dark=Dye::socket;
    bool front=i>=6295&&i<=6300;
    bool opening=i<=6280;
    bool broad=i>=6301&&i<=6316;
    // Trace the exposed outside valleys before cutting the dark bays.
    c.path(bone,1.44,{{191,110},{185,100},{198,97},{204,104},
        {207,99},{227,106},{232,117},{240,121},{240,127},{236,131},
        {240,136},{235,140},{231,140},{232,147},{225,150},{222,150},
        {218,164},{196,170},{184,161},{177,162},{158,151},{167,140},
        {163,135},{166,131},{171,129},{167,124},{172,119},{180,119},
        {176,111},{183,107},{191,110}});
    struct Gap{Point a,b,c,d;double h;};
    std::array<Gap,4> gaps{{
        {{195,108},{203,108},{215,120},{219,124},4.5},
        {{186,115},{193,112},{209,125},{212,131},5.1},
        {{176,124},{182,122},{199,133},{204,139},5.2},
        {{170,134},{176,131},{189,139},{195,142},4.1}
    }};
    if(front){
        gaps={{{{191,107},{196,111},{201,114},{207,115},3.92},
               {{182,114},{188,117},{196,122},{202,124},4.14},
               {{174,124},{180,129},{190,132},{199,134},4.55},
               {{170,135},{175,139},{183,142},{195,143},4.15}}};
    }
    if(broad){
        gaps={{{{201,99},{200,104},{212,117},{218,118},4.33},
               {{191,107},{188,112},{201,124},{208,127},4.81},
               {{181,114},{178,122},{194,133},{205,139},4.55},
               {{176,125},{174,134},{187,142},{200,145},4.36}}};
    }
    if(opening){
        gaps={{{{198,106},{209,105},{224,118},{230,124},4.69},
               {{185,115},{200,113},{218,126},{223,133},5.21},
               {{176,125},{188,122},{209,137},{215,143},5.05},
               {{172,136},{183,137},{194,145},{207,149},4.68}}};
    }
    for(auto g:gaps){
        c.band(dark,.18,g.a,g.b,g.c,g.d,{g.h*.43,g.h*.94,g.h*1.17,g.h*.72});
    }
    c.path(dark,.35,{{168,146},{171,142},{182,142},{187,145},
        {182,150},{178,150},{176,155},{172,155},{169,151},{168,146}});
    c.path(dark,.25,{{190,148},{196,148},{210,151},{211,155},
        {212,161},{195,157},{188,154}});
    c.path(dark,.25,{{183,156},{191,154},{198,160},{205,160},
        {197,164},{185,162},{182,161}});
    double u=front?14:broad?6.9:opening?-2:0;
    if(!opening)c.band(dark,.34,{231-u,120},{231-u*.6,120},{233,121},{234,125},{1.7,3.9,3.5,2.1});
    c.band(dark,.4,{228-u,129},{232-u*.66,132},{234,133},{234,130},{2.34,4.67,3.46,1.9});
    c.band(dark,.35,{223-u,136},{226-u*.5,141},{230,139},{230,137},{2.95,4.,3.,1.75});
    c.band(dark,.4,{216-u*.72,145},{219-u*.5,148},{222,149},{224,144},{2.85,3.6,3.6,1.35});
    if(front||broad)c.band(dark,.3,{203-u*.45,150},{205,154},{217,156},{218,152},{2.4,3,2.7,1.4});
    // Two bone edges remain between the low compartments and the spine.
    if(!broad&&!front)c.path(bone,1.05,{{172,158},{177,157},{175,148},{179,146},{188,142},{197,145},{195,147},
        {181,153},{185,157},{181,161},{179,158},{175,159},{172,158}});
    if(!broad&&!front)c.stroke(1.03,{{167,140},{175,136},{191,141},{202,145}});
    if(opening){
        c.band(bone,1.,{233,116},{236,130},{220,146},{211,153},{2,2.5,1.95,2.1});
    }
}
inline void torso(Cel& c,int i,const Balance& p){
    Plane map=ribPlane(i);
    backbone(c,i,p,map);
    pelvis(c,i,p);
    breast(c,i,map);
    auto top=map({203,86});
    auto shoulder=map({191,95});
    if(i==6295)shoulder={103,117};
    if(i==6296)shoulder={82,109};
    if(i==6297)shoulder={67,89};
    if(i==6298)shoulder={92,77};
    if(i==6299)shoulder={110,74};
    if(i==6300)shoulder={132,75};
    if(i>=6301&&i<=6314){shoulder={150,85};top={155,79};}
    auto end=map({221,114});
    c.group(Cast::player,ribs+1,530);
    c.band(Dye::bone,1.33,top,top+Point{4,4},end-Point{14,5},end,
           {3.65,3.6,3.15,4.35},-4.6,.3);
    c.band(Dye::bone,1.29,top,top-Point{3,3},shoulder+Point{7,-6},shoulder,
           {3.36,3.2,3,3.79},.52,-5.4);
    skull(c,i);
}
} // namespace fiddle
