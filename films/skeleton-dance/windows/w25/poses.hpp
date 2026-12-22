#pragma once
#include "bow.hpp"

namespace fiddle {
inline Cel pose(int i){
    Cel c;
    auto balance=weight(i);
    auto p=pull(i);
    struggle(c,i);
    legs(c,i,balance);
    torso(c,i,balance);
    grasp(c,i,p);
    stringLine(c,i,p);
    play(c,i);
    return c;
}
inline Color unlit(Dye d){
    switch(d){
        case Dye::bone:case Dye::face:case Dye::point:case Dye::bow:return 0xdadada;
        case Dye::pad:return 0xcacaca;
        case Dye::tongue:return 0xeeeeee;
        case Dye::coat:return 0x101010;
        case Dye::socket:return 0x1a1a1a;
        default:return 0x111111;
    }
}

inline void order(std::vector<Part>& parts){
    std::stable_sort(parts.begin(),parts.end(),[](auto& a,auto& b){return a.z<b.z;});
}
inline void flat(Brush& b,const Part& p){
    contour(b,p);
    if(!p.closed)b.stroke(p.pen,unlit(p.dye));
    else if(p.pen>0)b.fillEdge(unlit(p.dye),p.pen,unlit(Dye::ink));
    else b.fill(unlit(p.dye));
}
} // namespace fiddle
