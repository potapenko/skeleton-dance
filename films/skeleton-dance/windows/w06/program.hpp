#pragma once
#include "bank.hpp"
#include "hound.hpp"
#include "shoots.hpp"

namespace playphraseme::howl {
struct View {
    bool flat=false;
    bool dog=true;
    bool wind=true;
};

class Scene {
    const View view;
    const Score score;
    Sheet scenery, plate;
public:
    explicit Scene(int height, View options={}):
        view(options), scenery(height*61/45,height), plate(height*61/45,height) {
        const double zoom=height/360.;
        cairo_scale(scenery.ctx,zoom,zoom);
        cairo_scale(plate.ctx,zoom,zoom);
        Bank set(scenery.ctx,view.flat);
        set.sky();
        set.tree();
    }

    Sheet& draw(const Cue& cue) {
        plate.copy(scenery);
        if (view.wind) {
            Shoots wind(plate.ctx,cue,view.flat);
            wind.upper();
            wind.rush();
        }
        Bank(plate.ctx,view.flat).fence();
        if (view.dog) {
            Step step(score,cue);
            Hound(plate.ctx,step,view.flat).draw(cue);
        }
        Bank(plate.ctx,view.flat).earth();
        plate.check();
        return plate;
    }
};
} // namespace playphraseme::howl

namespace assignment { using Player=playphraseme::howl::Scene; }
