#pragma once
#include "drawing.hpp"

namespace fiddle {
// After the landing the rump recoils, well before the heel or paws
// can move. The loose hind feet are behind the shin, not part of it.
inline void rump(Cel& c,int i){
    constexpr auto fur=Dye::coat;
    bool a=i==6302,b=i==6303,h=i==6304||i==6309,loud=i==6305;
    double y=a?205:b?200:h?195:loud?192:211;
    double x=loud?296:293;
    double neck=a?267:b?258:h?250:loud?246:264;
    double left=a?262:b?263:h?265:loud?272:255;
    double rightEdge=a||b||h?300:loud?304:i==6314||i==6301?297:301;
    c.group(Cast::cat,haunch,100);
    c.path(fur,.95,{{x,y},{x+16,y-2},{x+23,y+10},{x+18.5,y+29},
        {x+15,y+41},{294,neck-20},{rightEdge,neck},
        {rightEdge+5,neck+18},{301,291},{288,303},
        {276,312},{254,303},{left,neck+8},
        {left+1,neck-6},{279,neck-15},{274,y+32},
        {269,y+13},{277,y+3},{x,y}});
    double pull=(y-192)/19.;
    c.band(fur,.62,{277,y+21},{273,y+39},{256+4*pull,249},{252,257},
           {5.7,4.6,10.5,5},1,1.78);
    double hip=loud?312:306;
    double bend=b||h?318:loud?316:a?310:307;
    c.band(fur,.8,{hip,y+22},{bend-2,y+30},{bend-2,242},{bend,253},
           {6,4.8,5,5.7});
    double toe=b||h?317:loud?316:a?316:320;
    double width=b||h?7.4:loud?8:6.2;
    c.oval(fur,.65,{toe-6,h||b?260.:259.},width*.98,18,loud?19:2);
    c.oval(fur,.65,{toe,260},width*1.08,18,b||h||loud?15:a?4:-4);
    if(loud)c.span(fur,.5,{301,242},{315,251},4.5,-1.2);

    // A single dark point springs out beside the right cheek on the
    // landing and at the end of the cry. The toe passes behind it.
    if(i==6301||i==6314){
        c.group(Cast::cat,onTop,113);
        c.band(fur,.63,{292,294},{298,290},{301,286},{306,283.5},
               {3.34,2.7,2.14,1.04});
    }
    // Radial lines are single exposure changes, not fur or extra limbs.
    c.group(Cast::cat,haunch,118);
    auto ray=[&](Point s,Point t){c.span(Dye::ink,0,s,t,.66);};
    if(a){
        ray({278,215},{271,210});ray({277,217},{269,216});
        ray({284,209},{282,205});ray({309,215},{317,210});
    }
    if(b){
        ray({277,215},{261,205});ray({279,212},{274,207});
        ray({289,203},{285,188});ray({274,222},{266,220});
        ray({273,228},{262,228});
        ray({307,206},{315,197});ray({310,211},{318,207});
        ray({312,216},{317,216});ray({310,230},{316,231});
    }
    if(h){
        ray({277,208},{265,196});ray({282,204},{276,195});
        ray({289,196},{289,182});ray({275,214},{263,209});ray({273,221},{265,220});
        ray({275,229},{261,232});ray({308,201},{319,190});
        ray({312,206},{320,202});ray({313,215},{319,215});ray({313,227},{320,228});
    }
    if(loud){
        ray({291,194},{284,185});ray({281,200},{268,188});
        ray({275,208},{263,196});ray({272,214},{256,204});
        ray({272,218},{256,217});ray({270,227},{251,227});
        ray({308,199},{319,188});ray({313,204},{325,198});
        ray({317,212},{331,210});ray({317,218},{334,221});ray({320,228},{326,230});
    }
}

inline void forepaws(Cel& c,int i){
    bool open=i<=6314;
    c.group(Cast::cat,onTop,150);
    c.path(Dye::point,1.2,{{215,307},{218,301},{221,293},{223,294},
        {224,295},{222,300},{221,305},{225,301},{231,296},{232,297},
        {234,298},{228,302},{226,309}});
    c.path(Dye::point,1.28,{{326,302},{327,298},{330,293},{328,290},
        {331,290},{333,297},{333,299},{337,295},{339,291},{339,289},
        {342,290},{341,298},{341,302}});
    double lift=open?0:-1;
    c.path(Dye::coat,1,{{267,300},{250,307},{239,312},{229,315},
        {231,302},{217,302},{209,309},{196,317},{201,340},{213,335},
        {224,332},{250,318},{266,314}});
    c.path(Dye::coat,1,{{291,305},{305,310},{312,315},{323,317},
        {321,304},{331,294},{340,300+lift},{347,304},{345,334},{336,331+lift},
        {324,329},{311,324},{287,318}});
}

inline void cry(Cel& c,int i){
    // Aperture, lids, nose, tongue and the far corner have separate tracks.
    // No light points survive the squeeze.
    bool shut=i==6301||i>=6314;
    bool full=i==6305;
    bool tall=full||i==6304||i==6309;
    bool mid=i==6303;
    c.group(Cast::cat,cheek,170);
    double left=i==6315?254:258;
    double top=full?260:tall?272:mid?283:shut?287:288;
    double x=full?288:tall?285:mid?283:273;
    double y=shut?293:mid?290:full?260.:top+2;
    double r=full?304:tall?302:mid?300:295;
    c.path(Dye::pad,1.28,{{253,315},{left+3,311},{left,308},{left,301},
        {left,top+4},{x-8,top-4},{x,y},
        {x+8,top-(tall?0:5)},{r+3,top+1},{r,297},
        {shut?r-1:r+1,304},{shut?r-5:r+1,310},{shut?287.:300.,312},
        {shut?298.:301.,315},{shut?307.:304.,315},{302,321},
        {299,326},{282,321},{273,323},
        {261,325},{244,325},{253,315}});
    double lean=i>=6326&&i<=6342?std::min(6,std::min(i-6325,6343-i)):0;
    bool wide=i<=6314;
    if(shut){
        c.oval(Dye::ink,0,{wide?270.:269.3,300},wide?2.81:2,wide?7:6.3,i==6315?9:5+lean*1.5);
        c.oval(Dye::ink,0,{wide?280.:279.9,300.6},wide?2.8:1.85,wide?7:6.1,i==6315?-5:1);
        c.oval(Dye::ink,0,{wide?275.:274.5,wide?310.5:310.2},wide?9.5:7.1,1.8,-1);
    }else if(mid){
        c.oval(Dye::ink,0,{272,288.6},4.6,1.65,-5);
        c.oval(Dye::ink,0,{294,291.8},2.52,1.49,35);
        c.oval(Dye::ink,0,{285,288},5,2.5);
    }else if(!tall){
        auto wedge=[&](double x,double y){
            c.path(Dye::ink,0,{{x-3.5,y+2},{x-3,y},{x-1,y-4},{x+.5,y-4},
                {x+2.6,y-4},{x+3,y},{x+3,y+1.6},
                {x+2,y+2},{x+1,y+2},{x,y+2},{x-2,y+2},{x-3,y+2},{x-3.5,y+2}});
        };
        wedge(269,297);wedge(287,298);
        c.oval(Dye::ink,0,{278,302.8},7.1,2.67,-10);
    }
    if(shut){
        c.group(Cast::cat,cheek,180);
        c.path(Dye::socket,.49,{{253,318},{259,319},{266,316.3},{274,316.1},
            {282,316.1},{291,318.5},{298,318.1},{294,320},{281,317.4},{274,317.3},
            {266,317.4},{257,320.6},{253,318}});
        if(i==6315)c.stroke(1.06,{{257,302},{258,299},{260,292},{263,290}});
        return;
    }
    c.group(Cast::cat,cheek,180);
    double ceiling=full?265:tall?279:mid?295:308;
    double crown=full?290:tall?286:mid?282:280;
    c.path(Dye::socket,.68,{{255,319},{267,308},{262,ceiling},{crown,ceiling},
        {crown+17,ceiling-1},{295,308},{298,319},
        {293,320},{286,320},{278,319.5},{269,319},{261,319.8},{255,319}});
    if(tall){
        c.path(Dye::point,.65,{{276,ceiling+4},{278,ceiling+2},{278,ceiling+2},{280,ceiling+2},
            {279,ceiling+6},{277,ceiling+10},{276,ceiling+4}});
        c.path(Dye::point,.55,{{296,ceiling+1},{301,ceiling+3},{299,ceiling+7},{297,ceiling+10},
            {296,ceiling+9},{296,ceiling+5},{296,ceiling+1}});
        c.path(Dye::point,.6,{{266,320},{266,316},{266,313},{267,311},
                               {268,314},{268,317},{269,320}});
        c.path(Dye::point,.6,{{291,320},{293,317},{294,314},{294,311},
                               {295,314},{295,317},{294,320}});
    }
    c.group(Cast::cat,cheek,190);
    Plane m=full?Plane{}:tall?Plane::at({281,311},{280,313},-5,1,.81):
        mid?Plane::at({281,313},{280,313},21,.9,.34):
            Plane::at({278,316},{280,313},-4,.75,.13);
    c.local=m;
    c.path(Dye::tongue,1.16,{{271,317},{272,308},{269,299},{275,298},
        {277,297},{280,299},{281,300},{286,293},{292,301},{291,312},
        {291,328},{279,337},{271,328},{269,326},{270,321},{271,317}});
    c.stroke(1.18,{{281,300},{284,307},{284,315},{283,mid?310.:322.}});
}
} // namespace fiddle
