#pragma once
#define Player ReturningPair
#include "../../films/skeleton-dance/windows/w09/program.hpp"
#undef Player

namespace assignment {
// A final pair of splashes crosses the hollow after the long spray.
// Both taper away from the wood. They leave with drawing 2110 while
// the opening between the fixed trunk and the face stays in register.
struct Player : ReturningPair {
    using ReturningPair::ReturningPair;
    Sheet& draw(const Cue& cue){
        auto& frame=ReturningPair::draw(cue);
        if(cue.drawing==2110){
            Brush ink(frame.ctx);
            ink.band({35.1,87.41},{29.2,90.48},{20.6,97.5},{12.6,102.8},
                     .85,3.34,1.30,4.04);
            ink.fill(0x100d29);
            ink.band({47.2,95.8},{36.8,99.1},{23.4,111.8},{8.2,128.9},
                     .29,2.18,5.72,5.42);
            ink.fill(0x100d29);
            frame.check();
        }
        return frame;
    }
};
} // namespace assignment

#include "performer-light.hpp"
