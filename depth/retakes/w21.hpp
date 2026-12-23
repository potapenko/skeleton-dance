#pragma once
#include "tablet.hpp"
#include "frame-edge.hpp"
#include "../../films/skeleton-dance/windows/w21/motion.hpp"

namespace landing {
class OpenGate : public Passage {
    Point origin;
    playphraseme::relief::CameraEdge frame;
    bool fixed;
public:
    OpenGate(const Book& book,const Cue& cue)
        :Passage(book,cue),origin(book.at(cue.drawing+int(cue.phase()>.5)).shift),
         frame(origin),fixed(cue.phase()==0. || book.at(cue.drawing).key==book.at(cue.drawing+1).key){
        if(!fixed)for(const auto& surface:drawing)if(!surface.ink)
            for(const auto& path:surface.boundary)frame.survey(path);
    }
    Point map(Point p)const{
        auto q=Passage::map(p);
        return fixed?q:frame.keep(p+origin,q);
    }
};
} // namespace landing
#define Passage OpenGate
#define Stage ReflectingTablet
#include "../../films/skeleton-dance/windows/w21/program.hpp"
#undef Passage
#ifndef PLAYPHRASEME_EMPTY
#undef Stage
#endif
