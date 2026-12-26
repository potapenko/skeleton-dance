#pragma once
#include "cropped-path.hpp"
#include "rib-shadow.hpp"
#include "../../films/skeleton-dance/windows/w30/hand.hpp"

namespace lastbone {
// The last vertebrae and the raised limbs cross the top border on
// the first three falling poses. The visible tips, lower profiles and
// contact at the grave remain with the original five moving landmarks.
struct Descent : Drawings {
    using Drawings::trace;
    template<class Position>
    void trace(Bone& pen,int id,Position move)const{
        relief::ribShadow(pen,id,move,pen.inkColour());
        if(id!=7588 && id!=7589 && id!=7591){
            Drawings::trace(pen,id,move);
            return;
        }
        relief::CroppedPath frame;
        for(const auto& path:(*this)[id])
            frame.observe(path,relief::CroppedPath::Top,.13,1.8,id==7588?17.:38.);
        Drawings::trace(pen,id,[&](Point p){return frame.expose(p,move(p));});
    }
};
} // namespace lastbone
#define Drawings Descent
#include "../../films/skeleton-dance/windows/w30/program.hpp"
#undef Drawings
