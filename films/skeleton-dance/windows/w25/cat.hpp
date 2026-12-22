#pragma once
#include "cry.hpp"

namespace fiddle {
// Camera positions of the pulled rump, back, mask and paw pads. The
// front paws stay down during the four shaking poses, not during the toss.
struct Brace {
    Point rump,withers,ear,face;
    double angle;
    Point backL,backR,frontL,frontR;
};
inline Brace braced(int i) {
    switch(i){
    case 6277:return {{389,287},{407,273},{441,263},{434,301},0,{329,334},{366,331},{399,347},{433,339}};
    case 6278:return {{398,288},{417,267},{449,262},{446,294},-5,{329,335},{366,331},{397,348},{431,340}};
    case 6279:return {{406,294},{426,262},{464,257},{457,303},-2,{327,335},{365,332},{395,348},{431,340}};
    case 6280:return {{405,294},{424,262},{457,261},{441,309},-1,{327,335},{365,331},{395,348},{432,340}};
    case 6294:return {{375,298},{409,271},{450,272},{481,284},-16,{327,334},{362,331},{397,346},{431,340}};
    case 6295:return {{360,307},{375,274},{437,272},{463,273},-19,{327,333},{359,329},{396,349},{431,342}};
    case 6296:return {{338,302},{374,308},{391,259},{433,275},-10,{324,333},{364,329},{411,344},{438,338}};
    case 6297:return {{312,301},{339,320},{365,295},{402,292},-12,{324,331},{361,328},{430,340},{446,332}};
    case 6298:return {{292,285},{309,325},{338,311},{370,296},-4,{318,330},{323,327},{409,317},{430,308}};
    case 6299:return {{277,275},{280,291},{318,312},{342,304},0,{264,310},{270,309},{378,311},{402,295}};
    default:  return {{282,251},{282,279},{285,293},{305,302},0,{253,279},{275,301},{268,315},{364,304}};
    }
}
inline void downPaw(Cel& c,int id,Point p,double angle,double size){
    c.group(Cast::cat,haunch-1,id,Plane::at(p,{0,0},angle,size,size));
    c.path(Dye::point,1.2,{{11,1},{17,0},{19,5},{19,10},{16,7},{14,6},{11,5}});
    c.path(Dye::point,1.12,{{16,-3},{23,-4},{26,0},{27,4},{24,2},{19,0},{15,0}});
    c.z=haunch;
    c.path(Dye::coat,.83,{{-18,1},{-17,-4},{-13,-7},{-5,-6},
                           {3,-5},{20,-7},{19,3},{17,8},{-20,6},{-18,1}});
}
inline void strain(Cel& c,int i,const Brace& p) {
    constexpr auto black=Dye::coat;
    bool first=i<=6280;
    int depth=i<6299?haunch:cheek;
    c.group(Cast::cat,depth,210,Plane::at(p.face,{434,301},p.angle));
    if(first){
        double lift=i==6278?-2:i==6280?-7:0;
        c.path(black,.85,{{402,298},{414,275+lift},{432,263+lift},{454,267+lift},
            {475,274+lift},{480,302},{449,317},{430,316},{419,306},{402,298}});
        c.band(black,.6,{452,277+lift},{457,274+lift},{468,272+lift},{472,273+lift},{4,3,2,1});
        c.band(black,.6,{464,297},{471,297},{477,297},{484,297},{3,2,2,1});
        c.path(Dye::pad,1.28,{{406,298},{419,297},{418,293},{428,285},
            {434,281},{441,275},{444,276},{438,282},{446,276},{454,278},
            {450,290},{443,296},{436,304},{445,309},{454,320},{449,323},
            {445,327},{430,317},{418,311},{412,307},{394,308},{406,298}});
        // The narrow white strip lies *above* the black wedge. Its
        // wedge and the outer eyelid do not share the same tangent.
        c.band(black,0,{406,293},{415,307},{426,290},{434,286},{4.8,5.1,3.1,1.48});
        c.path(Dye::pad,.58,{{416,295},{420,291},{426,284},{437,281},
               {429,288},{423,293},{420,296},{418,296},{417,295},{416,295}});
        c.stroke(.96,{{453,279},{449,286},{447,294},{441,298}});
        c.stroke(1,{{417,309},{414,305},{419,301},{421,299}});
        c.path(Dye::point,1.2,{{415,309},{421,308},{440,311},{443,319},
            {439,321},{418,313},{415,309}});
        c.stroke(1.05,{{422,310},{422,311},{422,312},{421,313}});
        c.stroke(1.15,{{434,313},{433,314},{433,316},{433,317}});
        return;
    }
    c.local=Plane::at(p.face,{0,0},p.angle);
    c.path(black,.8,{{-28,-1},{-27,-24},{4,-27},{13,-13},
          {19,-4},{18,16},{5,19},{-10,25},{-35,22},{-28,-1}});
    c.band(black,.7,{-21,-11},{-17,-20},{-7,-24},{-2,-27},{5,5,2,1.1});
    c.band(black,.7,{1,-17},{4,-19},{14,-20},{17,-19},{4,3,2,1.3});
    c.path(Dye::pad,1.2,{{-14,6},{-16,0},{-15,-10},{-9,-13},
        {-6,-16},{-2,-17},{2,-11},{4,-16},{6,-16},{9,-13},{11,-13},{13,-9},{13,-6},{13,0},{14,4},{16,7},
        {22,17},{-12,21},{-27,14},{-35,9},{-23,6},{-14,6}});
    c.oval(Dye::ink,0,{-1.2,-3},2.6,7,i==6296?-5:11);
    c.oval(Dye::ink,0,{8,-4},1.9,5.7,4);
    c.oval(black,.76,{11,3},9.7,3.5,-18);
    if(i<=6297){
        c.path(Dye::point,1.2,{{-23,13},{-18,10},{5,9},{8,11},
                {5,16},{-21,18},{-23,13}});
        c.stroke(1.15,{{-11,11},{-11,13},{-11,14},{-12,16}});
        c.stroke(1.09,{{-3,10},{-3,12},{-3,14},{-4,16}});
    }else c.stroke(1,{{-22,15},{-16,17},{-3,16},{9,14}});
}

inline void struggle(Cel& c,int i){
    if(i>6300){rump(c,i);forepaws(c,i);cry(c,i);return;}
    Brace p=braced(i);
    Point a=p.rump,e=p.face;
    constexpr auto f=Dye::coat;
    c.group(Cast::cat,haunch,100);
    bool curled=i>=6296;
    double t=curled?17.:10.;
    c.band(f,1,a,p.withers,p.ear,e,{t,curled?18.:10.,16,12},1.4,1);
    if(i>=6296)c.oval(f,.6,a,20,i>=6298?21:14,20);
    if(i<=6280)c.oval(f,0,a+Point{20,0},18,8,-33);
    c.index=102;
    Point back=a+Point{3,1};
    double fold=i<=6280?0:i<6296?9:i<6298?18:0;
    for(int k:{0,1}){
        Point tip=k?p.backR:p.backL;
        Point base=back+Point{k?12.:-3.,0};
        c.band(f,.72,base,mix(base,tip,.36)+Point{fold,4},
            mix(base,tip,.63)+Point{fold*.67,0},tip-Point{10,0},
            {6,5,3.6,4});
    }
    if(i<6299)downPaw(c,121,p.backL,0,i<6296?1:.83);
    else {
        c.group(Cast::cat,haunch,121);
        c.oval(f,.54,p.backL,12,15,-22);
        c.oval(f,.56,p.backL+Point{4,-8},12,8,-35);
        c.band(Dye::point,.9,p.backL+Point{4,7},p.backL+Point{8,8},
            p.backL+Point{10,10},p.backL+Point{12,12},{1.16,1.3,1,.19});
    }
    if(i<6299)downPaw(c,126,p.backR,i>=6296?-12:0,i<6296?.83:.76);

    double arc=i<=6294?0:i==6295?16:i==6296?26:i==6297?41:4;
    for(int k:{0,1}){
        Point tip=k?p.frontR:p.frontL;
        Point base=e+Point{k?7.:-5.,9};
        c.group(Cast::cat,i==6299&&!k?cheek+1:haunch,130+k);
        if(i==6296){
            Point x=k?Point{453,294}:Point{444,298};
            Point y=k?Point{444,319}:Point{430,324};
            c.band(f,.86,base,x,y,tip,{5,4.5,4,6});
        }else if(i==6297){
            c.band(f,.86,base,k?Point{467,295}:Point{439,309},
                k?Point{469,317}:Point{450,323},tip,{4.2,4.5,5,6.45});
        }else if(i==6299){
            c.band(f,.86,k?Point{322,312}:Point{320,318},
                k?Point{365,306}:Point{335,318},k?Point{386,309}:Point{367,323},
                tip,{5,4.2,5,6.1});
        }else c.band(f,.86,base,mix(base,tip,.28)+Point{arc,i==6298?0.:-6.},
          mix(base,tip,.74)+Point{arc,i==6298?0.:-5.},tip-Point{i>=6298?0.:10.,0},
          {5,4.54,3.65,4.7});
    }
    double angle=i<6296?0:i==6296?22:i==6297?37:i==6298?5:-96;
    if(i>=6299){
        c.group(Cast::cat,haunch,134);
        for(auto z:{p.frontL,p.frontR}){
            c.band(Dye::point,1.16,z-Point{5,6},z-Point{6,11},z-Point{7,13},z-Point{8,20},{2,1.6,1.2,.43});
            c.band(Dye::point,1.07,z+Point{5,-7},z+Point{5,-13},z+Point{6,-16},z+Point{7,-21},{2,1.6,1,.36});
            c.oval(f,.74,z,i==6299?13:11,14,24);
        }
    }else{
        downPaw(c,134,p.frontL,angle,i<6296?1:.64);
        downPaw(c,138,p.frontR,angle,i<6296?.82:.67);
    }
    if(i==6300){
        c.group(Cast::cat,haunch,143);
        c.oval(f,0,{273,302},14,22,-12);
        c.group(Cast::cat,cheek,144);
        c.oval(f,0,{304,296},21,18);
        c.band(f,.81,{316,290},{321,284},{323,283},{327,281},{4,4,2,1});
        c.oval(Dye::pad,1.1,{305,303},17,16);
        c.oval(Dye::ink,0,{303,303},2.6,6);
        c.oval(Dye::ink,0,{315,303},2,6);
        c.oval(Dye::ink,0,{309,311},8,1.9);
        c.span(Dye::pad,1,{285,320},{320,318},3.9);
        c.span(Dye::ink,0,{286,320},{319,318},.64);
    }else strain(c,i,p);
}
} // namespace fiddle
