#pragma once
#include "hand.hpp"

namespace lastbone {
using namespace playphraseme;

// The near socket at entry has a flatter bottom than the one below it.
// The jaw above each inverted crown opens to the right. The rear opening
// between the teeth is ink on the jaw, not a window on the bright meadow.
inline void profiles(Bone& pen,const Drawings& forms,const Cue& cue) {
    if(cue.drawing>=7593) return;
    double time=cue.pose();
    double q=unit(time-7588)+unit(time-7590)+unit(time-7592);
    const Point neck[]={{80,222},{91.8,258.8},{102.2,299.6},{113,336}};
    int i=std::min(2,int(q));
    // A photographed profile ends at the front lip. Only the outgoing
    // crown has enough exposed contour for a descent. Advancing the
    // incoming crop upwards would reveal its cut edge above the rim.
    int source=i;
    int key=source==0?7588:source==1?7589:7591;
    auto delta=mix(neck[i],neck[i+1],q-i)-neck[source];
    Layer local(pen.c);
    pen.shift(delta.x+(source==1?-.36:0),delta.y+(source==1?.19:0));
    Gradient ivory(90,235,90,335);
    ivory.at(0,0xfff7da);ivory.at(.48,0xffeecc);ivory.at(1,0xead5ae);
    auto ink=[&](double x,double y,double w,double h) {
        pen.oval(x,y,w,h,9); pen.fill(pen.inkColour());
    };
    Point root=neck[source];
    pen.move(root.x-6,root.y-11);pen.line(root.x+2,root.y-8);
    pen.line(root.x+2,root.y+13);pen.line(root.x-5,root.y+11);
    pen.line(root.x-7,root.y+6);pen.close();pen.paintBone(ivory,1.15);
    if(key==7588) {
        ink(92,247.7,6.5,5.6);ink(93.1,285.1,6.98,7.07);ink(91.8,326.3,4.6,3.1);
        ink(89.9,272.4,5.1,6.1);ink(87,311,4.2,6.1);
    } else if(key==7589) {
        ink(105,285.3,7.05,6.97);ink(105,325,5.55,5.4);
        ink(102.8,272,5,6.7);ink(101,310.7,4.7,6.7);
        pen.oval(110,256,4.7,4.4);pen.paintBone(ivory,1.3);
    } else ink(113.7,321.5,6.,4.3);
    forms.trace(pen,key+20000);pen.paintBone(ivory,1.34,.2);
    if(key==7588) {
        for(double x:{89.8,93.1,96.8})
            pen.lineTo({x,266.3},{x-.2,268.7},.87,pen.inkColour());
        pen.lineTo({94,303.5},{94,306.1},.84,pen.inkColour());
    }
}
} // namespace lastbone
