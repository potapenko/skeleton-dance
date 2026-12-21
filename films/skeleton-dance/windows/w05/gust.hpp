#pragma once
#include "night.hpp"

namespace midnight {
struct Gust : Inks {
    double age;
    Gust(cairo_t* context,bool unlit,double t):Inks(context,unlit),age(std::fmod(t,16.)){}
    template<class T> T flex(const T (&keys)[16])const{
        const int i=int(age);double u=age-i;
        const auto& a=keys[i];
        const auto& b=keys[(i+1)%16];
        const auto& p=keys[(i+15)%16];
        const auto& q=keys[(i+2)%16];
        return a+(b-a)*ease(u)+((b-p)*(1-u)-(q-a)*u)*(.5*u*(1-u));
    }
    void reeds(){
        // Two pairs, opening and crossing over a single carved stone.
        // Root angle, bend and seed heading have separate delays.
        static constexpr Point tall[]={{168,196},{175,197},{180,197},{187,199},
            {192,199},{179,198},{165,194},{147,191},{132,191},{126,190},{121,190},
            {117,191},{116,194},{119,194},{134,195},{151,195}};
        static constexpr Point far[]={{162,211},{166,212},{171,211},{174,211},
            {173,211},{155,211},{140,207},{122,205},{110,199},{104,201},{104,204},
            {104,211},{106,214},{112,212},{128,209},{144,210}};
        static constexpr Point shortHead[]={{181,238},{177,242},{175,246},{174,249},
            {169,249},{160,245},{147,241},{135,234},{122,227},{117,226},{116,225},
            {122,230},{130,231},{142,232},{154,235},{166,236}};
        static constexpr Point lowest[]={{172,277},{168,277},{165,279},{162,280},
            {156,283},{147,279},{137,277},{126,272},{114,265},{114,263},{116,264},
            {125,268},{138,269},{146,272},{154,275},{164,275}};
        static constexpr double bend[]={13,14,13,10,5,-7,-17,-25,-27,-25,-18,-8,2,8,12,13};
        static constexpr double angle[]={6,16,20,31,34,47,49,48,41,34,26,12,-16,-16,-11,-2};
        auto stem=[&](Point root,Point tip,double f,double tilt,double rx,double ry){
            double a=(flex(angle)+tilt)*rad;
            Point tangent{std::sin(a),-std::cos(a)};
            auto v=tip-root;
            Point p=root+v*.38+Point{flex(bend)*f,0};
            Point q=tip-tangent*(std::abs(v.y)*.32)+Point{flex(bend)*f*.73,0};
            band(root,p,q,tip,1.68,1.38,1.21,.8);fill(dark());
            oval(tip.x,tip.y,rx,ry,a/rad);
            fill(tone(0x100e25,17));
            if(!flat)arc(tip+tangent*(ry*.66),tip+tangent*ry,tip+normal(tangent)*(rx*.96),
                         tip+normal(tangent)*(rx*.81),.57,0xa56985,.48);
        };
        stem({97,366},flex(far),.49,-3,4.4,8.6);
        stem({108,369},flex(tall),.61,-.3,5.63,10.03);
        stem({105,370},flex(shortHead),.47,5.4,4.21,9.61);
        stem({103,370},flex(lowest),.24,15,4.02,8.83);
    }

