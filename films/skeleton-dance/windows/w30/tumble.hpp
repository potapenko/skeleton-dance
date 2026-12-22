#pragma once
#include "profiles.hpp"
#include "../../../../engine/clock.hpp"

namespace lastbone {
using namespace playphraseme;

struct Axes {
    int drawing;
    Point points[5];
};

// All five landmarks move on the same clock but receive different thrust.
// Apply a local displacement to each spline knot. There is one silhouette
// at a time, and every ink crossing changes on a specific pose.
inline Point attached(Point p,const Axes& left,const Axes& right,double t) {
    if(t==0.) return p;
    Point sum{};
    double total=0;
    for (int i=0;i<5;i++) {
        auto q=p-left.points[i];
        double d=90.+q.x*q.x+q.y*q.y;
        double w=1./(d*d);
        sum=sum+(right.points[i]-left.points[i])*w;
        total+=w;
    }
    return p+sum*(t/total);
}

template<std::size_t N>
inline void falling(Bone& pen,const Drawings& forms,const Cue& cue,
                    const Axes (&keys)[N],int shift,double border) {
    int d=cue.drawing;
    if(d<keys[0].drawing) return;
    std::size_t i=0;
    while (i+1<N && keys[i+1].drawing<=d) i++;
    auto& start=keys[i]; auto& next=keys[std::min(i+1,N-1)];
    // The duplicate exposure still hits its photographed anchor. Hold the
    // grip until the pull actually begins. Do not ease out of a long rest.
    double t=next.drawing==d+1?cue.phase():0.;
    bool reverse=t>.5;
    auto& key=reverse?next:start;
    auto& other=reverse?start:next;
    double phase=reverse?1.-t:t;
    Gradient ivory(92,215,shift?199:147,338);
    ivory.at(0,0xfff3ce);ivory.at(.59,0xffedc6);ivory.at(1,shift?0xf6e3be:0xdfc9a5);
    auto place=[&](Point p){return attached(p,key,other,phase);};
    // Low-contrast strokes against the moving wood can fall below the
    // ivory survey. Continue them under the corresponding articulated foot.
    auto strand=[&](Point root,Point h,Point k,Point tip,double radius) {
        pen.m(place(root)); pen.b(place(h),place(k),place(tip));
        pen.lit(ivory,radius,1.18);
    };
    switch(key.drawing) {
        case 7756:
            // The three short toe ends rise behind the brighter crossing
            // foot. Keep their shaded root attached throughout the grasp.
            strand({387,311},{391,310},{394,309},{400,308},5.3);
            break;
        case 7763:
            // Pale shaft passes underneath the turned fingers.
            strand({284,262},{288,264},{295,264},{305,265},5.8);
            break;
        case 7765:
            strand({221,298},{224,298},{227,296},{233,296},4.6);
            break;
        case 7588:
            strand({118,222},{127,207},{134,202},{137,190},1.97);
            strand({115,219},{121,207},{129,201},{134,189},1.69);
            strand({112,215},{117,204},{124,197},{130,189},1.57);
            break;
        case 7589:
            strand({135,191},{142,175},{144,163},{146,151},1.54);
            strand({139,192},{145,175},{148,162},{149,151},1.61);
            break;
        case 7591:
            strand({143,237},{146,223},{145,210},{143,195},1.62);
            strand({147,235},{149,224},{149,209},{147,193},1.57);
            break;
        case 7593:
            strand({159,258},{162,245},{160,232},{158,217},1.62);
            strand({155,259},{157,247},{157,233},{155,218},1.69);
            break;
        case 7595:
            strand({166,291},{170,276},{168,258},{166,247},1.84);
            strand({162,292},{167,274},{164,264},{163,247},1.61);
            strand({158,293},{162,281},{161,257},{159,247},1.54);
            break;
        case 7597:
            strand({174,309},{173,296},{173,288},{172,278},1.7);
            break;
        case 7605:
            strand({157,300},{159,313},{163,320},{171,325},1.77);
            strand({160,301},{161,311},{167,319},{173,324},1.59);
            strand({162,300},{165,310},{170,318},{175,323},1.4);
            break;
    }
    Layer local(pen.c);
    if(key.drawing==7757) pen.shift(0,.5);
    forms.trace(pen,key.drawing+shift,place);
    pen.paintBone(ivory,border,shift?.19:.12);
    if(key.drawing==7763) {
        strand({295,270},{298,267.1},{302.3,261.4},{306.3,259.2},1.53);
    }
}

inline void tumble(Bone& pen,const Drawings& forms,const Cue& cue) {
    // Profile and jaw, low cage, fold of the spine, last pelvis, free toes.
    // Once a part is covered its locator follows the lower rim, never back up.
    static constexpr Axes points[]={
        {7588,{{82,248},{89,192},{116,99},{155,37},{217,4}}},
        {7589,{{93,285},{99,231},{122,126},{146,60},{196,18}}},
        {7591,{{109,324},{108,269},{129,160},{142,91},{186,41}}},
        {7593,{{112,346},{114,302},{133,192},{138,126},{168,72}}},
        {7595,{{129,360},{133,331},{135,226},{139,159},{162,99}}},
        {7597,{{145,360},{141,343},{142,257},{136,194},{155,129}}},
        {7599,{{148,360},{135,343},{129,287},{124,227},{145,158}}},
        {7601,{{140,360},{120,343},{111,310},{112,253},{146,182}}},
        {7603,{{119,360},{105,342},{95,332},{102,280},{134,209}}},
        {7605,{{92,360},{79,342},{76,311},{106,268},{136,227}}},
        {7607,{{70,360},{76,346},{69,316},{98,286},{136,255}}},
        {7609,{{69,360},{84,352},{82,332},{106,310},{130,289}}},
        {7611,{{80,360},{90,348},{111,334},{131,326},{157,312}}}
    };
    profiles(pen,forms,cue);
    falling(pen,forms,cue,points,0,1.43);
}

inline void pull(Bone& pen,const Drawings& forms,const Cue& cue) {
    // The planted end, elbow, cuff, near ankle and the last remaining toe.
    // The heel lags behind the turning wrist until the reach reverses.
    static constexpr Axes points[]={
        {7755,{{222,326},{273,284},{350,263},{383,315},{401,337}}},
        {7756,{{222,326},{273,284},{350,263},{381,312},{401,329}}},
        {7757,{{222,326},{284,278},{373,274},{372,312},{418,331}}},
        {7761,{{226,326},{271,288},{347,265},{381,304},{414,328}}},
        {7762,{{225,326},{252,300},{316,264},{365,287},{407,305}}},
        {7763,{{222,325},{243,306},{285,276},{340,277},{390,287}}},
        {7764,{{226,326},{242,313},{264,295},{319,284},{366,289}}},
        {7765,{{225,326},{229,317},{234,311},{288,285},{334,282}}},
        {7766,{{213,328},{218,324},{218,320},{267,290},{304,282}}},
        {7767,{{204,335},{208,334},{216,331},{235,315},{270,295}}},
        {7768,{{201,342},{201,340},{210,337},{216,334},{240,310}}}
    };
    falling(pen,forms,cue,points,10000,1.42);
}
} // namespace lastbone
