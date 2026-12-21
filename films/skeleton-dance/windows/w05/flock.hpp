#pragma once
#include "night.hpp"

namespace midnight {
struct Flock : Inks {
    using Inks::Inks;

    enum Pose { Edge, Arch, Check, Stoop, Splay, Rake, Cup, Sweep, Hook, Fold, Brake, Tuck };
    // Width and height are before the bank. The face changes side in
    // the rear view. A negative width turns just that drawing around.
    struct Key {double x,y,w,h; Pose pose; double roll=0;};

    void wings(Pose pose){
        // Foreshortening collapses a membrane into a pointed stroke.
        // Do not interpolate its topology across the reversal.
        switch(pose){
        case Edge:
            move(-10,3);curve(-7,-1,-3,-5,-3,-8);line(-1,-6);line(3,-9);line(2,-5);
            curve(6,-7,7,-3,10,-3);curve(6,0,5,3,3,3);line(4,8);line(1,5);
            line(-3,9);curve(-2,2,-6,4,-10,3);break;
        case Arch:
            move(-10,8);curve(-6,4,-7,-3,-2,-5);line(-.4,-10);line(.4,-6);
            line(2,-9);line(2.2,-5);curve(7,-4,6,4,10,9);
            curve(7,8,6,4,4,6);curve(4,3,1,2,.4,4);
            curve(-1,0,-4,2,-5,5);curve(-7,4,-8,8,-10,8);break;
        case Check:
            move(-10,1);curve(-8,5,-6,-2,-2,-2);line(-1,-8);line(.5,-5);line(2,-9);
            line(2,-3);curve(6,-4,8,.7,10,1);curve(7,0,6,3,5,7);
            curve(5,3,2,3,0,6);curve(-2,3,-3,6,-4,9);curve(-5,4,-6,5,-10,1);break;
        case Stoop:
            move(-5,9);line(-7,3);line(-10,-3);line(-6,-5);line(1,-10);
            line(-1,-5);line(4,-8);line(3,-4);line(7,-3);line(6,0);line(10,2);
            line(6,10);line(2,6);line(0,2);line(-3,4);break;
        case Splay:
            move(-10,3);curve(-5,-2,-2,0,-1,-9);line(.2,-4);line(1,-9);
            line(1.8,-3);curve(6,-5,7,1,10,3);curve(7,3,6,5,6,8);
            curve(4,3,2,4,1,6);curve(-1,3,-3,3,-5,8);line(-4,3);line(-7,2);break;
        case Rake:
            move(-10,3);curve(-8,-1,-8,-5,-3,-5);line(6,-10);
            curve(6,-7,.5,-4,1,-2);curve(5,-3,6,-5,10,-4);
            line(4,1);line(6,1);curve(3,6,-3,8,-7,9);line(-7,6);break;
        case Cup:
            move(-10,-8);curve(-9,0,-7,-3,-6,-4);line(-5,0);line(-2,1);
            line(0,-7);line(.2,-1);line(2,-8);line(2,0);line(4,-2);line(5,0);
            curve(7,-1,10,-4,10,-7);curve(11,2,5,7,1,8);line(-.3,10);
            curve(-3,5,-10,7,-10,-8);break;
        case Sweep:
            move(-10,-8);curve(-7,-1,-5,-5,-5,-5);curve(-5,-1,-3,-1,-2,-2);
            line(0,-10);line(.2,-2);line(2,-9);line(2.2,-1);line(4,-2);
            curve(4,2,8,-1,10,-5);curve(10,1,6,8,0,8);line(-2,10);line(-4,6);
            curve(-6,6,-10,4,-10,-8);break;
        case Hook:
            move(6,-10);curve(1,-8,3,-5,8,-6);curve(5,-4,6,-1,10,-1);
            line(5,1);line(8,4);curve(3,4,1,6,6,10);
            curve(-1,10,-8,7,-8,1);line(-10,-.6);line(-8,-2);
            curve(-8,-6,-3,-10,6,-10);break;
        case Fold:
            move(-9,4);curve(-7,0,-9,-6,0,-10);
            curve(-3,-6,-2,-2,2,-6);curve(-1,-2,0,1,6,-3);line(3,2);
            curve(7,.4,9,-1,10,-3);curve(7,5,1,6,-5,8);
            line(-9,10);line(-8,7);line(-10,7);break;
        case Brake:
            move(-10,1);curve(-8,-3,-6,-9,5,-10);
            curve(1,-7,0,-5,7,-6);curve(3,-4,3,0,8,-2);line(4,1);
            curve(4,4,8,5,10,4);curve(6,8,4,10,2,10);curve(-2,7,-8,7,-10,1);break;
        case Tuck:
            move(-9,10);curve(-8,1,-10,-5,-4,-10);
            curve(-6,-3,-4,-3,1,-8);line(-1,-3);line(5,-9);line(4,-2);
            curve(8,-4,8,-8,10,-8);line(8,-2);line(2,4);line(0,9);line(-4,7);break;
        }
        close();
    }