    void middle(){
        // The small return curls over the long fork, never joining its tips.
        static constexpr Point curl[]={{153,93},{150,87},{149,86},{146,85},{142,83},
            {142,82},{134,85},{127,80},{129,85},{134,87},{137,87},{141,83},
            {145,82},{149,84},{150,87},{155,87}};
        static constexpr double turn[]={26,20,10,5,-1,-4,-6,-11,-14,-15,-12,-7,-3,5,19,25};
        auto z=flex(curl);
        double u=flex(turn);
        m({99,107});b({88+u,78},{105+u*.94,77},{z.x-19,z.y-1.2});
        b({z.x-7,z.y+4},{z.x-6,z.y-.8},z);
        stroke(1.61,dark());
        arc(z-Point{7,0},z-Point{4,1},z-Point{1,0},z+Point{1.6,1.9},1.07,dark());
        static constexpr Point high[]={{243,97},{241,98},{240,98},{232,97},{226,95},{221,96},
            {214,97},{210,96},{204,97},{211,98},{218,98},{224,95},{225,94},{230,95},{236,96},{238,96}};
        static constexpr Point low[]={{248,104},{249,105},{245,105},{237,104},{232,103},
            {227,103},{221,106},{215,104},{207,105},{215,107},{222,109},{227,105},{228,102},
            {234,104},{240,104},{247,105}};
        static constexpr double fold[]={15,11,7,2,-3,-6,-13,-16,-15,-12,-8,-3,0,6,9,13};
        static constexpr double sway[]={7,5,5,2,-4,-5,-8,-7,-9,-11,-8,-5,-4,-2,2,6};
        Point t=flex(high),s=flex(low);
        double k=flex(fold),h=flex(sway);
        Point a{134+k,102+h},d{161+k,103-h*.54},e{179+k,100+h*.37},f{t.x-22,102-h*.32};
        m({108,111});
        b({112+k*.41,104},{119+k,99+h},a);
        b({a.x+10,a.y+1},{d.x-11,d.y+2},d);
        b({d.x+7,d.y-1},{e.x-8,e.y-1},e);
        b({e.x+7,e.y+1},{f.x-9,f.y+2},f);stroke(1.74,dark());
        arc(f,f+Point{8,-.5},t-Point{9,1},t,1.39,dark());
        arc(f,f+Point{9,.5},s-Point{8,-1.3},s,1.43,dark());
        oval(t.x,t.y,6.8,3.21,-14+h);fill(dark());
        oval(s.x,s.y,6.6,3.03,13-h);fill(dark());
    }
    void upper(){
        static constexpr Point a[]={{177,25},{179,18},{191,13},{166,16},{163,15},{169,9},
            {178,5},{158,8},{151,8},{158,7},{156,10},{159,14},{160,15},{172,15},{182,13},{182,22}};
        static constexpr Point knee[]={{210,29},{225,29},{238,25},{199,20},{202,27},{217,25},
            {244,21},{204,14},{208,22},{222,28},{203,12},{212,18},{202,28},{223,30},{241,27},{226,15}};
        static constexpr Point top[]={{309,18},{307,16},{303,20},{302,17},{300,20},{286,18},
            {280,18},{268,19},{260,21},{268,18},{277,14},{287,16},{299,18},{303,16},{313,17},{308,19}};
        static constexpr Point lower[]={{286,31},{318,27},{312,31},{309,28},{300,27},{295,27},
            {292,28},{284,26},{277,31},{279,27},{288,20},{294,23},{304,27},{309,25},{318,27},{316,26}};
        auto p=flex(a),q=flex(knee),u=flex(top),v=flex(lower);
        m({142,43});b({142+(p.x-171)*.5,23},p-Point{14,1.5},p);
        b(p+Point{17,.2},q-Point{18,1.6},q);
        b(q+Point{24,1.3},u-Point{39,7},u);
        stroke(1.87,dark());
        Point d{q.x+std::max(24.,(v.x-q.x)*.5),q.y-4};
        m(q);b(q+Point{18,10},d-Point{12,.7},d);
        b(d+Point{13,.2},v-Point{14,-5.5},v);stroke(1.51,dark());
        oval(v.x,v.y,6.72,3.04,-18);fill(dark());
        oval(u.x,u.y,6.03,2.66,5);fill(dark());
        auto x=track(age,{{0,182},{3,158},{5,145},{8,138},{10,146},{14,159},{16,182}});
        arc({125,44},{135,59},{x-11,46},{x,54},1.28,dark());
        lineTo({x-6,51.2},{x+.7,50.6},1,dark());
    }
};
} // namespace midnight
