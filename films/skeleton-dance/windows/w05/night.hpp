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
    void pollard(){
        // The old cut stands behind both flexing forks. Eleven stems can
        // be separated across the fan at y143. The lowest left return is
        // shorter, and a little spur forks from the kink at far right.
        auto bark=tone(0x39294f,47);
        auto willow=[&](Point a,Point p,Point q,Point z,double foot,double middle,double tip){
            // The distant wood has a cooler soft edge, especially where
            // the stems crowd together. Keep the inked core independent.
            if(!flat){
                band(a,p,q,z,foot*1.38,middle*1.75,middle*1.39,tip*1.25,32);
                fill(0x382c58,.23);
            }
            band(a,p,q,z,foot,middle,middle*.82,tip,32);
            fill(bark);
            if(!flat){
                auto d=normal(z-a);
                band(a+d*(foot*.49),p+d*(middle*.65),q+d*(middle*.56),z,
                     0,middle*.34,middle*.11,0,32);
                fill(0x916c91,.36);
            }
        };
        willow({100,170},{89.6,168.5},{81.9,159.9},{78.6,151.4},1.56,1.04,.49);
        willow({101,168.8},{87,164.5},{82.2,147},{77.5,133.5},1.34,1.04,.27);
        willow({101,166.3},{90.8,158.4},{78.8,132.5},{80,121.2},1.83,1.14,.32);
        willow({102,164},{92.7,158.3},{89.2,143.1},{88.5,135.9},1.38,.79,.19);
        willow({102,163.5},{93.7,153},{91.6,137.4},{90.7,117.3},1.32,.96,.48);
        willow({103,162.1},{95.6,152.1},{96.7,134.8},{97.3,112.4},1.74,1.39,.67);
        willow({105.1,163.8},{101.3,154.1},{101.1,141.9},{101.1,132.7},1.65,1.21,.16);
        willow({106.1,163.4},{105.1,143.7},{106.2,124.3},{104.9,97.2},1.5,1.15,1.07);
        willow({104.9,97.7},{103.6,84.5},{102,78.6},{102.6,60.5},1.25,1.21,.29);
        willow({104.1,93.7},{104.6,86.3},{106.1,80.3},{106,76.1},.95,.71,.28);
        willow({108.4,165.7},{111.1,147.9},{110.9,92.4},{112.9,88.1},1.59,1.27,.27);
        willow({110.9,162.4},{116.5,151.7},{118.4,138.2},{116.1,122.9},1.55,1.03,.23);
        willow({113.1,164.8},{116.2,153.9},{123.3,149.6},{123.7,135},1.44,1.29,.9);
        willow({123.7,135.5},{123.8,127.6},{125.5,115.2},{124.2,105},.92,1,.32);
        willow({115.1,168.5},{122.9,164.4},{121.4,159.5},{124.3,155.9},1.77,1.31,1.07);
        willow({124,156.4},{130.8,149.3},{125.6,143.1},{128.2,124.6},1.18,1.52,1.19);
        willow({128.1,125.1},{128.6,118.5},{127.1,116.4},{128.2,110.5},1.14,.95,.28);
        willow({127.7,129.1},{130.8,121.9},{132.3,126},{132,107.4},1.15,.91,.29);

        // Uneven knuckles at the cut. Retain the S bend and let the fence
        // cover the divided foot before the mist reaches the foreground.
        move(94.4,218.1);curve(96.5,206.7,93.6,198.9,101.1,193.4);
        curve(108.2,188.8,104.6,182.8,101.7,177.8);
        curve(99.9,174.8,98.9,171.8,96.9,170.7);
        curve(94.9,168.5,98.1,167.4,97.7,165.6);
        curve(96.9,163.5,96.8,161.9,99.6,161.1);
        curve(100.1,157,102.2,161.6,104.1,158.9);
        curve(107.3,156.1,107.4,160.8,111.1,158.9);
        curve(115.4,157.8,115.2,161.1,116.7,162.1);
        curve(120.7,164.5,116.8,167.4,115.1,170.7);
        curve(111.7,177.5,120.9,181.7,119.6,190.4);
        curve(119,198.6,116.8,205.1,119.6,214.4);
        line(111.6,218.7);line(108.1,207.2);line(105.2,220.1);close();
        Gradient trunk(95.5,195,119,188);
        trunk.at(0,0x413256);trunk.at(.51,0x302447);trunk.at(.84,0x3d2d52);trunk.at(1,0x594065);
        wash(trunk,44);
        if(!flat){
            band({99,162},{96.5,170.4},{114.2,183.9},{106,191.3},0,1.2,1.6,0);fill(0x211a3d,.54);
            band({114,163},{105,172},{117,179},{117.5,190},0,1.42,2.1,0);fill(0x9b7190,.34);
            band({99.3,199.3},{110.1,191.8},{117.9,188},{114.7,177},0,1.8,.78,0);fill(0x695178,.36);
            band({103.7,166},{109.3,174.9},{106.8,165.1},{115.4,164},0,1.38,.94,0);fill(0x865e78,.18);
        }
    }
    void copse(){
        auto distant=tone(0x5a477a,77);
        move(23,216);curve(36,207,57,212,67,196);
        curve(62.4,185,71,195,69,190);curve(66,185.8,61.4,180.7,66,178.5);
        curve(69.1,176.6,72.6,185.9,74,183.8);
        curve(71.6,175.5,74.6,176.5,74.2,169);
        curve(74,164,75.2,162,76.9,157.7);
        curve(82.7,162.7,78.9,168.1,83.4,171.1);
        curve(83.6,174.7,89,175.6,84.5,181.5);
        curve(89.1,184.4,85.2,190.4,90.7,191.8);
        curve(91,188.1,85,180.6,89.7,179.8);
        curve(93.8,179.1,94.8,188.1,97.3,187);
        curve(98.6,185.8,98.1,181.6,102.5,183.9);
        curve(106,190,110.4,199.9,117.7,191);
        curve(121.6,187.8,120.7,178.7,124.1,181.2);
        curve(130.7,185.6,133.3,191.8,129.2,198);
        curve(133.4,200.7,132,194.3,135.4,195.2);
        curve(140.3,197.6,138.8,191.6,141.8,193.7);
        curve(150,199.2,146.8,190.6,150.4,190);
        curve(154.3,188.4,154.9,197.9,157.9,196.4);
        curve(162.5,191.6,166.3,198.7,173.3,198.2);
        line(199,215);line(16,242);close();
        Gradient bank(95,167,94,215);
        bank.at(0,0x685384);bank.at(.46,0x584571);bank.at(1,0x4e3968);
        if(flat)fill(distant);else fill(bank);
    }
    void bareTree(){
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
