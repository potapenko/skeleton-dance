#pragma once
#define Performance FirstChallenge
#include "../../films/skeleton-dance/windows/w07/performance.hpp"
#undef Performance

namespace dare {
// One enamel edge throughout the held grimace. At this scale the bright
// edge of each tooth used to grow into the two dark separators. Return
// the lip's own coat to the boundary of the three measured shapes.
struct Performance : FirstChallenge {
    using FirstChallenge::FirstChallenge;
    void feline(bool right){
        FirstChallenge::feline(right);
        if(right || cue.drawing<1846 || style.flat)return;
        const auto& face=here.cast[0];
        const Gesture fixed(face,next.cast[0],cue,false);
        if(face.teeth.size()!=3)throw std::runtime_error("Recheck the pinched grin");
        Layer layer(c);
        cairo_rectangle(c,119,165,37,22);
        clip();
        cairo_push_group_with_content(c,CAIRO_CONTENT_ALPHA);
        // The enamel catches light above and to the left. Keep that
        // edge clear of the lower lip at the return of the drawing.
        cairo_save(c);
        shift(-.10,-.13);
        for(auto& tooth:face.teeth){
            loop(fixed.onFace(tooth));
            stroke(.55,white);
        }
        cairo_restore(c);
        auto* mask=cairo_pop_group(c);
        ink.cover(c,mask);
        cairo_pattern_destroy(mask);
    }
};
} // namespace dare
