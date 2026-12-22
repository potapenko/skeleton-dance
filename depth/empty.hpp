#pragma once
// A still test uses the same scene and light as the performance. The
// measured pan, occluders and grave continue to use the supplied cue.
namespace playphraseme::relief {
#if PLAYPHRASEME_WINDOW == 9 || PLAYPHRASEME_WINDOW == 10
class CastingOff {
    cats::Style style;
    CatsSet slabs;
    Sheet frame;
public:
    explicit CastingOff(int h):slabs(h,style),frame(h*61/45,h){}
    Sheet& draw(const Cue& cue){slabs.paint(frame,cue);return frame;}
};
#elif PLAYPHRASEME_WINDOW == 28
struct CastingOff : photographed::Player {
    explicit CastingOff(int h):photographed::Player(h,playphraseme::w28::setOnly){}
};
#elif PLAYPHRASEME_WINDOW == 29
class CastingOff {
    photographed::Player scene;
public:
    explicit CastingOff(int h):scene(h){}
    Sheet& draw(const Cue& cue){return scene.study(cue,"set");}
};
#elif PLAYPHRASEME_WINDOW == 30
class CastingOff {
    photographed::Player scene;
    static lastbone::Layers scenery(){
        lastbone::Layers view;
        view.stack=view.feet=view.arm=view.impact=false;
        return view;
    }
public:
    explicit CastingOff(int h):scene(h,scenery()){}
    Sheet& draw(const Cue& cue){return scene.draw(cue);}
};
#elif PLAYPHRASEME_WINDOW >= 16 || defined(PLAYPHRASEME_SOLO)
class CastingOff {
#ifdef PLAYPHRASEME_SOLO
    panorama::Stage set;
#elif defined(PLAYPHRASEME_PROCESSION_VIEW)
    procession::Stage set;
#else
    percussion::Stage set;
#endif
    Sheet frame;
public:
    explicit CastingOff(int h):frame(h*61/45,h){cairo_scale(frame.ctx,h/360.,h/360.);}
    Sheet& draw(const Cue& cue){
        set.paint(frame.ctx,cue);
#if PLAYPHRASEME_WINDOW == 21
        landing::Apron(frame.ctx).expose(set.camera(cue));
#endif
        return frame;
    }
};
#endif
} // namespace playphraseme::relief
