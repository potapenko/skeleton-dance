#pragma once
#define PLAYPHRASEME_EMBED
#include "../../units/procession/program.hpp"
#undef PLAYPHRASEME_EMBED
#include "grave.hpp"
#include "iris.hpp"
#include "stride.hpp"
#include "title.hpp"
#include "tumble.hpp"
#include <memory>

namespace lastbone {
using namespace playphraseme;

// Layer switches are for the private isolation and monochrome proofs.
struct Layers {
    bool flat=false, set=true, grave=true, stack=true, impact=true;
    bool feet=true, arm=true, iris=true, lettering=true, staff=true;
};

inline void dust(Bone& pen,const Drawings& forms,const Cue& cue) {
    if(cue.drawing<7613 || cue.drawing>7619) return;
    int d=cue.drawing;
    Layer keep(pen.c);
    Gradient chalk(341,248,356,347);
    chalk.at(0,0xffedca);chalk.at(1,0xe2bf98);
    double t=cue.phase();
    forms.trace(pen,d,[&](Point p) {
        if(p.x<276) return p;
        bool high=p.y<300;
        double dx=high?31:34;
        if(d==7613 && p.y>333) return p+Point{12,12}*t;
        if(d==7614 && p.y>332) return p+Point{23,16}*t;
        return p+Point{dx,high?-12.:1.8}*t;
    });
    pen.paintBone(chalk,d<7617?1.35:.95);
    auto streak=[&](Point p, Point z) {
        auto v=Point{29*t,-4*t};
        pen.lineTo(p+v,z+v,1.16,pen.inkColour());
    };
    if (d==7614) streak({301,317},{311,316});
    if (d==7615) {streak({292,349},{305,355});streak({330,318},{344,320});}
    if (d==7616) {streak({347,281},{358,278});streak({357,321},{366,323});}
    if (d==7617) {streak({375,276},{383,273});streak({380,322},{397,325});}
}

inline void chips(Bone& b,const Cue& cue) {
    if(cue.drawing<7661 || cue.drawing>7684) return;
    int d=cue.drawing;
    auto line=[&](double x,double y,double x1,double y1) {
        b.lineTo({x,y},{x1,y1},1.14,b.inkColour());
    };
    switch(repeat(d)) {
        case 7661: line(288,297,289,297.7); line(292,304,294,305);
            line(286,330,287,331);line(296,329,299,331); break;
        case 7662: line(291,307,293,305);line(297,303,298.5,301);
            line(293,331,294,333);line(300,329,302,332); break;
        case 7663: line(297,297,300,295);line(303,294,305,293);
            line(305,335,306,336.5); break;
        case 7664: line(304,291,306,289);line(312,287,314,286);break;
        case 7682: line(297,298,300,296);line(303,292,305,291);line(296,330,298,334);break;
        case 7683: line(312,291,317,289);line(307,324,310,327);break;
        case 7684: line(318,283,321,282);line(316,323,320,325);break;
    }
}

class Scene {
    Drawings forms;
    procession::Stage stage;
    Sheet sheet;
    std::unique_ptr<Sheet> card;
    Layers show;
public:
    explicit Scene(int height,Layers layers={})
        :sheet(height*61/45,height),show(layers) {
        cairo_scale(sheet.ctx,height/360.,height/360.);
    }

    Sheet& draw(const Cue& cue) {
        auto c=sheet.ctx;
        Layer keep(c);
        Bone pen(c,show.flat);
        pen.paint(0);
        if(cue.drawing>=7807) {
            double alpha=Title::exposure(cue);
            if(alpha>0.) {
                if(!card) {
                    card=std::make_unique<Sheet>(sheet.width,sheet.height);
                    cairo_scale(card->ctx,sheet.height/360.,sheet.height/360.);
                    Title(card->ctx,forms,show.flat).draw(show.lettering,show.staff);
                }
                cairo_identity_matrix(c);
                cairo_set_source_surface(c,card->surface,0,0);
                cairo_paint_with_alpha(c,alpha);
            }
            return sheet;
        }
        if(show.iris && cue.drawing>=7802) return sheet;
        if(show.set) {
            Layer background(c);
            stage.paint(c,cue);
            // The illumination of the field rises as the hand emerges,
            // briefly recedes at the pull and returns before the shutter.
            // Keep the shared camera and the contact at entry unchanged.
            double wash=track(cue.pose(),{{7703,0},{7717,.128},{7755,.155},
                                          {7764,.14},{7768,.04},{7771,.19}});
            if(wash>0 && !show.flat) {
                cairo_set_operator(c,CAIRO_OPERATOR_OVERLAY);
                pen.paint(0xffdfbb,wash);
            }
        } else pen.paint(0x686868);
        {
            Layer foreground(c);
            int d=cue.drawing;
            pen.shift(0,-2*range(cue.pose(),7769,7770));
            Grave grave(c,cue.pose(),show.flat);
            if(show.grave) grave.base();
            if(show.grave && d<7607) grave.lid();
            if(show.stack && d<7613) {
                Layer gate(c);
                cairo_rectangle(c,0,0,488,330+grave.block.swell*6);
                pen.clip();
                tumble(pen,forms,cue);
            }
            if(show.arm && d>=7703 && d<7755) {
                Layer aperture(c);
                // The fingertips first appear *inside* the opening. Both
                // the near lip and the short return hide them on the way up.
                if (d<7711) {
                    pen.poly({{186,213},{391,213},{391,327},{271,327},
                              {260,304},{251,302},{256,328},{186,328}});
                    pen.clip();
                }
                fingers(pen,cue.pose());
            }
            if(show.arm && d>=7755 && d<7769) pull(pen,forms,cue);
            if(show.grave) {
                grave.lip();
                if(d>=7607) grave.lid();
            }
            if(show.impact) { dust(pen,forms,cue); chips(pen,cue); }
            if(show.feet) running(pen,forms,cue);
        }
        if(show.iris) shutter(pen,cue,show.flat);
        return sheet;
    }
};
} // namespace lastbone

namespace assignment {
using Player=lastbone::Scene;
}