    template<size_t N>
    void route(double t,int entry,const Key (&k)[N]){
        double v=t-entry;
        if(v<0||v>=N)return;
        int i=static_cast<int>(v);
        int last=N-1;
        if(i>=last){i=last-1;v=last;}
        const Key &a=k[i],&b=k[i+1];
        const Key &prev=k[std::max(0,i-1)],&after=k[std::min(last,i+2)];
        double u=v-i;
        auto axis=[&](double Key::*value){
            double da=a.*value,db=b.*value;
            return lerp(da,db,ease(u))+
                u*(1-u)*((db-prev.*value)*(1-u)-(after.*value-da)*u)*.5;
        };
        Point center{axis(&Key::x),axis(&Key::y)};
        const auto& pose=u<.55?a:b;
        double f=u-.21*u*(1-u);
        double w=lerp(std::abs(a.w),std::abs(b.w),f);
        double h=lerp(a.h,b.h,f);
        double roll=a.pose==b.pose?lerp(a.roll,b.roll,f):pose.roll;
        Layer keep(c);
        shift(center.x,center.y);rotate(roll);
        scale(std::copysign(w/20,pose.w),h/20);
        wings(pose.pose);
        Gradient fur(-4,-8,1,11);
        fur.at(0,0x211632);fur.at(.38,0x110e24);fur.at(1,0x0b0920);
        washEdge(fur,16,.87,tone(0x100b20,13));
    }

