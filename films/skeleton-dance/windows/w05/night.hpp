#pragma once
#include "../../../../engine/scene.hpp"
#include "../../../../engine/clock.hpp"

// The entire drawing, including projected offsets, uses the 488 by 360 camera.
// The unlit view is for checking the drawing before any reflected light.
namespace midnight {
using namespace playphraseme;

struct Inks : Brush {
    const bool flat;
    Inks(cairo_t* context,bool monochrome):Brush(context),flat(monochrome){}
    Color tone(Color col,unsigned grey) const {return flat?grey*0x010101:col;}
    Color dark() const {return tone(0x0d0a23,18);}
    void wash(const Gradient& g,unsigned grey){
        if(flat)fill(grey*0x010101);else fill(g);
    }
    void washEdge(const Gradient& g,unsigned grey,double w,Color edge){
        if(flat)fillEdge(grey*0x010101,w,edge);else fillEdge(g,w,edge);
    }
    void arc(Point a,Point p,Point q,Point z,double w,Color col,double alpha=1){
        m(a);b(p,q,z);stroke(w,col,alpha);
    }
    void haze(Point p,double w,double h,Color col,double amount){
        if(!flat)halo(p,w,h,col,amount);
    }
    void chain(std::initializer_list<Point> pts,double weight,Color col,double alpha=1){
        auto p=pts.begin();m(*p++);while(p!=pts.end())l(*p++);
        stroke(weight,col,alpha);
    }
    void leaf(Point a,Point v,double w,Color col){
        const Point t=normal(v)*w;
        m(a);b(a+v*.23-t,a+v*.76-t,a+v);
        b(a+v*.74+t,a+v*.35+t,a);fill(col);
    }
};

// The little patches of colour are glazing on solid, individually drawn
// planes. Keep the seed local so the pattern survives actor isolation.
struct Night : Inks {
    using Inks::Inks;
    void sky(){
        Gradient evening(-2,-12,-19,269);
        evening.at(0,0x1a143c);evening.at(.28,0x402960);
        evening.at(.57,0x684882);evening.at(.86,0x9c769c);evening.at(1,0x59588e);
        if(flat)paint(0x636363);else paint(evening);
        haze({153,132},152,196,0xac789d,.31);
        haze({432,87},131,179,0x241b52,.55);
        haze({307,73},204,185,0xf98b91,.39);
        haze({307,73},127,123,0xffbd82,.58);
        haze({307,73},81,83,0xffde99,.8);
        Random rng{73531};
        if(!flat)for(int i=0;i<35;++i)
            halo({rng.between(0,488),rng.between(9,206)},rng.between(18,88),rng.between(9,35),
                 i%3?0xc39caa:0x341d5c,rng.between(.03,.09));
        Gradient disc(293,58,91);
        disc.at(0,0xffffe9);disc.at(.43,0xfff7d0);disc.at(.78,0xffe6a6);disc.at(1,0xffba7e);
        oval(306.95,74.6,57.8,58.65,-5);washEdge(disc,225,.55,tone(0xffefbf,222));
        if(flat)return;
        Layer keep(c);
        oval(306.95,74.6,57.6,58.4,-5);clip();
        for(int j=0;j<22;++j){
            double a=rng.between(0,2*pi),r=rng.between(36,60);
            halo({306.+std::cos(a)*r,74.+std::sin(a)*r},rng.between(5,16),rng.between(4,14),
                 j%2?0xea9f79:0xfff5cb,.085);
        }
    }
    void copse(){
        auto distant=tone(0x5a477a,77);
        move(25,213);curve(54,201,65,202,74,181);line(87,192);
        curve(99,167,120,196,136,201);line(160,197);line(151,219);line(16,242);fill(distant);
        for(auto p:{Point{69,177},{76,157},{80,171},{85,163},{91,177},{95,175},
                    {120,188},{126,181},{133,195},{141,198},{149,192},{157,201}}){
            leaf({p.x+3,207},{-4,p.y-207},6.2,distant);
        }
        const auto bark=tone(0x382b5d,49);
        move(91,214);curve(94,193,100,198,104,188);curve(108,181,94,173,99,162);
        curve(103,154,109,161,114,158);curve(121,164,112,167,116,176);
        curve(126,187,110,196,114,215);fill(bark);
        // Each shoot has its own height. Several disappear behind the closer limb.
        arc({104,171},{89,168},{81,142},{75,130},1.35,bark);
        arc({102,166},{87,164},{80,133},{80,120},1.27,bark);
        arc({103,164},{92,152},{90,143},{90,114},1.67,bark);
        arc({104,164},{94,138},{98,120},{95,97},1.52,bark);
        arc({104,164},{103,129},{101,88},{103,60},1.25,bark);
        arc({107,161},{108,123},{105,94},{107,78},1.1,bark);
        arc({111,162},{110,135},{111,114},{112,92},1.45,bark);
        arc({111,165},{117,138},{115,130},{117,105},1.52,bark);
        arc({115,160},{124,153},{121,113},{125,104},1.45,bark);
        chain({{116,164},{124,151},{126,139},{128,116},{128,109}},1.55,bark);
        chain({{115,169},{123,161},{127,153},{129,128},{132,122},{133,110}},1.38,bark);
        arc({99,169},{91,169},{83,161},{78,152},1.45,bark);
        auto hill=tone(0x24204b,29);
        move(211,225);line(218,207);line(225,203);line(230,190);line(233,194);
        curve(243,167,254,189,267,181);line(287,184);line(299,234);close();fill(hill);
        chain({{255,186},{258,174},{255,163},{256,134},{254,119}},2,hill);
        chain({{255,169},{263,157},{266,138},{264,116},{265,91}},1.7,hill);
        chain({{265,146},{270,145},{274,138},{276,113},{277,103}},1.45,hill);
        chain({{276,118},{286,112},{289,104}},1.2,hill);
        // Small forks in the crown continue into their terminal leaves.
        chain({{255,126},{254.5,117},{255,113}},1.04,hill);
        chain({{254.7,119},{259,120},{262,123},{266,124}},.94,hill);
        chain({{253.7,126},{249,126},{245,131}},1.13,hill);
        chain({{265,92},{268,89},{271,89}},1.02,hill);
        chain({{236,89},{238,92},{241,97},{245,91},{247,97}},1.,hill);
        leaf({286,111},{4,-15},2.95,dark());
        chain({{247,191},{248,166},{243,161},{244,143},{240,140},{240,105},{237,76}},1.68,hill);
        chain({{247,180},{254,175},{254,153},{249,137},{248,130}},1.45,hill);
        chain({{247,165},{251,160},{245,143},{246,124}},1.36,hill);
        chain({{241,119},{245,112},{246,89}},1.2,hill);
        chain({{266,133},{270,118},{270,89}},1.36,hill);
        for(auto p:{Point{237,76},{235,88},{237,91},{241,97},{245,91},{247,97},
                    {244,105},{243,130},{248,127},{251,132},{255,113},{258,120},
                    {253,124},{261,122},{263,117},{265,100},{264,94},{268,90},
                    {271,89},{269,102},{267,109},{268,127}}){
            double dir=std::cos(p.x*1.8);
            oval(p.x,p.y,1.65,2.75,dir*47);fill(tone(0x16142e,22));
        }
    }
    void web(){
        // Eight unequal turns on a fan cropped at two edges.
        const Point hub{433,33};
        const Point ray[]={{345,-14},{384,-20},{421,-12},{457,-14},{499,-7},
            {502,38},{506,66},{479,88},{442,91},{396,43}};
        Color thread=tone(0x100d27,19);
        for(auto q:ray)lineTo(hub,q,1.08,thread,.93);
        constexpr double radii[][10]={
            {.075,.14,.18,.16,.13,.106,.12,.105,.15,.21},
            {.142,.215,.31,.28,.20,.169,.207,.21,.24,.37},
            {.205,.328,.445,.38,.283,.26,.29,.318,.365,.50},
            {.29,.457,.61,.535,.416,.39,.43,.454,.49,.68},
            {.40,.59,.776,.7,.53,.49,.54,.594,.60,.846},
            {.492,.701,.95,.85,.70,.594,.66,.72,.776,1.01},
            {.584,.87,1.12,.995,.817,.741,.78,.833,.854,1.2},
            {.69,1.,1.23,1.1,.95,.9,.95,1.04,1.,1.41}};
        for(auto& r:radii)for(int j=0;j<10;++j){
            auto a=mix(hub,ray[j],r[j]),z=mix(hub,ray[(j+1)%10],r[(j+1)%10]);
            Point mid=mix((a+z)*.5,hub,.055);
            arc(a,mid,mid,z,.81,thread,.85);
        }
        chain({{359,-3},{397,40},{441,91}},1.1,thread);
        move(492,64);curve(479,68,477,70,471,79);curve(459,70,438,79,441,89);
        curve(443,99,458,101,465,96);curve(474,94,481,98,495,88);fill(dark());
        move(454,89);curve(438,93,442,105,424,104);line(425,114);line(413,121);
        move(425,114);line(431,118);line(422,132);move(428,123);line(441,125);stroke(1.95,dark());
        move(464,-2);curve(471,11,483,9,488,23);line(495,-4);fill(dark());
    }
};
} // namespace midnight
