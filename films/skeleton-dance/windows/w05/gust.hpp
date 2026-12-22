#pragma once
#include "oak.hpp"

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

    // The short sprays can be seen only through openings in the foreground
    // wood. Both entrances into the fork are hidden, not pinned to the sky.
    void branches(){
        Layer keep(c);
        shift(0,-.75);
        cairo_rectangle(c,-10,-10,344,166);
        Oak(c,flat).outline();
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);clip();
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_WINDING);
        behindOak();
        shift(0,.75);
        smallFork();upper();middle();
    }
    void behindOak(){
        auto coal=tone(0x110e28,22);
        constexpr double cross[]={37.1,44.1,47.8,41.9,37.2,44,48.6,42,36.5,42.2,47.2,43,37,42.7,47.5,42.3};
        constexpr double slant[]={.6,.4,1.8,4.5,-.6,-1.9,-2.2,5.4,2.4,-1.6,1.2,5.5,.4,-2.3,.9,4.7};
        constexpr double breadth[]={.84,1.22,.87,.94,1.16,2.83,2.9,1.25,.75,1.68,2.55,1.02,.83,1.1,1.36,.91};
        double k=flex(slant),h=flex(cross),w=flex(breadth);
        band({55,h-1.4*k},{69,h-k*.3-1.1},{77,h+k*.6},{96,h+k*2.2},.81,.72,1.13,1.53);fill(coal);
        // A narrow leaf sometimes hides the line as the stem rolls over.
        Point tip{76-2.1*k,h+k*.47};
        band({88,h+k*1.6},{82,h+k*1.25-w*.47},tip-Point{1.3,.91},tip-Point{6,-.28},
             1,w*1.56,w*1.3,.04);fill(coal,.92);

        // Small piece of canopy and the short shoot at the extreme left.
        move(-5,-6);line(21,-6);curve(17,4,10.6,5.8,11,13.7);
        curve(11.2,17.4,7.4,16.6,6.4,20.4);curve(5.3,23,.4,20.6,-5,25);fill(coal);
        band({-3,33},{5,28},{8.8,32.2},{17.1,25.8},1.61,1.59,1.08,.46);fill(dark());
        move(9.8,29.8);curve(10.8,26,15.1,20.5,18.6,23.9);
        curve(23,28.7,14.8,31.7,9.8,29.8);fill(coal);
        constexpr double edge[]={36.2,34.4,30.2,27.3,28,24.8,18.6,26,28,22,21,27.3,28.4,26.8,31.2,34.8};
        double e=flex(edge);
        band({-4,e-1.45*k},{6,e-1.2},{14.4,e+.2},{32,e+k*1.7},1.3,1.1,.74,.89);fill(coal);

        // The tips over the fork and the moon enter from beyond the cut.
        // Only the last curve of each shape is visible. Neighbouring tips
        // lag as the thin branch changes direction below them.
        constexpr Point pendant[]={{135,25},{132,30},{127,29},{119,31},{112,26},{108,23},
            {99,20},{94,19},{93,14},{95,18},{101,23},{105,28},{111,29},{116,26},{121,25},{126,23}};
        static constexpr double offset[]={13,11,9,5,2,0,-3.8,-6.1,-9.3,-7,-4.1,-1.1,2.3,5.3,9,11.2};
        static constexpr double drop[]={1,3,4,3,2,1,0,-1.2,-2.4,-1.2,0,.7,1.8,2.3,3.5,2.1};
        double x=flex(offset),y=flex(drop);
        auto end=[&](Point z,double lean,double width,Color col){
            Point a{z.x-lean,-15};
            m({a.x-width*.77,a.y});
            b({a.x-width-1,-1},{z.x-width-.36,z.y-6.2},z);
            b({z.x+width*.77,z.y+.06},{a.x+width*.82,-6},{a.x+width,a.y});
            close();fill(col);
            if(!flat&&z.y>0){
                band({a.x+width*.21,-4},{z.x+.26*width,.48*z.y},{z.x+width*.39,z.y-1.23},
                     {z.x,z.y-.58},.13,.61,.41,0);
                fill(0x8f6076,.24);
            }
        };
        Point p=flex(pendant);
        end(p,(p.x-112)*.46,9.6,coal);
        end({p.x-(p.x>110?6.4:4.5),p.y*.48},(p.x-111)*.58,6.9,tone(0x1d1430,25));
        end({159+x,5.1+.72*y},x*.45,8.9,coal);
        end({184+x,4.4+y*.9},x*.6-3.4,10.8,tone(0x191229,22));
        end({236+x,16+y*.73},x*.44+3.7,11.5,coal);
        end({228+x,7.2+y*.63},x*.52-.2,7.1,dark());
        end({278+x,21.1+y},x*.68+1.9,13.2,coal);
        end({297+x,17.4+y*1.08},x*.79+1.2,10.7,dark());
    }

    void tipLeaf(Point tip,double w,double h,double tilt){
        Layer local(c);shift(tip.x,tip.y);rotate(tilt);
        move(-w,.04);curve(-w*.47,-h*1.14,w*.6,-h*1.38,w,0);
        curve(w*.34,h*1.24,-w*.65,h*1.33,-w,.04);
        fill(dark());
        if(!flat){
            band({-w*.64,.14},{-w*.25,-h*.41},{w*.53,-h*.67},{w*.9,0},0,.45,.31,0);
            fill(0x93647a,.35);
        }
    }

    void smallFork(){
        // As the spray swings towards us it foreshortens into the crook
        // for three drawings, then both points sweep back into view.
        constexpr Point reach[]={{182,55.5},{174,51.7},{165.6,58.1},{156,53.5},{158,48.2},
            {152,45.7},{143,46.6},{137,43.1},{138,42.8},{139.5,50.7},{157,55.1},{151,52.9},
            {152,48.6},{159.4,50.1},{166.4,56.4},{166.8,55.7}};
        constexpr double bow[]={-5,4,4,.1,-3.2,-1,2.1,3,4.4,6.4,4.3,1.5,-.2,4.9,4.6,4};
        auto tip=flex(reach);double d=flex(bow),visible=range(tip.x,140,157);
        Point joint{tip.x-(3.6+visible*4),tip.y+.12*d};
        band({108.8,53.7},{118.3,56.9},{124.1,53.6},{128.5,52.7},.58,.7,.9,1.3);fill(dark());
        band({132,49},{138,50.+d},{joint.x-6.4,joint.y+d*.47},joint,1.41,.92,.71,.66);fill(dark());
        round(joint,.75,dark());
        Point spread{.5,1.62*visible+.44};
        for(double s:{-1.,1.}){
            Point z=tip+spread*s;
            band(joint-Point{1.8,.12*d},joint+Point{2,.2*d},z-Point{2.3,.5*d},z,
                 .89,.84,.61,.18);fill(dark());
        }
    }

    // Shape each wave between its measured bends. A bend is free to
    // move along the limb as well as up or down. Limit the slope on both
    // sides of a crest to keep the open channel between the two shoots.
    template<std::size_t N>
    void wave(const std::array<Point,N>& points,double width,double endSlope=0){
        auto slope=[&](int i){
            if(i==0)return 0.;
            if(i==int(N)-1)return endSlope;
            auto a=points[i-1],d=points[i],e=points[i+1];
            return tangent({a.x,a.y},{d.x,d.y},{e.x,e.y});
        };
        m(points[0]);
        for(int j=1;j<int(N);++j){
            Point a=points[j-1],z=points[j];double h=(z.x-a.x)/3.;
            b({a.x+h,a.y+h*slope(j-1)},{z.x-h,z.y-h*slope(j)},z);
        }
        stroke(width,dark());
    }
    void middle(){
        // The short return curls over the long fork. The small terminal
        // split closes nearly edge-on as the turn passes the far tree.
        constexpr Point curl[]={{153,93},{150,87},{149,86},{146,85},{142,83},
            {142,86},{134,85},{127,80},{129,85},{134,87},{137,87},{141,83},
            {145,82},{149,84},{150,87},{155,87}};
        constexpr Point bow[]={{134,85},{113,85},{118,82},{117,85},{106,84},{108,79},
            {107,80},{96,81},{95,79},{100,77},{104,77},{104,79},{105,81},
            {110,81},{115,82},{120,82}};
        constexpr double turn[]={24,18,12,1,-3,-6,-9,-12,-16,-15,-13,-7,-5,1,14,17};
        constexpr double flick[]={-5,-3,2,1,3,-.5,1,-3.7,-3.3,-2,-2.8,-2,1.2,1.6,-1.8,-1.9};
        auto z=flex(curl),tip=flex(bow);
        Point joint{z.x-10,z.y+.36*flex(flick)};
        band({99,103},{95+flex(turn),91},{tip.x-12,tip.y-1.1},tip,
             1.4,1.17,.93,.85);fill(dark());
        round(tip,.89,dark());
        band(tip,tip+Point{9,1},joint-Point{7,-3.4},joint,.87,.89,1.05,1);fill(dark());
        round(joint,1.06,dark());
        Point t2=z+Point{-1.1,flex(flick)};
        band(joint,joint+Point{4.8,.4},z-Point{3.2,-1.4},z,1.14,1.02,.63,.11);fill(dark());
        band(joint,joint+Point{4.2,-1.3},t2-Point{2.4,1.1},t2,.96,.84,.8,.12);fill(dark());

        constexpr Point high[]={{243,97},{241,98},{240,98},{232,97},{226,95},{221,96},
            {214,97},{210,96},{204,97},{211,98},{218,98},{224,95},{225,94},{230,95},{236,96},{238,96}};
        constexpr Point low[]={{248,104},{249,105},{245,105},{237,104},{232,103},
            {227,103},{221,106},{215,104},{207,105},{215,107},{222,109},{227,105},{228,102},
            {234,104},{240,104},{247,105}};
        constexpr Point first[]={{122,110},{128,107},{127,104},{123,105},{125,102},
            {128,97.5},{128,93.7},{116,95},{116,92},{123,92},{120,96},{124,96},
            {126,98},{135,98},{127,105},{120,108}};
        constexpr Point second[]={{144,105},{151,105},{144,99},{134,105},{145,104},
            {144,102.2},{138,93},{131,99.5},{124,93.8},{143,101.4},{139,93},{139,98},
            {145,104},{147,102},{144,98},{141,101}};
        constexpr Point hollow[]={{168,98},{178,99.6},{176,104.4},{163,98},{170,98},
            {156,105.5},{168,107},{156,95},{145,105},{160,107.7},{171,106.2},{155,95.6},
            {170,98},{163,104.2},{175,106},{152,96.5}};
        constexpr Point last[]={{200,107},{200,103.6},{204,100.2},{193,106.2},{201,106.1},
            {187,98},{183,103.3},{186,107.1},{175,98},{186,98.2},{197,98.2},{184,106},
            {197,106.1},{186,97.5},{201,100},{187,107.9}};
        constexpr Point division[]={{214,104.2},{216,107.6},{216,101.4},{216,100},
            {206,105.7},{202,102.5},{193,98},{196,102.1},{187,100.6},{198,101.8},
            {206,99.8},{207,98.1},{202,106},{200,101.8},{215,102.4},{218,98.1}};
        constexpr double tilt[]={-9,-17,-12,-10,-19,-17,-13,-13,-9,-12,-14,-9,-12,-15,-13,-8};
        auto a=flex(first),d=flex(second),e=flex(hollow),f=flex(last),g=flex(division);
        auto t=flex(high),s=flex(low);
        double raised=range(a.y,107,94);
        band({108,110},{111-raised*5,110-raised*11},{a.x-7.6,a.y+.6},a,
             1.61,1.49,1.08,.94);fill(dark());
        wave<5>({a,d,e,f,g},1.87);
        arc(g,g+Point{8,-1.1},t-Point{9,1.2},t,1.55,dark());
        arc(g,g+Point{9,2.1},s-Point{8,-1.1},s,1.41,dark());
        tipLeaf(t,6.8,3.21,flex(tilt));
        tipLeaf(s,6.6,3.03,-.72*flex(tilt));
    }
    void upper(){
        // The bend propagates towards the tower. At full reach both tips
        // cross the slate and the smaller inner leaf shows on the moon.
        constexpr Point crest[]={{177,25},{179,18},{189,13},{166,16},{163,15},{169,9},
            {176,5},{158,8},{152,7},{158,7},{156,10},{158,14},{160,15},{172,15},{182,13},{180,22}};
        constexpr Point shoulder[]={{206,29},{201,22},{201,15},{192,20},{181,20},{192,16},
            {193,7},{174,10},{165,8},{182,12},{180,13},{190,20},{183,23},{197,24},{204,19},{202,18}};
        constexpr Point fork[]={{246,20},{226,29.5},{221,22},{223,16.8},{202,27.8},
            {211,24.5},{205,12},{191,16.2},{177,13},{204,23.5},{207,14.4},
            {220,18},{203,28.3},{223,29.3},{232,26.5},{230,15}};
        constexpr Point ridge[]={{259,18},{267,16},{242,25},{257,23},{244,15},
            {226,24.8},{245,23},{214,14},{206,22},{221,26},{243,24},{254,24},
            {245,15.8},{258,15.2},{243,26.9},{253,21}};
        constexpr Point arch[]={{281,22.6},{299,18.5},{284,14.8},{278,16},
            {282,23.5},{258,16},{270,17.5},{254,23.4},{246,14.8},{249,16},
            {270,14},{270,19},{285,22.8},{287,18.5},{288,16.2},{288,13.6}};
        constexpr Point high[]={{325,16},{320,15.6},{315,20},{302,17},{299,18},
            {289,17},{281,16},{272,19},{270,19},{273,18.1},{279,15},{287,16},
            {298,19},{302,17},{310,19.4},{309,16}};
        constexpr Point dip[]={{264,27.3},{240,29.1},{247,31.8},{244,26.5},{234,22.8},
            {226,30},{224,24.5},{216,16},{204,28.2},{220,30.8},{230,27.5},{234,25.9},
            {242,21.8},{236,27.2},{240,29.2},{251,25.5}};
        constexpr Point inner[]={{286,31},{280,24.8},{270.5,27.5},{257,31.7},{258.5,26.1},
            {247,25.5},{245.5,31.6},{240,24.4},{241,21.1},{245,25.4},{245,30.1},{255,31.5},
            {262,26.3},{248,24.6},{248,29.5},{269,30.7}};
        constexpr Point last[]={{309,26.8},{298,30.4},{288,25.6},{272,30.7},{284,31.8},
            {262,23.9},{272,25.3},{260,30.1},{256,22.7},{257,24.5},{269,25.3},{265,31.4},
            {285,31.7},{279,30.8},{281,22.9},{290,23}};
        constexpr Point low[]={{325,27},{318,26.7},{315,30.8},{308,28},{301,27.2},{295,27.5},
            {291.5,28.1},{283,26},{278,32},{279,27.5},{283,21.5},{295,23.2},
            {304,27.6},{309,25},{315,27},{317,26.3}};
        constexpr double roll[]={-16,17,-15,14,17,-14,5,22,-15,4,-5,13,19,-18,3,12};
        constexpr double size[]={1,.95,.91,.93,1,.9,.96,.86,.78,.19,.16,.22,.97,.72,.54,.99};
        auto p=flex(crest),q=flex(fork),u=flex(high),v=flex(low),e=flex(inner);
        band({146,37.6},{143+(p.x-171)*.5,23},p-Point{14,1.5},p,1.89,1.51,.87,1.02);
        fill(dark());
        wave<6>({p,flex(shoulder),q,flex(ridge),flex(arch),u},1.85);
        // Before turning up at the leaf the lower twig dips across the
        // pale moon. This bend also passes above the rising coil of silk.
        double turn=track(age,{{0,0},{3,0},{4,-.22},{5,-.7},{6,0},{16,0}});
        wave<5>({q,flex(dip),e,flex(last),v},1.48,turn);
        double k=flex(size);
        tipLeaf(e,6.63*k,2.91*k,flex(roll));
        tipLeaf(v,6.72,3.04,-18);
        tipLeaf(u,6.03,2.66,5);
    }
};
} // namespace midnight
