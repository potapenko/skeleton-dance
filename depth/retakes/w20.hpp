#pragma once
#include "tablet.hpp"
#include "frame-edge.hpp"
#include "../../films/skeleton-dance/windows/w20/motion.hpp"

namespace balance {
class OnTheRoll : public Articulation {
    playphraseme::relief::CameraEdge frame;
public:
    OnTheRoll(const Score& score,int key,unsigned actor,
              const std::array<Pins,2>& now,bool together)
        :Articulation(score,key,actor,now,together),frame(score.at(key).offset){
        for(const auto& island:score.pose(key).islands){
            if(island.actor>=2 || (island.actor^score.at(key).exchange)!=actor)continue;
            for(const auto& path:island.paths)frame.survey(path);
        }
    }
    Point carry(Point p)const{return frame.keep(p,Articulation::carry(p));}
};
} // namespace balance
#define Articulation OnTheRoll
#define Stage ReflectingTablet
#include "../../films/skeleton-dance/windows/w20/program.hpp"
#undef Articulation
#ifndef PLAYPHRASEME_EMPTY
#undef Stage
#endif
