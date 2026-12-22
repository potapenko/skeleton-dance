#pragma once
#include "hand.hpp"
#include "../../../../engine/clock.hpp"

namespace lastbone {
using namespace playphraseme;

struct Shin {
    Point head, ankle, toe;
    double arch=0;
};

struct Step { Shin back, front; };

inline int repeat(int d) {
    if (d>=7653 && d<=7657) return d-8;
    if (d>=7665 && d<=7681) return 7661+(d-7661)%4;
    if (d>=7693 && d<=7754) return 7685+(d-7685)%8;
    return d;
}

// The free heads, ankles and tips are separate controls. Screen left is
// not an identity. Follow each leg across the other, then reverse the two
// assemblies through the narrow tip-down pose. Off-camera continuations
// constrain entry only, and are clipped by the camera.
inline Step stride(int drawing) {
    switch (repeat(drawing)) {
    case 7627: return {{{493,279},{539,299},{512,337}},{{518,266},{509,316},{496,338}}};
    case 7628: return {{{485,275},{528,291},{478,303}},{{503,267},{509,342},{498,343}}};
    case 7629: return {{{464,281},{507,302},{474,313}},{{484,283},{509,335},{468,335}}};
    case 7630: return {{{466,286},{511,300},{467,337}},{{458,262},{482,314},{447,303}}};
    case 7631: return {{{436,283},{484,292},{472,324},-4},{{447,263},{447,317},{411,293},-4}};
    case 7632: return {{{411,285},{462,301},{438,321},1},{{428,279},{433,339},{399,319},-2}};
    case 7633: return {{{392,290},{444,315},{400,320}},{{412,292},{432,342},{394,342}}};
    case 7634: return {{{377,266},{397,315},{365,295}},{{396,284},{424,333},{390,343},-5}};
    case 7635: return {{{378,286},{426,303},{404,337},-3},{{365,248},{363,302},{332,280},-4}};
    case 7636: return {{{352,268},{398,290},{373,321},-3},{{337,261},{337,325},{308,302},-4}};
    case 7637: return {{{326,275},{345,328},{303,327}},{{328,270},{376,294},{350,318},-4}};
    case 7638: return {{{324,275},{338,328},{303,327}},{{329,261},{363,302},{324,305},-4}};
    case 7639: return {{{330,276},{341,328},{303,328}},{{345,260},{357,312},{325,292},2}};
    case 7640: return {{{335,275},{340,328},{303,328}},{{350,276},{356,335},{324,316},-2}};
    case 7641: return {{{338,275},{339,328},{303,328}},{{355,283},{357,338},{319,339}}};
    case 7642: return {{{331,267},{343,312},{305,330},-3},{{350,279},{357,335},{320,340},-3}};
    case 7643: return {{{318,257},{347,296},{308,306},-5},{{346,271},{356,322},{322,341}}};
    case 7644: return {{{328,271},{343,319},{309,307}},{{335,261},{358,309},{322,323},-2}};
    case 7645: return {{{340,278},{340,328},{301,330}},{{321,257},{354,292},{316,301},-4}};
    case 7646: return {{{330,274},{340,322},{301,330},-3},{{331,256},{359,300},{322,291},-5}};
    case 7647: return {{{327,265},{334,310},{303,330},-4},{{346,260},{360,310},{326,290}}};
    case 7648: return {{{321,255},{342,294},{307,310}},{{354,270},{361,325},{324,312}}};
    case 7649: return {{{311,243},{343,282},{306,289},-5},{{352,287},{358,339},{320,339}}};
    case 7650: return {{{320,244},{343,291},{306,281},-3},{{350,279},{356,337},{320,340}}};
    case 7651: return {{{334,250},{346,297},{310,279}},{{344,270},{355,321},{321,340},-3}};
    case 7652: return {{{343,260},{343,315},{303,302}},{{334,256},{356,307},{321,322}}};
    case 7658: return {{{319,244},{342,289},{306,280}},{{342,277},{366,326},{338,341},-7}};
    case 7659: return {{{335,247},{347,297},{312,279}},{{332,267},{370,290},{350,323},-2}};
    case 7660: return {{{337,263},{342,311},{302,299}},{{338,268},{344,308},{309,324},-3}};
    case 7661: return {{{327,282},{343,328},{302,329}},{{340,268},{321,319},{280,317}}};
    case 7662: return {{{325,281},{337,327},{302,329}},{{337,266},{341,315},{301,320},-2}};
    case 7663: return {{{325,281},{344,328},{302,329}},{{331,269},{369,291},{346,322}}};
    case 7664: return {{{326,281},{341,327},{302,329}},{{334,264},{359,304},{321,321}}};
    case 7682: return {{{340,263},{345,328},{320,332},-3},{{342,249},{341,313},{305,321}}};
    case 7683: return {{{356,252},{345,301},{341,328}},{{357,243},{363,297},{349,329}}};
    case 7684: return {{{377,265},{363,314},{400,307},6},{{383,243},{369,289},{383,319},-4}};
    case 7685: return {{{391,277},{384,326},{418,327}},{{405,253},{369,290},{406,299},-5}};
    case 7686: return {{{393,271},{382,319},{418,330},2},{{396,256},{368,300},{403,294},-3}};
    case 7687: return {{{401,265},{385,319},{420,333}},{{383,262},{361,315},{399,298},4}};
    case 7688: return {{{407,254},{382,296},{420,308},-2},{{378,276},{362,326},{401,314},5}};
    case 7689: return {{{422,244},{384,280},{420,290},-4},{{376,285},{363,338},{404,339}}};
    case 7690: return {{{406,245},{384,285},{419,282},-3},{{379,282},{362,332},{401,339},3}};
    case 7691: return {{{396,249},{382,303},{417,281},4},{{386,270},{370,323},{401,340}}};
    case 7692: return {{{398,259},{383,315},{419,303},6},{{392,258},{370,306},{404,322}}};
    default:   return {{{398,249},{388,303},{422,281},4},{{386,270},{374,323},{404,340}}};
    }
}

inline Shin swing(Shin a,Shin b,double t) {
    // Keep the toe rotating about the load-bearing joint. Straight
    // interpolation of the tip alone would collapse it during the turn.
    Point u=a.toe-a.ankle,v=b.toe-b.ankle;
    double arc=std::atan2(u.x*v.y-u.y*v.x,u.x*v.x+u.y*v.y);
    double angle=std::atan2(u.y,u.x)+t*arc;
    double length=lerp(std::hypot(u.x,u.y),std::hypot(v.x,v.y),t);
    Point ankle=mix(a.ankle,b.ankle,t);
    Point toe=ankle+Point{std::cos(angle),std::sin(angle)}*length;
    if (std::abs(u.y)<1.5 && std::abs(v.y)<1.5) toe=mix(a.toe,b.toe,t);
    return {mix(a.head,b.head,t),ankle,toe,lerp(a.arch,b.arch,t)};
}

inline void foot(Bone& p,const Shin& bone,bool far) {
    Point top=bone.head,ankle=bone.ankle,tip=bone.toe;
    Point v=ankle-top, n=normal(v), t{n.y,-n.x};
    Gradient g(top.x,top.y-6,ankle.x,ankle.y+6);
    g.at(0,0xfff4d5);g.at(.62,0xffeecb);g.at(1,far?0xe8d4ab:0xf4dfbc);
    p.m(top+n*2.84+t*3);
    p.b(top+n*10,top+n*6-t*7,top-t*3.7);
    p.b(top-n*6-t*7,top-n*10,top-n*3+t*3);
    p.b(top+v*.34-n*2.52,top+v*.79-n*1.85,ankle-n*3.05-t*4);
    p.b(ankle-n*8.5,ankle-n*5+t*2,ankle+t*2);
    p.b(ankle+n*8+t*3,ankle+n*8-t*1.4,ankle+n*3.2-t*4);
    p.b(top+v*.67+n*1.89,top+v*.37+n*2.16,top+n*2.84+t*3);
    p.close();p.paintBone(g,1.35);
    Point w=tip-ankle;
    double length=std::hypot(w.x,w.y);
    Point side=normal(w);Point forward=w*(1/std::max(1.,length));
    Point heel=ankle-forward*13;
    auto sole=[&](double f,double offset=0.) {
        return mix(ankle,tip,f)+Point{0,bone.arch*4*f*(1-f)}+side*offset;
    };
    p.m(heel);
    p.b(heel-side*5.5,sole(-.09,-3.92),sole(.21,-3.97));
    p.b(sole(.51,-3.94),sole(.77,-3.71),sole(.93,-3.21));
    p.b(sole(1,-3.2),sole(1.07,-.6),sole(.96,.07));
    p.b(sole(1.01,2.8),sole(.9,3.25),sole(.8,3.42));
    p.b(sole(.72,3.94),sole(.49,3.97),sole(.22,4.13));
    p.b(sole(.02,4.55),heel+side*6,heel);
    p.close();p.paintBone(g,1.29);
    for (double f:{-.075,.126,.315}) {
        p.m(sole(f,-4.1));
        p.b(sole(f-.04,-1.7),sole(f+.03,2.6),sole(f-.016,4.12));
        p.stroke(.94,p.inkColour(),.92);
    }
    p.m(sole(.335,-.47));p.b(sole(.56,-.94),sole(.84,-.84),sole(.976,.2));
    p.stroke(.95,p.inkColour());
    p.m(sole(.44,1.47));p.b(sole(.53,1.63),sole(.72,1.97),sole(.81,3.4));
    p.stroke(.82,p.inkColour(),.93);
}

// On the eight right-facing poses the far toes are much dimmer than
// the upright shins. Their two fine curves extend beyond the lit core.
// Lay the grey return underneath the ivory. The free tips are distinct.
inline void returns(Bone& pen, int pose) {
    auto toe=[&](Point root,Point mid,Point end,double width) {
        pen.m(root);
        pen.b(mix(root,mid,.75),mix(mid,end,.34),end);
        Gradient light(root.x,root.y,end.x,end.y);
        light.at(0,0xeddbb9);light.at(.72,0xd5bf9e);light.at(1,0xb4a595);
        pen.lit(light,width,1.22);
    };
    switch (pose) {
        case 7685:
            toe({395,324.7},{405,324.1},{417,325.2},2.8);
            toe({392,328.4},{405,328.1},{418,328.8},2.9);
            break;
        case 7686:
            toe({379,296},{391,292},{404,292.4},2.6);
            toe({397,324.9},{409,326},{420,330},2.35);
            break;
        case 7687: toe({376,308},{388,302},{397,295},2.9); break;
        case 7688:
            toe({379,322},{391,320},{400,315},2.68);
            toe({379,326},{391,324},{399,319},2.32);
            break;
        case 7689:
            toe({378,336.5},{390,337},{402,337.4},2.65);
            toe({376,340},{389,340.5},{400,340.7},2.82);
            break;
        case 7690:
            toe({379,336.4},{390,337},{399,337.5},2.64);
            toe({378,340.5},{389,341.1},{398,340.6},2.45);
            break;
        case 7691: toe({395,292},{406,287},{415,279},2.35); break;
        case 7692: toe({402,311},{411,310},{417,307.3},2.62); break;
    }
}

inline void running(Bone& pen,const Drawings& forms,const Cue& cue) {
    int d=cue.drawing;
    if(d<7627 || d>=7755) return;
    Layer contact(pen.c);
    // The planted heel varies by less than two source pixels across
    // these six returns. Keep its support between the repeated contacts.
    double registration=track(cue.pose(),{{7661,0},{7665,-1},{7669,-1.5},
                                          {7673,-1.5},{7677,-1},{7681,-1},{7682,0}});
    if(cue.step==0 || cue.held) {
        pen.shift(0,registration);
        returns(pen,repeat(d));
        pen.exposed(forms,repeat(d),{339,246},{346,341},1.36);
        return;
    }
    auto start=stride(d),end=stride(d+1);
    if (d>=7661 && d<7682) pen.shift(0,.6+registration*.5);
    foot(pen,swing(start.back,end.back,cue.phase()),true);
    foot(pen,swing(start.front,end.front,cue.phase()),false);
}
} // namespace lastbone
