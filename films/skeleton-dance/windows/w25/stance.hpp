#pragma once
#include "drawing.hpp"

namespace fiddle {
struct Balance {
    Point pelvis;
    double roll;
    Point nearHip,nearKnee,nearAnkle;
    Point farHip,farKnee,farAnkle;
    double femur,tibia;
};

inline Balance weight(int i){
    switch(i){
    case 6277:return {{133,242},-4,{110,248},{63,272},{128,302},{168,251},{236,266},{198,302},0,0};
    case 6278:return {{135,244},-4,{114,248},{65,272},{128,302},{171,250},{238,266},{199,302},1,1};
    case 6279:return {{136,244},-4,{115,249},{65,272},{130,304},{172,252},{239,268},{200,304},2,0};
    case 6280:return {{135,244},-4,{115,248},{64,272},{130,302},{171,251},{238,266},{199,302},2,0};
    case 6294:return {{115,236},-14,{99,247},{54,276},{127,301},{151,238},{223,231},{188,286},0,4};
    case 6295:return {{97,225},-20,{88,245},{46,280},{127,300},{134,228},{198,200},{175,262},-4,-6};
    case 6296:return {{95,210},-24,{83,232},{49,275},{127,298},{120,211},{183,163},{178,231},5,-8};
    case 6297:return {{95,190},-22,{81,216},{54,264},{129,296},{128,198},{167,138},{187,189},-11,2};
    case 6298:return {{103,184},-18,{91,205},{59,256},{128,297},{137,189},{198,144},{224,212},-6,-6};
    case 6299:return {{121,183},-5,{103,204},{67,255},{128,297},{148,194},{227,172},{246,241},-6,-2};
    case 6300:return {{136,184},-7,{119,204},{76,251},{127,298},{161,197},{240,200},{256,276},-2,0};
    default:break;
    }
    if(i<=6314)return {{154,190},-4,{137,208},{87,247},{125,298},{178,206},{244,237},{258,291},4,-5};
    // The hip runs after the hand. Both heels have settled before the
    // answering left stroke, although the knees are still travelling.
    if(i<=6318){
        double a=(i-6314)*.25;
        return {{154+14*a,190},-4+3*a,{137+10*a,206},{87+10*a,247-3*a},{123,299},
            {178+7*a,206},{244+7*a,237-4*a},{258,291},3.65,-4.11};
    }
    double travel=0;
    if(i>=6326&&i<6343)travel=std::min(6,std::min(i-6325,6343-i));
    double slide=travel/6.;
    return {{174+27*slide,190-2*slide},1,
        {152+29*slide,206-2*slide},{100+15*slide,244-8*slide},{123,298},
        {193+24*slide,207-1*slide},{255+27*slide,235-9*slide},{257,291},
        1.6,-3.51};
}

struct Sole {
    Point heel,base,tip;
    double lift;
};
inline Sole movingFoot(int i){
    switch(i){
    case 6277: case 6278:case 6279:case 6280:{
        double a=i==6279?2.:0.;
        return {{179,308+a},{219,308+a},{255,308+a},1};
    }
    case 6294:return {{173,288},{219,293},{246,296},-1};
    case 6295:return {{160,270},{207,255},{237,265},-4};
    case 6296:return {{162,237},{215,221},{239,231},-2};
    case 6297:return {{171,205},{225,190},{249,198},-4};
    case 6298:return {{205,212},{259,218},{281,201},3};
    case 6299:return {{234,242},{278,250},{304,226},3};
    case 6300:return {{242,280},{292,278},{315,259},0};
    default:return {{239,304},{291,295},{316,306},-3};
    }
}
inline void support(Cel& c,int i){
    // The toe end of the left foot stays down. The heel rolls back up
    // off the ground, while three overlapping toes remain visible.
    c.group(Cast::player,foot,300);
    double rise=(i>=6295&&i<=6300)?(i==6297?14.:8.):0;
    Point a{146,308-rise},m{130,307-rise*.35},b{113,307};
    c.band(Dye::bone,1.14,b,{99,306},{81,301},{72,304},{2.9,1.7,2,1.86});
    c.band(Dye::bone,1.14,b+Point{1,1},{95,305},{81,305},{74,307},{2.72,2,1.6,2.05});
    c.band(Dye::bone,1.21,b+Point{3,3},{101,311},{93,312},{84,311},{2.64,2.44,2.13,1.98});
    c.band(Dye::bone,1.24,a,a+Point{-6,1},m+Point{6,0},m,{2.59,4.47,4.95,5.11});
    c.band(Dye::bone,1.19,m,m+Point{-6,1},b+Point{4,0},b,{4.19,4.8,5,4.4},.8,.5);
    c.stroke(.91,{{124,306},{125,307},{126,310},{127,311}});
    auto s=movingFoot(i);
    c.group(Cast::player,i>=6297&&i<=6300?onTop-2:foot,314);
    auto d=s.tip-s.base, n=normal(d);
    for(int k=-1;k<=1;++k){
        Point root=s.base+n*(k*3.32);
        Point tip=s.tip+n*(k*3.5)-d*(k==1?.09:0.);
        c.band(Dye::bone,1.1,root,mix(root,tip,.38)+Point{0,s.lift},
            mix(root,tip,.81)+Point{1,s.lift},tip,{2.72,2.46,1.48,2.06},.4,1.);
    }
    Point mid=mix(s.heel,s.base,.53);
    if(i>=6295&&i<=6297)mid.y-=4;
    if(i>=6298&&i<=6300)mid.y+=4;
    c.band(Dye::bone,1.2,s.heel,mix(s.heel,mid,.4),mix(mid,s.heel,.2),mid,{4,5.6,5,5.2});
    c.band(Dye::bone,1.22,mid,mix(mid,s.base,.31),mix(mid,s.base,.71),s.base,{5.3,4.8,5.6,5.8},.34,.18);
}
inline void legs(Cel& c,int i,const Balance& f){
    support(c,i);
    c.group(Cast::player,foot+1,335);
    auto thigh=[&](Point a,Point b,double bow){
        Point shift=normal(b-a)*bow,d=normal(right(a-b));
        c.band(Dye::bone,1.36,a,mix(a,b,.25)+shift,mix(a,b,.8)+shift,b-d*2,
          {4.23,3.88,2.63,4.48},-8.64,-9.32);
    };
    auto shin=[&](Point a,Point b,double bow){
        Point d=normal(right(a-b)),shift=normal(b-a)*bow;
        c.band(Dye::bone,1.34,a+d*2,mix(a,b,.23)+shift,mix(a,b,.8)+shift,b,
          {4.72,3.36,3.21,4.38},-9.76,-8.86);
    };
    Plane socket=Plane::at(f.pelvis,{175,190},f.roll);
    Point nearRoot=mix(socket({157,203}),f.nearHip,.49);
    Point farRoot=mix(socket({190,203}),f.farHip,i<6301?.47:.65);
    if(i<=6280)farRoot=socket({202,199});
    thigh(nearRoot,f.nearKnee,i<=6280?2.1:3.8);
    shin(f.nearKnee,f.nearAnkle,i<=6280?1.79:i<=6314?5.9:1.56);
    if(i==6297)
        c.band(Dye::bone,1.37,{125,198},{133,168},{145,145},{162,136},
               {4.8,2.2,2.4,5.53},-8.76,-10.5);
    else thigh(farRoot,f.farKnee,f.femur);
    if(i>=6297&&i<=6300)c.z=onTop-1;
    if(i==6297)
        c.band(Dye::bone,1.39,{171,138},{177,143},{181,167},{187,191},
               {5.21,3.28,3.36,4.3},-11.92,-9.4);
    else shin(f.farKnee,f.farAnkle,f.tibia);
}

inline void pelvis(Cel& c,int i,const Balance& p){
    bool young=i<=6314;
    Plane map=Plane::at(p.pelvis,{175,190},p.roll,young?.98:1.,young?1.08:1.);
    c.group(Cast::player,spine,350,map);
    double l=i<6315?3:0,r=i<6315?4:0;
    if(i<=6280){
        c.path(Dye::bone,1.23,{{167,180},{153,181},{145,163},{139,173},
          {131,183},{158,188},{149,192},{140,193},{145,202},{156,200},
          {156,207},{168,206},{172,201},{174,208},{186,195},{195,199},
          {209,206},{217,194},{205,191},{194,191},{216,175},{207,170},
          {197,161},{192,183},{180,181},{176,178},{183,171},{173,172},
          {166,171},{165,176},{167,180}});
        return;
    }
    c.path(Dye::bone,1.3,{{163,183},{150,183},{151,169},{144,174},
        {141-l,179},{139-l,190},{145,191},{153,193},{167,196},{158,199},
        {149,200},{149,204},{158,203},{161,203},{159,212},{165,210},
        {170,210},{164,201},{177,201},{185,201},{180,209},{184,208},
        {190,211},{194,207},{196,206},{203,204},{193,200},{186,198},
        {178,190},{207+r,194},{207+r,188},{207,183},{221,181},{209+r,176},
        {199,172},{194,182},{180,183},{177,182},{182,173},{177,173},
        {172,170},{168,169},{166,174},{164,178},{169,183},{163,183}});
    if(i==6301)c.stroke(.82,{{174,190},{174,192},{173,196},{173,199}});
}
} // namespace fiddle
