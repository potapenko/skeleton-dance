#pragma once
#include "gesture.hpp"

namespace playphraseme::w28 {

// Evaluate the dawn wash before quantisation. Noise is deterministic in
// space and applied to the sky alone, before any leaves, ink or feet.
struct Horizon {
    static double grit(uint32_t x,uint32_t y){
        uint32_t v=x*0x74125181u+y*0xcb1ab31fu;
        v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;v^=v>>16;
        return v/4294967296.-.5;
    }
    static void sky(Sheet& target){
        const double step=360./target.height;
        auto ptr=target.data();
        int stride=cairo_image_surface_get_stride(target.surface);
        for(int j=0;j<target.height;++j){
            auto line=reinterpret_cast<uint32_t*>(ptr+j*stride);
            double y=(j+.5)*step;
            for(int i=0;i<target.width;++i){
                double x=(i+.5)*step;
                double v=(y+6*std::sin(x*.009)+2*std::sin(x*.027+y*.021))/286.;
                double upper=range(v,-.11,.51);
                double lower=range(v,.15,.88);
                double cool=range(x,270.,543.)*range(v,.21,.98);
                double glow=std::exp(-std::pow((x-183.)/165.,2)-std::pow((y-210.)/128.,2));
                double error=2.21*grit(i,j)+1.32*grit(i/2+257,j/2)+.84*grit(i/4,j/4+67);
                auto value=[=](double a,double b,double d,double e,double light){
                    double k=lerp(lerp(a,b,upper),d,lower);
                    return uint32_t(std::clamp(int(std::lround(lerp(k,e,cool)+glow*light+error)),0,255));
                };
                line[i]=0xff000000u | (value(40,213,242,108,21)<<16)
                        |(value(24,87,173,103,31)<<8)|value(65,95,117,144,12);
            }
        }
        cairo_surface_mark_dirty(target.surface);
    }
};

// Section 27 is locked off. The split end of the lower rail and the
// scratches on the two standing posts stay in the same light as it rises.
struct Fence : Brush {
    using Brush::Brush;
    void rails(){
        const Color timber=0x151229, edge=0x0b0a20;
        // Rear rail runs up to the right. Both feet curl over this line.
        move(201,362);line(455,277);curve(466,275,470,280,465,294);
        line(263,363);close();
        Gradient g(300,329,306,346);
        g.at(0,0x8e5980);g.at(.22,0x3e2845);g.at(.48,timber);g.at(1,edge);
        fillEdge(g,1.2,edge);
        band({205,361},{304,327},{386,300},{457,278},.4,1.5,1.2,.28);
        fill(0xf5b677);
        // A chipped flat end shows at the lower edge of the camera.
        poly({{382,351},{400,343},{421,349},{425,365},{386,365}});
        fillEdge(timber,1.3,edge);
        poly({{383,351},{400,343},{418,348},{400,356},{391,357}});
        fill(0xbe8a70);

        move(332,269);line(340,253);curve(343,247,353,248,358,251);
        curve(363,267,367,302,392,363);line(355,363);close();
        fillEdge(timber,1.45,edge);
        move(332,269);line(340,253);line(349,290);line(338,288);close();
        fill(0xf7b775);
        lineTo({339,278},{337,267},.97,0x713a51);
        lineTo({345,284},{341,262},1.25,0x703d53);

        // The short cut face is visible to the left of the intersection.
        move(325,307);curve(317,304,317,292,328,285);line(337,284);
        line(492,326);line(492,352);close();
        Gradient cross(436,311,431,335);
        cross.at(0,0x865167);cross.at(.18,0x30213e);cross.at(1,edge);
        fillEdge(cross,1.55,edge);
        move(321,301);curve(318,293,324,285,333,284);
        curve(336,287,337,295,335,300);line(324,306);close();
        fill(0xe49d75);
        band({401,304},{425,309},{452,316},{489,326},.25,.88,.9,.31);
        fill(0x865167);

        // Foreground diagonal post. Keep the two nicks in the light plane.
        move(327,366);curve(353,326,380,290,398,254);
        curve(400,245,414,242,421,248);curve(425,251,428,265,426,274);
        line(370,365);close();
        Gradient front(389,275,417,294);
        front.at(0,0x5b3959);front.at(.32,0x2b2245);front.at(.61,0x17132c);front.at(1,edge);
        fillEdge(front,1.75,edge);
        move(399,254);line(400,267);line(397,274);line(401,270);
        curve(389,290,381,301,367,310);close();
        fill(0xffc682);
        lineTo({388,283},{396,268},.86,0x753f50);
        poly({{337,360},{349,341},{343,359}});fill(0xb7796a);
    }
    void landscape(const Pose& still){
        Gesture unchanged(still,still,0.);
        drawPaths(c,unchanged,hedge);
        fill(0x3a2c4e);
        move(-1,256);
        curve(46,259,101,269,164,274);
        curve(206,282,226,282,273,285);
        curve(342,286,396,266,489,262);
        line(489,361);line(-1,361);close();
        Gradient field(190,271,212,365);
        field.at(0,0x302a4b);field.at(.44,0x413557);field.at(1,0x302a4b);
        fill(field);
        // Follow the thin stems through the hedge and out to the cut
        // edge. The upper leaf bends left from a fork in the tall shoot.
        const Color stalk=0x332642;
        band({468,322},{470,300},{470,277},{481,253},1.02,1.66,1.41,1.24);
        fill(stalk);
        move(480.9,253);curve(484,244,478.7,239,483.5,227.5);
        curve(481.5,224,482,221,480.5,217);
        curve(476,216,473.5,215,471.5,212.5);
        stroke(1.91,stalk);
        move(480.5,217);curve(484.5,215,485,209,489,205);stroke(1.68,stalk);
        move(484,213.5);curve(482,210,481,208,483.5,198.5);stroke(1.11,stalk);
        band({481,245},{483.5,240},{488,241},{489,230},1.21,.92,.74,.85);
        fill(stalk);
        move(463.5,295);curve(464,278,471,266,474.5,249);
        curve(471,244,474,238,471.2,232);stroke(1.83,stalk);
        move(470,292);curve(474,279,484,264,489,257);stroke(2.03,stalk);
        move(459,315);curve(458,294,467,274,461,261);
        curve(464,253,458,256,451.5,253);stroke(1.67,stalk);
        move(461,256);curve(458,252,456,245,460,239);stroke(1.21,stalk);
        band({432,311},{434,290},{434,266},{441,249},1.0,1.35,1.06,.84);
        fill(stalk);
        move(434,277);curve(438,269,442,265,445,261);stroke(1.74,stalk);
        move(436,280);curve(443,264,449,268,453,264);stroke(1.43,stalk);
        move(430,286);curve(432,276,431,270,432,265);stroke(1.85,stalk);
        rails();
    }
};
} // namespace playphraseme::w28
