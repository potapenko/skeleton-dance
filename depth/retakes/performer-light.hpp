#pragma once
#ifndef PLAYPHRASEME_EMPTY
namespace playphraseme::colour {
// Resolve the painted material before 4:2:0 subsampling. An illuminated
// toe can be much narrower than a chroma cell. Only original vector
// coverage may protect its pigment. The gaps still show the blue plate.
class PerformerLight : public Grade {
#if PLAYPHRASEME_WINDOW == 19
    ::over_the_head::Player actor;
#else
    Sheet mask;
#if PLAYPHRASEME_WINDOW == 17
    ::quartet::Cast actors;
#endif
#endif
public:
#if PLAYPHRASEME_WINDOW == 19
    explicit PerformerLight(int h):Grade(h),actor(h){}
#else
    explicit PerformerLight(int h):Grade(h),mask(h*61/45,h){cairo_scale(mask.ctx,h/360.,h/360.);}
#endif
    Sheet& expose(Sheet& drawing,const Cue& cue,Point pan,const Coverage* occupied=nullptr){
        auto& lit=Grade::expose(drawing,cue,pan,occupied);
#if PLAYPHRASEME_WINDOW == 9
        if(cue.pose()<2210.)return lit;
        relief::clear(mask);
        {
            Layer keep(mask.ctx);
            cats::Style style;
            style.flat=true;
            cats::Visitor guest(mask.ctx,style,cue.pose());
            guest.move(138,-8);guest.line(332,-8);guest.line(332,206);guest.line(280,204);
            guest.line(275,199);guest.line(197,197.5);guest.line(188,204);
            guest.line(138,207);guest.close();guest.clip();
            guest.skull();
        }
        auto* role=mask.data();
#elif PLAYPHRASEME_WINDOW == 17
        relief::clear(mask);
        actors.paint(mask.ctx,cue,15,true);
        auto* role=mask.data();
#elif PLAYPHRASEME_WINDOW == 19
        auto* role=actor.inspect(cue,"flat").data();
#endif
        auto* prior=drawing.data();
        auto* target=lit.data();
        for(int n=0;n<lit.width*lit.height;++n,role+=4,prior+=4,target+=4){
#if PLAYPHRASEME_WINDOW == 19
            float cover=soft(2.f,26.f,float(std::abs(int(role[1])-99)));
#else
            float cover=role[3]/255.f;
#endif
            if(cover<=0.)continue;
            float reflection=0.f;
#if PLAYPHRASEME_WINDOW == 17 || PLAYPHRASEME_WINDOW == 19
            float y=(n/lit.width+.5f)*360.f/lit.height;
            reflection=soft(262.f,315.f,y)*soft(145.f,205.f,role[1])*3.f;
#endif
            for(int k=0;k<3;++k){
                float v=target[k]+(prior[k]+reflection-target[k])*cover;
                target[k]=static_cast<unsigned char>(std::clamp(v+.5f,0.f,255.f));
            }
        }
        cairo_surface_mark_dirty(lit.surface);
        return lit;
    }
};
}
#define Grade PerformerLight
#endif
