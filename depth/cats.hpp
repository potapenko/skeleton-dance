#pragma once
#include "../films/skeleton-dance/scene.hpp"
#include "camera.hpp"

namespace playphraseme::relief {
// Stems, distant crosses and small stones lead into the hedge. The two
// paws and the visitor share one closer set of slabs throughout w07–w10.
class CatsSet {
    Stack planes;
    Sheet set;
    double previous=99.;
public:
    CatsSet(int h,const cats::Style& style):
        planes(h/360,{0x878eae,.175,.83,.17}),set(h*61/45,h){
        cairo_scale(set.ctx,h/360.,h/360.);
        planes.add({"disc-and-sky",Material::sky,1},field,0,[&](Sheet& page){
            cats::Cemetery(page.ctx,style).heavens();
        });
        planes.support("outer-yard",.76);
        planes.add({"hedge-and-crosses",Material::foliage,0,Relation::planted,
                    "outer-yard",1.88},field,.92,[&](Sheet& page){
            cats::Cemetery(page.ctx,style).farGround();
        });
        planes.add({"willow",Material::timber,.45,Relation::independent,{},1.04},
            {375,-4,495,238},.65,[&](Sheet& page){
                cats::Cemetery(page.ctx,style).willow();
            });
        planes.support("landing",.22);
        planes.add({"three-supports",Material::stone,0,Relation::planted,"landing"},
            field,0.,[&](Sheet& page){
                cats::Cemetery ink(page.ctx,style);
                for(int i=0;i<3;++i)ink.stone(i);
                // Retain the top of each raised plinth. A lower lip
                // disappears into the turf on the two outer faces.
                depth::Turf turf(page.ctx,false);
                for(int side=0;side<2;++side){
                    Layer keep(page.ctx);
                    if(side){ink.shift(471,0);ink.scale(-1,1);}
                    depth::Foot foot{{95,304},{167,310},1.16,side?3011u:2731u};
                    turf.contact(foot,0x0e112a,.85);
                    turf.fringe(foot,8.,0x0d122c,0x3d5974,.83);
                }
                turf.fringe({{193,323},{279,323},1.25,347},7.,0x101534,0x364967,.75);
#if PLAYPHRASEME_WINDOW == 8
                // This reflected bevel is exposed at the wrist on the reply.
                ink.lineTo({197.,197.5},{275.,199.},1.46,0x51537c,.95);
#endif
            });
        // The near wood carries the live fork. A canvas translation here
        // would break the painted joint at (27,49).
        planes.add({"near-thicket",Material::soil,.22},field,0,[&](Sheet& page){
            cats::Cemetery ink(page.ctx,style);
            ink.thicket();
#if PLAYPHRASEME_WINDOW == 7
            ink.move(-1,-1);ink.line(100,-1);ink.line(100,74);
            ink.line(25,78);ink.curve(12,94,22,114,29,128);
            ink.line(100,131);ink.line(100,361);ink.line(-1,361);
            ink.close();ink.clip();
#endif
            ink.trunk();
        });
    }
    void paint(Sheet& frame,const Cue& cue){
        auto lens=parallax(cue);
        if(previous!=lens.travel){
            planes.expose(set.ctx,lens);
            cats::paper(set);
            previous=lens.travel;
        }
        frame.copy(set);
    }
};
} // namespace playphraseme::relief

#if PLAYPHRASEME_WINDOW >= 9
namespace cats {
// The checked hand, sleeve, recoil and departure code calls this scene
// at its own visibility changes. Only the scenery below those calls varies.
class DepthScene {
    const Style style;
    playphraseme::relief::CatsSet set;
    Sheet frame;
public:
    explicit DepthScene(int h,Style look={}):style(look),set(h,style),frame(h*61/45,h){
        cairo_scale(frame.ctx,h/360.,h/360.);
    }
    Sheet& draw(const Cue& cue){
        set.paint(frame,cue);
        auto pose=cue.pose();
        if(style.visitor)Visitor(frame.ctx,style,pose).perform();
        if(style.left)Cat(frame.ctx,style,pose,false).perform();
        if(style.right)Cat(frame.ctx,style,pose,true).perform();
        Cemetery(frame.ctx,style).twig(pose);
        frame.check();
        return frame;
    }
};
} // namespace cats
#endif
