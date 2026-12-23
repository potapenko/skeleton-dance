#pragma once
#include "pinch.hpp"
#define Performance MovingPair
#include "../../films/skeleton-dance/windows/w08/program.hpp"
#undef Performance

namespace answer {
// The handoff is in the middle of the left animal's recoil. Its tail,
// three teeth and clenched lids belong to one unchanged drawing.
// Keep the right paw, twig and escaping stars on the incoming clock.
struct Performance : MovingPair {
    using MovingPair::MovingPair;
    void play(){
        if(action.f>=1854 || !style.left){
            MovingPair::play();
            return;
        }
        const int height=cairo_image_surface_get_height(cairo_get_target(c));
        const dare::Score book;
        const dare::Ink ink(height,style);
        const playphraseme::Cue held{4629,1849,0,3,true};
        dare::Performance struck(c,style,book,held,ink);
        if(!style.flat)struck.halo({118,205},40,4.5,0x221632,.67);
        struck.feline(false);
        auto other=style;
        other.left=false;
        MovingPair(c,other,action).play();
    }
};
} // namespace answer
