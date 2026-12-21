#pragma once
#include "../../../../engine/clock.hpp"
#include "name.hpp"
#include "music.hpp"
#include "credits.hpp"
#include "storm.hpp"

namespace overture {
using namespace playphraseme;

struct Layers {
    bool flat=false;
    bool background=true;
    bool staff=true;
    bool music=true;
    bool credits=true;
    bool title=true;
    bool lightning=true;
};

// The surrounding card and the quoted name are two optical layers.
// The steadied card is a true hold. Projector weave and density flutter
// in the photographic copy are not extra animation keys.
struct Exposure {
    double card, name;

    static Exposure at(const Cue& cue) {
        const int i=cue.drawing;
        const double t=cue.pose();
        if(i<3||i>=375) return {0,0};
        if(i<12) {
            double gain=track(t,{{3,.077},{4,.187},{5,.27},{6,.365},
                                 {7,.48},{8,.585},{9,.71},{10,.812},
                                 {11,.91},{12,1}});
            return {gain,gain};
        }
        if(i<300) return {1,1};
        const double plate=track(t,{{300,.674},{301,.63},{302,.607},{303,.539},
                                   {304,.56},{305,.55},{306,.452},{307,.411},
                                   {308,.321},{309,.274},{310,.209},{311,.079},
                                   {312,.046},{313,.055},{314,.035},{315,0}});
        // Drawings 367–369 hold at one density through slot 925.
        // The large drop belongs to 370. Do not anticipate it on the
        // last two slots of 369 or lose the last full name on 373.
        const double lettering=i<370
            ?track(t,{{300,1},{346,1},{350,.961},{355,.93},{358,.896},
                      {361,.854},{364,.81},{366,.75},{367,.722},{370,.722}})
            :i<374?track(t,{{370,.526},{371,.39},{372,.332},{373,.259}})
                  :.054;
        return {plate,lettering};
    }
};

class Player {
    Sheet print;
    const Layers layers;
    int previous=-1;

    void plate(cairo_t* ctx) const {
        Brush paper(ctx);
        Layer local(ctx);
        cairo_rectangle(ctx,52,12.5,383.5,334.5);
        paper.clip();
        if(layers.flat) {paper.paint(0x212121);return;}
        Gradient dusk(240,12,241,347);
        dusk.at(0,0x110d27);
        dusk.at(.29,0x241a41);
        dusk.at(.64,0x141d3b);
        dusk.at(1,0x0b0d22);
        paper.paint(dusk);
        paper.halo({227,126},248,173,0x735384,.135);
        paper.halo({255,243},222,119,0x436386,.11);
    }

    void surround(cairo_t* ctx,int drawing) const {
        if(layers.background&&drawing<311) plate(ctx);
        Music heading(ctx);
        if(layers.staff&&drawing<311)
            heading.staff(layers.flat?0x424242:0x534665);
        if(layers.music) {
            Gradient gilt(233,72,233,138);
            gilt.at(0,0xffdfac);gilt.at(.48,0xffefc9);gilt.at(1,0xffd494);
            if(layers.flat) heading.color(0xe4e4e4);
            else cairo_set_source(ctx,gilt.p);
            heading.draw(layers.flat);
        }
        if(layers.credits) Credits(ctx).draw(layers.flat);
    }

    void titleCard(cairo_t* ctx,const Cue& cue) const {
        const auto exposure=Exposure::at(cue);
        Brush frame(ctx);
        frame.paint(0);
        if(exposure.card>0) {
            Layer keep(ctx);
            if(exposure.card<1) cairo_push_group(ctx);
            surround(ctx,cue.drawing);
            if(exposure.card<1) {
                cairo_pop_group_to_source(ctx);
                if(cue.drawing<311) cairo_paint_with_alpha(ctx,exposure.card);
                else {
                    // A faint uneven trace of the music and the names
                    // survives before the field finally clears.
                    Gradient trace(52,0,435,0);
                    const bool right=cue.drawing>=313;
                    trace.at(0,white,exposure.card*(right?.15:.68));
                    trace.at(.47,white,exposure.card*.18);
                    trace.at(1,white,exposure.card);
                    cairo_mask(ctx,trace.p);
                }
            }
        }
        if(!layers.title||exposure.name<=0) return;
        Layer isolate(ctx);
        // On the second plate the left quote stays almost stationary.
        // The right end spreads a little over one camera sample farther
        // during the superimposition. Register the whole name together.
        if(cue.drawing<300) frame.shift(.05,.10);
        else {
            const double t=cue.pose();
            const double spread=track(t,{{300,.0034},{305,.0034},{311,.0067},
                                         {329,.0067},{338,.0038},{350,.0038}});
            const double drop=track(t,{{300,.12},{311,-.04},{329,-.04},
                                       {338,.06},{370,.06},{373,.31}});
            cairo_matrix_t optical;
            cairo_matrix_init(&optical,1+spread,.0018,0,1,.12-124*spread,drop-124*.0018);
            cairo_transform(ctx,&optical);
        }
        Name title(ctx);
        if(layers.flat) frame.color(0xf3f3f3,exposure.name);
        else if(cue.drawing==374) {
            Gradient last(89,0,391,0);
            last.at(0,0xffebc8,exposure.name);
            last.at(.26,0xffe5b9,exposure.name*.69);
            last.at(.57,0xffdca6,0);
            last.at(.93,0xffdca6,exposure.name*.19);
            last.at(1,0xffdca6,0);
            cairo_set_source(ctx,last.p);
        } else {
            Gradient light(247,147,247,181);
            light.at(0,0xffe1ab,exposure.name);
            light.at(.33,0xfff2d2,exposure.name);
            light.at(.66,0xffefd2,exposure.name);
            light.at(1,0xffda9f,exposure.name);
            cairo_set_source(ctx,light.p);
        }
        title.draw();
    }

public:
    explicit Player(int height,Layers selection={})
        : print(height*61/45,height),layers(selection) {
        cairo_scale(print.ctx,height/360.,height/360.);
    }

    Sheet& draw(const Cue& cue) {
        const int i=cue.drawing;
        if(cue.globalFrame<0||cue.globalFrame>=1124||i<0||i>448)
            throw std::out_of_range("Outside opening and storm");
        // Reuse only an identical exposure. A cold start always goes
        // through the same drawing code, including in the middle of a fade.
        const int key=i>=12&&i<300?12:i>=315&&i<=328?315:i>=338&&i<346?338:
                      i>=375&&i<=416?375:i>=417?i:-1;
        if(key>=0&&key==previous) return print;
        Layer keep(print.ctx);
        if(i<417) titleCard(print.ctx,cue);
        else {
            Storm field(print.ctx);
            if(layers.background) field.sky(i,layers.flat);
            else field.paint(0);
            if(layers.lightning) Lightning(print.ctx,i,layers.flat).draw();
        }
        print.check();
        previous=key;
        return print;
    }
};
} // namespace overture

namespace assignment {
using Player=overture::Player;
}
