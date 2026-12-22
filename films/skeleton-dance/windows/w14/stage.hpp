#pragma once
#include "curves.hpp"

namespace assignment {
struct Stage:Painter {
    using Painter::Painter;
    static unsigned hash(unsigned v){
        v^=v>>16;v*=0x7feb352dU;v^=v>>15;v*=0x846ca68bU;
        return v^(v>>16);
    }
    // Quantize each continuous field only once. A small, position-locked
    // rounding offset breaks up rings. The ink and marks are applied later.
    void field(Sheet& page,bool night){
        auto data=page.data();
        double step=360./page.height;
        int stride=cairo_image_surface_get_stride(page.surface);
        for(int j=0;j<page.height;++j){
            auto row=reinterpret_cast<uint32_t*>(data+j*stride);
            double y=(j+.5)*step;
            for(int i=0;i<page.width;++i){
                double x=(i+.5)*step;
                double r,g,b;
                if(night){
                    double a=(x-245)/123.,v=(y-205.5)/125.3;
                    double d=a*a+v*v;
                    // Same moon as the preceding call. Use this camera's
                    // measured ellipse and the established warm falloff.
                    double radius=std::sqrt(d);
                    double rise=range(y,-24,187), fall=range(y,190,380);
                    double rose=.51*range(radius,1.96,.98);
                    double amber=.48*range(radius,1.33,.98);
                    double centre=range(radius,0,.85);
                    double rim=.86*range(radius,.74,1.02);
                    double boundary=range(radius,1.001,.999);
                    auto channel=[&](int top,int middle,int low,int blush,
                                     int glow,int core,int disc,int edge){
                        double sky=lerp(lerp(top,middle,rise),low,fall);
                        double halo=lerp(lerp(sky,blush,rose),glow,amber);
                        double lit=lerp(lerp(core,disc,centre),edge,rim);
                        return lerp(halo,lit,boundary);
                    };
                    r=channel(57,128,35,226,255,255,255,255);
                    g=channel(40,91,36,139,196,254,235,200);
                    b=channel(80,139,72,153,131,230,179,127);
                    if(flat)r=g=b=lerp(81+19*rise,214,boundary);
                }else{
                    double slope=range(y,-67,227);
                    double glow=bell(x,127,183)*bell(y,152,192);
                    r=37+48*slope+45*glow;
                    g=34+35*slope+30*glow;
                    b=78+36*slope+35*glow;
                    if(flat)r=g=b=62+31*slope+25*glow;
                    double edge=range(x,90,345);
                    double lawn=range(y,187+21*edge,241+20*edge);
                    double light=(.94*bell(x,131,102)+.81*bell(x,359,75))*
                                 (.30+.70*bell(y,256,80));
                    r=lerp(r,flat?70+115*light:24+94*light,lawn);
                    g=lerp(g,flat?70+115*light:31+131*light,lawn);
                    b=lerp(b,flat?70+115*light:64+116*light,lawn);
                }
                double bias=flat?.5:((hash(j*73159u+i)&65535)/65536.
                         +.56*((hash((j/3)*83437u+i/3)&65535)/65536.-.5));
                auto q=[&](double value){return uint32_t(std::clamp(value+bias,0.,255.));};
                row[i]=0xff000000u|(q(r)<<16)|(q(g)<<8)|q(b);
            }
        }
        cairo_surface_mark_dirty(page.surface);
    }
    void stone(std::initializer_list<Point> points,Color top,Color base,
               int grey,double y,double length){
        poly(points);
        Gradient material(0,y,15,y+length);
        material.at(0,top);material.at(1,base);
        if(flat)fillEdge(Color(grey)*0x010101,.85,0x202020);
        else fillEdge(material,.84,0x15132a);
    }
    void cemetery(){
        // The left trunk continues behind the sloping rail. The fine
        // shoots above it line up with the thicker marks in the bark.
        Gradient trunk(0,0,27,0);
        trunk.at(0,0x171327,.95);trunk.at(.56,0x29223d,.82);
        trunk.at(1,0x3e3655,.35);
        move(-1,51);curve(7,69,2,118,12,119);line(17,64);line(22,136);
        line(25,180);line(-1,188);close();
        if(flat)fill(0x282828,.69);else fill(trunk);
        move(20,156);curve(16,115,21,97,16,61);
        move(20,137);curve(51,118,29,63,41,11);
        move(34,101);curve(64,96,54,48,61,4);
        stroke(.73,tone(0x241a39,0x282828),.81);
        trace(1,2);fill(tone(0x29223d,0x292929),.8);
        // Behind the rear stones the fence is continuous through the
        // lower-contrast stretch of grass below the folded arm.
        move(0,174);curve(41,166,102,201,154,210);
        stroke(4.1,tone(0x352c4d,0x303030),.8);
        poly({{61,223},{70,186},{102,182},{89,225}});
        fill(tone(0x1c1935,0x202020));
        poly({{82,226},{96,187},{104,184},{92,226}});
        fill(tone(0x868496,0x727272));
        trace(1,0);fill(tone(0x322c52,0x333333));
        trace(1,1);fill(tone(0x17142c,0x1c1c1c));
        // Bright edge of the back stone returns through the gap
        // beneath the jaw as the figure reaches up.
        poly({{81.7,225},{95.5,184},{103.5,183},{91.5,226}});
        fill(tone(0xb0b9ba,0xafafaf));
        // Broad planes of the two cropped stones. The cap and face are
        // independent of the actor and remain in place on his disappearance.
        stone({{-2,303},{65,303},{78,333},{75,362},{-2,362}},0x48516a,0x1a1937,76,305,59);
        stone({{-2,306},{65,300},{72,318},{39,321},{-2,316}},0xb5acaa,0x546287,142,299,24);
        stone({{-2,188},{34,193},{63,301},{38,318},{-2,310}},0x686486,0x343858,100,188,129);
        stone({{1,212},{34,193},{63,301},{38,318}},0xe9e1cf,0x9fb8bc,192,190,129);
        stone({{-2,189},{34,193},{3,212},{-2,211}},0xe8ddc8,0xb7c0c2,190,188,26);
        stone({{417,323},{440,312},{490,320},{490,362},{416,362}},0x4a4c68,0x14132f,60,314,46);
        stone({{418,322},{441,312},{490,316},{490,327},{447,332}},0x938699,0x4d5276,105,313,16);
        stone({{434,315},{467,185},{490,184},{490,323},{450,326}},0x857991,0x343a63,94,185,148);
        stone({{466,186},{490,208},{490,324},{451,326}},0x30274b,0x15122e,40,185,138);
        stone({{466,185},{490,183},{490,208}},0xb7a1a4,0x796c8c,148,185,24);
        trace(1,3);fill(tone(0x16162f,0x1e1e1e),.27);
        trace(1,4);fill(tone(0xc2d2c6,0xe4e4e4),.24);
        if(!flat) {
            halo({359,256},114,87,0xf4cec8,.14);
            halo({113,254},83,122,0xfff5ce,.19);
            halo({144,344},68,79,0xc7d9b9,.13);
            halo({419,322},89,126,0x080723,.47);
        }
        move(170,202);line(301,204);line(298,247);line(294,252);line(298,256);
        line(299,359);line(173,362);line(173,311);line(175,305);line(172,300);close();
        Gradient face(250,202,237,355);
        face.at(0,0x4a4869);face.at(.57,0x303859);face.at(1,0x181831);
        if(flat)fillEdge(0x3e3e3e,1.2,0x191919);else fillEdge(face,1.2,0x111028);
        stone({{170,202},{192,190.3},{281,190.9},{301,204},{248,205.6},{191,204.7}},
              0xffeed1,0xabbec8,191,188,26);
        trace(1,5);fill(tone(0x10112c,0x141414),.43);
        move(299,248);line(290,257);line(286,256);line(268,273);
        stroke(.83,tone(0x171431,0x1f1f1f),.85);
        trace(1,6);fill(tone(0x0c0b22,0x111111),.91);
        trace(1,7);fill(tone(0x9391a0,0x919191));
    }
    void perch(){
        // Keep the short contour above the perch separate from the
        // mass of wood. The hairline is broken in the softest exposures.
        move(97.3,307.4);curve(100.6,293.8,112.4,296.3,120,285.8);
        curve(125,279.3,131.5,277.3,137.3,282.1);
        stroke(1.02,tone(0x171229,0x141414));
        move(152,274.4);curve(155,251.4,171,258.4,178,268.4);
        curve(184,273.4,196,270.4,204,277.4);
        move(230,275);curve(258,271.7,289,267.3,310,272.4);
        move(360,105);curve(373,103,375,89,384,110);
        curve(392,95,399,85,407,107);
        move(415,123);curve(405,141,381,168,410,189);
        move(422,211);curve(475,248,433,260,410,284);
        stroke(.99,tone(0x171229,0x141414),.9);
        // Restore the top of the left crook and the second shoulder
        // above the lit slit. The plate stays fixed through the cutaway.
        pose(2,0,[](Point q){
            double bend=window(q.x,117,138,192,208)+window(q.x,264,280,319,334);
            double top=window(q.y,247,259,285,302);
            double lower=window(q.x,180,207,264,285)*window(q.y,289,297,302,307);
            return Point{q.x,q.y-.73*bend*top-.63*lower};
        });
        Gradient ink(0,0,0,360);
        ink.at(0,0x120f24);ink.at(.5,0x1e1536);ink.at(1,0x09071b);
        if(flat)fill(0x111111);else fill(ink);
    }
    void prepare(Sheet& page,bool night){
        field(page,night);
        if(night)perch();else cemetery();
    }
};
}
