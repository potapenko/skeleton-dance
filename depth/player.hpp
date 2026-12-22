#pragma once
#include "camera.hpp"
#include "grade.hpp"
#if PLAYPHRASEME_WINDOW >= 7 && PLAYPHRASEME_WINDOW <= 10
#include "cats.hpp"
#endif

// Select the set at compile time. The include for the actual performance
// comes from the registered unit. Leave its measurements and timing alone.
#if PLAYPHRASEME_WINDOW >= 2 && PLAYPHRASEME_WINDOW <= 4
#include "../films/skeleton-dance/units/owl/perch.hpp"
namespace owl {
struct ActorOnly : Perch {
    using Perch::Perch;
    void sky(){
        Layer keep(c);
        cairo_set_operator(c,CAIRO_OPERATOR_CLEAR);
        cairo_paint(c);
    }
    void bough(){}
};
}
#define Perch ActorOnly
#elif PLAYPHRASEME_WINDOW == 9 || PLAYPHRASEME_WINDOW == 10
#define Scene DepthScene
#elif PLAYPHRASEME_WINDOW == 11 || PLAYPHRASEME_WINDOW == 12
#define PLAYPHRASEME_SOLO
#define PLAYPHRASEME_EMBED
#define Stage RegisteredStage
#include "../films/skeleton-dance/units/lawn/program.hpp"
#undef Stage
#undef PLAYPHRASEME_EMBED
#include "rolling-yard.hpp"
#elif (PLAYPHRASEME_WINDOW >= 16 && PLAYPHRASEME_WINDOW <= 21) || \
      (PLAYPHRASEME_WINDOW >= 24 && PLAYPHRASEME_WINDOW <= 26) || PLAYPHRASEME_WINDOW >= 29
#define PLAYPHRASEME_PROCESSION_VIEW
#define PLAYPHRASEME_EMBED
#define Stage RegisteredStage
#include "../films/skeleton-dance/units/procession/program.hpp"
#undef Stage
#undef PLAYPHRASEME_EMBED
#include "rolling-yard.hpp"
#elif PLAYPHRASEME_WINDOW == 22 || PLAYPHRASEME_WINDOW == 23 || \
      PLAYPHRASEME_WINDOW == 27 || PLAYPHRASEME_WINDOW == 28
#define PLAYPHRASEME_EMBED
#define Stage RegisteredStage
#include "../films/skeleton-dance/units/percussion/program.hpp"
#undef Stage
#undef PLAYPHRASEME_EMBED
#include "percussion.hpp"
#if PLAYPHRASEME_WINDOW == 28
#include "../films/skeleton-dance/windows/w28/gesture.hpp"
namespace playphraseme::w28 {
// The only measured path requested by the sunrise painter is the
// distant hedge. Intercept it here before the near rail and feet, then
// restore the ordinary path painter for the entire cast.
inline void distantGrowth(cairo_t* c,const Gesture& action,Material kind){
    if(kind!=hedge)throw std::invalid_argument("Unexpected sunrise contour");
    depth::Distance::layer(c,false,{0,144},{488,360},.58,.17,[&]{
        drawPaths(c,action,kind);
        Brush(c).fill(0x483751);
    });
    cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
    cairo_new_path(c);
}
}
#define drawPaths distantGrowth
#include "../films/skeleton-dance/windows/w28/dawn.hpp"
#undef drawPaths
#endif
#endif

#if PLAYPHRASEME_WINDOW == 29 || PLAYPHRASEME_WINDOW == 30
#include "last-grave.hpp"
#if PLAYPHRASEME_WINDOW == 29
#define OpenGrave PlantedGrave
#else
#define Grave PlantedGrave
#endif
#endif
#define assignment photographed
#include "performance.hpp"
#undef assignment
#undef OpenGrave
#undef Grave
#ifdef Perch
#undef Perch
#endif
#ifdef Scene
#undef Scene
#endif
#if PLAYPHRASEME_WINDOW >= 2 && PLAYPHRASEME_WINDOW <= 8
#include "opening.hpp"
#elif PLAYPHRASEME_WINDOW >= 13 && PLAYPHRASEME_WINDOW <= 15
#include "cutaways.hpp"
#endif

#ifdef PLAYPHRASEME_EMPTY
#include "empty.hpp"
#endif

namespace assignment {
using namespace playphraseme;
#if PLAYPHRASEME_WINDOW >= 2 && PLAYPHRASEME_WINDOW <= 4
using Stage=relief::Opening;
#elif PLAYPHRASEME_WINDOW == 5
using Stage=relief::Midnight;
#elif PLAYPHRASEME_WINDOW == 6
using Stage=relief::Howl;
#elif PLAYPHRASEME_WINDOW == 7
using Stage=relief::Challenge;
#elif PLAYPHRASEME_WINDOW == 8
using Stage=relief::Answer;
#elif PLAYPHRASEME_WINDOW == 13
using Stage=relief::HidingPlace;
#elif PLAYPHRASEME_WINDOW == 14
using Stage=relief::Projectile;
#elif PLAYPHRASEME_WINDOW == 15
using Stage=relief::Heads;
#elif defined(PLAYPHRASEME_EMPTY) && PLAYPHRASEME_WINDOW >= 9
using Stage=relief::CastingOff;
#else
using Stage=photographed::Player;
#endif

class Player {
    Stage stage;
    colour::Grade grade;
#ifdef PLAYPHRASEME_SOLO
    panorama::Set registration;
#elif defined(PLAYPHRASEME_PROCESSION_VIEW)
    procession::Camera registration;
#endif
public:
    explicit Player(int h):stage(h),grade(h){}
    Sheet& draw(const Cue& cue){
#if (PLAYPHRASEME_WINDOW >= 2 && PLAYPHRASEME_WINDOW <= 5) || PLAYPHRASEME_WINDOW == 14
        return stage.draw(cue,grade);
#else
        auto& image=stage.draw(cue);
#if !defined(PLAYPHRASEME_EMPTY) && (PLAYPHRASEME_WINDOW == 9 || PLAYPHRASEME_WINDOW == 10)
        // Use the current drawing to protect the pale back, not the
        // colour of an adjacent patch of moonlight or the previous frame.
        double t=cue.pose();
        std::unique_ptr<colour::Coverage> mask;
        if(t>2272.&&(t<2332.||t>2434.)){
            mask=std::make_unique<colour::Coverage>(image);
            auto c=mask->context();
            cats::Style style;
            style.flat=true;
#if PLAYPHRASEME_WINDOW == 9
            if(t<2277.)w09::Recoil(c).face(style,t,true);
            else cats::Cat(c,style,t,true).perform();
#else
            if(t<=2302.)cats::Cat(c,style,t,true).perform();
            else if(t<2332.)flight::Escape(c,style,t,true).run();
            else if(t<2530.){
                flight::Performance(c,style,t).play();
                if(t>2509.)flight::Rush(c,style,t,flight::RushPose::sample(t)).play();
            }else flight::Passage(c,style,t).through();
#endif
        }
        return grade.expose(image,cue,{},mask.get());
#elif defined(PLAYPHRASEME_SOLO)
        return grade.expose(image,cue,registration.camera(cue));
#elif defined(PLAYPHRASEME_PROCESSION_VIEW)
        return grade.expose(image,cue,cue.drawing<7807?registration.at(cue):Point{});
#else
        return grade.expose(image,cue,{});
#endif
#endif
    }
};
} // namespace assignment
