#pragma once
#include "cat.hpp"
#include "cage.hpp"

namespace fiddle {
struct Pull {
    Point elbow,wrist,grip,tailEnd;
    double wristTurn;
};

inline Pull pull(int i){
    switch(i){
    case 6277:return {{247,203},{298,235},{304,249},{278,248},10};
    case 6278:return {{249,203},{302,236},{307,250},{284,249},9};
    case 6279:return {{250,205},{307,238},{311,253},{289,251},8};
    case 6280:return {{249,203},{303,237},{308,251},{285,249},8};
    case 6294:return {{219,188},{260,226},{272,238},{247,241},6};
    case 6295:return {{210,158},{230,205},{241,221},{218,228},0};
    case 6296:return {{201,123},{225,179},{229,182},{229,182},-5};
    case 6297:return {{194,90},{218,145},{225,163},{248,153},-18};
    case 6298:return {{214,76},{226,111},{237,130},{256,119},-31};
    case 6299:return {{231,64},{250,92},{255,109},{278,96},-28};
    case 6300:return {{252,58},{284,86},{286,101},{308,85},-31};
    case 6315:return {{281,48},{312,86},{319,100},{339,85},-33};
    case 6316:return {{295,40},{314,84},{321,99},{341,87},-25};
    case 6317:return {{297,37},{317,83},{321,101},{342,93},-21};
    case 6318:return {{302,33},{321,81},{320,98},{345,96},-9};
    case 6319:return {{307,34},{322,80},{319,98},{346,100},-9};
    case 6326:case 6342:return {{312,34},{328,73},{334,84},{351,84},-45};
    case 6327:case 6341:return {{316,35},{342,51},{350,65},{354,57},-68};
    case 6328:case 6340:return {{321,39},{339,36},{350,34},{353,28},-85};
    case 6329:case 6339:return {{326,42},{356,15},{362,8},{366,1},-111};
    case 6330:case 6338:return {{334,40},{367,-12},{377,-24},{382,-30},-125};
    case 6331:case 6332:case 6333:case 6334:case 6335:case 6336:case 6337:
        return {{343,43},{372,-10},{378,-25},{385,-31},-129};
    default:break;
    }
    if(i<=6314)return {{269,56},{306,86},{318,99},{337,84},-38};
    return {{307,32},{322,79},{319,99},{326,105},-6};
}

// The kink is a contact, not a global deformation of the cat. It runs
// in opposite directions on the drawing and returning strokes.
inline Point kink(int i){
    switch(i){
    case 6325:return {303,137};
    case 6326:return {285,155};
    case 6327:return {271,158};
    case 6328:return {256,161};
    case 6329:return {254,163};
    case 6330:return {250,164};
    case 6331:return {256,165};
    case 6332:return {293,149};
    case 6333:case 6334:case 6335:case 6336:return {310,151};
    case 6337:return {319,170};
    case 6338:return {338,173};
    case 6339:return {338,171};
    case 6340:return {345,168};
    case 6341:return {340,165};
    case 6342:return {329,165};
    case 6343:return {326,164};
    case 6344:return {314,164};
    case 6395:return {321,147};
    case 6396:return {353,156};
    case 6397:case 6403:return {366,148};
    case 6404:return {319,147};
    default:return {306,155};
    }
}
inline void stringLine(Cel& c,int i,const Pull& p){
    Point a=i<=6300?braced(i).rump:Point{295,215};
    if(i==6302)a={294,207};
    if(i==6303)a={294,202};
    if(i==6304||i==6309)a={296,198};
    if(i==6305)a={297,194};
    Point b=i>=6325?kink(i):mix(a,p.grip,.52);
    if(i==6296||i==6297)b=b+Point{-9,9};
    if(i==6298||i==6299)b=b+Point{-4,1};
    if(i>=6301&&i<=6318)b=b+Point{-4,0};
    c.group(Cast::cat,i<6301?haunch:string,600);
    double w=i<6301?5.65:i<6319?5.16:3.19;
    double low=i>=6326&&i<=6344?2.6:3.57;
    if(i<6319)low=w;
    Point bend=i==6332?Point{-9,-2}:i>=6333&&i<=6336?Point{0,-3}:Point{};
    bool dragging=i<6325;
    Point tangent=(p.grip-a)*.154;
    c.band(Dye::coat,.37,a,mix(a,b,.28)+bend,dragging?b-tangent:mix(a,b,.72)+bend*.7,b,
           {low,low-.25,low,low*.92});
    Point hook=i>=6332&&i<=6337?Point{-9,0}:i==6339?Point{-1,0}:Point{};
    c.band(Dye::coat,.39,b,dragging?b+tangent:mix(b,p.grip,.32)+hook,mix(b,p.grip,.74)+hook,p.grip,
           {low*.98,w*.9,w*1.28,w*1.32});
    if(i<=6319&&i!=6296){
        c.band(Dye::coat,.54,p.grip,mix(p.grip,p.tailEnd,.28),
            mix(p.grip,p.tailEnd,.63),p.tailEnd,{6,6.6,7.5,7.9});
    }
}

inline void grasp(Cel& c,int i,const Pull& p){
    constexpr auto bone=Dye::bone;
    Point shoulder=look(i).temple+Point{0,18};
    if(i<6296)shoulder=look(i).temple+Point{-19,31};
    if(i>=6296&&i<=6300)shoulder=look(i).temple+Point{8,21};
    if(i>=6301)shoulder=look(i).temple+Point{-5,11};
    c.group(Cast::player,farArm,610);
    auto e=p.elbow,w=p.wrist;
    Point rise=i>=6301?Point{-4,1}:Point{};
    bool up=i>=6315;
    c.band(bone,1.32,shoulder,mix(shoulder,e,.38)+rise,
        mix(shoulder,e,.74),e,{3.68,2.97,2.78,3.66},.25,up?.72:-9.62);
    Point arm=normal(right(e-w));
    Point bow=i>=6295&&i<=6317?Point{5,-5}:i>=6318?Point{2,-6}:Point{};
    if(i>=6327&&i<=6341)bow={4.,3.};
    c.band(bone,1.3,e+arm*3,mix(e,w,.3)+bow,mix(e,w,.7)+bow,w,
        {3.63,2.91,2.93,3.88},up?.66:-9.2,-7.92);
    if(up){
        // Two long tips above the joint and two short returns below it.
        // The elbow is seen end-on as the hand clears the top border.
        bool high=i>=6328&&i<=6340;
        c.local=Plane::at(e,{307,32},high?-31.:i<6318?-4.:0.,high?.89:1.,high?.71:1.);
        c.path(bone,1.18,{{298,32},{300,30},{302,26},{304,21},
            {306,16},{310,18},{308,24},{306,30},{307,32},{310,25},
            {312,18},{318,19},{315,27},{313,31},{312,31},{315,36},
            {317,40},{314,43},{312,40},{309,36},{309,36},{308,42},
            {307,47},{303,47},{304,41},{305,35},{303,37},{302,41},
            {300,47},{296,45},{298,40},{301,34},{294,38},{298,32}});
        c.local={};
    }
    // The palm lies in front of the string. A separate bent thumb
    // leaves the end of the tail visible below the wrist.
    c.group(Cast::player,hold,620,Plane::at(p.grip,{0,0},p.wristTurn));
    if(i>=6326&&i<=6342){
        // Fingers seen edge-on, then fanned as the tail rises. The tips
        // just clear the top of the frame at the fullest extension.
        Point f=p.grip;
        bool fan=i>=6328&&i<=6340;
        c.local={};
        c.band(bone,1.17,w,mix(w,f,.26),mix(w,f,.67),f,{5.,6.,6.,4.8});
        Point one=fan?Point{-8,-11}:Point{1,-13};
        Point two=fan?Point{7,-15}:Point{8,-12};
        Point three=fan?Point{16,-4}:Point{13,-6};
        if(i==6326||i==6342){
            one={-11,-2};two={11,-3};three={17,1};
        }
        auto digit=[&](Point v,double bow){
            c.band(bone,1.12,f+Point{1,1},f+v*.33+Point{fan?1.4:5.,bow},
               f+v*.8+Point{fan?1.1:5.,bow},f+v,{2.3,3.53,2.27,2.71});
        };
        digit(three,3.);digit(two,.0);digit(one,-2.);
        return;
    }
    if(i<=6280){
        c.path(bone,1.12,{{-12,-7},{-10,-19},{4,-17},{13,-12},
                          {18,-9},{18,-6},{18,-2},{8,-11},{2,-6},{-12,-7}});
        c.band(bone,1.1,{-6,-8},{-14,0},{-16,2},{-11,17},{2.4,2,2.1,2.8});
        c.band(bone,1.1,{-2,-7},{-8,1},{-10,3},{-7,14},{2.,2,1.5,2.1});
        c.band(bone,1.1,{4,-6},{0,1},{-1,11},{1,19},{2.24,1.6,2,2.6});
        c.band(bone,1.1,{10,-7},{10,0},{7,10},{9,18},{2.4,1.8,2,2.64});
        c.span(bone,1.14,{-13,-10},{9,-13},1.9,-1.);
        return;
    }
    if(i==6296){
        // For one exposure the string turns over the three curled
        // fingers. Only the diagonal thumb stays in front of it.
        c.local={};
        c.z=farArm;
        c.band(bone,1.15,{226,180},{216,184},{218,193},{218,200},{6,4.1,3.,2.7});
        c.band(bone,1.14,{218,201},{222,208},{234,207},{245,204},{3.35,3.,3.2,3.18});
        c.band(bone,1.13,{220,196},{226,202},{238,201},{247,198},{3.02,3.6,3.72,3.2});
        c.band(bone,1.13,{222,190},{227,195},{239,194},{246,192},{3.,3.4,3.1,3.58});
        c.z=hold;
        c.path(bone,1.26,{{213,187},{217,182},{225,173},{230,175},
            {234,176},{247,188},{244,192},{242,194},{231,179},{228,182},
            {220,188},{213,193},{213,187}});
        return;
    }
    double len=i<6297?14:16;
    if(i>=6301&&i<=6314){
        // The fingers wrap back, reappearing below the little bridge
        // where the end of the tail comes through. Leave both openings.
        c.local={};
        c.band(bone,1.08,w,{307,92},{309,82},{319,91},{4.6,7.4,8.2,5.6},.74,.9);
        c.band(bone,1.1,{314,94},{308,95},{305,104},{310,110},{2.5,2.23,2.31,2.11});
        c.path(bone,1.16,{{315,96},{315,89},{324,91},{332,95},
             {346,98},{348,103},{334,105},{329,103},{329,103},{331,101},
             {335,99},{323,97},{315,96}});
        c.path(bone,1.15,{{312,98},{312,92},{316,93},{321,96},
             {333,102},{342,107},{328,112},{326,111},{326,110},{327,108},
             {330,106},{318,99},{312,98}});
        c.path(bone,1.07,{{309,101},{311,95},{317,101},{325,109},
             {336,114},{323,116},{325,119},{326,122},{329,120},{328,122},
             {324,125},{317,121},{322,115},{316,111},{311,107},{309,101}});
        c.path(bone,1.36,{{302,98},{299,94},{305,86},{313,86},
            {319,86},{324,89},{320,92},{314,92},{309,104},{302,98}});
        return;
    }
    if(i>=6319)len=16.5;
    if(i<=6295){
        c.local={};
        c.band(bone,1.11,w,mix(w,p.grip,.3),mix(w,p.grip,.5),p.grip-Point{3,7},
               {3.9,6.,5.,4.});
        c.local=Plane::at(p.grip,{0,0},p.wristTurn);
        c.z=farArm;
        c.band(bone,1.11,{-9,-10},{-12,-7},{-13,-4},{-13,2},{3.,2.4,2.5,2.5});
        c.z=hold;
        c.band(bone,1.11,{-6,-5},{-5,0},{-8,9},{-9,13},{3.,2.81,2.91,3.05});
        c.band(bone,1.12,{2,-5},{1,2},{-2,8},{-1,14},{3.12,2.94,3.04,3.06});
        c.band(bone,1.14,{9,-5},{10,1},{9,9},{9,13},{3.23,2.58,3.03,3.25});
        c.path(bone,1.2,{{-13,-6},{-15,-17},{2,-13},{10,-9},
                       {16,-7},{12,-4},{6,-5},{-2,-4},{-9,-4},{-13,-6}});
        c.span(bone,1.1,{-7,-7},{10,-9},1.76,.5);
        return;
    }
    c.local={};
    // Seat the root of the palm in the cuff. It must stop before
    // the finger valleys, especially over the upright black string.
    Point cap=mix(w,p.grip,.56);
    c.band(bone,1.24,w,mix(w,cap,.22),mix(w,cap,.56),cap,{4.7,7.,6.,4.92});
    c.local=Plane::at(p.grip,{0,0},p.wristTurn);
    if(i>=6297&&i<=6300){
        c.band(bone,1.28,{-7,-8},{-14,-3},{-17,8},{-14,13},{3.8,3.02,2.8,2.32});
        c.band(bone,1.21,{-6,-7},{-2,2},{-2,9},{-6,16},{4.15,4.35,4.32,3.75});
        c.band(bone,1.18,{2,-8},{6,1},{5,10},{3,15},{4.22,4.43,3.7,3.86});
        c.band(bone,1.24,{10,-8},{14,1},{13,8},{12,13},{3.88,4.,3.56,3.82});
        c.path(bone,1.23,{{-10,-4},{-12,-22},{12,-24},{14,-6},
                {10,-7},{2,-5},{-4,-3},{-8,-2},{-9,-2},{-10,-4}});
        return;
    }
    if(i>=6343)c.z=farArm;
    c.band(bone,1.19,{-6,-8},{-13,-3},{-11,4},{-9,10},{2.78,2.2,2,1.83});
    c.z=hold;
    c.band(bone,1.17,{-4,-7},{-7,3},{-5,8},{-3,len},{2.26,1.84,1.64,2.23});
    c.band(bone,1.22,{2,-7},{.5,2},{4,10},{4,len-.6},{2.3,1.94,1.98,2.75});
    c.band(bone,1.24,{7,-8},{11,1},{9,7},{11,len-1.8},{2.41,2,2.25,2.45});
    c.path(bone,1.22,{{-7,-15},{-6,-22},{5,-21},{7,-15},
        {10,-10},{13,-4},{11,-3},{7,-2},{3,-5},{-1,-2},
        {-6,2},{-11,-8},{-7,-15}});
}
} // namespace fiddle
