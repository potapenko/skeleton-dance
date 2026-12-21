#pragma once
#include "../../scene.hpp"
#include "hands.hpp"
#include "recoil.hpp"
#include <optional>

namespace assignment {
using namespace playphraseme;

// Keep the pilot Scene and its global Cue, including the last fraction of
// drawing 2301. Only the hands and the brief sleeve crossing need separate passes.
class Player {
    int height;
    cats::Style style;
    std::optional<cats::Scene> stage;
    bool visitor = false, peeling = false;

    // At two angles of each turn a narrow fourth tooth comes into view.
    // Follow the moving mouth. Leave the profile and the left grin alone.
    static void clenchedRow(cairo_t* c, double f) {
        if (f>=2125.) return;
        double beat = std::fmod(f-2110.,4.);
        double amount = window(beat,1.,2.,2.05,3.);
        if (amount<=0.) return;
        bool high = std::fmod(f-2110.,8.)<4.;
        Point corner = high ? motion(beat,{{1,384,139},{2,390.4,141.6},{3,383,136.3}})
                            : motion(beat,{{1,375,139.5},{2,366,141.1},{3,374,136.5}});
        if (f>=2124.) corner=motion(f,{{2124,366,140},{2125,366,141}});
        Brush brush(c);
        Layer local(c);
        brush.shift(corner.x,corner.y);
        brush.rotate(high?-8.:7.);
        double x = high ? 7.2 : 6.9;
        brush.lineTo({x+.36,-3.1},{x-.52,2.7},1.22*amount,cats::pen);
    }
public:
    explicit Player(int h, cats::Style s={}):height(h),style(s) {}

    Sheet& draw(const Cue& cue) {
        const double f=cue.pose();
        bool show = style.visitor && f>=2202.5;
        bool peel = f>2273. && f<2277.;
        if (!stage || show!=visitor || peel!=peeling) {
            auto layers=style;
            visitor=show;
            peeling=peel;
            layers.visitor=show;
            if (peel) layers.left=layers.right=false;
            stage.emplace(height,layers);
        }
        Sheet& frame=stage->draw(cue);
        if (style.right) clenchedRow(frame.ctx,f);
        if (style.visitor && f>=2189. && !show)
            w09::Hands(frame.ctx,style,f).draw();
        if (f>2272. && f<2277.) {
            w09::Recoil lip(frame.ctx);
            if (style.left) lip.face(style,f,false);
            if (style.right) lip.face(style,f,true);
        }
        frame.check();
        return frame;
    }
};
} // namespace assignment
