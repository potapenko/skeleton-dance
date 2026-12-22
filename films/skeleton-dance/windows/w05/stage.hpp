#pragma once
#include "yard.hpp"
#include "church.hpp"

namespace midnight {
namespace depth = playphraseme::depth;

// Signed camera travel is reserved for the separate demonstration. The
// production value is zero. All distances are inferred, in relative units.
struct Stage {
    static constexpr double churchPlane=.59,oakPlane=.06,reedPlane=.025;
    static constexpr depth::Air mist{0x95a7b9,.324,.91,.14};
    static constexpr depth::Bounds full{{0,0},{488,360}};
    cairo_t* c;
    Night sky;
    Church church;
    Yard yard;
    depth::Scene scene;
    Stage(cairo_t* ctx,bool unlit,depth::Camera camera):c(ctx),sky(ctx,unlit),
        church(ctx,unlit),yard(ctx,unlit),scene(camera,mist){
        using depth::Material;
        using depth::Relation;
        using depth::Exposure;
        scene.add({"moon-and-sky",Material::sky,1.},full,[this](const Exposure&){sky.sky();});
        scene.add({"skyline",Material::foliage,.965},{{6,139},{226,252}},
                  [this](const Exposure&){sky.copse();});
        scene.add({"cut-tree",Material::foliage,.869,Relation::independent,{},.72},{{64,48},{149,234}},
                  [this](const Exposure&){sky.pollard();});
        scene.add({"thin-tree",Material::foliage,.842,Relation::independent,{},.64},{{200,66},{310,246}},
                  [this](const Exposure&){sky.bareTree();});
        yard.populate(scene,mist);
        scene.add({"church",Material::plaster,churchPlane},{{222,0},{488,273}},
                  [this](const Exposure&){church.draw();});
        scene.add({"oak",Material::timber,oakPlane},{{0,0},{165,360}},
                  [this](const Exposure&){yard.oak();});
        scene.add({"web",Material::silk,.05},{{327,0},{488,145}},
                  [this](const Exposure&){sky.web();});
    }
    void paint(bool flat,std::string_view isolate={}){
        Layer fix(c);cairo_translate(c,0,-.75);
        scene.draw(c,flat,isolate);
    }
};
} // namespace midnight