    void flight(double t){
        if(t<87||t>=124)return;
        // First rise under the twig
        static constexpr Key aPath[]={
            {314,51,7,4,Edge},{305,47,8,21,Edge,-11},{298,50,15,19,Edge,-10},
            {285,48,20,17,Edge,17},{282,40,8,19,Stoop,-18},{279,29,20,19,Arch,-21},
            {278,21,34,16,Splay},{270,12,16,14,Edge,-12},{271,7,20,22,Stoop},
            {265,6,22,22,Stoop,21},{252,2,18,20,Edge},{234,9,18,25,Edge,-9},
            {224,15,22,31,Stoop,32},{216,20,19,41,Hook,16},{203,27,22,40,Hook,14},
            {195,22,23,32,Brake,-3},{183,17,21,26,Stoop,-36},{172,10,21,26,Brake,20},
            {155,3,21,19,Rake,10}};
        route(t,87,aPath);
        // Above the spire
        static constexpr Key bPath[]={
            {319,39,23,10,Edge},{318,33,23,13,Edge,15},{319,27,24,13,Edge,8},
            {326,24,24,18,Arch,-19},{334,20,25,16,Arch,-6},{349,13,27,22,Edge,48},
            {360,10,25,15,Edge,28},{372,7,18,18,Edge,15},{379,3,22,16,Edge,6},
            {392,6,18,15,Edge,39},{409,15,17,15,Rake,17},{424,12,13,18,Edge,35},
            {437,8,14,16,Stoop},{449,7,16,14,Rake}};
        route(t,88,bPath);
        // Long sweep from the web to the knot
        static constexpr Key cPath[]={
            {354,38,17,11,Edge,29},{357,35,-23,15,Check,15},{361,33,-21,15,Edge,43},
            {364,31,-30,22,Arch,6},{376,27,-20,21,Stoop,33},{388,24,-19,20,Arch,17},
            {400,26,-12,13,Edge},{402,38,-18,17,Rake,15},{416,40,21,12,Rake},
            {428,51,14,15,Edge},{423,64,22,15,Edge},{412,71,22,18,Edge},
            {400,78,22,34,Hook,-20},{391,83,22,32,Hook,-14},{384,92,26,22,Fold,7},
            {374,103,20,18,Fold,15},{366,117,28,22,Sweep,29},{359,130,32,19,Cup,19},
            {352,146,31,24,Cup,25},{342,154,28,25,Rake,29},{332,161,25,37,Hook,-15},
            {317,164,34,29,Brake,-25},{302,169,36,31,Brake,-25},{289,176,34,26,Fold,4},
            {278,184,30,22,Rake,3},{262,201,29,21,Rake,-26},{243,213,26,29,Fold,20},
            {223,217,25,21,Brake,18},{204,220,29,19,Fold,25},{182,224,31,22,Fold,4},
            {165,229,34,29,Fold,5},{141,228,24,36,Hook,24},{120,233,29,34,Hook,-6},
            {99,240,34,29,Fold,13},{81,247,26,26,Fold,-4},{69,255,19,23,Edge,-49}};
        route(t,88,cPath);
        // Bell and right roof
        static constexpr Key dPath[]={
            {354,51,9,13,Stoop},{361,56,-15,17,Stoop},{364,58,23,12,Edge},
            {380,56,22,12,Edge,18},{387,50,21,19,Tuck,-30},{394,52,26,10,Cup},
            {401,59,25,12,Splay,16},{405,69,28,17,Sweep,21},{402,81,25,22,Brake,-39},
            {393,93,25,25,Fold,19},{382,101,24,19,Hook,-25},{377,113,16,22,Hook,21},
            {377,128,24,15,Cup,12},{387,144,31,13,Cup,6},{398,152,-24,15,Check,48},
            {411,159,-23,15,Edge,41},{422,157,-27,19,Sweep,-18},{439,157,-29,16,Fold,24},
            {451,156,-31,18,Arch},{458,146,35,22,Arch,26},{462,133,-34,19,Arch,18},
            {465,125,-33,21,Sweep,-10},{477,114,-30,18,Rake},{486,103,-22,16,Rake,-4}};
        route(t,88,dPath);
        // The dial to the thin tree
        static constexpr Key ePath[]={
            {325,53,15,14,Edge},{316,55,17,18,Stoop,-39},{309,62,22,21,Arch,35},
            {304,72,20,24,Arch,-30},{297,83,32,19,Arch,-22},{296,93,32,17,Splay,-3},
            {291,106,30,21,Splay,26},{276,117,23,29,Tuck,-9},{262,111,19,14,Tuck,24},
            {249,104,23,20,Tuck,19},{232,110,16,23,Stoop,14},{225,104,25,14,Rake,5},
            {210,103,20,16,Rake},{196,112,17,27,Tuck,-7},{189.9,125.5,27,20,Cup,5},
            {182,137,34,21,Cup,20},{176,146,29,19,Fold,10},{168,155,28,18,Fold,7},
            {155,163,29,36,Brake,-11},{139,163,20,37,Hook,10},{124,162,20,34,Hook,4},
            {112,161,20,31,Hook,8},{94,163,35,23,Brake},{75,166,18,34,Hook,5},
            {60,173,13,21,Hook,4}};
        route(t,89,ePath);
        // Between roof and web
        static constexpr Key fPath[]={
            {344,57,14,17,Edge},{347,62,13,15,Edge},{339,76,17,13,Edge},
            {343,82,18,23,Cup,22},{345,96,19,19,Sweep,-17},{347,105,19,17,Edge},
            {359,109,17,20,Stoop,-18},{372,106,21,12,Rake},{391,101,22,13,Rake,5},
            {399,94,-26,20,Arch,9},{407,91,-25,14,Fold,4},{421,87,-25,27,Hook,-31},
            {431,80,-19,28,Hook,-2},{446,69,-16,20,Hook,-7},{452,61,-25,15,Rake,31},
            {470,51,-17,13,Rake,24},{473,43,-15,16,Edge,32},{478,36,-21,20,Rake,16}};
        route(t,89,fPath);
        // The second low left exit
        static constexpr Key gPath[]={
            {323,49,11,9,Edge},{309,49,20,14,Edge,-3},{305,43,17,17,Arch,-17},
            {299,41,24,14,Arch,-5},{289.8,45.6,30,16,Arch,-4},{281,57,25,21,Arch,9},
            {277.8,66.3,14,25,Stoop},{273,76,19,21,Arch,17},{272,89,35,21,Arch,7},
            {271,109,37,18,Sweep,15},{275,124,24,20,Tuck,27},{279,137,19,24,Tuck,-28},
            {277,154,30,28,Cup,15},{270,169,36,20,Sweep},{264,182,20,25,Hook,-10},
            {261,196,25,24,Edge},{253,214,32,26,Sweep,30},{239,222,31,34,Hook,-26},
            {222,228,19,44,Hook,-19},{211,229,29,30,Brake,-29},{197,231,26,26,Brake},
            {178,234,18,31,Brake},{160,234,17,34,Hook,7},{140,227,19,32,Hook,16},
            {124,228,29,17,Rake,15},{102.1,232,34,19,Rake,-22},{81,247,25,24,Fold},
            {74,258,27,23,Sweep,24}};
        route(t,90,gPath);
        // Over the clock to the last row of stones
        static constexpr Key hPath[]={
            {336,52,11,6,Edge},{343,53,-18,12,Rake},{350,62,27,11,Cup},
            {357,71,19,12,Cup},{353,81,21,15,Sweep,9},{338,98,20,13,Check},
            {331,104,35,26,Cup,32},{322,119,35,22,Sweep,23},{316,135,27,21,Cup},
            {313,154,14,24,Tuck},{316,171,16,26,Tuck,-25},{325,186,32,28,Cup},
            {334,198,30,26,Cup,16},{349,211,-39,29,Sweep,-21},{363,216,-30,32,Fold,14},
            {384,224,-32,34,Brake,11},{402,223,-30,19,Check},{420,222,-31,13,Edge,-7},
            {434,218,-28,22,Fold,21},{454,212,-21,32,Hook},{470,205,-17,24,Hook},
            {484,217,-15,23,Hook}};
        route(t,96,hPath);
        // Passing the clapper
        static constexpr Key iPath[]={
            {345,52,17,13,Edge},{363,49,-18,24,Tuck,15},{370,41,-19,21,Tuck,23},
            {382,35,-19,21,Tuck,16},{388,28,-25,22,Fold,28},{401,23,-16,19,Fold,38},
            {416,30,-15,20,Hook,6},{427,48,-17,16,Brake},{432,56,25,19,Arch,33},
            {431,67,19,17,Tuck,18},{432,79,25,15,Edge,44},{423,90,28,21,Fold},
            {415,102,29,23,Cup,17},{410,116,39,21,Sweep},{411,130,29,22,Cup,-24},
            {412,144,20,30,Stoop},{413,163,28,24,Tuck},{408,179,28,23,Sweep},
            {398,194,29,21,Edge,45},{390,208,29,23,Cup},{387,222,-25,26,Cup},
            {390,236,-24,22,Brake},{402,251,-25,25,Stoop},{409,265,-30,20,Rake},
            {426,266,-27,19,Tuck,63},{444,267,-32,14,Rake,12},{460,265,-30,23,Brake},
            {474,261,-23,17,Rake,6},{487,252,-20,16,Rake,13}};
        route(t,94,iPath);
        // Rising behind the roof
        static constexpr Key jPath[]={
            {321,37,14,11,Rake},{323,32,20,15,Rake},{326,24,16,18,Stoop,51},
            {347,13,22,20,Arch,17},{348,5,20,14,Rake,47}};
        route(t,96,jPath);
        // From the cornice over the seam
        static constexpr Key kPath[]={
            {308,46,12,15,Hook},{302,45,21,24,Hook,-4},{294,47,22,17,Brake,-15},
            {280,46,20,15,Rake},{267,48,17,18,Rake,-11},{262,57,20,13,Sweep},
            {256,67,27,16,Sweep,7},{256,83,34,16,Sweep,5},{258,97,32,21,Sweep,12},
            {266,113,-25,24,Fold,44},{280,122,-28,16,Tuck,52},{296,129,-26,17,Edge,4},
            {312,128,-27,16,Edge,12},{330,125,-26,17,Rake,18},{344,124,-25,21,Rake,20},
            {363,118,-25,24,Brake,8},{384,119,-20,27,Hook},{405,123,23,22,Cup,16},
            {423,128,33,19,Edge,5},{439,131,32,15,Edge},{453,129,34,14,Edge,5},
            {467,126,-31,25,Brake,7},{481,125,-22,21,Brake,6}};
        route(t,99,kPath);
        // High right
        static constexpr Key lPath[]={
            {356,43,13,12,Arch},{358,35,21,18,Arch,32},{361,28,-24,21,Fold},
            {366,17,27,20,Arch},{370,7,32,19,Arch},{372,4,28,15,Arch,6}};
        route(t,104,lPath);
        // Last high left
        static constexpr Key mPath[]={
            {315,41,13,12,Edge},{305,40,22,16,Edge},{300,33,27,14,Edge,-9},
            {292,22,25,18,Arch,-26},{289,14,23,23,Edge,-18},{275,9,15,24,Edge},
            {274,6,22,21,Edge}};
        route(t,106,mPath);
        // Across the side wall
        static constexpr Key nPath[]={
            {319,52,12,10,Cup},{322,56,25,24,Cup,20},{313,70,28,22,Cup,19},
            {311.8,87.6,25,20,Cup,6},{313,102,27,19,Sweep},{313,118,20,14,Fold,1},
            {313,131,23,20,Sweep},{323,148,22,25,Tuck,-35},{340,165,24,23,Sweep},
            {355,177,33,21,Sweep},{370,190,-32,22,Fold,9},{390,196,-30,19,Edge},
            {407,197,-42,14,Edge},{426,191,-31,21,Edge,10},{440,187,-35,14,Edge,11},
            {463,183,-33,17,Rake},{482,193,-24,17,Edge}};
        route(t,107,nPath);
    }
    void draw(double t){
        // The second wave catches up while the first is still crossing the grass.
        flight(t);
        flight(t-22);
        // One more high shape climbs into the corner during the final launch.
        static constexpr Key high[]={{349,49,12,11,Edge},{359,39,25,16,Arch},
            {367,37,-24,17,Fold},{381,26,-29,21,Fold},{390,15,28,22,Arch},
            {404,8,33,22,Arch},{409,1,15,13,Edge},{414,-5,14,11,Edge}};
        route(t,132,high);
    }
};
} // namespace midnight
