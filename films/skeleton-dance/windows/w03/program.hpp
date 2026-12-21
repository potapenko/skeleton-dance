#pragma once
#define PLAYPHRASEME_EMBED
#include "../../units/owl/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "bird.hpp"
#include "expression.hpp"
#include "flight.hpp"
#include "reach.hpp"
#include "sprays.hpp"

namespace playphraseme::gust {
struct Layers {
    owl::Direction light{};
    bool bats=true, arm=true, sprigs=true;
};

class Scene {
    Layers layers;
    Sheet frame;
public:
    explicit Scene(int height, Layers view={}):layers(view),frame(height*61/45,height) {
        cairo_scale(frame.ctx,height/360.,height/360.);
    }
    Sheet& draw(const Cue& time) {
        auto cr=frame.ctx;
        auto& d=layers.light;
        Performance p(time);
        owl::Camera camera(time.pose());
        owl::Perch set(cr,camera,d);
        set.sky();
        set.bough();
        if(d.bird) {
            owl::Glance glance(time.pose());
            owl::Bird bird(cr,glance,d,camera,time);
            Plumage(cr,p,bird).paint();
            if(d.eyes) {
                Expression(cr,p,d).draw(glance);
            }
        }
        if(layers.sprigs) {
            if(time.pose()<654.) set.breeze();
            else Sprays(cr,time.pose()).draw();
        }
        if(layers.arm) Reach(cr,time.pose()).draw();
        if(layers.bats) Flock(cr,time,d.flat).draw();
        frame.check();
        return frame;
    }
};
} // namespace playphraseme::gust

namespace assignment { using Player=playphraseme::gust::Scene; }
